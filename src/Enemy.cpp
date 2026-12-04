#include "../headers/include/Enemy.h"
#include "../headers/include/ResourceManager.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <random>

struct EnemySpec
{
  const char *displayName;
  const char *idlePath;
  const char *walkPath;
  const char *attackPath;
  const char *hurtPath;
  const char *deathPath;
  int idleFrames;
  int walkFrames;
  int attackFrames;
  int hurtFrames;
  int deathFrames;
  int activeAttackStartFrame;
  int activeAttackEndFrame;
  bool isFlying;
  bool isBoss;
  bool nativeFacesRight;
  float scale;
  int maxHP;
  int scoreValue;
  float moveSpeed;
  float aggroRangeX;
  float aggroRangeY;
  float attackRange;
  float telegraphDuration;
  float attackCooldown;
  float nativeHitboxOffsetX;
  float hitboxOffsetY;
  float hitboxWidth;
  float hitboxHeight;
  float feetOffsetY;
  // Hitbox de ataque frontal (coordenadas nativas antes de escala)
  float attackOffsetX;
  float attackOffsetY;
  float attackWidth;
  float attackHeight;
};

namespace
{
constexpr float kInvSqrt2 = 0.70710678f;

const EnemySpec &getSpecForType(EnemyType type)
{
  static const EnemySpec vultureSpec{
      "VULTURE",
      "./assets/desert-enemys/4 Vulture/Vulture_idle.png",
      "./assets/desert-enemys/4 Vulture/Vulture_walk.png",
      "./assets/desert-enemys/4 Vulture/Vulture_attack.png",
      "./assets/desert-enemys/4 Vulture/Vulture_hurt.png",
      "./assets/desert-enemys/4 Vulture/Vulture_death.png",
      4, 4, 4, 2, 4, 2, 3,
      true, false, false, 1.0f,
      1, 15, 122.0f, 260.0f, 165.0f, 82.0f, 0.28f, 1.55f,
      12.0f, 21.0f, 32.0f, 22.0f, 43.0f,
      4.0f, 18.0f, 26.0f, 26.0f};

  static const EnemySpec hyenaSpec{
      "HYENA",
      "./assets/desert-enemys/2 Hyena/Hyena_idle.png",
      "./assets/desert-enemys/2 Hyena/Hyena_walk.png",
      "./assets/desert-enemys/2 Hyena/Hyena_attack.png",
      "./assets/desert-enemys/2 Hyena/Hyena_hurt.png",
      "./assets/desert-enemys/2 Hyena/Hyena_death.png",
      4, 6, 6, 2, 6, 3, 4,
      false, false, false, 1.0f,
      1, 20, 126.0f, 260.0f, 120.0f, 54.0f, 0.28f, 1.25f,
      8.0f, 22.0f, 34.0f, 25.0f, 47.0f,
      0.0f, 18.0f, 24.0f, 26.0f};

  static const EnemySpec scorpioSpec{
      "SCORPIO",
      "./assets/desert-enemys/3 Scorpio/Scorpio_idle.png",
      "./assets/desert-enemys/3 Scorpio/Scorpio_walk.png",
      "./assets/desert-enemys/3 Scorpio/Scorpio_attack.png",
      "./assets/desert-enemys/3 Scorpio/Scorpio_hurt.png",
      "./assets/desert-enemys/3 Scorpio/Scorpio_death.png",
      4, 4, 4, 2, 4, 2, 3,
      false, false, false, 1.0f,
      2, 25, 76.0f, 250.0f, 120.0f, 48.0f, 0.32f, 1.40f,
      14.0f, 26.0f, 30.0f, 21.0f, 47.0f,
      2.0f, 20.0f, 24.0f, 24.0f};

  static const EnemySpec mummySpec{
      "MUMMY",
      "./assets/desert-enemys/5 Mummy/Mummy_idle.png",
      "./assets/desert-enemys/5 Mummy/Mummy_walk.png",
      "./assets/desert-enemys/5 Mummy/Mummy_attack.png",
      "./assets/desert-enemys/5 Mummy/Mummy_hurt.png",
      "./assets/desert-enemys/5 Mummy/Mummy_death.png",
      4, 6, 6, 2, 6, 3, 4,
      false, false, false, 1.0f,
      3, 35, 84.0f, 260.0f, 120.0f, 58.0f, 0.34f, 1.45f,
      24.0f, 15.0f, 18.0f, 32.0f, 47.0f,
      0.0f, 10.0f, 28.0f, 34.0f};

  // Sub-jefe de elite con doble canon (attack4 horizontal + attack3 diagonal 45 grados)
  static const EnemySpec battleTurtleSpec{
      "BATTLE TURTLE",
      "./assets/swamp-bosses/2 Battle turtle/Battle_turtle_idle.png",
      "./assets/swamp-bosses/2 Battle turtle/Battle_turtle_walk.png",
      "./assets/swamp-bosses/2 Battle turtle/Battle_turtle_attack4.png",
      "./assets/swamp-bosses/2 Battle turtle/Battle_turtle_hurt.png",
      "./assets/swamp-bosses/2 Battle turtle/Battle_turtle_death.png",
      4, 4, 4, 2, 4, 1, 2,
      false, false, false, 1.15f,
      10, 100, 56.0f, 320.0f, 190.0f, 290.0f, 0.45f, 1.95f,
      16.0f, 34.0f, 50.0f, 37.0f, 71.0f,
      0.0f, 30.0f, 28.0f, 36.0f};

  // Jefe final en sala dedicada (nunca usa Centipede_attack1.png)
  static const EnemySpec centipedeSpec{
      "CENTIPEDE",
      "./assets/swamp-bosses/1 Centipede/Centipede_idle.png",
      "./assets/swamp-bosses/1 Centipede/Centipede_walk.png",
      "./assets/swamp-bosses/1 Centipede/Centipede_attack2.png",
      "./assets/swamp-bosses/1 Centipede/Centipede_hurt.png",
      "./assets/swamp-bosses/1 Centipede/Centipede_death.png",
      4, 4, 6, 2, 4, 3, 4,
      false, true, false, 1.35f,
      24, 250, 58.0f, 900.0f, 400.0f, 118.0f, 0.62f, 1.25f,
      24.0f, 37.0f, 45.0f, 34.0f, 71.0f,
      4.0f, 34.0f, 38.0f, 36.0f};

  switch (type)
  {
    case EnemyType::Hyena:
      return hyenaSpec;
    case EnemyType::Scorpio:
      return scorpioSpec;
    case EnemyType::Mummy:
      return mummySpec;
    case EnemyType::BattleTurtle:
      return battleTurtleSpec;
    case EnemyType::Centipede:
      return centipedeSpec;
    case EnemyType::Vulture:
    default:
      return vultureSpec;
  }
}

std::mt19937 &sharedRng()
{
  static std::mt19937 rng{std::random_device{}()};
  return rng;
}
} // namespace

