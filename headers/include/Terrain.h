#ifndef TERRAIN_H
#define TERRAIN_H

#include <optional>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Vector2.hpp>
#include "Collider.h"

class Terrain
{
private:
  sf::RectangleShape body;
  sf::Texture terrText;
  std::optional<sf::Sprite> terrSp;

public:
  Terrain() = default;
  Terrain(sf::Vector2f, sf::Vector2f);
  ~Terrain();

  void Draw(sf::RenderWindow &);
  Collider getCollider() { return Collider(body); }
};

#endif
