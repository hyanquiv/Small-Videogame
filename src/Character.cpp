#include "../headers/include/Character.h"
#include "../headers/include/ResourceManager.h"
#include <algorithm>
#include <cstdint>
#include <SFML/Window/Keyboard.hpp>

Character::Character(const sf::Vector2f &pos)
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
  isGrounded = (pos.y >= groundY);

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
    if (moveDir < 0.0f)
      faceR = false;
    else if (moveDir > 0.0f)
      faceR = true;

    // Eje vertical desacoplado: impulso de salto solo si esta en el suelo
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
    if (deathTimer > 0.0f)
      deathTimer = std::max(0.0f, deathTimer - elapsed);
  }

  // Gravedad independiente de FPS
  velocity.y += gravity * elapsed;

  // Integracion de posicion con dt (elapsed)
  sf::Vector2f charPos = spChar->getPosition();
  charPos += velocity * elapsed;

  if (charPos.x < 0.0f)
    charPos.x = 0.0f;
  else if (charPos.x > maxX)
    charPos.x = maxX;

  if (charPos.y < 0.0f)
  {
    charPos.y = 0.0f;
    if (velocity.y < 0.0f)
      velocity.y = 0.0f;
  }

  if (charPos.y >= groundY)
  {
    charPos.y = groundY;
    velocity.y = 0.0f;
    isGrounded = true;
  }
  else
  {
    isGrounded = false;
  }

  spChar->setPosition(charPos);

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
  if (e == nullptr)
    return false;
  return getHitbox().findIntersection(e->getHitbox()).has_value();
}