Enemy::Enemy(EnemyType enemyType,
             const sf::Vector2f &avoidPos,
             float speedScale,
             const std::vector<Terrain> *worldTerrains,
             float levelWidth,
             std::optional<sf::Vector2f> fixedSpawnPos)
    : type(enemyType),
      spec(&getSpecForType(enemyType)),
      terrains(worldTerrains),
      maxWorldX(levelWidth),
      speedMultiplier(std::clamp(speedScale, 0.85f, 1.50f)),
      hp(spec->maxHP),
      maxHP(spec->maxHP)
{
  auto &rm = ResourceManager::getInstance();

  idleTexture = &rm.getTexture(spec->idlePath);
  walkTexture = &rm.getTexture(spec->walkPath);
  attackTexture = &rm.getTexture(spec->attackPath);
  hurtTexture = &rm.getTexture(spec->hurtPath);
  deathTexture = &rm.getTexture(spec->deathPath);

  if (type == EnemyType::BattleTurtle)
  {
    // attackTexture = Battle_turtle_attack4 (horizontal), altAttackTexture = Battle_turtle_attack3 (45 grados arriba)
    altAttackTexture = &rm.getTexture("./assets/swamp-bosses/2 Battle turtle/Battle_turtle_attack3.png");
    // Precalienta las texturas de proyectiles en ResourceManager
    (void)rm.getTexture("./assets/swamp-bosses/2 Battle turtle/Bullet1.png");
    (void)rm.getTexture("./assets/swamp-bosses/2 Battle turtle/Bullet2.png");
    (void)rm.getTexture("./assets/swamp-bosses/2 Battle turtle/Bullet3.png");
    (void)rm.getTexture("./assets/swamp-bosses/2 Battle turtle/Bullet4.png");
  }
  else if (type == EnemyType::Centipede)
  {
    // Centipede usa attack2 (golpe vertical), attack3 (mordida) y attack4 (carga tipo tren); nunca attack1
    altAttackTexture = &rm.getTexture("./assets/swamp-bosses/1 Centipede/Centipede_attack3.png");
    chargeAttackTexture = &rm.getTexture("./assets/swamp-bosses/1 Centipede/Centipede_attack4.png");
  }

  activeTexture = idleTexture;
  spEnemy.emplace(*idleTexture);
  spEnemy->setScale({spec->scale, spec->scale});

  enemyAnim.setAnim(idleTexture, spec->idleFrames, 0.14f);
  enemyAnim.updateAnim(0.0f, faceR, spec->nativeFacesRight, true);
  spEnemy->setTextureRect(enemyAnim.uvRect);

  const float spriteWidth = spEnemy->getGlobalBounds().size.x;
  const float maxX = std::max(minWorldX, maxWorldX - spriteWidth);
  const float scaledFeetY = spec->feetOffsetY * spec->scale;
  auto &rng = sharedRng();

  sf::Vector2f spawn = fixedSpawnPos.value_or(sf::Vector2f{std::clamp(avoidPos.x + 240.0f, minWorldX, maxX), defaultGroundTopY});
  spawn.x = std::clamp(spawn.x, minWorldX, maxX);
  if (!spec->isFlying)
  {
    spawn.y = spawn.y - scaledFeetY;
  }

  spEnemy->setPosition(spawn);
  homeX = spawn.x;
  homeY = spawn.y;

  patrolDir = (spawn.x >= avoidPos.x) ? -1.0f : 1.0f;
  lockedAttackDir = patrolDir;
  faceR = (patrolDir >= 0.0f);

  std::uniform_real_distribution<float> pauseDist(0.6f, 1.5f);
  idlePauseTimer = pauseDist(rng);
  patrolWalkTimer = 0.0f;

  if (spec->isFlying)
  {
    velocity.x = patrolDir * spec->moveSpeed * 0.65f;
    velocity.y = 28.0f;
  }
  else
  {
    velocity = {0.0f, 0.0f};
  }

  if (type == EnemyType::Centipede)
  {
    isAggroed = true;
    idlePauseTimer = 0.0f;
    attackCooldownTimer = 0.95f;
  }

  enemyAnim.updateAnim(0.0f, faceR, spec->nativeFacesRight, true);
  spEnemy->setTextureRect(enemyAnim.uvRect);
}

void Enemy::setHorizontalBounds(float minX, float maxX)
{
  minWorldX = std::max(0.0f, minX);
  maxWorldX = std::max(minWorldX + 80.0f, maxX);
}

void Enemy::setActiveTexture(const sf::Texture *texture)
{
  if (texture != nullptr && activeTexture != texture)
  {
    activeTexture = texture;
    spEnemy->setTexture(*activeTexture);
  }
}

sf::Vector2f Enemy::computeWorldPointFromNative(float nativeX, float nativeY) const
{
  const sf::FloatRect bounds = spEnemy->getGlobalBounds();
  const float s = spec->scale;
  const bool isFlipped = (faceR != spec->nativeFacesRight);
  const float worldX = !isFlipped
      ? bounds.position.x + nativeX * s
      : bounds.position.x + (bounds.size.x - nativeX * s);
  const float worldY = bounds.position.y + nativeY * s;
  return {worldX, worldY};
}

void Enemy::emitTurtleCannonShot(bool diagonal, bool secondaryCannon, bool syncParallel)
{
  constexpr float bulletSpeed = 255.0f;
  const float dirX = lockedAttackDir;

  // Vectores unitarios de avance (u) y desplazamiento paralelo perpendicular hacia arriba/fondo (n)
  const sf::Vector2f travelDir = diagonal
      ? sf::Vector2f{dirX * kInvSqrt2, -kInvSqrt2}
      : sf::Vector2f{dirX, 0.0f};
  const sf::Vector2f parallelNormal = diagonal
      ? sf::Vector2f{-dirX * kInvSqrt2, -kInvSqrt2}
      : sf::Vector2f{0.0f, -1.0f};

  // Boca del canon frontal (lider) en coordenadas nativas 72x72
  const sf::Vector2f leadMuzzle = diagonal
      ? computeWorldPointFromNative(26.0f, 32.0f)
      : computeWorldPointFromNative(20.0f, 44.0f);

  ProjectileSpawnRequest req;
  req.faceRight = (dirX >= 0.0f);
  req.isBackgroundLayer = secondaryCannon;
  req.owner = this;
  req.velocity = travelDir * bulletSpeed;

  if (!secondaryCannon)
  {
    // Canon frontal (lider): bala CLARA adelante (Bullet2 en horizontal, Bullet4 en 45 grados)
    req.texturePath = diagonal
        ? "./assets/swamp-bosses/2 Battle turtle/Bullet4.png"
        : "./assets/swamp-bosses/2 Battle turtle/Bullet2.png";
    req.position = leadMuzzle;
  }
  else
  {
    // Canon trasero (fondo): bala OPACA detras (Bullet1 en horizontal, Bullet3 en 45 grados)
    // Con retraso longitudinal (16 px en salva paralela) + desplazamiento perpendicular paralelo (7.5 px)
    req.texturePath = diagonal
        ? "./assets/swamp-bosses/2 Battle turtle/Bullet3.png"
        : "./assets/swamp-bosses/2 Battle turtle/Bullet1.png";
    const float longitudinalLag = syncParallel ? 16.0f : 4.0f;
    constexpr float perpendicularOffset = 7.5f;
    req.position = leadMuzzle - travelDir * longitudinalLag + parallelNormal * perpendicularOffset;
  }

  pendingProjectiles.push_back(std::move(req));
}

std::vector<ProjectileSpawnRequest> Enemy::consumePendingProjectiles()
{
  std::vector<ProjectileSpawnRequest> out;
  out.swap(pendingProjectiles);
  return out;
}

bool Enemy::wantsTemporaryBossPlatform() const
{
  if (type != EnemyType::Centipede || dying)
    return false;

  return centipedeMode == CentipedeAttackMode::Attack4ChargePrep ||
         centipedeMode == CentipedeAttackMode::Attack4TrainCharge ||
         (centipedeWallCrashStun && stunTimer > 0.0f);
}

bool Enemy::consumeChargeStartEvent()
{
  const bool fired = centipedeChargeStartEvent;
  centipedeChargeStartEvent = false;
  return fired;
}

bool Enemy::consumeWallCrashEvent()
{
  const bool fired = centipedeWallCrashEvent;
  centipedeWallCrashEvent = false;
  return fired;
}

bool Enemy::isTrainCharging() const
{
  return type == EnemyType::Centipede &&
         !dying &&
         centipedeMode == CentipedeAttackMode::Attack4TrainCharge;
}

void Enemy::displace(float dx)
{
  if (!spEnemy || dx == 0.0f)
    return;

  const float maxX = std::max(minWorldX, maxWorldX - spEnemy->getGlobalBounds().size.x);
  sf::Vector2f pos = spEnemy->getPosition();
  pos.x = std::clamp(pos.x + dx, minWorldX, maxX);
  spEnemy->setPosition(pos);
}

