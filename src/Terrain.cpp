#include "../headers/include/Terrain.h"
#include "../headers/include/ResourceManager.h"
#include <algorithm>

Terrain::Terrain(const sf::Vector2f &topLeft,
                 int tileCountX,
                 const std::string &leftTilePath,
                 const std::string &midTilePath,
                 const std::string &rightTilePath,
                 bool oneWay,
                 float colliderHeight,
                 const std::string &fillTilePath,
                 int fillRows)
    : collider(
          sf::FloatRect(topLeft, {static_cast<float>(std::max(1, tileCountX)) * tileSize, colliderHeight}),
          oneWay)
{
  const int countX = std::max(1, tileCountX);
  auto &rm = ResourceManager::getInstance();

  const sf::Texture &leftTex = rm.getTexture(leftTilePath);
  const sf::Texture &midTex = rm.getTexture(midTilePath);
  const sf::Texture &rightTex = rm.getTexture(rightTilePath);

  tiles.reserve(static_cast<std::size_t>(countX * (1 + std::max(0, fillRows))));

  for (int x = 0; x < countX; ++x)
  {
    const sf::Texture *tex = &midTex;
    if (countX > 1)
    {
      if (x == 0)
        tex = &leftTex;
      else if (x == countX - 1)
        tex = &rightTex;
    }

    sf::Sprite tile(*tex);
    tile.setPosition({topLeft.x + static_cast<float>(x) * tileSize, topLeft.y});
    tiles.push_back(tile);
  }

  if (!fillTilePath.empty() && fillRows > 0)
  {
    const sf::Texture &fillTex = rm.getTexture(fillTilePath);
    for (int row = 1; row <= fillRows; ++row)
    {
      for (int x = 0; x < countX; ++x)
      {
        sf::Sprite fillTile(fillTex);
        fillTile.setPosition({topLeft.x + static_cast<float>(x) * tileSize,
                              topLeft.y + static_cast<float>(row) * tileSize});
        tiles.push_back(fillTile);
      }
    }
  }
}

void Terrain::draw(sf::RenderWindow &window) const
{
  if (!active)
    return;

  for (const auto &tile : tiles)
  {
    window.draw(tile);
  }
}
