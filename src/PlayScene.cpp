#include "../headers/include/PlayScene.h"
#include "../headers/include/EndScene.h"
#include "../headers/include/Game.h"
#include "../headers/include/ResourceManager.h"
#include <algorithm>
#include <iostream>
#include <memory>
#include <sstream>
#include <utility>
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/ConvexShape.hpp>

PlayScene::PlayScene()
{
  auto &rm = ResourceManager::getInstance();

  // Fondo, fuente y textura de efecto desde ResourceManager
  const sf::Texture &bgTex = rm.getTexture("./assets/swamp-game-tileset/2 Background/Background.png");
  spBackground.emplace(bgTex);

  dustTexture = &rm.getTexture("./assets/characters/4 Effects/Run_dust_8x38.png");

  const sf::Font &scoreFont = rm.getFont("./assets/font/Cave-Story.ttf");
  scoreText.emplace(scoreFont, "PUNTAJE: 0", 30);
  scoreText->setFillColor(sf::Color::White);
  scoreText->setOutlineColor(sf::Color::Black);
  scoreText->setOutlineThickness(1.5f);
  scoreText->setPosition({12.0f, 4.0f});

  // Crear el personaje en el suelo (y = 210)
  auto character = std::make_unique<Character>(sf::Vector2f{100.0f, 210.0f});
  player = character.get();
  add(std::move(character));

  minVel = 150.0f;
  enemySpawnTimer = 0.0f;
  score = 0.0f;
  createNewEnemy(minVel);

  // Musica de partida
  if (!bgm.openFromFile("./assets/music/GameBGM.wav"))
  {
    std::cerr << "ERROR: no se pudo abrir ./assets/music/GameBGM.wav" << std::endl;
  }
  else
  {
    bgm.setLooping(true);
    bgm.play();
  }
}

PlayScene::~PlayScene()
{
  bgm.stop();
}

void PlayScene::spawnDustEffect(const sf::Vector2f &centerPos)
{
  if (dustTexture == nullptr)
    return;

  DustEffect fx{sf::Sprite(*dustTexture), Animation(dustTexture, 6, 0.055f)};
  fx.anim.updateAnim(0.0f, true, true, false);
  fx.sprite.setTextureRect(fx.anim.uvRect);
  fx.sprite.setOrigin({19.0f, 4.0f}); // centro de 1 frame (38x8)
  fx.sprite.setScale({1.6f, 1.6f});
  fx.sprite.setPosition(centerPos);
  dustEffects.push_back(std::move(fx));
}

void PlayScene::update(float elapsed)
{
  // Actualiza entidades (Character y Enemies)
  BaseScene::update(elapsed);

  // Actualiza y limpia efectos breves de polvo
  for (auto &fx : dustEffects)
  {
    fx.anim.updateAnim(elapsed, true, true, false);
    fx.sprite.setTextureRect(fx.anim.uvRect);
  }
  dustEffects.erase(
      std::remove_if(
          dustEffects.begin(),
          dustEffects.end(),
          [](const DustEffect &fx) { return fx.anim.isFinished(); }),
      dustEffects.end());

  // Si termino la animacion de muerte, transiciona a EndScene
  if (player->isDeathAnimFinished())
  {
    Global::updateHighScore(static_cast<int>(score));
    Game::getInstance().switchScene(std::make_unique<EndScene>());
    return;
  }

  if (!player->isDead())
  {
    // Combate: verifica impacto de la hitbox de ataque del jugador sobre enemigos
    if (const auto attackBox = player->getAttackHitbox())
    {
      bool removedAny = false;
      for (auto it = enemies.begin(); it != enemies.end();)
      {
        Enemy *enemy = *it;
        if (attackBox->findIntersection(enemy->getHitbox()).has_value())
        {
          const sf::FloatRect enemyBox = enemy->getHitbox();
          const sf::Vector2f center{
              enemyBox.position.x + enemyBox.size.x * 0.5f,
              enemyBox.position.y + enemyBox.size.y * 0.5f};
          spawnDustEffect(center);

          score += 15.0f;
          remove(enemy);
          it = enemies.erase(it);
          removedAny = true;
        }
        else
        {
          ++it;
        }
      }
      if (removedAny)
        flushRemovals();
    }

    // Colision enemigo -> jugador (aplica dano, hurt/invulnerabilidad o muerte)
    for (const Enemy *enemy : enemies)
    {
      if (player->collidesWithEnemy(enemy))
      {
        if (player->takeDamage(1))
        {
          if (player->isDead())
          {
            Global::updateHighScore(static_cast<int>(score));
          }
        }
        break;
      }
    }

    // Spawn periodico de enemigos cada 20 segundos
    enemySpawnTimer += elapsed;
    if (enemySpawnTimer >= 20.0f)
    {
      minVel += 20.0f;
      createNewEnemy(minVel);
      enemySpawnTimer -= 20.0f;
    }

    // Puntaje por supervivencia
    score += elapsed;
  }

  std::stringstream tmp;
  tmp << "PUNTAJE: " << static_cast<int>(score);
  if (scoreText)
    scoreText->setString(tmp.str());
}