void Enemy::applyRepulsion(float pushDirX, float speed)
{
  if (dying || isTrainCharging())
    return;

  const float sign = (pushDirX >= 0.0f) ? 1.0f : -1.0f;
  if (spec->isFlying)
  {
    velocity.x = sign * std::max(std::abs(velocity.x), std::abs(speed));
    velocity.y = -std::max(std::abs(velocity.y) * 0.85f, 80.0f);
    if (!isAttacking && telegraphTimer <= 0.0f)
      faceR = (velocity.x >= 0.0f);
  }
  else
  {
    const bool heavy = spec->isBoss || type == EnemyType::BattleTurtle;
    recoilTimer = heavy ? 0.12f : 0.20f;
    velocity.x = sign * (heavy ? 70.0f : std::abs(speed));
  }
}

void Enemy::markParryBonus(float duration)
{
  parryBonusTimer = std::max(parryBonusTimer, duration);
}

void Enemy::applyParryStun(float knockbackDirX, float duration)
{
  if (dying)
    return;

  const float sign = (knockbackDirX >= 0.0f) ? 1.0f : -1.0f;
  telegraphTimer = 0.0f;
  isAttacking = false;
  turtleMode = TurtleAttackMode::None;
  turtleSecondShotPending = false;
  centipedeMode = CentipedeAttackMode::None;
  centipedeWallCrashStun = false;

  const float actualDuration = (type == EnemyType::Centipede) ? std::max(duration, 0.85f) : duration;
  stunTimer = std::max(stunTimer, actualDuration);
  parryBonusTimer = std::max(parryBonusTimer, actualDuration + 1.15f);
  attackCooldownTimer = std::max(attackCooldownTimer, 0.95f);

  if (spec->isFlying)
  {
    velocity.x = sign * 210.0f;
    velocity.y = -115.0f;
  }
  else
  {
    const bool heavy = spec->isBoss || type == EnemyType::BattleTurtle;
    velocity.x = sign * (heavy ? 125.0f : 225.0f);
    velocity.y = heavy ? -50.0f : -120.0f;
    isGrounded = false;
    recoilTimer = actualDuration;
  }

  setActiveTexture(hurtTexture);
  enemyAnim.setAnim(hurtTexture, spec->hurtFrames, 0.12f);
  enemyAnim.reset();
  enemyAnim.updateAnim(0.0f, faceR, spec->nativeFacesRight, false);
  spEnemy->setTextureRect(enemyAnim.uvRect);
  spEnemy->setColor(sf::Color(255, 240, 145));
}

bool Enemy::takeDamage(int amount, float knockbackDirX, float knockbackMultiplier, std::uint32_t swingId)
{
  if (amount <= 0 || dying)
    return false;

  if (swingId != 0)
  {
    if (swingId == lastHitSwingId)
      return false;
  }
  else if (hitInvulnTimer > 0.0f)
  {
    return false;
  }

  lastHitSwingId = swingId;
  hp = std::max(0, hp - amount);
  isAggroed = true;

  const float kbScale = std::max(0.5f, knockbackMultiplier);
  if (hp > 0)
  {
    hitInvulnTimer = 0.08f;
    hurtFlashTimer = 0.20f;

    // Durante la preparacion o carga tipo tren de Centipede, o durante su aturdimiento por choque contra pared,
    // conserva su estado (armadura en carga / ventana de castigo estable en aturdimiento)
    if (type == EnemyType::Centipede &&
        (centipedeMode == CentipedeAttackMode::Attack4ChargePrep ||
         centipedeMode == CentipedeAttackMode::Attack4TrainCharge))
    {
      return true;
    }

    if (type == EnemyType::Centipede && centipedeWallCrashStun && stunTimer > 0.0f)
    {
      return true;
    }

    isAttacking = false;
    telegraphTimer = 0.0f;
    turtleMode = TurtleAttackMode::None;
    turtleSecondShotPending = false;
    centipedeMode = CentipedeAttackMode::None;

    const bool heavy = spec->isBoss || type == EnemyType::BattleTurtle;
    hurtTimer = heavy ? 0.16f : ((kbScale > 1.5f) ? 0.28f : 0.20f);

    if (knockbackDirX != 0.0f)
    {
      const float sign = (knockbackDirX >= 0.0f) ? 1.0f : -1.0f;
      if (spec->isFlying)
      {
        velocity.x = sign * std::max(std::abs(velocity.x), 140.0f * kbScale);
        velocity.y = -std::max(std::abs(velocity.y) * 0.7f, 95.0f);
      }
      else
      {
        const float baseKnock = heavy ? 46.0f : 115.0f;
        velocity.x = sign * baseKnock * kbScale;
        recoilTimer = (kbScale > 1.5f) ? (heavy ? 0.18f : 0.28f) : 0.14f;
        if (kbScale > 1.5f && !spec->isBoss)
        {
          velocity.y = heavy ? -55.0f : -125.0f;
          isGrounded = false;
        }
      }
    }

    setActiveTexture(hurtTexture);
    enemyAnim.setAnim(hurtTexture, spec->hurtFrames, 0.11f);
    enemyAnim.reset();
    enemyAnim.updateAnim(0.0f, faceR, spec->nativeFacesRight, false);
    spEnemy->setTextureRect(enemyAnim.uvRect);
    spEnemy->setColor(sf::Color(255, 145, 145));
  }
  else
  {
    dying = true;
    isAttacking = false;
    telegraphTimer = 0.0f;
    turtleMode = TurtleAttackMode::None;
    turtleSecondShotPending = false;
    centipedeMode = CentipedeAttackMode::None;
    centipedeWallCrashStun = false;
    hurtTimer = 0.0f;
    hurtFlashTimer = 0.0f;
    stunTimer = 0.0f;
    hitInvulnTimer = 0.0f;
    velocity.x = (knockbackDirX != 0.0f && kbScale > 1.5f && !spec->isBoss) ? (knockbackDirX * 70.0f) : 0.0f;
    if (spec->isFlying)
      velocity.y = 0.0f;
    spEnemy->setColor(sf::Color::White);
    setActiveTexture(deathTexture);
    enemyAnim.setAnim(deathTexture, spec->deathFrames, spec->isBoss ? 0.18f : 0.09f);
    enemyAnim.reset();
    enemyAnim.updateAnim(0.0f, faceR, spec->nativeFacesRight, false);
    spEnemy->setTextureRect(enemyAnim.uvRect);
  }

  return true;
}

bool Enemy::isAttackThreatening() const
{
  if (dying || stunTimer > 0.0f || hurtTimer > 0.0f)
    return false;

  if (type == EnemyType::Centipede)
  {
    if (centipedeMode == CentipedeAttackMode::Attack4TrainCharge)
      return true;
    if ((centipedeMode == CentipedeAttackMode::Attack2Slam ||
         centipedeMode == CentipedeAttackMode::Attack3Bite) &&
        isAttacking &&
        enemyAnim.getCurrentFrame() <= spec->activeAttackEndFrame)
    {
      return true;
    }
    if (telegraphTimer > 0.0f && telegraphTimer <= 0.18f &&
        centipedeMode != CentipedeAttackMode::Attack4ChargePrep)
    {
      return true;
    }
    return false;
  }

  if (isAttacking && enemyAnim.getCurrentFrame() <= spec->activeAttackEndFrame)
    return true;

  if (telegraphTimer > 0.0f && telegraphTimer <= 0.14f)
    return true;

  return false;
}

