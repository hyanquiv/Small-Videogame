#include "../headers/include/Character.h"
#include <iostream>
#include <SFML/Window/Keyboard.hpp>

Character::Character(const sf::Vector2f &pos)
{
  // Cargando texturas
  if (!textCharIdle.loadFromFile("./assets/characters/1 Woodcutter/Woodcutter_idle.png"))
    std::cerr << "ERROR: no se pudo cargar Woodcutter_idle.png" << std::endl;
  if (!textCharRun.loadFromFile("./assets/characters/1 Woodcutter/Woodcutter_run.png"))
    std::cerr << "ERROR: no se pudo cargar Woodcutter_run.png" << std::endl;
  if (!textCharAtk.loadFromFile("./assets/characters/1 Woodcutter/Woodcutter_attack1.png"))
    std::cerr << "ERROR: no se pudo cargar Woodcutter_attack1.png" << std::endl;
  if (!textCharJump.loadFromFile("./assets/characters/1 Woodcutter/Woodcutter_jump.png"))
    std::cerr << "ERROR: no se pudo cargar Woodcutter_jump.png" << std::endl;

  activeTexture = &textCharIdle;
  spChar.emplace(textCharIdle);
  spChar->setPosition(pos);
  isGrounded = (pos.y >= groundY);

  // Animacion inicial (asegura textureRect de 1 frame 48x48 desde el inicio)
  charAnim.setAnim(&textCharIdle, 4, 0.1f);
  charAnim.updateAnim(0.0f, faceR);
  spChar->setTextureRect(charAnim.uvRect);

  // Hitbox sincronizada
  const sf::FloatRect hitbox = getHitbox();
  body.setSize(hitbox.size);
  body.setPosition(hitbox.position);
  body.setFillColor(sf::Color::Transparent);
}

void Character::update(float elapsed)
{
  // Eje horizontal desacoplado (funciona en el suelo, en el aire y atacando)
  float moveDir = 0.0f;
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

  // Gravedad independiente de FPS
  velocity.y += gravity * elapsed;

  // Integracion de posicion con dt (elapsed)
  sf::Vector2f charPos = spChar->getPosition();
  charPos += velocity * elapsed;

  // Limites horizontales
  if (charPos.x < 0.0f)
    charPos.x = 0.0f;
  else if (charPos.x > maxX)
    charPos.x = maxX;

  // Techo y suelo (y = 210)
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

  // Accion de ataque independiente del movimiento y seleccion de animacion
  const bool attacking = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::J);
  const sf::Texture *targetTexture = &textCharIdle;
  int targetFrames = 4;

  if (attacking)
  {
    targetTexture = &textCharAtk;
    targetFrames = 6;
  }
  else if (!isGrounded)
  {
    targetTexture = &textCharJump;
    targetFrames = 6;
  }
  else if (moveDir != 0.0f)
  {
    targetTexture = &textCharRun;
    targetFrames = 6;
  }

  if (activeTexture != targetTexture)
  {
    activeTexture = targetTexture;
    spChar->setTexture(*activeTexture);
  }
  charAnim.setAnim(activeTexture, targetFrames, 0.1f);
  charAnim.updateAnim(elapsed, faceR);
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

bool Character::collidesWithEnemy(const Enemy *e) const
{
  if (e == nullptr)
    return false;
  return getHitbox().findIntersection(e->getHitbox()).has_value();
}
