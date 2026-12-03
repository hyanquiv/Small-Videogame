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
  bool isFlying;
  bool isBoss;
  bool nativeFacesRight;
  float scale;
  int maxHP;
  int scoreValue;
  float moveSpeed;
  float attackRange;
  float attackCooldown;
  float nativeHitboxOffsetX;
  float hitboxOffsetY;
  float hitboxWidth;
  float hitboxHeight;
  float feetOffsetY;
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
      4, 4, 2, 4,
      true, false, false, 1.0f,
      1, 15, 135.0f, 64.0f, 1.5f,
      12.0f, 21.0f, 32.0f, 22.0f, 43.0f};

  static const EnemySpec hyenaSpec{
      "HYENA",
      "./assets/desert-enemys/2 Hyena/Hyena_walk.png",
      "./assets/desert-enemys/2 Hyena/Hyena_attack.png",
      "./assets/desert-enemys/2 Hyena/Hyena_hurt.png",
      "./assets/desert-enemys/2 Hyena/Hyena_death.png",
      6, 6, 2, 6,
      false, false, false, 1.0f,
      1, 20, 132.0f, 46.0f, 1.1f,
      8.0f, 22.0f, 34.0f, 25.0f, 47.0f};

  static const EnemySpec scorpioSpec{
      "SCORPIO",
      "./assets/desert-enemys/3 Scorpio/Scorpio_walk.png",
      "./assets/desert-enemys/3 Scorpio/Scorpio_attack.png",
      "./assets/desert-enemys/3 Scorpio/Scorpio_hurt.png",
      "./assets/desert-enemys/3 Scorpio/Scorpio_death.png",
      4, 4, 2, 4,
      false, false, false, 1.0f,
      2, 25, 78.0f, 42.0f, 1.3f,
      14.0f, 26.0f, 30.0f, 21.0f, 47.0f};

  static const EnemySpec battleTurtleSpec{
      "BATTLE TURTLE",
      "./assets/swamp-bosses/2 Battle turtle/Battle_turtle_walk.png",
      "./assets/swamp-bosses/2 Battle turtle/Battle_turtle_attack2.png",
      "./assets/swamp-bosses/2 Battle turtle/Battle_turtle_hurt.png",
      "./assets/swamp-bosses/2 Battle turtle/Battle_turtle_death.png",
      4, 4, 2, 4,
      false, true, false, 1.15f,
      8, 100, 62.0f, 92.0f, 2.0f,
      16.0f, 34.0f, 50.0f, 37.0f, 71.0f};

  switch (type)
  {
    case EnemyType::Hyena:
      return hyenaSpec;
    case EnemyType::Scorpio:
      return scorpioSpec;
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
             const std::vector<Terrain> *worldTerrains)
    : type(enemyType),
      spec(&getSpecForType(enemyType)),
      terrains(worldTerrains),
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
  const float maxX = std::max(0.0f, windowWidth - spriteWidth);
  const float scaledFeetY = spec->feetOffsetY * spec->scale;
  auto &rng = sharedRng();

  if (spec->isFlying)
  {
    std::uniform_real_distribution<float> posXDist(0.0f, maxX);
    std::uniform_real_distribution<float> posYDist(16.0f, 165.0f);

    sf::Vector2f spawnPos{maxX, 24.0f};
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
      spawnPos.x = (avoidPos.x < maxX * 0.5f) ? maxX : 0.0f;
      spawnPos.y = 24.0f;
    }
    spEnemy->setPosition(spawnPos);

    const float baseSpeed = spec->moveSpeed * speedMultiplier;
    std::uniform_real_distribution<float> speedDist(baseSpeed * 0.8f, baseSpeed * 1.15f);
    std::uniform_int_distribution<int> signDist(0, 1);

    velocity.x = speedDist(rng) * (signDist(rng) == 0 ? -1.0f : 1.0f);
    velocity.y = speedDist(rng) * (signDist(rng) == 0 ? -1.0f : 1.0f);
    faceR = (velocity.x >= 0.0f);
  }
  else if (spec->isBoss)
  {
    // El jefe aparece en el extremo opuesto al jugador y aterriza en el suelo del pantano
    const bool spawnRight = (avoidPos.x < windowWidth * 0.5f);
    const float spawnX = spawnRight ? std::max(0.0f, maxX - 8.0f) : 8.0f;
    const float spawnY = defaultGroundTopY - scaledFeetY - 24.0f;
    spEnemy->setPosition({spawnX, spawnY});

    patrolDir = spawnRight ? -1.0f : 1.0f;
    velocity = {patrolDir * spec->moveSpeed, 0.0f};
    faceR = (patrolDir >= 0.0f);
  }
  else
  {
    // Enemigos terrestres: aparecen sobre el suelo o sobre una plataforma alejada del jugador
    const bool spawnRight = (avoidPos.x < windowWidth * 0.5f);
    std::uniform_int_distribution<int> spawnModeDist(0, 2);
    const int spawnMode = spawnModeDist(rng);

    float spawnX = spawnRight ? std::max(0.0f, maxX - 10.0f) : 10.0f;
    float spawnY = defaultGroundTopY - scaledFeetY;

    if (spawnMode == 0 && terrains != nullptr)
    {
      // Intenta aparecer en una plataforma elevada lejana al jugador
      for (const Terrain &t : *terrains)
      {
        if (!t.isOneWay())
          continue;
        const sf::FloatRect &tb = t.getBounds();
        const float midX = tb.position.x + tb.size.x * 0.5f;
        if (std::abs(midX - avoidPos.x) >= minSpawnDistance)
        {
          spawnX = std::clamp(midX - spriteWidth * 0.5f, 0.0f, maxX);
          spawnY = tb.position.y - scaledFeetY;
          break;
        }
      }
    }

    spEnemy->setPosition({spawnX, spawnY});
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

  const float maxX = std::max(0.0f, windowWidth - spEnemy->getGlobalBounds().size.x);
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

bool Enemy::takeDamage(int amount, float knockbackDirX)
{
  if (amount <= 0 || dying || hitInvulnTimer > 0.0f)
    return false;

  hp = std::max(0, hp - amount);
  isAttacking = false;

  if (hp > 0)
  {
    hitInvulnTimer = 0.32f;
    hurtTimer = 0.22f;
    if (!spec->isFlying && knockbackDirX != 0.0f)
    {
      velocity.x = knockbackDirX * (spec->isBoss ? 55.0f : 110.0f);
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
    hitInvulnTimer = 0.0f;
    velocity.x = 0.0f;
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

void Enemy::updateFlying(float elapsed, float maxX)
{
  if (dying)
    return;

  sf::Vector2f pos = spEnemy->getPosition();
  pos += velocity * elapsed;

  if (pos.x < 0.0f)
  {
    pos.x = 0.0f;
    velocity.x = std::abs(velocity.x);
  }
  else if (pos.x > maxX)
  {
    pos.x = maxX;
    velocity.x = -std::abs(velocity.x);
  }

  if (pos.y < 8.0f)
  {
    pos.y = 8.0f;
    velocity.y = std::abs(velocity.y);
  }
  else if (pos.y > flyingMaxY)
  {
    pos.y = flyingMaxY;
    velocity.y = -std::abs(velocity.y);
  }

  faceR = (velocity.x >= 0.0f);
  spEnemy->setPosition(pos);

  // Activa animacion de ataque breve al acercarse al jugador
  if (!isAttacking && attackCooldownTimer <= 0.0f && hurtTimer <= 0.0f)
  {
    const sf::FloatRect hb = getHitbox();
    const float dx = targetPos.x - (hb.position.x + hb.size.x * 0.5f);
    const float dy = targetPos.y - (hb.position.y + hb.size.y * 0.5f);
    if (dx * dx + dy * dy <= spec->attackRange * spec->attackRange)
    {
      isAttacking = true;
      attackCooldownTimer = spec->attackCooldown;
      setActiveTexture(attackTexture);
      enemyAnim.setAnim(attackTexture, spec->attackFrames, 0.09f);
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

  if (!dying && hurtTimer <= 0.0f && recoilTimer <= 0.0f)
  {
    const float effectiveSpeed = spec->moveSpeed * (spec->isBoss ? 1.0f : speedMultiplier);

    if (type == EnemyType::Hyena)
    {
      // Corredor rapido: persigue activamente al jugador y puede saltar hacia plataformas
      if (absDx > 8.0f)
        patrolDir = (dxToTarget >= 0.0f) ? 1.0f : -1.0f;
      velocity.x = patrolDir * effectiveSpeed;

      if (isGrounded && hopCooldownTimer <= 0.0f && dyToTarget < -40.0f && absDx < 150.0f)
      {
        velocity.y = -360.0f;
        isGrounded = false;
        hopCooldownTimer = 1.6f;
      }
    }
    else if (type == EnemyType::Scorpio)
    {
      // Patrullero resistente: patrulla y persigue cuando el jugador entra en rango medio
      if (absDx < 210.0f && absDx > 10.0f && std::abs(dyToTarget) < 90.0f)
      {
        patrolDir = (dxToTarget >= 0.0f) ? 1.0f : -1.0f;
      }
      velocity.x = patrolDir * effectiveSpeed;
    }
    else if (type == EnemyType::BattleTurtle)
    {
      // Jefe: marcha firme hacia el jugador y acelera levemente durante la embestida de ataque
      if (absDx > 12.0f)
        patrolDir = (dxToTarget >= 0.0f) ? 1.0f : -1.0f;
      const float speedBoost = isAttacking ? 1.4f : 1.0f;
      velocity.x = patrolDir * effectiveSpeed * speedBoost;
    }

    faceR = (patrolDir >= 0.0f);

    // Dispara animacion de ataque cuando esta en rango cuerpo a cuerpo
    if (!isAttacking &&
        attackCooldownTimer <= 0.0f &&
        absDx <= spec->attackRange &&
        std::abs(dyToTarget) <= (spec->isBoss ? 65.0f : 42.0f))
    {
      isAttacking = true;
      attackCooldownTimer = spec->attackCooldown;
      setActiveTexture(attackTexture);
      enemyAnim.setAnim(attackTexture, spec->attackFrames, spec->isBoss ? 0.11f : 0.08f);
      enemyAnim.reset();
    }
  }
  else if (dying)
  {
    velocity.x = 0.0f;
  }
  else
  {
    // Amortiguacion suave durante hurt o repulsion mutua
    constexpr float recoilFriction = 450.0f;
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
      // El jefe camina siempre sobre el suelo principal; los enemigos regulares usan tambien plataformas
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
  else if (hurtTimer > 0.0f)
  {
    setActiveTexture(hurtTexture);
    enemyAnim.setAnim(hurtTexture, spec->hurtFrames, 0.11f);
    enemyAnim.updateAnim(elapsed, faceR, spec->nativeFacesRight, false);
  }
  else if (isAttacking)
  {
    setActiveTexture(attackTexture);
    enemyAnim.setAnim(attackTexture, spec->attackFrames, spec->isBoss ? 0.11f : 0.085f);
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

  if (hurtTimer > 0.0f)
  {
    hurtTimer = std::max(0.0f, hurtTimer - elapsed);
    if (hurtTimer <= 0.0f && !dying)
      spEnemy->setColor(sf::Color::White);
  }

  const float maxX = std::max(0.0f, windowWidth - spEnemy->getGlobalBounds().size.x);
  if (spec->isFlying)
    updateFlying(elapsed, maxX);
  else
    updateGround(elapsed, maxX);

  updateAnimation(elapsed);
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
