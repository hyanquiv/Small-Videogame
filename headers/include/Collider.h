#ifndef COLLIDER_H
#define COLLIDER_H

#include <SFML/Graphics/Rect.hpp>

class Collider
{
public:
  explicit Collider(const sf::FloatRect &bounds = {}, bool oneWay = false);

  const sf::FloatRect &getBounds() const { return bounds; }
  bool isOneWay() const { return oneWay; }

  float left() const { return bounds.position.x; }
  float right() const { return bounds.position.x + bounds.size.x; }
  float top() const { return bounds.position.y; }
  float bottom() const { return bounds.position.y + bounds.size.y; }

  bool intersects(const sf::FloatRect &other) const;

  // Resuelve aterrizaje desde arriba (velocityY >= 0) con origen en esquina superior izquierda
  bool resolveLanding(const sf::FloatRect &entityHitbox,
                      float prevBottom,
                      float velocityY,
                      float &outSurfaceTop) const;

private:
  sf::FloatRect bounds;
  bool oneWay = false;
};

#endif