void Enemy::updateFlying(float elapsed, float minX, float maxX)
{
  if (dying)
    return;

  if (stunTimer > 0.0f)
  {
    sf::Vector2f pos = spEnemy->getPosition();
    pos += velocity * elapsed;
    pos.x = std::clamp(pos.x, minX, maxX);
    pos.y = std::clamp(pos.y, 8.0f, flyingMaxY);
    spEnemy->setPosition(pos);

    constexpr float airDrag = 320.0f;
    if (velocity.x > 0.0f)
      velocity.x = std::max(0.0f, velocity.x - airDrag * elapsed);
    else if (velocity.x < 0.0f)
      velocity.x = std::min(0.0f, velocity.x + airDrag * elapsed);
    if (velocity.y < 0.0f)
      velocity.y = std::min(0.0f, velocity.y + airDrag * elapsed);
    return;
  }

  const sf::FloatRect hb = getHitbox();
  const float centerX = hb.position.x + hb.size.x * 0.5f;
  const float centerY = hb.position.y + hb.size.y * 0.5f;
  const float dxToTarget = targetPos.x - centerX;
  const float dyToTarget = targetPos.y - centerY;
  const float absDx = std::abs(dxToTarget);
  const float absDy = std::abs(dyToTarget);
  const float distSq = dxToTarget * dxToTarget + dyToTarget * dyToTarget;

  // Evaluacion de rango de interes (aggro por proximidad) cuando no esta comprometido en un ataque
  if (!isAttacking && telegraphTimer <= 0.0f)
  {
    if (!isAggroed)
    {
      if (absDx <= spec->aggroRangeX && absDy <= spec->aggroRangeY)
        isAggroed = true;
    }
    else if (absDx > spec->aggroRangeX + 50.0f || absDy > spec->aggroRangeY + 50.0f)
    {
      isAggroed = false;
    }
  }

  // Fase de preparacion (telegraph) con direccion Y vector de picado BLOQUEADOS
  if (telegraphTimer > 0.0f)
  {
    telegraphTimer = std::max(0.0f, telegraphTimer - elapsed);
    faceR = (lockedAttackDir >= 0.0f);
    if (telegraphTimer <= 0.0f)
    {
      isAttacking = true;
      attackCooldownTimer = spec->attackCooldown;
      velocity = lockedSwoopVelocity;
      setActiveTexture(attackTexture);
      enemyAnim.setAnim(attackTexture, spec->attackFrames, 0.085f);
      enemyAnim.reset();
    }
    return;
  }

  sf::Vector2f pos = spEnemy->getPosition();

  if (isAttacking)
  {
    // Trayectoria bloqueada durante todo el picado (no corrige hacia el jugador)
    pos += velocity * elapsed;
    pos.x = std::clamp(pos.x, minX, maxX);
    pos.y = std::clamp(pos.y, 10.0f, flyingMaxY);
    faceR = (lockedAttackDir >= 0.0f);
    spEnemy->setPosition(pos);
    return;
  }

  if (isAggroed)
  {
    // Persecucion suave dentro del radio de aggro
    const float dist = std::max(1.0f, std::sqrt(distSq));
    const float desiredX = (dxToTarget / dist) * spec->moveSpeed * speedMultiplier * 0.92f;
    const float desiredY = ((targetPos.y - 34.0f) - centerY) * 1.4f;
    velocity.x += (desiredX - velocity.x) * std::min(1.0f, 3.8f * elapsed);
    velocity.y += (std::clamp(desiredY, -90.0f, 90.0f) - velocity.y) * std::min(1.0f, 3.5f * elapsed);
    pos += velocity * elapsed;
    pos.x = std::clamp(pos.x, minX, maxX);
    pos.y = std::clamp(pos.y, 12.0f, flyingMaxY);
    faceR = (velocity.x >= 0.0f);
    spEnemy->setPosition(pos);

    if (attackCooldownTimer <= 0.0f && hurtTimer <= 0.0f && distSq <= spec->attackRange * spec->attackRange)
    {
      // Bloquea direccion y trayectoria del picado al iniciar la preparacion
      telegraphTimer = spec->telegraphDuration;
      lockedAttackDir = (dxToTarget >= 0.0f) ? 1.0f : -1.0f;
      faceR = (lockedAttackDir >= 0.0f);
      const float swoopSpeed = spec->moveSpeed * speedMultiplier * 1.35f;
      lockedSwoopVelocity = {(dxToTarget / dist) * swoopSpeed, (dyToTarget / dist) * swoopSpeed * 0.85f};
      velocity = {0.0f, 0.0f};
      setActiveTexture(attackTexture);
      enemyAnim.setAnim(attackTexture, spec->attackFrames, 0.10f);
      enemyAnim.reset();
    }
  }
  else
  {
    // Patrulla corta y serena alrededor de su nido/punto inicial
    const float minPatrolX = std::max(minX, homeX - 95.0f);
    const float maxPatrolX = std::min(maxX, homeX + 95.0f);
    if (std::abs(velocity.x) < 35.0f)
      velocity.x = patrolDir * spec->moveSpeed * 0.52f;
    pos.x += velocity.x * elapsed;
    if (pos.x <= minPatrolX)
    {
      pos.x = minPatrolX;
      patrolDir = 1.0f;
      velocity.x = spec->moveSpeed * 0.52f;
    }
    else if (pos.x >= maxPatrolX)
    {
      pos.x = maxPatrolX;
      patrolDir = -1.0f;
      velocity.x = -spec->moveSpeed * 0.52f;
    }

    const float targetY = std::clamp(homeY, 20.0f, 150.0f);
    pos.y += (targetY - pos.y) * std::min(1.0f, 2.0f * elapsed);
    faceR = (velocity.x >= 0.0f);
    spEnemy->setPosition(pos);
  }
}

