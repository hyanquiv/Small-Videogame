#ifndef ENEMY_H
#define ENEMY_H

#include <optional>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Vector2.hpp>
#include "Entity.h"
#include "Animation.h"

class Enemy : public Entity
{
private:
  const sf::Texture *textEnemy = nullptr; // gestionada por ResourceManager
  std::optional<sf::Sprite> spEnemy;
  // Velocidad del enemigo en px/s
  sf::Vector2f vellEnemy{0.0f, 0.0f};
  // Limites de pantalla para sprite 48x48 en ventana 576x324
  static constexpr float maxX = 528.0f;
  static constexpr float maxY = 276.0f;
  static constexpr float minSpawnDistance = 160.0f;
  // Animacion
  Animation enemyAnim;
  bool faceR = true;

public:
  explicit Enemy(const sf::Vector2f &avoidPos = {100.0f, 210.0f}, float baseSpeed = 150.0f);
  // Manejo de escena
  void update(float elapsed) override;
  void draw(sf::RenderWindow &) override;
  // Consultas de estado y colision
  sf::Sprite getSprite() const;
  sf::FloatRect getHitbox() const;
};

#endif
