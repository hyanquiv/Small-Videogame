#include "../headers/include/MenuScene.h"
#include "../headers/include/CharacterSelectScene.h"
#include "../headers/include/Game.h"
#include "../headers/include/Global.h"
#include "../headers/include/ResourceManager.h"
#include "../headers/include/SoundManager.h"
#include <iostream>
#include <memory>
#include <string>
#include <SFML/Window/Keyboard.hpp>

MenuScene::MenuScene()
{
  auto &rm = ResourceManager::getInstance();

  // Fondo con leve oscurecimiento para resaltar el logo y botones
  const sf::Texture &bgTex = rm.getTexture("./assets/swamp-game-tileset/2 Background/Background.png");
  bgSprite.emplace(bgTex);

  dimOverlay.setSize({576.0f, 324.0f});
  dimOverlay.setFillColor(sf::Color(0, 0, 0, 115));

  // Logo Swamp Escape (250x125)
  const sf::Texture &logoTex = rm.getTexture("./assets/menu-tiles/swampescape-logo.png");
  logoSprite.emplace(logoTex);
  constexpr float logoScale = 0.84f;
  logoSprite->setScale({logoScale, logoScale});
  const float logoWidth = logoSprite->getGlobalBounds().size.x;
  logoSprite->setPosition({(576.0f - logoWidth) / 2.0f, 6.0f});

  // Botones del menu principal (160x80)
  selectedTextures = {
      &rm.getTexture("./assets/menu-tiles/play-sel.png"),
      &rm.getTexture("./assets/menu-tiles/records-sel.png"),
      &rm.getTexture("./assets/menu-tiles/exit-sel.png")};
  unselectedTextures = {
      &rm.getTexture("./assets/menu-tiles/play-unsel.png"),
      &rm.getTexture("./assets/menu-tiles/records-unsel.png"),
      &rm.getTexture("./assets/menu-tiles/exit-unsel.png")};

  constexpr float buttonScale = 0.62f;
  constexpr std::array<float, 3> buttonYs = {120.0f, 176.0f, 232.0f};
  for (std::size_t i = 0; i < buttonSprites.size(); ++i)
  {
    buttonSprites[i].emplace(*unselectedTextures[i]);
    buttonSprites[i]->setScale({buttonScale, buttonScale});
    const float bw = buttonSprites[i]->getGlobalBounds().size.x;
    buttonSprites[i]->setPosition({(576.0f - bw) / 2.0f, buttonYs[i]});
  }
  refreshButtonTextures();

  // Fuentes compartidas
  const sf::Font &caveFont = rm.getFont("./assets/font/Cave-Story.ttf");
  const sf::Font &pixelFont = rm.getFont("./assets/font/pixelated.ttf");

  navHintText.emplace(pixelFont, "W/S o Flechas: Navegar  |  ENTER: Seleccionar", 13);
  navHintText->setFillColor(sf::Color(225, 235, 220));
  navHintText->setPosition({(576.0f - navHintText->getLocalBounds().size.x) / 2.0f, 296.0f});

  // Overlay de Records
  recordsPanel.setSize({380.0f, 192.0f});
  recordsPanel.setPosition({(576.0f - 380.0f) / 2.0f, 118.0f});
  recordsPanel.setFillColor(sf::Color(18, 28, 20, 230));
  recordsPanel.setOutlineThickness(2.0f);
  recordsPanel.setOutlineColor(sf::Color(160, 195, 95));

  recordsTitleText.emplace(caveFont, "RECORDS", 44);
  recordsTitleText->setFillColor(sf::Color(255, 225, 65));
  recordsTitleText->setPosition({(576.0f - recordsTitleText->getLocalBounds().size.x) / 2.0f, 122.0f});

  recordsScoreText.emplace(pixelFont, "", 18);
  recordsScoreText->setFillColor(sf::Color::White);
  refreshRecordsText();

  const sf::Texture &backTex = rm.getTexture("./assets/menu-tiles/back-sel.png");
  backButtonSprite.emplace(backTex);
  constexpr float backScale = 0.60f;
  backButtonSprite->setScale({backScale, backScale});
  const float backWidth = backButtonSprite->getGlobalBounds().size.x;
  backButtonSprite->setPosition({(576.0f - backWidth) / 2.0f, 222.0f});

  recordsHintText.emplace(pixelFont, "Presione ENTER o ESC para volver", 13);
  recordsHintText->setFillColor(sf::Color(210, 220, 205));
  recordsHintText->setPosition({(576.0f - recordsHintText->getLocalBounds().size.x) / 2.0f, 282.0f});

  // Musica de menu
  if (!bgm.openFromFile("./assets/music/MenuBGM.wav"))
  {
    std::cerr << "ERROR: no se pudo abrir ./assets/music/MenuBGM.wav" << std::endl;
  }
  else
  {
    bgm.setLooping(true);
    bgm.setVolume(Global::getEffectiveVolume());
    bgm.play();
  }

  // Inicializa estado previo de teclas para evitar pulsaciones arrastradas entre escenas
  prevUp = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up) ||
           sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W);
  prevDown = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down) ||
             sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S);
  prevConfirm = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Enter);
  prevCancel = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape);
}

