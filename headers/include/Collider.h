#ifndef COLLIDER_H
#define COLLIDER_H

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/System/Vector2.hpp>

class Collider
{
public:
  Collider(sf::RectangleShape &body);
  ~Collider();

  void Move(float dx, float dy) { body.move({dx, dy}); }

  bool CheckCollision(Collider &, float);

  sf::Vector2f GetPosition() { return body.getPosition(); }
  sf::Vector2f GetHalfSize() { return body.getSize() / 2.0f; }

private:
  sf::RectangleShape &body;
};

#endif
