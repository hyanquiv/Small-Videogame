#ifndef TERRAIN_H
#define TERRAIN_H

#include <string>
#include <vector>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/System/Vector2.hpp>
#include "Collider.h"

class Terrain
{
private:
  std::vector<sf::Sprite> tiles;
  Collider collider;
  bool active = true;

public:
  static constexpr float tileSize = 32.0f;

  Terrain(const sf::Vector2f &topLeft,
          int tileCountX,
          const std::string &leftTilePath,
          const std::string &midTilePath,
          const std::string &rightTilePath,
          bool oneWay = false,
          float colliderHeight = tileSize,
          const std::string &fillTilePath = "",
          int fillRows = 0);

  void draw(sf::RenderWindow &window) const;

  const Collider &getCollider() const { return collider; }
  const sf::FloatRect &getBounds() const { return collider.getBounds(); }
  bool isOneWay() const { return collider.isOneWay(); }
  bool isActive() const { return active; }
  void setActive(bool value) { active = value; }
};

#endif
