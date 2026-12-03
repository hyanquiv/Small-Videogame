#include "../headers/include/EndScene.h"
#include "../headers/include/Game.h"
#include "../headers/include/Global.h"
#include "../headers/include/MenuScene.h"
#include "../headers/include/PlayScene.h"
#include <iostream>
#include <memory>
#include <sstream>
#include <SFML/Window/Keyboard.hpp>

EndScene::EndScene()
{
  if (!titleFont.openFromFile("./assets/font/Cave-Story.ttf"))
  {
    std::cerr << "ERROR: no se encontro la fuente EndScene.cpp" << std::endl;
  }

  titleText.emplace(titleFont, "GAME OVER", 120);
  titleText->setFillColor(sf::Color::White);
  // centra el texto
  titleText->setPosition({(576.0f - titleText->getLocalBounds().size.x) / 2.0f, 0.0f});

  std::stringstream ss;
  ss << "Puntaje Maximo: " << Global::highScore;
  scoreText.emplace(titleFont, ss.str(), 40);
  scoreText->setFillColor(sf::Color::White);
  scoreText->setPosition({(576.0f - scoreText->getLocalBounds().size.x) / 2.0f, 145.0f});

  pressStartText.emplace(titleFont, "Presione ENTER para reintentar", 36);
  pressStartText->setFillColor(sf::Color::White);
  pressStartText->setPosition({(576.0f - pressStartText->getLocalBounds().size.x) / 2.0f, 220.0f});

  returnMenuText.emplace(titleFont, "Presione ESC para volver al menu", 32);
  returnMenuText->setFillColor(sf::Color::White);
  returnMenuText->setPosition({(576.0f - returnMenuText->getLocalBounds().size.x) / 2.0f, 265.0f});
}

void EndScene::update(float /*elapsed*/)
{
  if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Enter))
  {
    Game::getInstance().switchScene(std::make_unique<PlayScene>());
  }
  else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape))
  {
    Game::getInstance().switchScene(std::make_unique<MenuScene>());
  }
}

void EndScene::draw(sf::RenderWindow &w)
{
  BaseScene::draw(w);
  if (titleText)
    w.draw(*titleText);
  if (scoreText)
    w.draw(*scoreText);
  if (pressStartText)
    w.draw(*pressStartText);
  if (returnMenuText)
    w.draw(*returnMenuText);
}