void PlayScene::drawHeart(sf::RenderWindow &window, const sf::Vector2f &pos, bool filled) const
{
  const sf::Color fillColor = filled ? sf::Color(225, 45, 60) : sf::Color(55, 55, 60, 190);
  const sf::Color outlineColor(20, 15, 20, 230);

  auto drawShapeSet = [&](const sf::Vector2f &offset, const sf::Color &color, float expand) {
    sf::CircleShape leftLobe(5.0f + expand);
    leftLobe.setFillColor(color);
    leftLobe.setPosition({pos.x + offset.x - expand, pos.y + offset.y - expand});

    sf::CircleShape rightLobe(5.0f + expand);
    rightLobe.setFillColor(color);
    rightLobe.setPosition({pos.x + 8.0f + offset.x - expand, pos.y + offset.y - expand});

    sf::ConvexShape bottomTip(3);
    bottomTip.setFillColor(color);
    bottomTip.setPoint(0, {pos.x + 0.6f + offset.x - expand, pos.y + 7.2f + offset.y});
    bottomTip.setPoint(1, {pos.x + 17.4f + offset.x + expand, pos.y + 7.2f + offset.y});
    bottomTip.setPoint(2, {pos.x + 9.0f + offset.x, pos.y + 17.0f + offset.y + expand});

    window.draw(leftLobe);
    window.draw(rightLobe);
    window.draw(bottomTip);
  };

  drawShapeSet({0.0f, 0.0f}, outlineColor, 1.4f);
  drawShapeSet({0.0f, 0.0f}, fillColor, 0.0f);
}

void PlayScene::draw(sf::RenderWindow &window)
{
  if (spBackground)
    window.draw(*spBackground);

  BaseScene::draw(window);

  for (const auto &fx : dustEffects)
    window.draw(fx.sprite);

  if (scoreText)
    window.draw(*scoreText);

  // HUD de corazones/vidas en la esquina superior derecha
  if (player != nullptr)
  {
    const int maxHearts = player->getMaxHP();
    const int currentHP = player->getHP();
    constexpr float heartSpacing = 24.0f;
    const float startX = 576.0f - 14.0f - static_cast<float>(maxHearts) * heartSpacing + 6.0f;
    constexpr float heartY = 12.0f;

    for (int i = 0; i < maxHearts; ++i)
    {
      drawHeart(window, {startX + static_cast<float>(i) * heartSpacing, heartY}, i < currentHP);
    }
  }
}

void PlayScene::createNewEnemy(float speed)
{
  auto enemy = std::make_unique<Enemy>(player->getPosition(), speed);
  enemies.push_back(enemy.get());
  add(std::move(enemy));
}