void Enemy::updateBattleTurtle(float elapsed, float minX, float maxX)
{
  const sf::FloatRect hb = getHitbox();
  const float centerX = hb.position.x + hb.size.x * 0.5f;
  const float centerY = hb.position.y + hb.size.y * 0.5f;
  const float dxToTarget = targetPos.x - centerX;
  const float dyToTarget = targetPos.y - centerY;
  const float absDx = std::abs(dxToTarget);
  const float absDy = std::abs(dyToTarget);

  // Segundo disparo del modo Asincrono Alternado (0.40 s despues), solo si sigue viva y no aturdida por Parry
  if (turtleSecondShotPending)
  {
    if (dying || stunTimer > 0.0f || hurtTimer > 0.0f)
    {
      turtleSecondShotPending = false;
    }
    else
    {
      turtleSecondShotTimer -= elapsed;
      if (turtleSecondShotTimer <= 0.0f)
      {
        turtleSecondShotPending = false;
        const bool isDiag = (turtleMode == TurtleAttackMode::Diagonal45);
        emitTurtleCannonShot(isDiag, true, false);

        // Reinicia el retroceso visual del segundo canon y cierra el ataque al concluir la animacion
        const sf::Texture *atkTex = isDiag ? altAttackTexture : attackTexture;
        setActiveTexture(atkTex);
        enemyAnim.setAnim(atkTex, spec->attackFrames, 0.095f);
        enemyAnim.reset();
      }
    }
  }

  if (!dying && stunTimer <= 0.0f && hurtTimer <= 0.0f && recoilTimer <= 0.0f)
  {
    if (!isAttacking && telegraphTimer <= 0.0f)
    {
      if (!isAggroed)
      {
        if (absDx <= spec->aggroRangeX && absDy <= spec->aggroRangeY)
          isAggroed = true;
      }
      else if (absDx > spec->aggroRangeX + 55.0f || absDy > spec->aggroRangeY + 55.0f)
      {
        isAggroed = false;
      }
    }

    if (telegraphTimer > 0.0f)
    {
      // Direccion bloqueada durante todo el telegraph de canones
      telegraphTimer = std::max(0.0f, telegraphTimer - elapsed);
      velocity.x *= std::max(0.0f, 1.0f - 9.0f * elapsed);
      faceR = (lockedAttackDir >= 0.0f);

      if (telegraphTimer <= 0.0f)
      {
        isAttacking = true;
        turtleFirstShotFired = false;
        turtleSecondShotPending = false;
        attackCooldownTimer = spec->attackCooldown;
        velocity.x = 0.0f;

        const sf::Texture *atkTex =
            (turtleMode == TurtleAttackMode::Diagonal45) ? altAttackTexture : attackTexture;
        setActiveTexture(atkTex);
        enemyAnim.setAnim(atkTex, spec->attackFrames, 0.11f);
        enemyAnim.reset();
      }
    }
    else if (isAttacking)
    {
      // Compromiso total de ataque: permanece quieta y mirando en lockedAttackDir hasta terminar ambos canones
      velocity.x = 0.0f;
      faceR = (lockedAttackDir >= 0.0f);

      if (!turtleFirstShotFired && enemyAnim.getCurrentFrame() >= 1)
      {
        turtleFirstShotFired = true;
        const bool isDiag = (turtleMode == TurtleAttackMode::Diagonal45);
        if (turtleFirePattern == TurtleFirePattern::SyncParallel)
        {
          // Modo Sincronico (Salva paralela): dispara ambos canones a la vez (opaca atras + clara adelante)
          emitTurtleCannonShot(isDiag, true, true);
          emitTurtleCannonShot(isDiag, false, true);
          turtleSecondShotPending = false;
        }
        else
        {
          // Modo Asincrono (Rafaga alternada en 2 tiempos): primero clara, y 0.40 s despues opaca paralela
          emitTurtleCannonShot(isDiag, false, false);
          turtleSecondShotPending = true;
          turtleSecondShotTimer = 0.40f;
        }
      }
    }
    else if (isAggroed)
    {
      patrolDir = (dxToTarget >= 0.0f) ? 1.0f : -1.0f;
      faceR = (patrolDir >= 0.0f);

      // Mantiene distancia media de artilleria (acercandose lento si esta lejos)
      if (absDx > 215.0f)
      {
        velocity.x = patrolDir * spec->moveSpeed;
      }
      else
      {
        velocity.x = 0.0f;
      }

      if (attackCooldownTimer <= 0.0f && absDx <= spec->attackRange && absDy <= spec->aggroRangeY)
      {
        // Bloquea orientacion y elige exclusivamente Horizontal (attack4) o Diagonal 45° arriba (attack3)
        lockedAttackDir = (dxToTarget >= 0.0f) ? 1.0f : -1.0f;
        faceR = (lockedAttackDir >= 0.0f);
        ++turtleSalvoCount;

        if (dyToTarget < -28.0f || (turtleSalvoCount % 3 == 0 && absDx > 95.0f))
          turtleMode = TurtleAttackMode::Diagonal45;
        else
          turtleMode = TurtleAttackMode::Horizontal;

        // Alterna entre Disparo Sincronico (salva paralela) y Disparo Asincrono (rafaga en 2 tiempos)
        if (!turtlePatternInitialized)
        {
          turtlePatternInitialized = true;
          turtleFirePattern = (absDx >= 175.0f)
              ? TurtleFirePattern::AsyncBurst
              : TurtleFirePattern::SyncParallel;
        }
        else
        {
          turtleFirePattern = (turtleFirePattern == TurtleFirePattern::SyncParallel)
              ? TurtleFirePattern::AsyncBurst
              : TurtleFirePattern::SyncParallel;
        }

        telegraphTimer = spec->telegraphDuration;
        velocity.x = 0.0f;
        const sf::Texture *atkTex =
            (turtleMode == TurtleAttackMode::Diagonal45) ? altAttackTexture : attackTexture;
        setActiveTexture(atkTex);
        enemyAnim.setAnim(atkTex, spec->attackFrames, 0.12f);
        enemyAnim.reset();
      }
    }
    else
    {
      // Guardia calmada en Idle / patrulla corta antes de detectar al jugador
      if (idlePauseTimer > 0.0f)
      {
        idlePauseTimer = std::max(0.0f, idlePauseTimer - elapsed);
        velocity.x = 0.0f;
        if (idlePauseTimer <= 0.0f)
          patrolWalkTimer = 1.4f;
      }
      else
      {
        patrolWalkTimer = std::max(0.0f, patrolWalkTimer - elapsed);
        if (centerX < homeX - 55.0f)
          patrolDir = 1.0f;
        else if (centerX > homeX + 55.0f)
          patrolDir = -1.0f;
        velocity.x = patrolDir * spec->moveSpeed * 0.55f;
        faceR = (patrolDir >= 0.0f);
        if (patrolWalkTimer <= 0.0f)
          idlePauseTimer = 1.6f;
      }
    }
  }
  else if (dying)
  {
    velocity.x = 0.0f;
  }
  else
  {
    const float fric = 480.0f;
    if (velocity.x > 0.0f)
      velocity.x = std::max(0.0f, velocity.x - fric * elapsed);
    else if (velocity.x < 0.0f)
      velocity.x = std::min(0.0f, velocity.x + fric * elapsed);
  }

  integrateGroundPhysics(elapsed, minX, maxX);
}

