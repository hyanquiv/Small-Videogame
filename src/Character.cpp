#include "../headers/include/Character.h"
#include "../headers/include/ResourceManager.h"
#include "../headers/include/SoundManager.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>
#include <SFML/System/Angle.hpp>
#include <SFML/Window/Keyboard.hpp>

Character::Character(const sf::Vector2f &pos,
                     CharacterType characterType,
                     const std::vector<Terrain> *worldTerrains,
                     float levelWidth)
    : config(&getCharacterConfig(characterType)),
      terrains(worldTerrains),
      worldWidth(levelWidth),
      hp(config->maxHP),
      maxHP(config->maxHP)
{
  auto &rm = ResourceManager::getInstance();

  textCharIdle = &rm.getTexture(config->idlePath);
  textCharRun = &rm.getTexture(config->runPath);
  textCharAtk1 = &rm.getTexture(config->attack1Path);
  textCharAtk2 = &rm.getTexture(config->attack2Path);
  textCharAtk3 = &rm.getTexture(config->attack3Path);
  textCharJump = &rm.getTexture(config->jumpPath);
  textCharHurt = &rm.getTexture(config->hurtPath);
  textCharDeath = &rm.getTexture(config->deathPath);
  dustTexture = &rm.getTexture("./assets/characters/4 Effects/Run_dust_8x38.png");

  if (config->hasSteamEffect)
  {
    steamTexture = &rm.getTexture(config->steamEffectPath);
  }

  activeTexture = textCharIdle;
  spChar.emplace(*textCharIdle);
  spChar->setPosition(pos);
  isGrounded = (pos.y + config->feetOffsetY >= defaultGroundTopY);
  prevAttackKey = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::J);
  prevRollKey = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift) ||
                sf::Keyboard::isKeyPressed(sf::Keyboard::Key::K);

  // Animacion inicial (asegura textureRect de 1 frame 48x48 desde el inicio)
  charAnim.setAnim(textCharIdle, config->idleFrames, 0.1f);
  charAnim.updateAnim(0.0f, faceR);
  spChar->setTextureRect(charAnim.uvRect);

  // Hitbox sincronizada
  const sf::FloatRect hitbox = getHitbox();
  body.setSize(hitbox.size);
  body.setPosition(hitbox.position);
  body.setFillColor(sf::Color::Transparent);
}

void Character::setActiveTexture(const sf::Texture *texture)
{
  if (activeTexture != texture)
  {
    activeTexture = texture;
    spChar->setTexture(*activeTexture);
  }
}

bool Character::consumeStamina(float cost)
{
  if (stamina < cost)
    return false;

  stamina = std::max(0.0f, stamina - cost);
  staminaRegenDelayTimer = staminaRegenDelay;
  return true;
}

void Character::restoreStamina(float amount)
{
  if (amount <= 0.0f || dead)
    return;

  stamina = std::min(maxStaminaValue, stamina + amount);
}

bool Character::heal(int amount)
{
  if (dead || amount <= 0)
    return false;

  const int oldHp = hp;
  hp = std::min(maxHP, hp + amount);
  healFlashTimer = healFlashDuration;
  return hp > oldHp;
}

void Character::healFull()
{
  if (dead)
    return;

  hp = maxHP;
  stamina = maxStaminaValue;
  staminaRegenDelayTimer = 0.0f;
  healFlashTimer = healFlashDuration * 1.4f;
}

