#include "../headers/include/Enemy.h"
#include "../headers/include/ResourceManager.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <random>

struct EnemySpec
{
  const char *displayName;
  const char *walkPath;
  const char *attackPath;
  const char *hurtPath;
  const char *deathPath;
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
  float aggroRange;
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
const EnemySpec &getSpecForType(EnemyType type)
{
  static const EnemySpec vultureSpec{
      "VULTURE",
      "./assets/desert-enemys/4 Vulture/Vulture_walk.png",
      "./assets/desert-enemys/4 Vulture/Vulture_attack.png",
      "./assets/desert-enemys/4 Vulture/Vulture_hurt.png",
      "./assets/desert-enemys/4 Vulture/Vulture_death.png",
      4, 4, 2, 4, 2, 3,
      true, false, false, 1.0f,
      1, 15, 130.0f, 340.0f, 68.0f, 0.24f, 1.55f,
      12.0f, 21.0f, 32.0f, 22.0f, 43.0f,
      4.0f, 18.0f, 26.0f, 26.0f};

  static const EnemySpec hyenaSpec{
      "HYENA",
      "./assets/desert-enemys/2 Hyena/Hyena_walk.png",
      "./assets/desert-enemys/2 Hyena/Hyena_attack.png",
      "./assets/desert-enemys/2 Hyena/Hyena_hurt.png",
      "./assets/desert-enemys/2 Hyena/Hyena_death.png",
      6, 6, 2, 6, 3, 4,
      false, false, false, 1.0f,
      1, 20, 128.0f, 360.0f, 52.0f, 0.26f, 1.25f,
      8.0f, 22.0f, 34.0f, 25.0f, 47.0f,
      0.0f, 18.0f, 24.0f, 26.0f};

  static const EnemySpec scorpioSpec{
      "SCORPIO",
      "./assets/desert-enemys/3 Scorpio/Scorpio_walk.png",
      "./assets/desert-enemys/3 Scorpio/Scorpio_attack.png",
      "./assets/desert-enemys/3 Scorpio/Scorpio_hurt.png",
      "./assets/desert-enemys/3 Scorpio/Scorpio_death.png",
      4, 4, 2, 4, 2, 3,
      false, false, false, 1.0f,
      2, 25, 76.0f, 320.0f, 48.0f, 0.30f, 1.40f,
      14.0f, 26.0f, 30.0f, 21.0f, 47.0f,
      2.0f, 20.0f, 24.0f, 24.0f};

  static const EnemySpec mummySpec{
      "MUMMY",
      "./assets/desert-enemys/5 Mummy/Mummy_walk.png",
      "./assets/desert-enemys/5 Mummy/Mummy_attack.png",
      "./assets/desert-enemys/5 Mummy/Mummy_hurt.png",
      "./assets/desert-enemys/5 Mummy/Mummy_death.png",
      6, 6, 2, 6, 3, 4,
      false, false, false, 1.0f,
      3, 35, 86.0f, 380.0f, 58.0f, 0.32f, 1.45f,
      24.0f, 15.0f, 18.0f, 32.0f, 47.0f,
      0.0f, 10.0f, 28.0f, 34.0f};

  static const EnemySpec battleTurtleSpec{
      "BATTLE TURTLE",
      "./assets/swamp-bosses/2 Battle turtle/Battle_turtle_walk.png",
      "./assets/swamp-bosses/2 Battle turtle/Battle_turtle_attack2.png",
      "./assets/swamp-bosses/2 Battle turtle/Battle_turtle_hurt.png",
      "./assets/swamp-bosses/2 Battle turtle/Battle_turtle_death.png",
      4, 4, 2, 4, 2, 3,
      false, true, false, 1.15f,
      8, 100, 62.0f, 2400.0f, 95.0f, 0.38f, 2.0f,
      16.0f, 34.0f, 50.0f, 37.0f, 71.0f,
      0.0f, 28.0f, 32.0f, 40.0f};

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
      worldWidth(levelWidth),
      speedMultiplier(std::clamp(speedScale, 0.85f, 1.65f)),
      hp(spec->maxHP),
      maxHP(spec->maxHP)
{
  auto &rm = ResourceManager::getInstance();

  walkTexture = &rm.getTexture(spec->walkPath);
  attackTexture = &rm.getTexture(spec->attackPath);
  hurtTexture = &rm.getTexture(spec->hurtPath);
  deathTexture = &rm.getTexture(spec->deathPath);

  activeTexture = walkTexture;
  spEnemy.emplace(*walkTexture);
  spEnemy->setScale({spec->scale, spec->scale});

  enemyAnim.setAnim(walkTexture, spec->walkFrames, 0.1f);
  enemyAnim.updateAnim(0.0f, faceR, spec->nativeFacesRight);
  spEnemy->setTextureRect(enemyAnim.uvRect);

  const float spriteWidth = spEnemy->getGlobalBounds().size.x;
  const float maxX = std::max(0.0f, worldWidth - spriteWidth);
  const float scaledFeetY = spec->feetOffsetY * spec->scale;
  auto &rng = sharedRng();

  if (fixedSpawnPos.has_value())
  {
    sf::Vector2f spawn = *fixedSpawnPos;
    spawn.x = std::clamp(spawn.x, 0.0f, maxX);
    if (!spec->isFlying)
    {
      // Ajusta Y para que los pies queden apoyados en la superficie indicada
      spawn.y = spawn.y - scaledFeetY;
    }
    spEnemy->setPosition(spawn);
    homeX = spawn.x;

    if (spec->isFlying)
    {
      const float baseSpeed = spec->moveSpeed * speedMultiplier;
      std::uniform_real_distribution<float> speedDist(baseSpeed * 0.8f, baseSpeed * 1.1f);
      std::uniform_int_distribution<int> signDist(0, 1);
      velocity.x = speedDist(rng) * (signDist(rng) == 0 ? -1.0f : 1.0f);
      velocity.y = speedDist(rng) * 0.65f * (signDist(rng) == 0 ? -1.0f : 1.0f);
      faceR = (velocity.x >= 0.0f);
    }
    else
    {
      patrolDir = (spawn.x >= avoidPos.x) ? -1.0f : 1.0f;
      velocity = {patrolDir * spec->moveSpeed * (spec->isBoss ? 1.0f : speedMultiplier), 0.0f};
      faceR = (patrolDir >= 0.0f);
    }
  }
  else if (spec->isFlying)
  {
    // Spawn local alrededor de la camara/jugador respetando distancia minima
    const float minZoneX = std::max(0.0f, avoidPos.x - 280.0f);
    const float maxZoneX = std::min(maxX, avoidPos.x + 280.0f);
    std::uniform_real_distribution<float> posXDist(minZoneX, std::max(minZoneX + 1.0f, maxZoneX));
    std::uniform_real_distribution<float> posYDist(18.0f, 155.0f);

    sf::Vector2f spawnPos{std::clamp(avoidPos.x + 220.0f, 0.0f, maxX), 28.0f};
    const float minDistSq = minSpawnDistance * minSpawnDistance;
    for (int attempt = 0; attempt < 24; ++attempt)
    {
      const sf::Vector2f candidate{posXDist(rng), posYDist(rng)};
      const float dx = candidate.x - avoidPos.x;
      const float dy = candidate.y - avoidPos.y;
      if (dx * dx + dy * dy >= minDistSq)
      {
        spawnPos = candidate;
        break;
      }
    }
    spEnemy->setPosition(spawnPos);
    homeX = spawnPos.x;

    const float baseSpeed = spec->moveSpeed * speedMultiplier;
    std::uniform_real_distribution<float> speedDist(baseSpeed * 0.8f, baseSpeed * 1.1f);
    std::uniform_int_distribution<int> signDist(0, 1);

    velocity.x = speedDist(rng) * (signDist(rng) == 0 ? -1.0f : 1.0f);
    velocity.y = speedDist(rng) * 0.65f * (signDist(rng) == 0 ? -1.0f : 1.0f);
    faceR = (velocity.x >= 0.0f);
  }
  else if (spec->isBoss)
  {
    // Jefe aparece en el borde visible de la zona actual del jugador
    const bool spawnRight = (avoidPos.x + 240.0f <= maxX);
    const float spawnX = std::clamp(avoidPos.x + (spawnRight ? 220.0f : -220.0f), 8.0f, maxX - 8.0f);
    const float spawnY = defaultGroundTopY - scaledFeetY - 24.0f;
    spEnemy->setPosition({spawnX, spawnY});
    homeX = spawnX;

    patrolDir = spawnRight ? -1.0f : 1.0f;
    velocity = {patrolDir * spec->moveSpeed, 0.0f};
    faceR = (patrolDir >= 0.0f);
  }
  else
  {
    // Refuerzo terrestre cercano a la zona actual pero fuera del rango inmediato
    const bool spawnRight = (avoidPos.x + 230.0f <= maxX);
    const float spawnX = std::clamp(avoidPos.x + (spawnRight ? 230.0f : -230.0f), 10.0f, maxX - 10.0f);
    const float spawnY = defaultGroundTopY - scaledFeetY;
    spEnemy->setPosition({spawnX, spawnY});
    homeX = spawnX;

    patrolDir = spawnRight ? -1.0f : 1.0f;
    velocity = {patrolDir * spec->moveSpeed * speedMultiplier, 0.0f};
    faceR = (patrolDir >= 0.0f);
  }

  enemyAnim.updateAnim(0.0f, faceR, spec->nativeFacesRight);
  spEnemy->setTextureRect(enemyAnim.uvRect);
}

void Enemy::setActiveTexture(const sf::Texture *texture)
{
  if (activeTexture != texture)
  {
    activeTexture = texture;
    spEnemy->setTexture(*activeTexture);
  }
}

void Enemy::displace(float dx)
{
  if (!spEnemy || dx == 0.0f)
    return;

  const float maxX = std::max(0.0f, worldWidth - spEnemy->getGlobalBounds().size.x);
  sf::Vector2f pos = spEnemy->getPosition();
  pos.x = std::clamp(pos.x + dx, 0.0f, maxX);
  spEnemy->setPosition(pos);
}

void Enemy::applyRepulsion(float pushDirX, float speed)
{
  if (dying)
    return;

  const float sign = (pushDirX >= 0.0f) ? 1.0f : -1.0f;
  if (spec->isFlying)
  {
    velocity.x = sign * std::max(std::abs(velocity.x), std::abs(speed));
    velocity.y = -std::max(std::abs(velocity.y) * 0.85f, 80.0f);
    faceR = (velocity.x >= 0.0f);
  }
  else
  {
    recoilTimer = spec->isBoss ? 0.14f : 0.20f;
    velocity.x = sign * (spec->isBoss ? 85.0f : std::abs(speed));
  }
}

void Enemy::applyParryStun(float knockbackDirX, float duration)
{
  if (dying)
    return;

  const float sign = (knockbackDirX >= 0.0f) ? 1.0f : -1.0f;
  telegraphTimer = 0.0f;
  isAttacking = false;
  stunTimer = std::max(stunTimer, duration);
  attackCooldownTimer = std::max(attackCooldownTimer, 0.9f);

  if (spec->isFlying)
  {
    velocity.x = sign * 210.0f;
    velocity.y = -115.0f;
  }
  else
  {
    velocity.x = sign * (spec->isBoss ? 145.0f : 225.0f);
    velocity.y = spec->isBoss ? -65.0f : -120.0f;
    isGrounded = false;
    recoilTimer = duration;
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
  isAttacking = false;
  telegraphTimer = 0.0f;

  const float kbScale = std::max(0.5f, knockbackMultiplier);
  if (hp > 0)
  {
    hitInvulnTimer = 0.08f;
    hurtTimer = (kbScale > 1.5f) ? 0.28f : 0.20f;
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
        const float baseKnock = spec->isBoss ? 58.0f : 115.0f;
        velocity.x = sign * baseKnock * kbScale;
        recoilTimer = (kbScale > 1.5f) ? (spec->isBoss ? 0.22f : 0.28f) : 0.14f;
        if (kbScale > 1.5f)
        {
          velocity.y = spec->isBoss ? -60.0f : -125.0f;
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
    hurtTimer = 0.0f;
    stunTimer = 0.0f;
    hitInvulnTimer = 0.0f;
    velocity.x = (knockbackDirX != 0.0f && kbScale > 1.5f) ? (knockbackDirX * 80.0f) : 0.0f;
    if (spec->isFlying)
      velocity.y = 0.0f;
    spEnemy->setColor(sf::Color::White);
    setActiveTexture(deathTexture);
    enemyAnim.setAnim(deathTexture, spec->deathFrames, spec->isBoss ? 0.14f : 0.08f);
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

  if (isAttacking && enemyAnim.getCurrentFrame() <= spec->activeAttackEndFrame)
    return true;

  // Ventana justa al final del telegraph para recompensar el Parry anticipado
  if (telegraphTimer > 0.0f && telegraphTimer <= 0.14f)
    return true;

  return false;
}

void Enemy::updateFlying(float elapsed, float maxX)
{
  if (dying)
    return;

  if (stunTimer > 0.0f)
  {
    sf::Vector2f pos = spEnemy->getPosition();
    pos += velocity * elapsed;
    pos.x = std::clamp(pos.x, 0.0f, maxX);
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
  const float distSq = dxToTarget * dxToTarget + dyToTarget * dyToTarget;

  // Fase de preparacion (telegraph) antes del picado de ataque
  if (telegraphTimer > 0.0f)
  {
    telegraphTimer = std::max(0.0f, telegraphTimer - elapsed);
    faceR = (dxToTarget >= 0.0f);
    if (telegraphTimer <= 0.0f)
    {
      isAttacking = true;
      attackCooldownTimer = spec->attackCooldown;
      const float dist = std::max(1.0f, std::sqrt(distSq));
      const float swoopSpeed = spec->moveSpeed * speedMultiplier * 1.25f;
      velocity.x = (dxToTarget / dist) * swoopSpeed;
      velocity.y = (dyToTarget / dist) * swoopSpeed * 0.8f;
      setActiveTexture(attackTexture);
      enemyAnim.setAnim(attackTexture, spec->attackFrames, 0.085f);
      enemyAnim.reset();
    }
    return;
  }

  sf::Vector2f pos = spEnemy->getPosition();
  pos += velocity * elapsed;

  // Mantiene al Vulture patrullando su zona (~300 px) salvo que persiga al jugador cercano
  const bool playerNearby = (std::abs(dxToTarget) < spec->aggroRange);
  const float minPatrolX = playerNearby ? 0.0f : std::max(0.0f, homeX - 240.0f);
  const float maxPatrolX = playerNearby ? maxX : std::min(maxX, homeX + 240.0f);

  if (pos.x < minPatrolX)
  {
    pos.x = minPatrolX;
    velocity.x = std::max(std::abs(velocity.x), spec->moveSpeed * 0.8f);
  }
  else if (pos.x > maxPatrolX)
  {
    pos.x = maxPatrolX;
    velocity.x = -std::max(std::abs(velocity.x), spec->moveSpeed * 0.8f);
  }

  if (pos.y < 10.0f)
  {
    pos.y = 10.0f;
    velocity.y = std::max(std::abs(velocity.y), 70.0f);
  }
  else if (pos.y > flyingMaxY)
  {
    pos.y = flyingMaxY;
    velocity.y = -std::max(std::abs(velocity.y), 70.0f);
  }

  faceR = (velocity.x >= 0.0f);
  spEnemy->setPosition(pos);

  // Inicia telegraph cuando se acerca al jugador
  if (!isAttacking && attackCooldownTimer <= 0.0f && hurtTimer <= 0.0f)
  {
    if (distSq <= spec->attackRange * spec->attackRange)
    {
      telegraphTimer = spec->telegraphDuration;
      faceR = (dxToTarget >= 0.0f);
      setActiveTexture(attackTexture);
      enemyAnim.setAnim(attackTexture, spec->attackFrames, 0.1f);
      enemyAnim.reset();
    }
  }
}

void Enemy::updateGround(float elapsed, float maxX)
{
  const sf::FloatRect prevHitbox = getHitbox();
  const float prevBottom = prevHitbox.position.y + prevHitbox.size.y;
  const float centerX = prevHitbox.position.x + prevHitbox.size.x * 0.5f;
  const float centerY = prevHitbox.position.y + prevHitbox.size.y * 0.5f;
  const float dxToTarget = targetPos.x - centerX;
  const float dyToTarget = targetPos.y - centerY;
  const float absDx = std::abs(dxToTarget);

  if (!dying && stunTimer <= 0.0f && hurtTimer <= 0.0f && recoilTimer <= 0.0f)
  {
    if (telegraphTimer > 0.0f)
    {
      // Pausa breve de preparacion legible antes de lanzar el golpe
      telegraphTimer = std::max(0.0f, telegraphTimer - elapsed);
      velocity.x *= std::max(0.0f, 1.0f - 8.0f * elapsed);
      patrolDir = (dxToTarget >= 0.0f) ? 1.0f : -1.0f;
      faceR = (patrolDir >= 0.0f);

      if (telegraphTimer <= 0.0f)
      {
        isAttacking = true;
        attackCooldownTimer = spec->attackCooldown;
        const float lunge = spec->isBoss ? (spec->moveSpeed * 1.45f) : (spec->moveSpeed * 1.25f);
        velocity.x = patrolDir * lunge;
        setActiveTexture(attackTexture);
        enemyAnim.setAnim(attackTexture, spec->attackFrames, spec->isBoss ? 0.11f : 0.08f);
        enemyAnim.reset();
      }
    }
    else
    {
      const float effectiveSpeed = spec->moveSpeed * (spec->isBoss ? 1.0f : speedMultiplier);
      const bool inAggro = (absDx <= spec->aggroRange);

      if (inAggro)
      {
        if (absDx > 10.0f)
          patrolDir = (dxToTarget >= 0.0f) ? 1.0f : -1.0f;

        const float speedBoost = isAttacking ? (spec->isBoss ? 1.35f : 1.15f) : 1.0f;
        velocity.x = patrolDir * effectiveSpeed * speedBoost;

        // Hyena puede saltar para perseguir al jugador en plataformas elevadas
        if (type == EnemyType::Hyena &&
            isGrounded &&
            hopCooldownTimer <= 0.0f &&
            dyToTarget < -42.0f &&
            absDx < 150.0f)
        {
          velocity.y = -360.0f;
          isGrounded = false;
          hopCooldownTimer = 1.6f;
        }
      }
      else
      {
        // Patrullaje local en su zona del nivel cuando el jugador esta lejos
        const float patrolRadius = 120.0f;
        if (centerX < homeX - patrolRadius)
          patrolDir = 1.0f;
        else if (centerX > homeX + patrolRadius)
          patrolDir = -1.0f;
        velocity.x = patrolDir * effectiveSpeed * 0.65f;
      }

      faceR = (patrolDir >= 0.0f);

      // Inicia preparacion de ataque cuando el jugador entra en rango cuerpo a cuerpo
      if (!isAttacking &&
          attackCooldownTimer <= 0.0f &&
          absDx <= spec->attackRange &&
          std::abs(dyToTarget) <= (spec->isBoss ? 68.0f : 44.0f))
      {
        telegraphTimer = spec->telegraphDuration;
        patrolDir = (dxToTarget >= 0.0f) ? 1.0f : -1.0f;
        faceR = (patrolDir >= 0.0f);
        setActiveTexture(attackTexture);
        enemyAnim.setAnim(attackTexture, spec->attackFrames, 0.1f);
        enemyAnim.reset();
      }
    }
  }
  else if (dying)
  {
    velocity.x = 0.0f;
  }
  else
  {
    // Amortiguacion durante stun, hurt o repulsion
    const float recoilFriction = (stunTimer > 0.0f) ? 520.0f : 450.0f;
    if (velocity.x > 0.0f)
      velocity.x = std::max(0.0f, velocity.x - recoilFriction * elapsed);
    else if (velocity.x < 0.0f)
      velocity.x = std::min(0.0f, velocity.x + recoilFriction * elapsed);
  }

  // Gravedad e integracion
  velocity.y += gravity * elapsed;
  sf::Vector2f pos = spEnemy->getPosition();
  pos += velocity * elapsed;

  if (pos.x < 0.0f)
  {
    pos.x = 0.0f;
    patrolDir = 1.0f;
    velocity.x = std::abs(velocity.x);
  }
  else if (pos.x > maxX)
  {
    pos.x = maxX;
    patrolDir = -1.0f;
    velocity.x = -std::abs(velocity.x);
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
      if (spec->isBoss && terrain.isOneWay())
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
    enemyAnim.setAnim(deathTexture, spec->deathFrames, spec->isBoss ? 0.14f : 0.08f);
    enemyAnim.updateAnim(elapsed, faceR, spec->nativeFacesRight, false);
  }
  else if (stunTimer > 0.0f || hurtTimer > 0.0f)
  {
    setActiveTexture(hurtTexture);
    enemyAnim.setAnim(hurtTexture, spec->hurtFrames, 0.12f);
    enemyAnim.updateAnim(elapsed, faceR, spec->nativeFacesRight, false);
  }
  else if (telegraphTimer > 0.0f)
  {
    // Congela en los primeros frames de ataque para que el jugador lea el golpe
    setActiveTexture(attackTexture);
    enemyAnim.setAnim(attackTexture, spec->attackFrames, 0.15f);
    enemyAnim.updateAnim(0.0f, faceR, spec->nativeFacesRight, false);
  }
  else if (isAttacking)
  {
    setActiveTexture(attackTexture);
    enemyAnim.setAnim(attackTexture, spec->attackFrames, spec->isBoss ? 0.11f : 0.08f);
    enemyAnim.updateAnim(elapsed, faceR, spec->nativeFacesRight, false);
    if (enemyAnim.isFinished())
    {
      isAttacking = false;
    }
  }
  else
  {
    setActiveTexture(walkTexture);
    enemyAnim.setAnim(walkTexture, spec->walkFrames, spec->isBoss ? 0.14f : 0.1f);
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
  else if (stunTimer > 0.0f)
  {
    const bool pulse = (static_cast<int>(stunTimer * 18.0f) % 2) == 0;
    spEnemy->setColor(pulse ? sf::Color(255, 245, 165) : sf::Color(255, 210, 90));
  }
  else if (hurtTimer > 0.0f)
  {
    spEnemy->setColor(sf::Color(255, 145, 145));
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

  const float maxX = std::max(0.0f, worldWidth - spEnemy->getGlobalBounds().size.x);
  if (spec->isFlying)
    updateFlying(elapsed, maxX);
  else
    updateGround(elapsed, maxX);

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

sf::FloatRect Enemy::getHitbox() const
{
  const sf::FloatRect bounds = spEnemy->getGlobalBounds();
  const float s = spec->scale;
  const float scaledOffsetX = spec->nativeHitboxOffsetX * s;
  const float scaledOffsetY = spec->hitboxOffsetY * s;
  const float scaledW = spec->hitboxWidth * s;
  const float scaledH = spec->hitboxHeight * s;

  const bool isFlipped = (faceR != spec->nativeFacesRight);
  const float left = !isFlipped
      ? bounds.position.x + scaledOffsetX
      : bounds.position.x + (bounds.size.x - scaledOffsetX - scaledW);

  return sf::FloatRect({left, bounds.position.y + scaledOffsetY}, {scaledW, scaledH});
}

std::optional<sf::FloatRect> Enemy::getAttackHitbox() const
{
  if (!isAttacking || dying || stunTimer > 0.0f || hurtTimer > 0.0f || activeTexture != attackTexture)
    return std::nullopt;

  const int frame = enemyAnim.getCurrentFrame();
  if (frame < spec->activeAttackStartFrame || frame > spec->activeAttackEndFrame)
    return std::nullopt;

  const sf::FloatRect bounds = spEnemy->getGlobalBounds();
  const float s = spec->scale;
  const float scaledOffsetX = spec->attackOffsetX * s;
  const float scaledOffsetY = spec->attackOffsetY * s;
  const float scaledW = spec->attackWidth * s;
  const float scaledH = spec->attackHeight * s;

  const bool isFlipped = (faceR != spec->nativeFacesRight);
  const float left = !isFlipped
      ? bounds.position.x + scaledOffsetX
      : bounds.position.x + (bounds.size.x - scaledOffsetX - scaledW);

  return sf::FloatRect({left, bounds.position.y + scaledOffsetY}, {scaledW, scaledH});
}