void Enemy::updateCentipede(float elapsed, float minX, float maxX)
{
  const sf::FloatRect hb = getHitbox();
  const float centerX = hb.position.x + hb.size.x * 0.5f;
  const float dxToTarget = targetPos.x - centerX;
  const float absDx = std::abs(dxToTarget);

  if (stunTimer <= 0.0f && centipedeWallCrashStun)
  {
    centipedeWallCrashStun = false;
  }

  if (!dying && stunTimer <= 0.0f && hurtTimer <= 0.0f && recoilTimer <= 0.0f)
  {
    // 1. Preparacion de Carga tipo Tren (Centipede_attack4) + aparicion de plataforma temporal
    if (centipedeMode == CentipedeAttackMode::Attack4ChargePrep)
    {
      telegraphTimer = std::max(0.0f, telegraphTimer - elapsed);
      velocity.x = 0.0f;
      faceR = (lockedAttackDir >= 0.0f);

      if (telegraphTimer <= 0.0f)
      {
        centipedeMode = CentipedeAttackMode::Attack4TrainCharge;
        isAttacking = true;
        velocity.x = lockedAttackDir * 355.0f;
        setActiveTexture(chargeAttackTexture);
        enemyAnim.setAnim(chargeAttackTexture, 4, 0.06f);
        enemyAnim.reset();
      }
    }
    // 2. Carga tipo Tren de extremo a extremo hasta estamparse contra la pared opuesta
    else if (centipedeMode == CentipedeAttackMode::Attack4TrainCharge)
    {
      velocity.x = lockedAttackDir * 355.0f;
      faceR = (lockedAttackDir >= 0.0f);
    }
    // 3. Preparacion de ataque cuerpo a cuerpo lento (attack2 o attack3) con direccion bloqueada
    else if (telegraphTimer > 0.0f)
    {
      telegraphTimer = std::max(0.0f, telegraphTimer - elapsed);
      velocity.x *= std::max(0.0f, 1.0f - 8.0f * elapsed);
      faceR = (lockedAttackDir >= 0.0f);

      if (telegraphTimer <= 0.0f)
      {
        isAttacking = true;
        attackCooldownTimer = spec->attackCooldown;

        const bool isBite = (centipedeMode == CentipedeAttackMode::Attack3Bite);
        velocity.x = lockedAttackDir * (isBite ? 132.0f : 65.0f);
        const sf::Texture *atkTex = isBite ? altAttackTexture : attackTexture;
        setActiveTexture(atkTex);
        enemyAnim.setAnim(atkTex, 6, isBite ? 0.12f : 0.13f);
        enemyAnim.reset();
      }
    }
    // 4. Ejecucion de ataque cuerpo a cuerpo (direccion estrictamente bloqueada)
    else if (isAttacking)
    {
      faceR = (lockedAttackDir >= 0.0f);
      const float decel = (centipedeMode == CentipedeAttackMode::Attack3Bite) ? 160.0f : 190.0f;
      if (velocity.x > 0.0f)
        velocity.x = std::max(0.0f, velocity.x - decel * elapsed);
      else if (velocity.x < 0.0f)
        velocity.x = std::min(0.0f, velocity.x + decel * elapsed);
    }
    // 5. Acecho lento y eleccion de patron (attack2, attack3, attack4)
    else
    {
      if (absDx > 14.0f)
        patrolDir = (dxToTarget >= 0.0f) ? 1.0f : -1.0f;
      faceR = (patrolDir >= 0.0f);

      velocity.x = (absDx > 86.0f) ? (patrolDir * spec->moveSpeed) : 0.0f;

      if (attackCooldownTimer <= 0.0f)
      {
        const bool triggerCharge = ((centipedeAttackCount % 3) == 2) || (absDx > 215.0f);
        if (triggerCharge)
        {
          // Carga tipo Tren hacia el lado opuesto de la sala
          ++centipedeAttackCount;
          const float arenaMidX = (minWorldX + maxWorldX) * 0.5f;
          if (centerX < arenaMidX - 85.0f)
            lockedAttackDir = 1.0f;
          else if (centerX > arenaMidX + 85.0f)
            lockedAttackDir = -1.0f;
          else
            lockedAttackDir = (dxToTarget >= 0.0f) ? 1.0f : -1.0f;

          patrolDir = lockedAttackDir;
          faceR = (lockedAttackDir >= 0.0f);
          centipedeMode = CentipedeAttackMode::Attack4ChargePrep;
          centipedeChargeStartEvent = true;
          telegraphTimer = 1.15f;
          velocity.x = 0.0f;
          setActiveTexture(chargeAttackTexture);
          enemyAnim.setAnim(chargeAttackTexture, 4, 0.14f);
          enemyAnim.reset();
        }
        else if (absDx <= spec->attackRange)
        {
          // Alterna entre attack2 (golpe vertical lento) y attack3 (mordida adelantada lenta)
          const bool useAttack3 = ((centipedeAttackCount % 2) == 1);
          ++centipedeAttackCount;
          lockedAttackDir = (dxToTarget >= 0.0f) ? 1.0f : -1.0f;
          patrolDir = lockedAttackDir;
          faceR = (lockedAttackDir >= 0.0f);
          centipedeMode = useAttack3
              ? CentipedeAttackMode::Attack3Bite
              : CentipedeAttackMode::Attack2Slam;
          telegraphTimer = useAttack3 ? 0.56f : 0.62f;
          velocity.x = 0.0f;
          const sf::Texture *atkTex = useAttack3 ? altAttackTexture : attackTexture;
          setActiveTexture(atkTex);
          enemyAnim.setAnim(atkTex, 6, 0.13f);
          enemyAnim.reset();
        }
      }
    }
  }
  else if (dying)
  {
    velocity.x = 0.0f;
  }
  else
  {
    const float fric = 460.0f;
    if (velocity.x > 0.0f)
      velocity.x = std::max(0.0f, velocity.x - fric * elapsed);
    else if (velocity.x < 0.0f)
      velocity.x = std::min(0.0f, velocity.x + fric * elapsed);
  }

  integrateGroundPhysics(elapsed, minX, maxX);

  // Detecta colision contra la pared opuesta durante la Carga tipo Tren -> Aturdido ~1.85 s
  if (!dying && centipedeMode == CentipedeAttackMode::Attack4TrainCharge)
  {
    const float currentX = spEnemy->getPosition().x;
    const bool hitLeftWall = (lockedAttackDir < 0.0f && currentX <= minX + 1.5f);
    const bool hitRightWall = (lockedAttackDir > 0.0f && currentX >= maxX - 1.5f);
    if (hitLeftWall || hitRightWall)
    {
      centipedeMode = CentipedeAttackMode::None;
      isAttacking = false;
      centipedeWallCrashEvent = true;
      centipedeWallCrashStun = true;
      stunTimer = 1.85f;
      attackCooldownTimer = 1.35f;
      velocity.x = -lockedAttackDir * 85.0f;
      recoilTimer = 0.32f;

      setActiveTexture(hurtTexture);
      enemyAnim.setAnim(hurtTexture, spec->hurtFrames, 0.15f);
      enemyAnim.reset();
      enemyAnim.updateAnim(0.0f, faceR, spec->nativeFacesRight, false);
      spEnemy->setTextureRect(enemyAnim.uvRect);
    }
  }
}

void Enemy::updateGround(float elapsed, float minX, float maxX)
{
  const sf::FloatRect prevHitbox = getHitbox();
  const float centerX = prevHitbox.position.x + prevHitbox.size.x * 0.5f;
  const float centerY = prevHitbox.position.y + prevHitbox.size.y * 0.5f;
  const float dxToTarget = targetPos.x - centerX;
  const float dyToTarget = targetPos.y - centerY;
  const float absDx = std::abs(dxToTarget);
  const float absDy = std::abs(dyToTarget);

  if (!dying && stunTimer <= 0.0f && hurtTimer <= 0.0f && recoilTimer <= 0.0f)
  {
    // Evaluacion de rango de aggro por proximidad (260 px horizontal / 120 px vertical)
    if (!isAttacking && telegraphTimer <= 0.0f)
    {
      if (!isAggroed)
      {
        if (absDx <= spec->aggroRangeX && absDy <= spec->aggroRangeY)
          isAggroed = true;
      }
      else if (absDx > spec->aggroRangeX + 45.0f || absDy > spec->aggroRangeY + 45.0f)
      {
        isAggroed = false;
        idlePauseTimer = 1.1f;
      }
    }

    if (telegraphTimer > 0.0f)
    {
      // Direccion estrictamente BLOQUEADA al iniciar el ataque (no corrige hacia el jugador)
      telegraphTimer = std::max(0.0f, telegraphTimer - elapsed);
      velocity.x *= std::max(0.0f, 1.0f - 8.5f * elapsed);
      faceR = (lockedAttackDir >= 0.0f);

      if (telegraphTimer <= 0.0f)
      {
        isAttacking = true;
        attackCooldownTimer = spec->attackCooldown;
        velocity.x = lockedAttackDir * spec->moveSpeed * speedMultiplier * 1.25f;
        setActiveTexture(attackTexture);
        enemyAnim.setAnim(attackTexture, spec->attackFrames, 0.085f);
        enemyAnim.reset();
      }
    }
    else if (isAttacking)
    {
      // Compromiso de ataque: mantiene la direccion y trayectoria bloqueadas hasta terminar
      faceR = (lockedAttackDir >= 0.0f);
      const float drag = 190.0f;
      if (velocity.x > 0.0f)
        velocity.x = std::max(0.0f, velocity.x - drag * elapsed);
      else if (velocity.x < 0.0f)
        velocity.x = std::min(0.0f, velocity.x + drag * elapsed);
    }
    else if (isAggroed)
    {
      const float effectiveSpeed = spec->moveSpeed * speedMultiplier;
      if (absDx > 10.0f)
        patrolDir = (dxToTarget >= 0.0f) ? 1.0f : -1.0f;
      velocity.x = patrolDir * effectiveSpeed;
      faceR = (patrolDir >= 0.0f);

      // Hyena puede saltar para alcanzar plataformas cuando el jugador esta dentro del radio de aggro
      if (type == EnemyType::Hyena &&
          isGrounded &&
          hopCooldownTimer <= 0.0f &&
          dyToTarget < -42.0f &&
          absDx < 140.0f)
      {
        velocity.y = -360.0f;
        isGrounded = false;
        hopCooldownTimer = 1.6f;
      }

      // Inicia preparacion de ataque y BLOQUEA la direccion faceR
      if (attackCooldownTimer <= 0.0f &&
          absDx <= spec->attackRange &&
          absDy <= 44.0f)
      {
        telegraphTimer = spec->telegraphDuration;
        lockedAttackDir = (dxToTarget >= 0.0f) ? 1.0f : -1.0f;
        patrolDir = lockedAttackDir;
        faceR = (lockedAttackDir >= 0.0f);
        setActiveTexture(attackTexture);
        enemyAnim.setAnim(attackTexture, spec->attackFrames, 0.10f);
        enemyAnim.reset();
      }
    }
    else
    {
      // Sin aggro: alterna entre reposo (Idle) y patrulla corta local alrededor de homeX
      const float effectiveSpeed = spec->moveSpeed * speedMultiplier;
      if (idlePauseTimer > 0.0f)
      {
        idlePauseTimer = std::max(0.0f, idlePauseTimer - elapsed);
        velocity.x = 0.0f;
        if (idlePauseTimer <= 0.0f)
        {
          patrolWalkTimer = 1.35f;
          if (centerX < homeX - 50.0f)
            patrolDir = 1.0f;
          else if (centerX > homeX + 50.0f)
            patrolDir = -1.0f;
          else
            patrolDir = -patrolDir;
        }
      }
      else
      {
        patrolWalkTimer = std::max(0.0f, patrolWalkTimer - elapsed);
        const float patrolRadius = 68.0f;
        if (centerX < homeX - patrolRadius)
          patrolDir = 1.0f;
        else if (centerX > homeX + patrolRadius)
          patrolDir = -1.0f;
        velocity.x = patrolDir * effectiveSpeed * 0.55f;
        faceR = (patrolDir >= 0.0f);

        if (patrolWalkTimer <= 0.0f)
        {
          idlePauseTimer = 1.45f;
          velocity.x = 0.0f;
        }
      }
    }
  }
  else if (dying)
  {
    velocity.x = 0.0f;
  }
  else
  {
    const float recoilFriction = (stunTimer > 0.0f) ? 520.0f : 450.0f;
    if (velocity.x > 0.0f)
      velocity.x = std::max(0.0f, velocity.x - recoilFriction * elapsed);
    else if (velocity.x < 0.0f)
      velocity.x = std::min(0.0f, velocity.x + recoilFriction * elapsed);
  }

  integrateGroundPhysics(elapsed, minX, maxX);
}