bool Character::startComboAttack(int step)
{
  if (!consumeStamina(attackStaminaCost))
    return false;

  const int clampedStep = std::clamp(step, 1, 3);
  isAttacking = true;
  activeComboStep = clampedStep;
  comboStep = clampedStep;
  comboWindowTimer = 0.0f;
  queuedNextAttack = false;
  ++attackSwingId;

  const sf::Texture *atkTex = textCharAtk1;
  int atkFrames = config->attack1Frames;
  float frameTime = config->attackFrameTime;
  float lungeSpeed = 40.0f;

  if (clampedStep == 2)
  {
    atkTex = textCharAtk2;
    atkFrames = config->attack2Frames;
    frameTime = config->attackFrameTime * 0.95f;
    lungeSpeed = 65.0f;
  }
  else if (clampedStep == 3)
  {
    atkTex = textCharAtk3;
    atkFrames = config->attack3Frames;
    frameTime = config->attackFrameTime * 1.10f;
    lungeSpeed = 95.0f;
  }

  const float dir = faceR ? 1.0f : -1.0f;
  attackLungeVelocityX = dir * lungeSpeed;

  setActiveTexture(atkTex);
  charAnim.setAnim(atkTex, atkFrames, frameTime);
  charAnim.reset();
  charAnim.updateAnim(0.0f, faceR, true, false);
  spChar->setTextureRect(charAnim.uvRect);

  // Sonido de corte (mas grave y potente en el remate attack3)
  const float slashPitch = (clampedStep == 3) ? 0.78f : (clampedStep == 2 ? 0.96f : 1.04f);
  const float slashVol = (clampedStep == 3) ? 80.0f : 66.0f;
  SoundManager::play(SoundId::Slash, slashVol, slashPitch);

  if (config->hasSteamEffect)
  {
    const sf::Vector2f center = getCenter();
    const float puffScale = (clampedStep == 3) ? 1.8f : (clampedStep == 2 ? 1.45f : 1.3f);
    spawnSteamPuff({center.x + dir * 18.0f, center.y - 4.0f}, {dir * 42.0f, -26.0f}, puffScale);
    if (clampedStep == 3)
    {
      spawnSteamPuff({center.x + dir * 28.0f, center.y + 2.0f}, {dir * 65.0f, -18.0f}, 1.55f);
    }
  }

  return true;
}

void Character::startDodgeRoll(float inputMoveDir)
{
  if (!consumeStamina(rollStaminaCost))
    return;

  // Cancelacion responsiva de cualquier animacion o estado previo
  isAttacking = false;
  activeComboStep = 0;
  queuedNextAttack = false;
  comboWindowTimer = 0.0f;
  comboStep = 1;
  hurtTimer = 0.0f;
  attackLungeVelocityX = 0.0f;
  knockbackVelocity = {0.0f, 0.0f};

  rollDir = (inputMoveDir != 0.0f) ? inputMoveDir : (faceR ? 1.0f : -1.0f);
  faceR = (rollDir >= 0.0f);
  isRolling = true;
  rollTimer = rollDuration;
  rollCooldownTimer = rollCooldownDuration;
  rollDustTimer = 0.0f;

  setActiveTexture(textCharRun);
  charAnim.setAnim(textCharRun, config->runFrames, 0.055f);
  charAnim.reset();
  charAnim.updateAnim(0.0f, faceR, true, true);
  spChar->setTextureRect(charAnim.uvRect);

  const sf::FloatRect hb = getHitbox();
  spawnRollDust({hb.position.x + hb.size.x * 0.5f, hb.position.y + hb.size.y - 3.0f}, 1.35f);
  SoundManager::play(SoundId::Roll, 68.0f);
}

void Character::spawnSteamPuff(const sf::Vector2f &pos, const sf::Vector2f &vel, float scale)
{
  if (steamTexture == nullptr || config->steamEffectFrames <= 0)
    return;

  ParticlePuff puff{
      sf::Sprite(*steamTexture),
      Animation(steamTexture, config->steamEffectFrames, 0.085f),
      vel};
  puff.anim.updateAnim(0.0f, faceR, true, false);
  puff.sprite.setTextureRect(puff.anim.uvRect);
  puff.sprite.setOrigin({14.0f, 7.0f});
  puff.sprite.setScale({scale, scale});
  puff.sprite.setPosition(pos);
  particlePuffs.push_back(std::move(puff));
}

