#include "../headers/include/EndScene.h"
#include "../headers/include/CharacterData.h"
#include "../headers/include/Game.h"
#include "../headers/include/Global.h"
#include "../headers/include/MenuScene.h"
#include "../headers/include/PlayScene.h"
#include "../headers/include/ResourceManager.h"
#include "../headers/include/SoundManager.h"
#include <cmath>
#include <memory>
#include <sstream>
#include <SFML/Window/Keyboard.hpp>

EndScene::EndScene(bool isVictory, int achievedScore, bool beatRecord)
    : victory(isVictory),
      isNewRecord(beatRecord),
      finalScore(achievedScore)
{
  auto &rm = ResourceManager::getInstance();

  const sf::Texture &bgTex = rm.getTexture("./assets/swamp-game-tileset/2 Background/Background.png");
  bgSprite.emplace(bgTex);

  dimOverlay.setSize({576.0f, 324.0f});
  dimOverlay.setFillColor(victory ? sf::Color(8, 22, 12, 165) : sf::Color(10, 6, 8, 175));

  const sf::Font &pixelFont = rm.getFont("./assets/font/pixelated.ttf");
  const CharacterConfig &heroCfg = getCharacterConfig(Global::selectedCharacter);

  // Sprite animado del personaje activo en la pantalla de victoria
  if (victory)
  {
    const sf::Texture &heroTex = rm.getTexture(heroCfg.idlePath);
    heroSprite.emplace(heroTex);
    heroAnim.setAnim(&heroTex, heroCfg.idleFrames, 0.13f);
    heroAnim.updateAnim(0.0f, true, true, true);
    heroSprite->setTextureRect(heroAnim.uvRect);
    heroSprite->setOrigin({15.0f, 47.0f});
    heroSprite->setScale({2.0f, 2.0f});
    heroSprite->setPosition({92.0f, 206.0f});
    SoundManager::play(SoundId::Heal, 82.0f, 1.15f);
  }

  titleText.emplace(pixelFont, victory ? "VICTORIA!" : "GAME OVER", 58);
  titleText->setFillColor(victory ? sf::Color(255, 225, 65) : sf::Color(235, 70, 65));
  titleText->setOutlineColor(sf::Color::Black);
  titleText->setOutlineThickness(2.0f);
  titleText->setPosition({std::floor((576.0f - titleText->getLocalBounds().size.x) * 0.5f), 20.0f});

  const std::string subMsg = victory
      ? (std::string(heroCfg.name) + " HA ESCAPADO DEL PANTANO!")
      : (std::string("CAIDO EN EL PANTANO - ") + heroCfg.name);
  subtitleText.emplace(pixelFont, subMsg, 18);
  subtitleText->setFillColor(victory ? sf::Color(145, 248, 158) : sf::Color(220, 170, 165));
  subtitleText->setOutlineColor(sf::Color::Black);
  subtitleText->setOutlineThickness(1.5f);
  subtitleText->setPosition({std::floor((576.0f - subtitleText->getLocalBounds().size.x) * 0.5f), 92.0f});

  std::stringstream runSs;
  runSs << "PUNTAJE FINAL: " << finalScore;
  runScoreText.emplace(pixelFont, runSs.str(), 23);
  runScoreText->setFillColor(sf::Color::White);
  runScoreText->setOutlineColor(sf::Color::Black);
  runScoreText->setOutlineThickness(1.5f);
  runScoreText->setPosition({std::floor((576.0f - runScoreText->getLocalBounds().size.x) * 0.5f), 132.0f});

  std::stringstream recSs;
  recSs << "RECORD (" << heroCfg.name << "): " << Global::getSelectedCharacterHighScore();
  recordScoreText.emplace(pixelFont, recSs.str(), 22);
  recordScoreText->setFillColor(sf::Color(255, 225, 65));
  recordScoreText->setOutlineColor(sf::Color::Black);
  recordScoreText->setOutlineThickness(1.5f);
  recordScoreText->setPosition({std::floor((576.0f - recordScoreText->getLocalBounds().size.x) * 0.5f), 166.0f});

  if (isNewRecord)
  {
    newRecordBadgeText.emplace(pixelFont, "*** NUEVO RECORD PERSONAL! ***", 17);
    newRecordBadgeText->setFillColor(sf::Color(135, 255, 145));
    newRecordBadgeText->setOutlineColor(sf::Color::Black);
    newRecordBadgeText->setOutlineThickness(1.5f);
    newRecordBadgeText->setPosition(
        {std::floor((576.0f - newRecordBadgeText->getLocalBounds().size.x) * 0.5f), 202.0f});
  }

  pressStartText.emplace(
      pixelFont,
      victory ? "Presione ENTER para jugar de nuevo" : "Presione ENTER para reintentar",
      20);
  pressStartText->setFillColor(sf::Color::White);
  pressStartText->setOutlineColor(sf::Color::Black);
  pressStartText->setOutlineThickness(1.5f);
  pressStartText->setPosition({std::floor((576.0f - pressStartText->getLocalBounds().size.x) * 0.5f), 236.0f});

  returnMenuText.emplace(pixelFont, "Presione ESC para volver al menu", 19);
  returnMenuText->setFillColor(sf::Color(215, 228, 210));
  returnMenuText->setOutlineColor(sf::Color::Black);
  returnMenuText->setOutlineThickness(1.5f);
  returnMenuText->setPosition({std::floor((576.0f - returnMenuText->getLocalBounds().size.x) * 0.5f), 274.0f});

  prevConfirm = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Enter);
  prevCancel = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape);
}

void EndScene::update(float elapsed)
{
  if (heroSprite)
  {
    heroAnim.updateAnim(elapsed, true, true, true);
    heroSprite->setTextureRect(heroAnim.uvRect);
  }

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

  // Marco central sutil estilo pantano para enmarcar los puntajes
  sf::RectangleShape panel({476.0f, 108.0f});
  panel.setPosition({50.0f, 122.0f});
  panel.setFillColor(sf::Color(16, 26, 20, 215));
  panel.setOutlineThickness(2.0f);
  panel.setOutlineColor(victory ? sf::Color(220, 205, 80) : sf::Color(165, 78, 72));
  w.draw(panel);

  if (heroSprite)
    w.draw(*heroSprite);

  if (titleText)
    w.draw(*titleText);
  if (subtitleText)
    w.draw(*subtitleText);
  if (runScoreText)
    w.draw(*runScoreText);
  if (recordScoreText)
    w.draw(*recordScoreText);
  if (newRecordBadgeText)
    w.draw(*newRecordBadgeText);
  if (pressStartText)
    w.draw(*pressStartText);
  if (returnMenuText)
    w.draw(*returnMenuText);
}
