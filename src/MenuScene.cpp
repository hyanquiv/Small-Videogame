#include "../headers/include/MenuScene.h"
#include "../headers/include/Game.h"
#include "../headers/include/Global.h"
#include "../headers/include/PlayScene.h"
#include <iostream>
#include <memory>
#include <sstream>
#include <SFML/Window/Keyboard.hpp>

MenuScene::MenuScene()
{
  if (!titleFont.openFromFile("./assets/font/Cave-Story.ttf"))
  {
    std::cerr << "ERROR: no se encontro la fuente MenuScene.cpp" << std::endl;
  }

  titleText.emplace(titleFont, "Mario Bros RP", 100);
  titleText->setFillColor(sf::Color::White);
  // centra el texto
  titleText->setPosition({(576.0f - titleText->getLocalBounds().size.x) / 2.0f, 0.0f});

  std::stringstream ss;
  ss << "Puntaje Maximo: " << Global::highScore;
  scoreText.emplace(titleFont, ss.str(), 40);
  scoreText->setFillColor(sf::Color::White);
  scoreText->setPosition({(576.0f - scoreText->getLocalBounds().size.x) / 2.0f, 150.0f});

  pressStartText.emplace(titleFont, "Presione ENTER para comenzar", 40);
  pressStartText->setFillColor(sf::Color::White);
  pressStartText->setPosition({(576.0f - pressStartText->getLocalBounds().size.x) / 2.0f, 250.0f});
}

void MenuScene::update(float /*elapsed*/)
{
  if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Enter))
  {
    std::cout << "Presiono enter" << std::endl;
    Game::getInstance().switchScene(std::make_unique<PlayScene>());
  }
}

void MenuScene::draw(sf::RenderWindow &w)
{
  BaseScene::draw(w);
  if (titleText)
    w.draw(*titleText);
  if (scoreText)
    w.draw(*scoreText);
  if (pressStartText)
    w.draw(*pressStartText);
}