void Character::spawnRollDust(const sf::Vector2f &pos, float scale)
{
  if (dustTexture == nullptr)
    return;

  ParticlePuff puff{
      sf::Sprite(*dustTexture),
      Animation(dustTexture, 6, 0.055f),
      {-rollDir * 32.0f, -10.0f}};
  puff.anim.updateAnim(0.0f, rollDir >= 0.0f, true, false);
  puff.sprite.setTextureRect(puff.anim.uvRect);
  puff.sprite.setOrigin({19.0f, 4.0f});
  puff.sprite.setScale({scale, scale});
  puff.sprite.setColor(sf::Color(225, 238, 225, 210));
  puff.sprite.setPosition(pos);
  particlePuffs.push_back(std::move(puff));
}

void Character::displace(float dx)
{
  if (!spChar || dx == 0.0f)
    return;

  sf::Vector2f pos = spChar->getPosition();
  pos.x = std::clamp(pos.x + dx, getMinX(), getMaxX());
  spChar->setPosition(pos);

  const sf::FloatRect hitbox = getHitbox();
  body.setSize(hitbox.size);
  body.setPosition(hitbox.position);
}

void Character::applyKnockback(float dirX, float horizontalSpeed, float verticalImpulse, bool faceAttacker)
{
  if (dead || isRolling)
    return;

  const float sign = (dirX >= 0.0f) ? 1.0f : -1.0f;
  knockbackVelocity.x = sign * std::abs(horizontalSpeed);
  attackLungeVelocityX = 0.0f;
  velocity.y = verticalImpulse;
  isGrounded = false;

  if (faceAttacker)
  {
    faceR = (sign < 0.0f);
    const bool isLoopingAnim = (!dead && hurtTimer <= 0.0f && !isAttacking);
    charAnim.updateAnim(0.0f, faceR, true, isLoopingAnim);
    spChar->setTextureRect(charAnim.uvRect);
  }

  const sf::FloatRect hitbox = getHitbox();
  body.setSize(hitbox.size);
  body.setPosition(hitbox.position);
}

bool Character::takeDamage(int amount)
{
  if (amount <= 0 || isInvulnerable())
    return false;

  hp = std::max(0, hp - amount);
  isAttacking = false;
  activeComboStep = 0;
  queuedNextAttack = false;
  comboWindowTimer = 0.0f;
  comboStep = 1;
  attackLungeVelocityX = 0.0f;

  if (hp > 0)
  {
    invulnerableTimer = invulnerableDuration;
    hurtTimer = hurtDuration;
    setActiveTexture(textCharHurt);
    charAnim.setAnim(textCharHurt, config->hurtFrames, 0.08f);
    charAnim.reset();
    charAnim.updateAnim(0.0f, faceR, true, false);
    spChar->setTextureRect(charAnim.uvRect);
  }
  else
  {
    dead = true;
    invulnerableTimer = 0.0f;
    hurtTimer = 0.0f;
    healFlashTimer = 0.0f;
    deathTimer = deathDuration;
    velocity.x = 0.0f;
    knockbackVelocity = {0.0f, 0.0f};
    spChar->setColor(sf::Color::White);
    setActiveTexture(textCharDeath);
    charAnim.setAnim(textCharDeath, config->deathFrames, 0.12f);
    charAnim.reset();
    charAnim.updateAnim(0.0f, faceR, true, false);
    spChar->setTextureRect(charAnim.uvRect);
  }

  SoundManager::play(SoundId::Hurt, 78.0f, hp > 0 ? 1.0f : 0.80f);
  return true;
}

int Character::getCurrentAttackDamage() const
{
  const int base = config->attackDamage;
  if (activeComboStep == 2)
  {
    return std::max(base + 1, static_cast<int>(std::lround(static_cast<float>(base) * 1.25f)));
  }
  if (activeComboStep == 3)
  {
    return base * 2;
  }
  return base;
}

float Character::getCurrentAttackKnockbackMultiplier() const
{
  if (activeComboStep == 3)
    return 2.15f;
  if (activeComboStep == 2)
    return 1.25f;
  return 1.0f;
}

