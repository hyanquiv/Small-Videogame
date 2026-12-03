#include "../headers/include/Enemy.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <random>

namespace
{
std::mt19937 &sharedRng()
{
  static std::mt19937 rng{std::random_device{}()};
  return rng;
}
} // namespace

Enemy::Enemy(const sf::Vector2f &avoidPos, float baseSpeed)
{
  // Cargando texturas
  if (!textEnemy.loadFromFile("./assets/desert-enemys/4 Vulture/Vulture_walk.png"))
    std::cerr << "ERROR: no se pudo cargar Vulture_walk.png" << std::endl;

  spEnemy.emplace(textEnemy);

  auto &rng = sharedRng();
  std::uniform_real_distribution<float> posXDist(0.0f, maxX);
  std::uniform_real_distribution<float> posYDist(0.0f, 220.0f);

  // Evita aparecer encima de la posicion del jugador
  sf::Vector2f spawnPos{maxX, 20.0f};
  const float minDistSq = minSpawnDistance * minSpawnDistance;
  bool foundSafePos = false;
  for (int attempt = 0; attempt < 32; ++attempt)
  {
    const sf::Vector2f candidate{posXDist(rng), posYDist(rng)};
    const float dx = candidate.x - avoidPos.x;
    const float dy = candidate.y - avoidPos.y;
    if (dx * dx + dy * dy >= minDistSq)
    {
      spawnPos = candidate;
      foundSafePos = true;
      break;
    }
  }
  if (!foundSafePos)
  {
    // Respaldo determinista en la esquina superior opuesta al jugador
    spawnPos.x = (avoidPos.x < maxX * 0.5f) ? maxX : 0.0f;
    spawnPos.y = 20.0f;
  }
  spEnemy->setPosition(spawnPos);

  // Velocidad aleatoria en px/s con direccion inicial aleatoria
  const float clampedBase = std::clamp(baseSpeed, 100.0f, 260.0f);
  std::uniform_real_distribution<float> speedDist(clampedBase * 0.75f, clampedBase * 1.1f);
  std::uniform_int_distribution<int> signDist(0, 1);

  vellEnemy.x = speedDist(rng) * (signDist(rng) == 0 ? -1.0f : 1.0f);
  vellEnemy.y = speedDist(rng) * (signDist(rng) == 0 ? -1.0f : 1.0f);
  faceR = (vellEnemy.x >= 0.0f);

  // Animacion (Vulture_walk.png mira nativamente hacia la izquierda)
  enemyAnim.setAnim(&textEnemy, 4, 0.1f);
  enemyAnim.updateAnim(0.0f, faceR, false);
  spEnemy->setTextureRect(enemyAnim.uvRect);
}

void Enemy::update(float elapsed)
{
  // Mover al enemigo de forma independiente de FPS
  sf::Vector2f pos = spEnemy->getPosition();
  pos += vellEnemy * elapsed;

  // Limitar el movimiento del enemigo dentro de la ventana y rebotar
  if (pos.x < 0.0f)
  {
    pos.x = 0.0f;
    vellEnemy.x = std::abs(vellEnemy.x);
  }
  else if (pos.x > maxX)
  {
    pos.x = maxX;
    vellEnemy.x = -std::abs(vellEnemy.x);
  }

  if (pos.y < 0.0f)
  {
    pos.y = 0.0f;
    vellEnemy.y = std::abs(vellEnemy.y);
  }
  else if (pos.y > maxY)
  {
    pos.y = maxY;
    vellEnemy.y = -std::abs(vellEnemy.y);
  }

  faceR = (vellEnemy.x >= 0.0f);
  enemyAnim.updateAnim(elapsed, faceR, false);
  spEnemy->setTextureRect(enemyAnim.uvRect);
  spEnemy->setPosition(pos);
}

void Enemy::draw(sf::RenderWindow &window)
{
  if (spEnemy)
    window.draw(*spEnemy);
}

sf::Sprite Enemy::getSprite() const
{
  return *spEnemy;
}

sf::FloatRect Enemy::getHitbox() const
{
  const sf::FloatRect bounds = spEnemy->getGlobalBounds();
  // En Vulture_walk.png (48x48, mira nativamente a la izquierda), el cuerpo ocupa x=[12..44], y=[21..43]
  constexpr float nativeOffsetX = 12.0f;
  constexpr float offsetY = 21.0f;
  constexpr float hitboxWidth = 32.0f;
  constexpr float hitboxHeight = 22.0f;

  const float left = !faceR
      ? bounds.position.x + nativeOffsetX
      : bounds.position.x + (bounds.size.x - nativeOffsetX - hitboxWidth);

  return sf::FloatRect({left, bounds.position.y + offsetY}, {hitboxWidth, hitboxHeight});
}