void Enemy::integrateGroundPhysics(float elapsed, float minX, float maxX)
{
  const sf::FloatRect prevHitbox = getHitbox();
  const float prevBottom = prevHitbox.position.y + prevHitbox.size.y;

  velocity.y += gravity * elapsed;
  sf::Vector2f pos = spEnemy->getPosition();
  pos += velocity * elapsed;

  if (pos.x < minX)
  {
    pos.x = minX;
    if (!isAttacking && !isTrainCharging())
    {
      patrolDir = 1.0f;
      velocity.x = std::abs(velocity.x);
    }
  }
  else if (pos.x > maxX)
  {
    pos.x = maxX;
    if (!isAttacking && !isTrainCharging())
    {
      patrolDir = -1.0f;
      velocity.x = -std::abs(velocity.x);
    }
  }

  spEnemy->setPosition(pos);
  isGrounded = false;

  const float scaledFeetY = spec->feetOffsetY * spec->scale;
  if (terrains != nullptr && !terrains->empty())
  {
    const sf::FloatRect currHitbox = getHitbox();
    float bestSurfaceTop = std::numeric_limits<float>::max();
    bool landed = false;

    for (const Terrain &terrain : *terrains)
    {
      if (!terrain.isActive())
        continue;
      if ((spec->isBoss || type == EnemyType::BattleTurtle) && terrain.isOneWay())
        continue;

      float surfaceTop = 0.0f;
      if (terrain.getCollider().resolveLanding(currHitbox, prevBottom, velocity.y, surfaceTop))
      {
        if (surfaceTop < bestSurfaceTop)
        {
          bestSurfaceTop = surfaceTop;
          landed = true;
        }
      }
      else if (!terrain.isOneWay())
      {
        const sf::FloatRect &tb = terrain.getBounds();
        const bool horizOverlap =
            currHitbox.position.x + currHitbox.size.x > tb.position.x &&
            currHitbox.position.x < tb.position.x + tb.size.x;
        if (horizOverlap && currHitbox.position.y + currHitbox.size.y >= tb.position.y)
        {
          if (tb.position.y < bestSurfaceTop)
          {
            bestSurfaceTop = tb.position.y;
            landed = true;
          }
        }
      }
    }

    if (landed)
    {
      pos.y = bestSurfaceTop - scaledFeetY;
      velocity.y = 0.0f;
      isGrounded = true;
      spEnemy->setPosition(pos);
    }
  }
  else
  {
    const float fallbackY = defaultGroundTopY - scaledFeetY;
    if (pos.y >= fallbackY)
    {
      pos.y = fallbackY;
      velocity.y = 0.0f;
      isGrounded = true;
      spEnemy->setPosition(pos);
    }
  }
}

void Enemy::updateAnimation(float elapsed)
{
  if (dying)
  {
    setActiveTexture(deathTexture);
    enemyAnim.setAnim(deathTexture, spec->deathFrames, spec->isBoss ? 0.18f : 0.09f);
    enemyAnim.updateAnim(elapsed, faceR, spec->nativeFacesRight, false);
  }
  else if (stunTimer > 0.0f || hurtTimer > 0.0f)
  {
    setActiveTexture(hurtTexture);
    enemyAnim.setAnim(hurtTexture, spec->hurtFrames, 0.13f);
    enemyAnim.updateAnim(elapsed, faceR, spec->nativeFacesRight, stunTimer > 0.0f);
  }
  else if (type == EnemyType::Centipede && centipedeMode == CentipedeAttackMode::Attack4ChargePrep)
  {
    setActiveTexture(chargeAttackTexture);
    enemyAnim.setAnim(chargeAttackTexture, 4, 0.14f);
    enemyAnim.updateAnim(0.0f, faceR, spec->nativeFacesRight, false);
  }
  else if (type == EnemyType::Centipede && centipedeMode == CentipedeAttackMode::Attack4TrainCharge)
  {
    setActiveTexture(chargeAttackTexture);
    enemyAnim.setAnim(chargeAttackTexture, 4, 0.06f);
    enemyAnim.updateAnim(elapsed, faceR, spec->nativeFacesRight, true);
  }
  else if (telegraphTimer > 0.0f)
  {
    const sf::Texture *tex = attackTexture;
    int frames = spec->attackFrames;
    if (type == EnemyType::BattleTurtle && turtleMode == TurtleAttackMode::Diagonal45)
    {
      tex = altAttackTexture;
    }
    else if (type == EnemyType::Centipede && centipedeMode == CentipedeAttackMode::Attack3Bite)
    {
      tex = altAttackTexture;
      frames = 6;
    }
    setActiveTexture(tex);
    enemyAnim.setAnim(tex, frames, 0.15f);
    enemyAnim.updateAnim(0.0f, faceR, spec->nativeFacesRight, false);
  }
  else if (isAttacking)
  {
    const sf::Texture *tex = attackTexture;
    int frames = spec->attackFrames;
    float frameTime = 0.085f;
    if (type == EnemyType::BattleTurtle)
    {
      tex = (turtleMode == TurtleAttackMode::Diagonal45) ? altAttackTexture : attackTexture;
      frameTime = 0.11f;
    }
    else if (type == EnemyType::Centipede)
    {
      const bool isBite = (centipedeMode == CentipedeAttackMode::Attack3Bite);
      tex = isBite ? altAttackTexture : attackTexture;
      frames = 6;
      frameTime = isBite ? 0.12f : 0.13f;
    }

    setActiveTexture(tex);
    enemyAnim.setAnim(tex, frames, frameTime);
    enemyAnim.updateAnim(elapsed, faceR, spec->nativeFacesRight, false);
    if (enemyAnim.isFinished())
    {
      // En modo Asincrono de Battle Turtle mantiene bloqueado el estado de ataque hasta disparar el segundo canon
      if (!(type == EnemyType::BattleTurtle && turtleSecondShotPending))
      {
        isAttacking = false;
        if (type == EnemyType::BattleTurtle)
          turtleMode = TurtleAttackMode::None;
        else if (type == EnemyType::Centipede)
          centipedeMode = CentipedeAttackMode::None;
      }
    }
  }
  else if (!spec->isFlying && std::abs(velocity.x) < 4.0f)
  {
    setActiveTexture(idleTexture);
    enemyAnim.setAnim(idleTexture, spec->idleFrames, 0.15f);
    enemyAnim.updateAnim(elapsed, faceR, spec->nativeFacesRight, true);
  }
  else
  {
    setActiveTexture(walkTexture);
    enemyAnim.setAnim(walkTexture, spec->walkFrames, spec->isBoss ? 0.14f : 0.10f);
    enemyAnim.updateAnim(elapsed, faceR, spec->nativeFacesRight, true);
  }

  spEnemy->setTextureRect(enemyAnim.uvRect);
}