void Character::update(float elapsed)
{
  // Temporizadores de combate, esquiva, estamina y estado
  if (attackCooldownTimer > 0.0f)
    attackCooldownTimer = std::max(0.0f, attackCooldownTimer - elapsed);

  if (rollCooldownTimer > 0.0f)
    rollCooldownTimer = std::max(0.0f, rollCooldownTimer - elapsed);

  if (hurtTimer > 0.0f)
    hurtTimer = std::max(0.0f, hurtTimer - elapsed);

  if (runSteamTimer > 0.0f)
    runSteamTimer = std::max(0.0f, runSteamTimer - elapsed);

  if (healFlashTimer > 0.0f)
    healFlashTimer = std::max(0.0f, healFlashTimer - elapsed);

  if (!isAttacking && comboWindowTimer > 0.0f)
  {
    comboWindowTimer = std::max(0.0f, comboWindowTimer - elapsed);
    if (comboWindowTimer <= 0.0f)
    {
      comboStep = 1;
    }
  }

  if (invulnerableTimer > 0.0f && !dead)
  {
    invulnerableTimer = std::max(0.0f, invulnerableTimer - elapsed);
  }

  // Regeneracion pasiva de estamina tras 0.45 s sin gastar (cuando no rueda ni ataca)
  if (!dead && !isRolling && !isAttacking)
  {
    if (staminaRegenDelayTimer > 0.0f)
    {
      staminaRegenDelayTimer = std::max(0.0f, staminaRegenDelayTimer - elapsed);
    }
    else if (stamina < maxStaminaValue)
    {
      stamina = std::min(maxStaminaValue, stamina + staminaRegenRate * elapsed);
    }
  }

  const bool attackKeyNow = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::J);
  const bool justPressedJ = attackKeyNow && !prevAttackKey;
  prevAttackKey = attackKeyNow;

  const bool rollKeyNow = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift) ||
                          sf::Keyboard::isKeyPressed(sf::Keyboard::Key::K);
  const bool justPressedRoll = rollKeyNow && !prevRollKey;
  prevRollKey = rollKeyNow;

  float moveDir = 0.0f;
  bool dropThrough = false;
  if (!dead)
  {
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left))
    {
      moveDir -= 1.0f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right))
    {
      moveDir += 1.0f;
    }

    // Activacion responsiva de Dodge Roll (cancela ataques/hurt si hay estamina y sin cooldown)
    if (justPressedRoll && !isRolling && rollCooldownTimer <= 0.0f)
    {
      startDodgeRoll(moveDir);
    }

    if (isRolling)
    {
      rollTimer = std::max(0.0f, rollTimer - elapsed);
      velocity.x = rollDir * rollSpeed;
      faceR = (rollDir >= 0.0f);

      if (rollDustTimer > 0.0f)
        rollDustTimer = std::max(0.0f, rollDustTimer - elapsed);

      if (rollDustTimer <= 0.0f && rollTimer > 0.04f)
      {
        const sf::FloatRect hb = getHitbox();
        spawnRollDust({hb.position.x + hb.size.x * 0.5f, hb.position.y + hb.size.y - 3.0f}, 1.15f);
        rollDustTimer = 0.075f;
      }

      if (rollTimer <= 0.0f)
      {
        isRolling = false;
      }
    }
    else
    {
      velocity.x = moveDir * config->moveSpeed;
      if (hurtTimer <= 0.0f)
      {
        if (moveDir < 0.0f)
          faceR = false;
        else if (moveDir > 0.0f)
          faceR = true;
      }

      dropThrough = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S) ||
                    sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down);

      const bool jumpPressed =
          sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) ||
          sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up) ||
          sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space);

      if (jumpPressed && isGrounded)
      {
        velocity.y = config->jumpSpeed;
        isGrounded = false;
      }

      // Maquina de estados de combo 1 -> 2 -> 3 con coste de estamina y flanco justPressedJ
      if (hurtTimer <= 0.0f)
      {
        if (isAttacking)
        {
          if ((activeComboStep == 1 || activeComboStep == 2) &&
              justPressedJ &&
              charAnim.getCurrentFrame() >= 2)
          {
            queuedNextAttack = true;
          }
        }
        else if (attackCooldownTimer <= 0.0f)
        {
          if (comboWindowTimer > 0.0f && (comboStep == 2 || comboStep == 3))
          {
            if (justPressedJ)
            {
              startComboAttack(comboStep);
            }
          }
          else if (justPressedJ || attackKeyNow)
          {
            startComboAttack(1);
          }
        }
      }
    }
  }
  else
  {
    isRolling = false;
    velocity.x = 0.0f;
    knockbackVelocity = {0.0f, 0.0f};
    attackLungeVelocityX = 0.0f;
    if (deathTimer > 0.0f)
      deathTimer = std::max(0.0f, deathTimer - elapsed);
  }

  // Guarda la base de los pies antes de integrar para colisiones one-way precisas
  const sf::FloatRect prevHitbox = getHitbox();
  const float prevBottom = prevHitbox.position.y + prevHitbox.size.y;

  // Gravedad e integracion de posicion con dt
  velocity.y += gravity * elapsed;

  sf::Vector2f charPos = spChar->getPosition();
  charPos.x += (velocity.x + knockbackVelocity.x + attackLungeVelocityX) * elapsed;
  charPos.y += velocity.y * elapsed;

  // Friccion rapida sobre knockback y paso adelante del combo
  if (knockbackVelocity.x > 0.0f)
    knockbackVelocity.x = std::max(0.0f, knockbackVelocity.x - knockbackFriction * elapsed);
  else if (knockbackVelocity.x < 0.0f)
    knockbackVelocity.x = std::min(0.0f, knockbackVelocity.x + knockbackFriction * elapsed);

  if (attackLungeVelocityX > 0.0f)
    attackLungeVelocityX = std::max(0.0f, attackLungeVelocityX - attackLungeFriction * elapsed);
  else if (attackLungeVelocityX < 0.0f)
    attackLungeVelocityX = std::min(0.0f, attackLungeVelocityX + attackLungeFriction * elapsed);

  const float minX = getMinX();
  const float maxX = getMaxX();
  if (charPos.x < minX)
  {
    charPos.x = minX;
    knockbackVelocity.x = 0.0f;
    attackLungeVelocityX = 0.0f;
  }
  else if (charPos.x > maxX)
  {
    charPos.x = maxX;
    knockbackVelocity.x = 0.0f;
    attackLungeVelocityX = 0.0f;
  }

  if (charPos.y < 0.0f)
  {
    charPos.y = 0.0f;
    if (velocity.y < 0.0f)
      velocity.y = 0.0f;
  }

  spChar->setPosition(charPos);
  isGrounded = false;

  // Resolucion de colision con suelo continuo y plataformas elevadas (one-way)
  if (terrains != nullptr && !terrains->empty())
  {
    const sf::FloatRect currHitbox = getHitbox();
    float bestSurfaceTop = std::numeric_limits<float>::max();
    bool landed = false;

    for (const Terrain &terrain : *terrains)
    {
      if (!terrain.isActive())
        continue;
      if (terrain.isOneWay() && dropThrough)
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
      charPos.y = bestSurfaceTop - config->feetOffsetY;
      velocity.y = 0.0f;
      isGrounded = true;
      spChar->setPosition(charPos);
    }
  }
  else
  {
    const float fallbackY = defaultGroundTopY - config->feetOffsetY;
    if (charPos.y >= fallbackY)
    {
      charPos.y = fallbackY;
      velocity.y = 0.0f;
      isGrounded = true;
      spChar->setPosition(charPos);
    }
  }

  // Efecto de vapor de SteamMan al correr
  if (config->hasSteamEffect && !dead && !isRolling && isGrounded && moveDir != 0.0f && runSteamTimer <= 0.0f)
  {
    const sf::Vector2f center = getCenter();
    spawnSteamPuff({center.x - moveDir * 10.0f, center.y - 8.0f}, {-moveDir * 24.0f, -34.0f}, 1.1f);
    runSteamTimer = 0.25f;
  }

  // Actualiza y limpia particulas de vapor y polvo de esquiva
  for (auto &puff : particlePuffs)
  {
    puff.sprite.move(puff.velocity * elapsed);
    puff.anim.updateAnim(elapsed, faceR, true, false);
    puff.sprite.setTextureRect(puff.anim.uvRect);
  }
  particlePuffs.erase(
      std::remove_if(
          particlePuffs.begin(),
          particlePuffs.end(),
          [](const ParticlePuff &puff) { return puff.anim.isFinished(); }),
      particlePuffs.end());

  // Seleccion y actualizacion de animacion por prioridad de estado
  if (dead)
  {
    setActiveTexture(textCharDeath);
    charAnim.setAnim(textCharDeath, config->deathFrames, 0.12f);
    charAnim.updateAnim(elapsed, faceR, true, false);
  }
  else if (isRolling)
  {
    setActiveTexture(textCharRun);
    charAnim.setAnim(textCharRun, config->runFrames, 0.055f);
    charAnim.updateAnim(elapsed, faceR, true, true);
  }
  else if (hurtTimer > 0.0f)
  {
    setActiveTexture(textCharHurt);
    charAnim.setAnim(textCharHurt, config->hurtFrames, 0.08f);
    charAnim.updateAnim(elapsed, faceR, true, false);
  }
  else if (isAttacking)
  {
    charAnim.updateAnim(elapsed, faceR, true, false);
    if (charAnim.isFinished())
    {
      const int finishedStep = activeComboStep;
      isAttacking = false;
      activeComboStep = 0;

      if (finishedStep == 1)
      {
        if (queuedNextAttack)
        {
          if (!startComboAttack(2))
          {
            queuedNextAttack = false;
            comboStep = 2;
            comboWindowTimer = comboWindowDuration;
          }
        }
        else
        {
          comboStep = 2;
          comboWindowTimer = comboWindowDuration;
        }
      }
      else if (finishedStep == 2)
      {
        if (queuedNextAttack)
        {
          if (!startComboAttack(3))
          {
            queuedNextAttack = false;
            comboStep = 3;
            comboWindowTimer = comboWindowDuration;
          }
        }
        else
        {
          comboStep = 3;
          comboWindowTimer = comboWindowDuration;
        }
      }
      else
      {
        queuedNextAttack = false;
        comboStep = 1;
        comboWindowTimer = 0.0f;
        attackCooldownTimer = std::max(finisherRecoveryDuration, config->attackCooldown);
      }
    }
  }
  else if (!isGrounded)
  {
    setActiveTexture(textCharJump);
    charAnim.setAnim(textCharJump, config->jumpFrames, 0.1f);
    charAnim.updateAnim(elapsed, faceR, true, true);
  }
  else if (moveDir != 0.0f)
  {
    setActiveTexture(textCharRun);
    charAnim.setAnim(textCharRun, config->runFrames, 0.1f);
    charAnim.updateAnim(elapsed, faceR, true, true);
  }
  else
  {
    setActiveTexture(textCharIdle);
    charAnim.setAnim(textCharIdle, config->idleFrames, 0.1f);
    charAnim.updateAnim(elapsed, faceR, true, true);
  }

  spChar->setTextureRect(charAnim.uvRect);

  // Tinte de feedback visual (destello verde de curacion / parpadeo alpha de invulnerabilidad)
  if (!dead)
  {
    std::uint8_t alpha = 255;
    if (invulnerableTimer > 0.0f && !isRolling)
    {
      const bool blinkDim = (static_cast<int>(invulnerableTimer * 16.0f) % 2) == 0;
      alpha = blinkDim ? 90 : 255;
    }

    if (healFlashTimer > 0.0f)
    {
      const float ratio = std::clamp(healFlashTimer / healFlashDuration, 0.0f, 1.0f);
      const std::uint8_t rg = static_cast<std::uint8_t>(255.0f - 135.0f * ratio);
      spChar->setColor(sf::Color(rg, 255, rg, alpha));
    }
    else
    {
      spChar->setColor(sf::Color(255, 255, 255, alpha));
    }
  }

  const sf::FloatRect hitbox = getHitbox();
  body.setSize(hitbox.size);
  body.setPosition(hitbox.position);
}

