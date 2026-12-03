#include "../headers/include/Terrain.h"
#include <iostream>

Terrain::Terrain(sf::Vector2f size, sf::Vector2f position)
{
  if (!terrText.loadFromFile("./assets/swamp-game-tileset/1 Tiles/Tile_02.png"))
    std::cerr << "ERROR: no se pudo cargar Tile_02.png" << std::endl;

  terrSp.emplace(terrText);
  terrSp->setPosition(position);
  terrSp->setOrigin(size / 2.0f);
  body.setSize(size);
  body.setOrigin(size / 2.0f);
  body.setPosition(position);
}

Terrain::~Terrain() = default;

void Terrain::Draw(sf::RenderWindow &window)
{
  window.draw(body);
  if (terrSp)
    window.draw(*terrSp);
}
