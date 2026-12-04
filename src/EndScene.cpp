#include "../headers/include/EndScene.h"
#include "../headers/include/Game.h"
#include "../headers/include/Global.h"
#include "../headers/include/MenuScene.h"
#include "../headers/include/PlayScene.h"
#include "../headers/include/ResourceManager.h"
#include "../headers/include/SoundManager.h"
#include <memory>
#include <sstream>
#include <SFML/Window/Keyboard.hpp>

EndScene::EndScene()
{
  auto &rm = ResourceManager::getInstance();

  const sf::Texture &bgTex = rm.getTexture("./assets/swamp-game-tileset/2 Background/Background.png");
  bgSprite.emplace(bgTex);

  dimOverlay.setSize({576.0f, 324.0f});
  dimOverlay.setFillColor(sf::Color(0, 0, 0, 165));

  const sf::Font &titleFont = rm.getFont("./assets/font/Cave-Story.ttf");
  const sf::Font &pixelFont = rm.getFont("./assets/font/pixelated.ttf");

  titleText.emplace(titleFont, "GAME OVER", 110);
  titleText->setFillColor(sf::Color(235, 70, 65));
  titleText->setPosition({(576.0f - titleText->getLocalBounds().size.x) / 2.0f, 10.0f});

  std::stringstream ss;
  ss << "PUNTAJE MAXIMO: " << Global::highScore;
  scoreText.emplace(pixelFont, ss.str(), 22);
  scoreText->setFillColor(sf::Color(255, 225, 65));
  scoreText->setPosition({(576.0f - scoreText->getLocalBounds().size.x) / 2.0f, 155.0f});

  pressStartText.emplace(titleFont, "Presione ENTER para reintentar", 36);
  pressStartText->setFillColor(sf::Color::White);
  pressStartText->setPosition({(576.0f - pressStartText->getLocalBounds().size.x) / 2.0f, 215.0f});

  returnMenuText.emplace(titleFont, "Presione ESC para volver al menu", 32);
  returnMenuText->setFillColor(sf::Color(210, 220, 205));
  returnMenuText->setPosition({(576.0f - returnMenuText->getLocalBounds().size.x) / 2.0f, 262.0f});

  prevConfirm = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Enter);
  prevCancel = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape);
}

void EndScene::update(float /*elapsed*/)
{
  const bool confirmNow = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Enter);
  const bool cancelNow = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape);

  const bool confirmPressed = confirmNow && !prevConfirm;
  const bool cancelPressed = cancelNow && !prevCancel;

  prevConfirm = confirmNow;
  prevCancel = cancelNow;

  if (confirmPressed)
  {
    SoundManager::play(SoundId::MenuConfirm, 65.0f);
    Game::getInstance().switchScene(std::make_unique<PlayScene>());
  }
  else if (cancelPressed)
  {
    SoundManager::play(SoundId::MenuSelect, 55.0f, 0.85f);
    Game::getInstance().switchScene(std::make_unique<MenuScene>());
  }
}

void EndScene::draw(sf::RenderWindow &w)
{
  if (bgSprite)
    w.draw(*bgSprite);
  w.draw(dimOverlay);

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
