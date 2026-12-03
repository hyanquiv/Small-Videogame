#include "../headers/include/Game.h"
#include <algorithm>
#include <iostream>
#include <optional>
#include <utility>
#include <SFML/Window/Event.hpp>

Game &Game::create(const sf::VideoMode &videoMode, std::unique_ptr<BaseScene> scene, const std::string &name)
{
  Game &g = getInstance();
  if (g.initialized)
  {
    std::cerr << "ERROR: can't call create(), game already running." << std::endl;
  }
  else
  {
    g.window.create(videoMode, name, sf::Style::Default);
    g.nextScene.reset();
    g.currentScene = std::move(scene);
    g.window.setFramerateLimit(60);
    g.clock.restart();
    g.initialized = true;
  }
  return g;
}

Game &Game::getInstance()
{
  static Game instance;
  return instance;
}

void Game::processEvents()
{
  while (const std::optional event = window.pollEvent())
  {
    if (event->is<sf::Event::Closed>())
      window.close();
  }
}

void Game::run()
{
  while (window.isOpen() && currentScene != nullptr)
  {
    processEvents();
    if (!window.isOpen())
      break;
    update();
    draw();
    if (nextScene != nullptr)
    {
      currentScene = std::move(nextScene);
    }
  }

  // Libera escenas activas y recursos (ej. musica y entidades) antes de finalizar
  nextScene.reset();
  currentScene.reset();
  if (window.isOpen())
    window.close();
  initialized = false;
}

void Game::update()
{
  // Limita dt a 50 ms para evitar saltos fisicos si la ventana se pausa o arrastra
  const float elapsed = std::min(clock.restart().asSeconds(), 0.05f);
  currentScene->update(elapsed);
}

void Game::draw()
{
  window.clear(sf::Color(0, 0, 0, 255));
  currentScene->draw(window);
  window.display();
}

void Game::switchScene(std::unique_ptr<BaseScene> scene)
{
  nextScene = std::move(scene);
}
