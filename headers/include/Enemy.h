#ifndef ENEMY_H
#define ENEMY_H

#include <cstdint>
#include <optional>
#include <string>
#include <vector>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Vector2.hpp>
#include "Animation.h"
#include "Entity.h"
#include "Terrain.h"

enum class EnemyType
{
  Vulture,
  Hyena,
  Scorpio,
  Mummy,
  BattleTurtle,
  Centipede
};

struct ProjectileSpawnRequest
{
  std::string texturePath;
  sf::Vector2f position;
  sf::Vector2f velocity;
  bool faceRight = false;
  bool isBackgroundLayer = false; // true: bala opaca (canon trasero, se dibuja detras)
  const class Enemy *owner = nullptr;
};

struct EnemySpec;

class Enemy : public Entity
{
private:
  enum class TurtleAttackMode
  {
    None,
    Horizontal,
    Diagonal45
  };

  enum class TurtleFirePattern
  {
    SyncParallel,
    AsyncBurst
  };

  enum class CentipedeAttackMode
  {
    None,
    Attack2Slam,
    Attack3Bite,
    Attack4ChargePrep,
    Attack4TrainCharge
  };

  EnemyType type = EnemyType::Vulture;
  const EnemySpec *spec = nullptr;

  // Texturas compartidas gestionadas por ResourceManager
  const sf::Texture *idleTexture = nullptr;
  const sf::Texture *walkTexture = nullptr;
  const sf::Texture *attackTexture = nullptr;
  const sf::Texture *altAttackTexture = nullptr;
  const sf::Texture *chargeAttackTexture = nullptr;
  const sf::Texture *hurtTexture = nullptr;
  const sf::Texture *deathTexture = nullptr;
  const sf::Texture *activeTexture = nullptr;

  std::optional<sf::Sprite> spEnemy;
  const std::vector<Terrain> *terrains = nullptr;

  // Fisica, limites de zona/arena e IA por proximidad
  sf::Vector2f velocity{0.0f, 0.0f};
  sf::Vector2f targetPos{100.0f, 213.0f};
  float minWorldX = 0.0f;
  float maxWorldX = 2304.0f;
  float homeX = 300.0f;
  float homeY = 90.0f;
  float speedMultiplier = 1.0f;
  float patrolDir = -1.0f;
  float lockedAttackDir = -1.0f;
  sf::Vector2f lockedSwoopVelocity{0.0f, 0.0f};
  bool isAggroed = false;
  bool isGrounded = false;
  float idlePauseTimer = 0.0f;
  float patrolWalkTimer = 0.0f;
  float hopCooldownTimer = 0.0f;

  // Combate, preparacion de golpe (telegraph), direccion bloqueada y stun
  int hp = 1;
  int maxHP = 1;
  std::uint32_t lastHitSwingId = 0;
  float telegraphTimer = 0.0f;
  float attackCooldownTimer = 0.0f;
  float hurtTimer = 0.0f;
  float hurtFlashTimer = 0.0f;
  float hitInvulnTimer = 0.0f;
  float recoilTimer = 0.0f;
  float stunTimer = 0.0f;
  float parryBonusTimer = 0.0f;
  bool isAttacking = false;
  bool dying = false;

  // Estado especifico de Battle Turtle (doble canon: sincronico paralelo y asincrono alternado)
  TurtleAttackMode turtleMode = TurtleAttackMode::None;
  TurtleFirePattern turtleFirePattern = TurtleFirePattern::SyncParallel;
  bool turtlePatternInitialized = false;
  int turtleSalvoCount = 0;
  bool turtleFirstShotFired = false;
  bool turtleSecondShotPending = false;
  float turtleSecondShotTimer = 0.0f;
  std::vector<ProjectileSpawnRequest> pendingProjectiles;

  // Estado especifico del jefe Centipede
  CentipedeAttackMode centipedeMode = CentipedeAttackMode::None;
  int centipedeAttackCount = 0;
  bool centipedeWallCrashStun = false;
  bool centipedeChargeStartEvent = false;
  bool centipedeWallCrashEvent = false;

  // Animacion
  Animation enemyAnim;
  bool faceR = false;

  static constexpr float flyingMaxY = 205.0f;
  static constexpr float defaultGroundTopY = 260.0f;
  static constexpr float gravity = 980.0f;

  void setActiveTexture(const sf::Texture *texture);
  sf::Vector2f computeWorldPointFromNative(float nativeX, float nativeY) const;
  void emitTurtleCannonShot(bool diagonal, bool secondaryCannon, bool syncParallel);
  void updateFlying(float elapsed, float minX, float maxX);
  void updateBattleTurtle(float elapsed, float minX, float maxX);
  void updateCentipede(float elapsed, float minX, float maxX);
  void updateGround(float elapsed, float minX, float maxX);
  void integrateGroundPhysics(float elapsed, float minX, float maxX);
  void updateAnimation(float elapsed);
  void updateVisualTint();

public:
  explicit Enemy(EnemyType enemyType = EnemyType::Vulture,
                 const sf::Vector2f &avoidPos = {100.0f, 213.0f},
                 float speedScale = 1.0f,
                 const std::vector<Terrain> *worldTerrains = nullptr,
                 float levelWidth = 2304.0f,
                 std::optional<sf::Vector2f> fixedSpawnPos = std::nullopt);

  void setTargetPosition(const sf::Vector2f &pos) { targetPos = pos; }
  void setHorizontalBounds(float minX, float maxX);

  // Manejo de escena
  void update(float elapsed) override;
  void draw(sf::RenderWindow &) override;

  // Combate, Parry stun, bonificacion por Parry Kill y consultas
  bool takeDamage(int amount = 1,
                  float knockbackDirX = 0.0f,
                  float knockbackMultiplier = 1.0f,
                  std::uint32_t swingId = 0);
  void applyParryStun(float knockbackDirX, float duration = 0.65f);
  void markParryBonus(float duration = 1.8f);
  void displace(float dx);
  void applyRepulsion(float pushDirX, float speed = 130.0f);

  std::vector<ProjectileSpawnRequest> consumePendingProjectiles();
  bool wantsTemporaryBossPlatform() const;
  bool consumeChargeStartEvent();
  bool consumeWallCrashEvent();
  bool isTrainCharging() const;

  bool canDealDamage() const { return !dying && hurtTimer <= 0.0f && stunTimer <= 0.0f; }
  bool isAttackThreatening() const;
  bool isStunned() const { return stunTimer > 0.0f; }
  bool isParryBonusActive() const { return parryBonusTimer > 0.0f; }
  bool isDying() const { return dying; }
  bool isDeathAnimFinished() const { return dying && enemyAnim.isFinished(); }
  bool isBoss() const;
  bool isElite() const { return type == EnemyType::BattleTurtle; }

  EnemyType getType() const { return type; }
  std::string getDisplayName() const;
  int getHP() const { return hp; }
  int getMaxHP() const { return maxHP; }
  int getScoreValue() const;

  sf::Sprite getSprite() const;
  sf::Vector2f getCenter() const;
  sf::FloatRect getHitbox() const;
  std::optional<sf::FloatRect> getAttackHitbox() const;
};

#endif
