#ifndef CHARACTER_H
#define CHARACTER_H

#include <optional>
#include <vector>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Vector2.hpp>
#include "Animation.h"
#include "CharacterData.h"
#include "Enemy.h"
#include "Entity.h"
#include "Terrain.h"

class Character : public Entity
{
private:
  struct SteamPuff
  {
    sf::Sprite sprite;
    Animation anim;
    sf::Vector2f velocity;
  };

  const CharacterConfig *config = nullptr;
  sf::RectangleShape body;

  // Texturas compartidas gestionadas por ResourceManager
  const sf::Texture *textCharIdle = nullptr;
  const sf::Texture *textCharRun = nullptr;
  const sf::Texture *textCharAtk = nullptr;
  const sf::Texture *textCharJump = nullptr;
  const sf::Texture *textCharHurt = nullptr;
  const sf::Texture *textCharDeath = nullptr;
  const sf::Texture *steamTexture = nullptr;
  const sf::Texture *activeTexture = nullptr;

  std::optional<sf::Sprite> spChar;
  std::vector<SteamPuff> steamPuffs;
  const std::vector<Terrain> *terrains = nullptr;

  // Fisica independiente de FPS (px/s y px/s^2)
  sf::Vector2f velocity{0.0f, 0.0f};
  sf::Vector2f knockbackVelocity{0.0f, 0.0f};
  bool isGrounded = true;
  static constexpr float gravity = 980.0f;
  static constexpr float knockbackFriction = 1400.0f;
  static constexpr float defaultGroundTopY = 260.0f;
  static constexpr float maxX = 528.0f; // 576 - 48

  // Combate y vida (HP inicializado desde CharacterConfig)
  static constexpr float invulnerableDuration = 1.0f;
  static constexpr float hurtDuration = 0.24f;
  static constexpr float deathDuration = 0.85f;

  int hp = 3;
  int maxHP = 3;
  float invulnerableTimer = 0.0f;
  float hurtTimer = 0.0f;
  float deathTimer = 0.0f;
  float attackCooldownTimer = 0.0f;
  float runSteamTimer = 0.0f;
  bool isAttacking = false;
  bool dead = false;

  // Animacion
  Animation charAnim;
  bool faceR = true;

  void setActiveTexture(const sf::Texture *texture);
  void spawnSteamPuff(const sf::Vector2f &pos, const sf::Vector2f &vel, float scale);

public:
  explicit Character(const sf::Vector2f &pos,
                     CharacterType characterType = CharacterType::Woodcutter,
                     const std::vector<Terrain> *terrains = nullptr);

  void setTerrains(const std::vector<Terrain> *worldTerrains) { terrains = worldTerrains; }

  // Manejo de escena
  void update(float elapsed) override;
  void draw(sf::RenderWindow &) override;

  // Combate, vida y separacion fisica / knockback
  bool takeDamage(int amount = 1);
  void displace(float dx);
  void applyKnockback(float dirX,
                      float horizontalSpeed = 260.0f,
                      float verticalImpulse = -140.0f,
                      bool faceAttacker = true);

  CharacterType getType() const { return config->type; }
  int getHP() const { return hp; }
  int getMaxHP() const { return maxHP; }
  int getAttackDamage() const { return config->attackDamage; }
  bool isInvulnerable() const { return invulnerableTimer > 0.0f || dead; }
  bool isDead() const { return dead; }
  bool isDeathAnimFinished() const { return dead && deathTimer <= 0.0f; }

  // Consultas de estado y colision
  sf::Sprite getSprite() const;
  sf::Vector2f getPosition() const;
  sf::Vector2f getCenter() const;
  sf::FloatRect getHitbox() const;
  std::optional<sf::FloatRect> getAttackHitbox() const;
  bool collidesWithEnemy(const Enemy *) const;
};

#endif
