#ifndef CHARACTER_H
#define CHARACTER_H

#include <optional>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Vector2.hpp>
#include "Entity.h"
#include "Animation.h"
#include "Enemy.h"

class Character : public Entity
{
private:
  sf::RectangleShape body;
  sf::Texture textCharIdle;
  sf::Texture textCharRun;
  sf::Texture textCharAtk;
  sf::Texture textCharJump;
  std::optional<sf::Sprite> spChar;
  const sf::Texture *activeTexture = nullptr;

  // Fisica independiente de FPS (px/s y px/s^2)
  sf::Vector2f velocity{0.0f, 0.0f};
  bool isGrounded = true;
  static constexpr float moveSpeed = 180.0f;
  static constexpr float jumpSpeed = -420.0f;
  static constexpr float gravity = 980.0f;
  static constexpr float groundY = 210.0f;
  static constexpr float maxX = 528.0f; // 576 - 48

  // Animacion
  Animation charAnim;
  bool faceR = true;

public:
  explicit Character(const sf::Vector2f &);
  // Manejo de escena
  void update(float elapsed) override;
  void draw(sf::RenderWindow &) override;
  // Consultas de estado y colision
  sf::Sprite getSprite() const;
  sf::Vector2f getPosition() const;
  sf::FloatRect getHitbox() const;
  bool collidesWithEnemy(const Enemy *) const;
};

#endif