void Enemy::updateVisualTint()
{
  if (dying)
  {
    spEnemy->setColor(sf::Color::White);
  }
  else if (hurtFlashTimer > 0.0f)
  {
    spEnemy->setColor(sf::Color(255, 130, 130));
  }
  else if (stunTimer > 0.0f)
  {
    const bool pulse = (static_cast<int>(stunTimer * 16.0f) % 2) == 0;
    spEnemy->setColor(pulse ? sf::Color(255, 245, 165) : sf::Color(255, 205, 80));
  }
  else if (type == EnemyType::Centipede && centipedeMode == CentipedeAttackMode::Attack4ChargePrep)
  {
    const bool flash = (static_cast<int>(telegraphTimer * 18.0f) % 2) == 0;
    spEnemy->setColor(flash ? sf::Color(255, 195, 85) : sf::Color(255, 130, 75));
  }
  else if (hurtTimer > 0.0f)
  {
    spEnemy->setColor(sf::Color(255, 145, 145));
  }
  else if (type == EnemyType::BattleTurtle && turtleSecondShotPending && turtleSecondShotTimer <= 0.18f)
  {
    spEnemy->setColor(sf::Color(255, 225, 140));
  }
  else if (telegraphTimer > 0.0f)
  {
    spEnemy->setColor(sf::Color(255, 220, 120));
  }
  else
  {
    spEnemy->setColor(sf::Color::White);
  }
}

void Enemy::update(float elapsed)
{
  if (attackCooldownTimer > 0.0f)
    attackCooldownTimer = std::max(0.0f, attackCooldownTimer - elapsed);

  if (hopCooldownTimer > 0.0f)
    hopCooldownTimer = std::max(0.0f, hopCooldownTimer - elapsed);

  if (hitInvulnTimer > 0.0f)
    hitInvulnTimer = std::max(0.0f, hitInvulnTimer - elapsed);

  if (recoilTimer > 0.0f)
    recoilTimer = std::max(0.0f, recoilTimer - elapsed);

  if (stunTimer > 0.0f)
    stunTimer = std::max(0.0f, stunTimer - elapsed);

  if (hurtTimer > 0.0f)
    hurtTimer = std::max(0.0f, hurtTimer - elapsed);

  if (hurtFlashTimer > 0.0f)
    hurtFlashTimer = std::max(0.0f, hurtFlashTimer - elapsed);

  if (parryBonusTimer > 0.0f)
    parryBonusTimer = std::max(0.0f, parryBonusTimer - elapsed);

  const float maxX = std::max(minWorldX, maxWorldX - spEnemy->getGlobalBounds().size.x);
  if (spec->isFlying)
    updateFlying(elapsed, minWorldX, maxX);
  else if (type == EnemyType::BattleTurtle)
    updateBattleTurtle(elapsed, minWorldX, maxX);
  else if (type == EnemyType::Centipede)
    updateCentipede(elapsed, minWorldX, maxX);
  else
    updateGround(elapsed, minWorldX, maxX);

  updateAnimation(elapsed);
  updateVisualTint();
}

void Enemy::draw(sf::RenderWindow &window)
{
  if (spEnemy)
    window.draw(*spEnemy);
}

bool Enemy::isBoss() const
{
  return spec->isBoss;
}

std::string Enemy::getDisplayName() const
{
  return spec->displayName;
}

int Enemy::getScoreValue() const
{
  return spec->scoreValue;
}

sf::Sprite Enemy::getSprite() const
{
  return *spEnemy;
}

sf::Vector2f Enemy::getCenter() const
{
  const sf::FloatRect hb = getHitbox();
  return {hb.position.x + hb.size.x * 0.5f, hb.position.y + hb.size.y * 0.5f};
}

sf::FloatRect Enemy::getHitbox() const
{
  const sf::FloatRect bounds = spEnemy->getGlobalBounds();
  const float s = spec->scale;

  float offsetX = spec->nativeHitboxOffsetX;
  float offsetY = spec->hitboxOffsetY;
  float width = spec->hitboxWidth;
  float height = spec->hitboxHeight;

  // Durante la carga tipo tren, Centipede se agacha por debajo de la plataforma temporal (y >= 224)
  if (type == EnemyType::Centipede &&
      (centipedeMode == CentipedeAttackMode::Attack4TrainCharge ||
       centipedeMode == CentipedeAttackMode::Attack4ChargePrep))
  {
    offsetX = 12.0f;
    offsetY = 46.0f;
    width = 56.0f;
    height = 25.0f;
  }

  const float scaledOffsetX = offsetX * s;
  const float scaledOffsetY = offsetY * s;
  const float scaledW = width * s;
  const float scaledH = height * s;

  const bool isFlipped = (faceR != spec->nativeFacesRight);
  const float left = !isFlipped
      ? bounds.position.x + scaledOffsetX
      : bounds.position.x + (bounds.size.x - scaledOffsetX - scaledW);

  return sf::FloatRect({left, bounds.position.y + scaledOffsetY}, {scaledW, scaledH});
}

std::optional<sf::FloatRect> Enemy::getAttackHitbox() const
{
  if (dying || stunTimer > 0.0f || hurtTimer > 0.0f)
    return std::nullopt;

  // Battle Turtle ataca mediante proyectiles de sus dos canones (sin golpe melee extra)
  if (type == EnemyType::BattleTurtle)
    return std::nullopt;

  const sf::FloatRect bounds = spEnemy->getGlobalBounds();
  const float s = spec->scale;
  const bool isFlipped = (faceR != spec->nativeFacesRight);

  if (type == EnemyType::Centipede)
  {
    if (centipedeMode == CentipedeAttackMode::Attack4TrainCharge)
    {
      const float scaledOffsetX = 9.0f * s;
      const float scaledOffsetY = 46.0f * s;
      const float scaledW = 60.0f * s;
      const float scaledH = 25.0f * s;
      const float left = !isFlipped
          ? bounds.position.x + scaledOffsetX
          : bounds.position.x + (bounds.size.x - scaledOffsetX - scaledW);
      return sf::FloatRect({left, bounds.position.y + scaledOffsetY}, {scaledW, scaledH});
    }

    if (!isAttacking)
      return std::nullopt;

    const int frame = enemyAnim.getCurrentFrame();
    if (frame < 3 || frame > 4)
      return std::nullopt;

    const bool isBite = (centipedeMode == CentipedeAttackMode::Attack3Bite);
    const float atkOffX = isBite ? 4.0f : 5.0f;
    const float atkOffY = isBite ? 40.0f : 32.0f;
    const float atkW = isBite ? 40.0f : 36.0f;
    const float atkH = isBite ? 30.0f : 38.0f;

    const float scaledOffsetX = atkOffX * s;
    const float scaledOffsetY = atkOffY * s;
    const float scaledW = atkW * s;
    const float scaledH = atkH * s;
    const float left = !isFlipped
        ? bounds.position.x + scaledOffsetX
        : bounds.position.x + (bounds.size.x - scaledOffsetX - scaledW);
    return sf::FloatRect({left, bounds.position.y + scaledOffsetY}, {scaledW, scaledH});
  }

  if (!isAttacking || activeTexture != attackTexture)
    return std::nullopt;

  const int frame = enemyAnim.getCurrentFrame();
  if (frame < spec->activeAttackStartFrame || frame > spec->activeAttackEndFrame)
    return std::nullopt;

  const float scaledOffsetX = spec->attackOffsetX * s;
  const float scaledOffsetY = spec->attackOffsetY * s;
  const float scaledW = spec->attackWidth * s;
  const float scaledH = spec->attackHeight * s;

  const float left = !isFlipped
      ? bounds.position.x + scaledOffsetX
      : bounds.position.x + (bounds.size.x - scaledOffsetX - scaledW);

  return sf::FloatRect({left, bounds.position.y + scaledOffsetY}, {scaledW, scaledH});
}