void Character::draw(sf::RenderWindow &window)
{
  for (const auto &puff : particlePuffs)
    window.draw(puff.sprite);

  window.draw(body);
  if (spChar)
  {
    if (isRolling && !dead)
    {
      // Render inclinado/translucido durante Dodge Roll sin alterar el AABB de spChar
      sf::Sprite rollVisual = *spChar;
      const sf::Vector2f pivot{24.0f, 34.0f};
      rollVisual.setOrigin(pivot);
      rollVisual.setPosition(spChar->getPosition() + pivot + sf::Vector2f{0.0f, 3.0f});
      rollVisual.setRotation(sf::degrees(rollDir * 22.0f));
      rollVisual.setScale({1.06f, 0.86f});
      rollVisual.setColor(sf::Color(200, 235, 255, 165));
      window.draw(rollVisual);
    }
    else
    {
      window.draw(*spChar);
    }
  }
}

sf::Sprite Character::getSprite() const
{
  return *spChar;
}

sf::Vector2f Character::getPosition() const
{
  return spChar->getPosition();
}

sf::Vector2f Character::getCenter() const
{
  const sf::FloatRect hb = getHitbox();
  return {hb.position.x + hb.size.x * 0.5f, hb.position.y + hb.size.y * 0.5f};
}

sf::FloatRect Character::getHitbox() const
{
  const sf::FloatRect bounds = spChar->getGlobalBounds();
  const float left = faceR
      ? bounds.position.x + config->hitboxOffsetX
      : bounds.position.x + (bounds.size.x - config->hitboxOffsetX - config->hitboxWidth);

  return sf::FloatRect(
      {left, bounds.position.y + config->hitboxOffsetY},
      {config->hitboxWidth, config->hitboxHeight});
}

