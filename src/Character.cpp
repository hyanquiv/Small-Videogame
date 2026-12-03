#include "../headers/include/Character.h"
#include "../headers/include/ResourceManager.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <SFML/Window/Keyboard.hpp>

Character::Character(const sf::Vector2f &pos, const std::vector<Terrain> *worldTerrains)
    : terrains(worldTerrains)
{
  auto &rm = ResourceManager::getInstance();

  textCharIdle = &rm.getTexture("./assets/characters/1 Woodcutter/Woodcutter_idle.png");
  textCharRun = &rm.getTexture("./assets/characters/1 Woodcutter/Woodcutter_run.png");
  textCharAtk = &rm.getTexture("./assets/characters/1 Woodcutter/Woodcutter_attack1.png");
  textCharJump = &rm.getTexture("./assets/characters/1 Woodcutter/Woodcutter_jump.png");
  textCharHurt = &rm.getTexture("./assets/characters/1 Woodcutter/Woodcutter_hurt.png");
  textCharDeath = &rm.getTexture("./assets/characters/1 Woodcutter/Woodcutter_death.png");

  activeTexture = textCharIdle;
  spChar.emplace(*textCharIdle);
  spChar->setPosition(pos);
  isGrounded = (pos.y + feetOffsetY >= defaultGroundTopY);

  // Animacion inicial (asegura textureRect de 1 frame 48x48 desde el inicio)
  charAnim.setAnim(textCharIdle, 4, 0.1f);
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
    charAnim.setAnim(textCharHurt, 3, 0.08f);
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
    charAnim.setAnim(textCharDeath, 6, 0.12f);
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

    velocity.x = moveDir * moveSpeed;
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
      velocity.y = jumpSpeed;
      isGrounded = false;
    }

    // Disparo de ataque con cooldown sin bloquear el movimiento
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::J) &&
        !isAttacking &&
        attackCooldownTimer <= 0.0f &&
        hurtTimer <= 0.0f)
    {
      isAttacking = true;
      attackCooldownTimer = attackCooldownDuration;
      setActiveTexture(textCharAtk);
      charAnim.setAnim(textCharAtk, 6, attackFrameTime);
      charAnim.reset();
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
      charPos.y = bestSurfaceTop - feetOffsetY;
      velocity.y = 0.0f;
      isGrounded = true;
      spChar->setPosition(charPos);
    }
  }
  else
  {
    const float fallbackY = defaultGroundTopY - feetOffsetY;
    if (charPos.y >= fallbackY)
    {
      charPos.y = fallbackY;
      velocity.y = 0.0f;
      isGrounded = true;
      spChar->setPosition(charPos);
    }
  }

  // Seleccion y actualizacion de animacion por prioridad de estado
  if (dead)
  {
    setActiveTexture(textCharDeath);
    charAnim.setAnim(textCharDeath, 6, 0.12f);
    charAnim.updateAnim(elapsed, faceR, true, false);
  }
  else if (hurtTimer > 0.0f)
  {
    setActiveTexture(textCharHurt);
    charAnim.setAnim(textCharHurt, 3, 0.08f);
    charAnim.updateAnim(elapsed, faceR, true, false);
  }
  else if (isAttacking)
  {
    setActiveTexture(textCharAtk);
    charAnim.setAnim(textCharAtk, 6, attackFrameTime);
    charAnim.updateAnim(elapsed, faceR, true, false);
    if (charAnim.isFinished())
    {
      isAttacking = false;
    }
  }
  else if (!isGrounded)
  {
    setActiveTexture(textCharJump);
    charAnim.setAnim(textCharJump, 6, 0.1f);
    charAnim.updateAnim(elapsed, faceR, true, true);
  }
  else if (moveDir != 0.0f)
  {
    setActiveTexture(textCharRun);
    charAnim.setAnim(textCharRun, 6, 0.1f);
    charAnim.updateAnim(elapsed, faceR, true, true);
  }
  else
  {
    setActiveTexture(textCharIdle);
    charAnim.setAnim(textCharIdle, 4, 0.1f);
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
  // En Woodcutter (48x48, mira nativamente a la derecha), el cuerpo ocupa x=[6..24], y=[17..47]
  constexpr float nativeOffsetX = 6.0f;
  constexpr float offsetY = 17.0f;
  constexpr float hitboxWidth = 18.0f;
  constexpr float hitboxHeight = 30.0f;

  const float left = faceR
      ? bounds.position.x + nativeOffsetX
      : bounds.position.x + (bounds.size.x - nativeOffsetX - hitboxWidth);

  return sf::FloatRect({left, bounds.position.y + offsetY}, {hitboxWidth, hitboxHeight});
}

std::optional<sf::FloatRect> Character::getAttackHitbox() const
{
  // Frames activos del golpe de hacha en Woodcutter_attack1.png: indices 3 y 4
  if (!isAttacking || dead || hurtTimer > 0.0f || activeTexture != textCharAtk)
    return std::nullopt;

  const int frame = charAnim.getCurrentFrame();
  if (frame < 3 || frame > 4)
    return std::nullopt;

  const sf::FloatRect bounds = spChar->getGlobalBounds();
  constexpr float nativeOffsetX = 22.0f;
  constexpr float offsetY = 12.0f;
  constexpr float attackWidth = 26.0f;
  constexpr float attackHeight = 34.0f;

  const float left = faceR
      ? bounds.position.x + nativeOffsetX
      : bounds.position.x + (bounds.size.x - nativeOffsetX - attackWidth);

  return sf::FloatRect({left, bounds.position.y + offsetY}, {attackWidth, attackHeight});
}

bool Character::collidesWithEnemy(const Enemy *e) const
{
  if (e == nullptr || !e->canDealDamage())
    return false;
  return getHitbox().findIntersection(e->getHitbox()).has_value();
}
