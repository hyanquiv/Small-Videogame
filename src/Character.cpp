#include "../headers/include/Character.h"
#include "../headers/include/ResourceManager.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <utility>
#include <SFML/Window/Keyboard.hpp>

Character::Character(const sf::Vector2f &pos,
                     CharacterType characterType,
                     const std::vector<Terrain> *worldTerrains)
    : config(&getCharacterConfig(characterType)),
      terrains(worldTerrains),
      hp(config->maxHP),
      maxHP(config->maxHP)
{
  auto &rm = ResourceManager::getInstance();

  textCharIdle = &rm.getTexture(config->idlePath);
  textCharRun = &rm.getTexture(config->runPath);
  textCharAtk = &rm.getTexture(config->attackPath);
  textCharJump = &rm.getTexture(config->jumpPath);
  textCharHurt = &rm.getTexture(config->hurtPath);
  textCharDeath = &rm.getTexture(config->deathPath);

  if (config->hasSteamEffect)
  {
    steamTexture = &rm.getTexture(config->steamEffectPath);
  }

  activeTexture = textCharIdle;
  spChar.emplace(*textCharIdle);
  spChar->setPosition(pos);
  isGrounded = (pos.y + config->feetOffsetY >= defaultGroundTopY);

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

void Character::spawnSteamPuff(const sf::Vector2f &pos, const sf::Vector2f &vel, float scale)
{
  if (steamTexture == nullptr || config->steamEffectFrames <= 0)
    return;

  SteamPuff puff{
      sf::Sprite(*steamTexture),
      Animation(steamTexture, config->steamEffectFrames, 0.085f),
      vel};
  puff.anim.updateAnim(0.0f, faceR, true, false);
  puff.sprite.setTextureRect(puff.anim.uvRect);
  puff.sprite.setOrigin({14.0f, 7.0f}); // centro de 1 frame (28x14)
  puff.sprite.setScale({scale, scale});
  puff.sprite.setPosition(pos);
  steamPuffs.push_back(std::move(puff));
}

void Character::displace(float dx)
{
  if (!spChar || dx == 0.0f)
    return;

  sf::Vector2f pos = spChar->getPosition();
  pos.x = std::clamp(pos.x + dx, 0.0f, maxX);
  spChar->setPosition(pos);

  const sf::FloatRect hitbox = getHitbox();
  body.setSize(hitbox.size);
  body.setPosition(hitbox.position);
}

void Character::applyKnockback(float dirX, float horizontalSpeed, float verticalImpulse, bool faceAttacker)
{
  if (dead)
    return;

  const float sign = (dirX >= 0.0f) ? 1.0f : -1.0f;
  knockbackVelocity.x = sign * std::abs(horizontalSpeed);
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

  return true;
}

void Character::update(float elapsed)
{
  // Temporizadores de combate y estado
  if (attackCooldownTimer > 0.0f)
    attackCooldownTimer = std::max(0.0f, attackCooldownTimer - elapsed);

  if (hurtTimer > 0.0f)
    hurtTimer = std::max(0.0f, hurtTimer - elapsed);

  if (runSteamTimer > 0.0f)
    runSteamTimer = std::max(0.0f, runSteamTimer - elapsed);

  if (invulnerableTimer > 0.0f && !dead)
  {
    invulnerableTimer = std::max(0.0f, invulnerableTimer - elapsed);
    if (invulnerableTimer > 0.0f)
    {
      const bool blinkDim = (static_cast<int>(invulnerableTimer * 16.0f) % 2) == 0;
      const std::uint8_t alpha = blinkDim ? 90 : 255;
      spChar->setColor(sf::Color(255, 255, 255, alpha));
    }
    else
    {
      spChar->setColor(sf::Color::White);
    }
  }

  float moveDir = 0.0f;
  bool dropThrough = false;
  if (!dead)
  {
    // Eje horizontal desacoplado (funciona en suelo, en aire y atacando)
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

    velocity.x = moveDir * config->moveSpeed;
    // Mantiene la orientacion automatica hacia el atacante durante el retroceso de dano
    if (hurtTimer <= 0.0f)
    {
      if (moveDir < 0.0f)
        faceR = false;
      else if (moveDir > 0.0f)
        faceR = true;
    }

    dropThrough = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S) ||
                  sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down);

    // Eje vertical desacoplado: impulso de salto solo si esta sobre suelo o plataforma
    const bool jumpPressed =
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space);

    if (jumpPressed && isGrounded)
    {
      velocity.y = config->jumpSpeed;
      isGrounded = false;
    }

    // Disparo de ataque con cooldown especifico del personaje sin bloquear el movimiento
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::J) &&
        !isAttacking &&
        attackCooldownTimer <= 0.0f &&
        hurtTimer <= 0.0f)
    {
      isAttacking = true;
      attackCooldownTimer = config->attackCooldown;
      setActiveTexture(textCharAtk);
      charAnim.setAnim(textCharAtk, config->attackFrames, config->attackFrameTime);
      charAnim.reset();

      if (config->hasSteamEffect)
      {
        const sf::Vector2f center = getCenter();
        const float dir = faceR ? 1.0f : -1.0f;
        spawnSteamPuff({center.x + dir * 18.0f, center.y - 4.0f}, {dir * 40.0f, -26.0f}, 1.35f);
      }
    }
  }
  else
  {
    velocity.x = 0.0f;
    knockbackVelocity = {0.0f, 0.0f};
    if (deathTimer > 0.0f)
      deathTimer = std::max(0.0f, deathTimer - elapsed);
  }

  // Guarda la base de los pies antes de integrar para colisiones one-way precisas
  const sf::FloatRect prevHitbox = getHitbox();
  const float prevBottom = prevHitbox.position.y + prevHitbox.size.y;

  // Gravedad e integracion de posicion con dt (incluye velocidad de knockback)
  velocity.y += gravity * elapsed;

  sf::Vector2f charPos = spChar->getPosition();
  charPos.x += (velocity.x + knockbackVelocity.x) * elapsed;
  charPos.y += velocity.y * elapsed;

  // Friccion rapida sobre knockbackVelocity.x
  if (knockbackVelocity.x > 0.0f)
    knockbackVelocity.x = std::max(0.0f, knockbackVelocity.x - knockbackFriction * elapsed);
  else if (knockbackVelocity.x < 0.0f)
    knockbackVelocity.x = std::min(0.0f, knockbackVelocity.x + knockbackFriction * elapsed);

  if (charPos.x < 0.0f)
  {
    charPos.x = 0.0f;
    knockbackVelocity.x = 0.0f;
  }
  else if (charPos.x > maxX)
  {
    charPos.x = maxX;
    knockbackVelocity.x = 0.0f;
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
  if (config->hasSteamEffect && !dead && isGrounded && moveDir != 0.0f && runSteamTimer <= 0.0f)
  {
    const sf::Vector2f center = getCenter();
    spawnSteamPuff({center.x - moveDir * 10.0f, center.y - 8.0f}, {-moveDir * 24.0f, -34.0f}, 1.1f);
    runSteamTimer = 0.25f;
  }

  // Actualiza y limpia particulas de vapor activas
  for (auto &puff : steamPuffs)
  {
    puff.sprite.move(puff.velocity * elapsed);
    puff.anim.updateAnim(elapsed, faceR, true, false);
    puff.sprite.setTextureRect(puff.anim.uvRect);
  }
  steamPuffs.erase(
      std::remove_if(
          steamPuffs.begin(),
          steamPuffs.end(),
          [](const SteamPuff &puff) { return puff.anim.isFinished(); }),
      steamPuffs.end());

  // Seleccion y actualizacion de animacion por prioridad de estado
  if (dead)
  {
    setActiveTexture(textCharDeath);
    charAnim.setAnim(textCharDeath, config->deathFrames, 0.12f);
    charAnim.updateAnim(elapsed, faceR, true, false);
  }
  else if (hurtTimer > 0.0f)
  {
    setActiveTexture(textCharHurt);
    charAnim.setAnim(textCharHurt, config->hurtFrames, 0.08f);
    charAnim.updateAnim(elapsed, faceR, true, false);
  }
  else if (isAttacking)
  {
    setActiveTexture(textCharAtk);
    charAnim.setAnim(textCharAtk, config->attackFrames, config->attackFrameTime);
    charAnim.updateAnim(elapsed, faceR, true, false);
    if (charAnim.isFinished())
    {
      isAttacking = false;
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

  const sf::FloatRect hitbox = getHitbox();
  body.setSize(hitbox.size);
  body.setPosition(hitbox.position);
}

void Character::draw(sf::RenderWindow &window)
{
  window.draw(body);
  if (spChar)
    window.draw(*spChar);
  for (const auto &puff : steamPuffs)
    window.draw(puff.sprite);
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
  if (!isAttacking || dead || hurtTimer > 0.0f || activeTexture != textCharAtk)
    return std::nullopt;

  const int frame = charAnim.getCurrentFrame();
  if (frame < config->activeAttackStartFrame || frame > config->activeAttackEndFrame)
    return std::nullopt;

  const sf::FloatRect bounds = spChar->getGlobalBounds();
  const float left = faceR
      ? bounds.position.x + config->attackOffsetX
      : bounds.position.x + (bounds.size.x - config->attackOffsetX - config->attackWidth);

  return sf::FloatRect(
      {left, bounds.position.y + config->attackOffsetY},
      {config->attackWidth, config->attackHeight});
}

bool Character::collidesWithEnemy(const Enemy *e) const
{
  if (e == nullptr || !e->canDealDamage())
    return false;
  return getHitbox().findIntersection(e->getHitbox()).has_value();
}