MenuScene::~MenuScene()
{
  bgm.stop();
}

void MenuScene::refreshButtonTextures()
{
  for (std::size_t i = 0; i < buttonSprites.size(); ++i)
  {
    const bool isSelected = (static_cast<int>(i) == selectedIndex);
    buttonSprites[i]->setTexture(isSelected ? *selectedTextures[i] : *unselectedTextures[i], true);
  }
}

void MenuScene::refreshRecordsText()
{
  if (!recordsScoreText)
    return;
  recordsScoreText->setString("PUNTAJE MAXIMO: " + std::to_string(Global::highScore));
  recordsScoreText->setPosition({(576.0f - recordsScoreText->getLocalBounds().size.x) / 2.0f, 182.0f});
}

void MenuScene::update(float /*elapsed*/)
{
  const bool upNow = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up) ||
                     sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W);
  const bool downNow = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down) ||
                       sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S);
  const bool confirmNow = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Enter);
  const bool cancelNow = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape);

  const bool upPressed = upNow && !prevUp;
  const bool downPressed = downNow && !prevDown;
  const bool confirmPressed = confirmNow && !prevConfirm;
  const bool cancelPressed = cancelNow && !prevCancel;

  prevUp = upNow;
  prevDown = downNow;
  prevConfirm = confirmNow;
  prevCancel = cancelNow;

  if (state == MenuState::Records)
  {
    if (confirmPressed)
    {
      SoundManager::play(SoundId::MenuConfirm, 62.0f);
      state = MenuState::Main;
    }
    else if (cancelPressed)
    {
      SoundManager::play(SoundId::MenuSelect, 55.0f, 0.85f);
      state = MenuState::Main;
    }
    return;
  }

  if (upPressed)
  {
    selectedIndex = (selectedIndex + 2) % 3;
    refreshButtonTextures();
    SoundManager::play(SoundId::MenuSelect, 55.0f);
  }
  else if (downPressed)
  {
    selectedIndex = (selectedIndex + 1) % 3;
    refreshButtonTextures();
    SoundManager::play(SoundId::MenuSelect, 55.0f);
  }

  if (confirmPressed)
  {
    SoundManager::play(SoundId::MenuConfirm, 64.0f);
    if (selectedIndex == 0)
    {
      Game::getInstance().switchScene(std::make_unique<CharacterSelectScene>());
    }
    else if (selectedIndex == 1)
    {
      refreshRecordsText();
      state = MenuState::Records;
    }
    else if (selectedIndex == 2)
    {
      Game::getInstance().quit();
    }
  }
}

void MenuScene::draw(sf::RenderWindow &w)
{
  if (bgSprite)
    w.draw(*bgSprite);
  w.draw(dimOverlay);

  BaseScene::draw(w);

  if (logoSprite)
    w.draw(*logoSprite);

  if (state == MenuState::Main)
  {
    for (const auto &btn : buttonSprites)
    {
      if (btn)
        w.draw(*btn);
    }
    if (navHintText)
      w.draw(*navHintText);
  }
  else
  {
    w.draw(recordsPanel);
    if (recordsTitleText)
      w.draw(*recordsTitleText);
    if (recordsScoreText)
      w.draw(*recordsScoreText);
    if (backButtonSprite)
      w.draw(*backButtonSprite);
    if (recordsHintText)
      w.draw(*recordsHintText);
  }
}
