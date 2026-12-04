#include <exception>
#include <iostream>
#include <memory>
#include <utility>
#include <SFML/Window/VideoMode.hpp>
#include "Game.h"
#include "Global.h"
#include "MenuScene.h"
#include "SoundManager.h"

int main()
{
  try
  {
    Global::loadHighScore();
    SoundManager::getInstance().init();
    auto scene = std::make_unique<MenuScene>();
    Game &g = Game::create(sf::VideoMode({576, 324}), std::move(scene), "Swamp Escape");
    g.run();
    return 0;
  }
  catch (const std::exception &ex)
  {
    std::cerr << "Error fatal: " << ex.what() << std::endl;
    return 1;
  }
}