std::optional<sf::FloatRect> Character::getAttackHitbox() const
{
  if (!isAttacking || isRolling || dead || hurtTimer > 0.0f || activeComboStep <= 0)
    return std::nullopt;

  const bool isAttackTex =
      (activeTexture == textCharAtk1 || activeTexture == textCharAtk2 || activeTexture == textCharAtk3);
  if (!isAttackTex)
    return std::nullopt;

  const int frame = charAnim.getCurrentFrame();
  if (frame < config->activeAttackStartFrame || frame > config->activeAttackEndFrame)
    return std::nullopt;

  const sf::FloatRect bounds = spChar->getGlobalBounds();
  // Golpe 3 (remate) amplia un 25% el ancho de la hitbox de ataque
  const float widthScale = (activeComboStep == 3) ? 1.25f : 1.0f;
  const float heightScale = (activeComboStep == 3) ? 1.10f : 1.0f;
  const float atkWidth = config->attackWidth * widthScale;
  const float atkHeight = config->attackHeight * heightScale;
  const float topOffset = config->attackOffsetY - (atkHeight - config->attackHeight) * 0.5f;

  const float left = faceR
      ? bounds.position.x + config->attackOffsetX
      : bounds.position.x + (bounds.size.x - config->attackOffsetX - atkWidth);

  return sf::FloatRect({left, bounds.position.y + topOffset}, {atkWidth, atkHeight});
}

bool Character::collidesWithEnemy(const Enemy *e) const
{
  if (e == nullptr || isRolling || !e->canDealDamage())
    return false;
  return getHitbox().findIntersection(e->getHitbox()).has_value();
}
