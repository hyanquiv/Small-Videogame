#include <memory>
#include <utility>
#include <SFML/Window/VideoMode.hpp>
#include "Game.h"
#include "MenuScene.h"

int main()
{
  auto scene = std::make_unique<MenuScene>();
  Game &g = Game::create(sf::VideoMode({576, 324}), std::move(scene), "Jungle Arcade");
  g.run();
  return 0;
}
