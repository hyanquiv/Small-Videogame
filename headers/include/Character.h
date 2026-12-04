#ifndef CHARACTER_H
#define CHARACTER_H

#include <algorithm>
#include <cstdint>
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
  struct ParticlePuff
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
  const sf::Texture *textCharAtk1 = nullptr;
  const sf::Texture *textCharAtk2 = nullptr;
  const sf::Texture *textCharAtk3 = nullptr;
  const sf::Texture *textCharJump = nullptr;
  const sf::Texture *textCharHurt = nullptr;
  const sf::Texture *textCharDeath = nullptr;
  const sf::Texture *steamTexture = nullptr;
  const sf::Texture *dustTexture = nullptr;
  const sf::Texture *activeTexture = nullptr;

  std::optional<sf::Sprite> spChar;
  std::vector<ParticlePuff> particlePuffs;
  const std::vector<Terrain> *terrains = nullptr;

  // Fisica independiente de FPS y limites del mundo expandido
  sf::Vector2f velocity{0.0f, 0.0f};
  sf::Vector2f knockbackVelocity{0.0f, 0.0f};
  float attackLungeVelocityX = 0.0f;
  float minWorldX = 0.0f;
  float worldWidth = 2304.0f;
  bool isGrounded = true;

  static constexpr float spriteFrameWidth = 48.0f;
  static constexpr float gravity = 980.0f;
  static constexpr float knockbackFriction = 1400.0f;
  static constexpr float attackLungeFriction = 420.0f;
  static constexpr float defaultGroundTopY = 260.0f;

  // Combate estilo Souls: combos, esquiva (dodge roll), estamina y curacion
  static constexpr float invulnerableDuration = 1.0f;
  static constexpr float hurtDuration = 0.24f;
  static constexpr float deathDuration = 0.85f;
  static constexpr float comboWindowDuration = 0.35f;
  static constexpr float finisherRecoveryDuration = 0.35f;
  static constexpr float rollDuration = 0.32f;
  static constexpr float rollCooldownDuration = 0.55f;
  static constexpr float rollSpeed = 360.0f;
  static constexpr float maxStaminaValue = 100.0f;
  static constexpr float staminaRegenRate = 28.0f;
  static constexpr float staminaRegenDelay = 0.45f;
  static constexpr float attackStaminaCost = 20.0f;
  static constexpr float rollStaminaCost = 30.0f;
  static constexpr float healFlashDuration = 0.32f;

  int hp = 3;
  int maxHP = 3;
  float stamina = maxStaminaValue;
  float staminaRegenDelayTimer = 0.0f;

  float invulnerableTimer = 0.0f;
  float hurtTimer = 0.0f;
  float deathTimer = 0.0f;
  float attackCooldownTimer = 0.0f;
  float comboWindowTimer = 0.0f;
  float rollTimer = 0.0f;
  float rollCooldownTimer = 0.0f;
  float rollDir = 1.0f;
  float rollDustTimer = 0.0f;
  float runSteamTimer = 0.0f;
  float healFlashTimer = 0.0f;

  int comboStep = 1;       // proximo paso de combo (1, 2 o 3)
  int activeComboStep = 0; // paso activo durante el golpe (0 si no ataca, 1..3 si ataca)
  std::uint32_t attackSwingId = 0;
  bool isAttacking = false;
  bool isRolling = false;
  bool queuedNextAttack = false;
  bool prevAttackKey = false;
  bool prevRollKey = false;
  bool dead = false;

  // Animacion
  Animation charAnim;
  bool faceR = true;

  float getMinX() const { return minWorldX; }
  float getMaxX() const { return std::max(minWorldX, worldWidth - spriteFrameWidth); }
  void setActiveTexture(const sf::Texture *texture);
  bool consumeStamina(float cost);
  bool startComboAttack(int step);
  void startDodgeRoll(float inputMoveDir);
  void spawnSteamPuff(const sf::Vector2f &pos, const sf::Vector2f &vel, float scale);
  void spawnRollDust(const sf::Vector2f &pos, float scale);

public:
  explicit Character(const sf::Vector2f &pos,
                     CharacterType characterType = CharacterType::Woodcutter,
                     const std::vector<Terrain> *terrains = nullptr,
                     float levelWidth = 2304.0f);

  void setTerrains(const std::vector<Terrain> *worldTerrains) { terrains = worldTerrains; }
  void setWorldWidth(float levelWidth) { worldWidth = levelWidth; }
  void setHorizontalBounds(float minX, float maxX)
  {
    minWorldX = std::max(0.0f, minX);
    worldWidth = std::max(minWorldX + spriteFrameWidth, maxX);
  }

  // Manejo de escena
  void update(float elapsed) override;
  void draw(sf::RenderWindow &) override;

  // Combate, estamina, curacion, esquiva y separacion fisica
  bool takeDamage(int amount = 1);
  bool heal(int amount = 1);
  void healFull();
  void restoreStamina(float amount);
  void displace(float dx);
  void applyKnockback(float dirX,
                      float horizontalSpeed = 260.0f,
                      float verticalImpulse = -140.0f,
                      bool faceAttacker = true);

  CharacterType getType() const { return config->type; }
  int getHP() const { return hp; }
  int getMaxHP() const { return maxHP; }
  float getStamina() const { return stamina; }
  float getMaxStamina() const { return maxStaminaValue; }
  int getAttackDamage() const { return config->attackDamage; }
  int getCurrentAttackDamage() const;
  float getCurrentAttackKnockbackMultiplier() const;
  int getActiveComboStep() const { return isAttacking ? activeComboStep : 0; }
  std::uint32_t getAttackSwingId() const { return attackSwingId; }
  bool isRollingNow() const { return isRolling; }
  bool isInvulnerable() const { return invulnerableTimer > 0.0f || isRolling || dead; }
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
