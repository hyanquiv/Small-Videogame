#include "../headers/include/CharacterSelectScene.h"
#include "../headers/include/Game.h"
#include "../headers/include/Global.h"
#include "../headers/include/MenuScene.h"
#include "../headers/include/PlayScene.h"
#include "../headers/include/ResourceManager.h"
#include "../headers/include/SoundManager.h"
#include <algorithm>
#include <iostream>
#include <memory>
#include <SFML/Window/Keyboard.hpp>

CharacterSelectScene::CharacterSelectScene()
{
  auto &rm = ResourceManager::getInstance();

  // Fondo del pantano con oscurecimiento suave
  const sf::Texture &bgTex = rm.getTexture("./assets/swamp-game-tileset/2 Background/Background.png");
  bgSprite.emplace(bgTex);

  dimOverlay.setSize({windowWidth, 324.0f});
  dimOverlay.setFillColor(sf::Color(0, 0, 0, 128));

  const sf::Font &pixelFont = rm.getFont("./assets/font/pixelated.ttf");

  // Titulo principal unificado en pixelated.ttf
  titleText.emplace(pixelFont, "ELIGE TU PERSONAJE", 28);
  titleText->setFillColor(sf::Color(255, 225, 65));
  titleText->setOutlineColor(sf::Color::Black);
  titleText->setOutlineThickness(1.5f);
  titleText->setPosition({(windowWidth - titleText->getLocalBounds().size.x) * 0.5f, 10.0f});

  // Indicador visual de regreso con ESC (back-sel.png)
  const sf::Texture &backTex = rm.getTexture("./assets/menu-tiles/back-sel.png");
  backButtonSprite.emplace(backTex);
  backButtonSprite->setScale({0.42f, 0.42f});
  backButtonSprite->setPosition({10.0f, 8.0f});

  backKeyText.emplace(pixelFont, "ESC", 14);
  backKeyText->setFillColor(sf::Color(235, 240, 225));
  backKeyText->setOutlineColor(sf::Color::Black);
  backKeyText->setOutlineThickness(1.0f);
  backKeyText->setPosition({28.0f, 38.0f});

  // Tarjetas lado a lado de los 3 personajes
  const auto &allTypes = getAllCharacterTypes();
  constexpr float cardWidth = 156.0f;
  constexpr float cardHeight = 120.0f;
  constexpr float cardTop = 58.0f;
  constexpr std::array<float, 3> cardXs = {28.0f, 210.0f, 392.0f};

  selectedIndex = static_cast<int>(Global::selectedCharacter);
  if (selectedIndex < 0 || selectedIndex >= static_cast<int>(slots.size()))
    selectedIndex = 0;

  for (std::size_t i = 0; i < slots.size(); ++i)
  {
    CharacterSlot &slot = slots[i];
    slot.type = allTypes[i];
    slot.config = &getCharacterConfig(slot.type);
    slot.idleTexture = &rm.getTexture(slot.config->idlePath);
    slot.attackTexture = &rm.getTexture(slot.config->attack1Path);

    slot.card.setSize({cardWidth, cardHeight});
    slot.card.setPosition({cardXs[i], cardTop});

    slot.sprite.emplace(*slot.idleTexture);
    slot.anim.setAnim(slot.idleTexture, slot.config->idleFrames, 0.12f);
    slot.anim.updateAnim(0.0f, true);
    slot.sprite->setTextureRect(slot.anim.uvRect);
    // Centra horizontalmente el torso (x ~ 15 en frame 48x48) y alinea los pies en y = 47
    slot.sprite->setOrigin({15.0f, 47.0f});
    slot.sprite->setPosition({cardXs[i] + cardWidth * 0.5f, cardTop + 94.0f});

    slot.nameLabel.emplace(pixelFont, slot.config->name, 16);
    slot.nameLabel->setOutlineColor(sf::Color::Black);
    slot.nameLabel->setOutlineThickness(1.0f);
    slot.nameLabel->setPosition(
        {cardXs[i] + (cardWidth - slot.nameLabel->getLocalBounds().size.x) * 0.5f, cardTop + 95.0f});
  }

  // Panel inferior de estadisticas
  statsPanel.setSize({520.0f, 108.0f});
  statsPanel.setPosition({28.0f, 184.0f});
  statsPanel.setFillColor(sf::Color(18, 28, 20, 234));
  statsPanel.setOutlineThickness(2.0f);
  statsPanel.setOutlineColor(sf::Color(160, 195, 95));

  selectedNameText.emplace(pixelFont, "", 24);
  selectedNameText->setFillColor(sf::Color(255, 225, 65));
  selectedNameText->setOutlineColor(sf::Color::Black);
  selectedNameText->setOutlineThickness(1.0f);
  selectedNameText->setPosition({44.0f, 191.0f});

  selectedRoleText.emplace(pixelFont, "", 17);
  selectedRoleText->setFillColor(sf::Color(235, 245, 230));
  selectedRoleText->setOutlineColor(sf::Color::Black);
  selectedRoleText->setOutlineThickness(1.0f);
  selectedRoleText->setPosition({44.0f, 227.0f});

  selectedTraitText.emplace(pixelFont, "", 15);
  selectedTraitText->setFillColor(sf::Color(185, 215, 175));
  selectedTraitText->setPosition({44.0f, 256.0f});

  lifeLabelText.emplace(pixelFont, "VIDA", 16);
  lifeLabelText->setFillColor(sf::Color::White);
  lifeLabelText->setPosition({296.0f, 198.0f});

  speedLabelText.emplace(pixelFont, "VELOCIDAD", 16);
  speedLabelText->setFillColor(sf::Color::White);
  speedLabelText->setPosition({296.0f, 228.0f});

  powerLabelText.emplace(pixelFont, "FUERZA", 16);
  powerLabelText->setFillColor(sf::Color::White);
  powerLabelText->setPosition({296.0f, 258.0f});

  controlsHintText.emplace(pixelFont, "A/D o Flechas: Elegir  |  ENTER/ESPACIO: Jugar  |  ESC: Volver", 15);
  controlsHintText->setFillColor(sf::Color(225, 235, 220));
  controlsHintText->setOutlineColor(sf::Color::Black);
  controlsHintText->setOutlineThickness(1.0f);
  controlsHintText->setPosition({(windowWidth - controlsHintText->getLocalBounds().size.x) * 0.5f, 299.0f});

  applySelectionStyles(true);

  // Musica continua del menu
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

  // Inicializa flanco previo para no arrastrar pulsaciones desde MenuScene
  prevLeft = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left) ||
             sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A);
  prevRight = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right) ||
              sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D);
  prevConfirm = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Enter) ||
                sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space);
  prevCancel = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape);
}

CharacterSelectScene::~CharacterSelectScene()
{
  bgm.stop();
}

void CharacterSelectScene::triggerAttackPreview(CharacterSlot &slot)
{
  slot.previewingAttack = true;
  slot.sprite->setTexture(*slot.attackTexture);
  slot.anim.setAnim(slot.attackTexture, slot.config->attack1Frames, 0.075f);
  slot.anim.reset();
  slot.anim.updateAnim(0.0f, true, true, false);
  slot.sprite->setTextureRect(slot.anim.uvRect);
}

void CharacterSelectScene::applySelectionStyles(bool triggerAttackOnSelected)
{
  for (std::size_t i = 0; i < slots.size(); ++i)
  {
    CharacterSlot &slot = slots[i];
    const bool isSelected = (static_cast<int>(i) == selectedIndex);

    if (isSelected)
    {
      slot.card.setFillColor(sf::Color(28, 48, 32, 238));
      slot.card.setOutlineThickness(2.5f);
      slot.card.setOutlineColor(sf::Color(255, 225, 65));
      slot.sprite->setScale({2.1f, 2.1f});
      slot.sprite->setColor(sf::Color::White);
      if (slot.nameLabel)
        slot.nameLabel->setFillColor(sf::Color(255, 225, 65));

      if (triggerAttackOnSelected)
        triggerAttackPreview(slot);
    }
    else
    {
      slot.card.setFillColor(sf::Color(16, 22, 18, 200));
      slot.card.setOutlineThickness(1.5f);
      slot.card.setOutlineColor(sf::Color(85, 110, 75));
      slot.sprite->setScale({1.6f, 1.6f});
      slot.sprite->setColor(sf::Color(165, 170, 180));
      if (slot.nameLabel)
        slot.nameLabel->setFillColor(sf::Color(185, 195, 180));

      if (slot.previewingAttack)
      {
        slot.previewingAttack = false;
        slot.sprite->setTexture(*slot.idleTexture);
        slot.anim.setAnim(slot.idleTexture, slot.config->idleFrames, 0.12f);
        slot.anim.reset();
      }
    }
  }

  const CharacterConfig &cfg = *slots[static_cast<std::size_t>(selectedIndex)].config;
  if (selectedNameText)
    selectedNameText->setString(cfg.name);
  if (selectedRoleText)
    selectedRoleText->setString(cfg.role);
  if (selectedTraitText)
    selectedTraitText->setString(cfg.traitSummary);
}

void CharacterSelectScene::update(float elapsed)
{
  // Actualiza animaciones en vivo de los 3 personajes
  for (auto &slot : slots)
  {
    if (slot.previewingAttack)
    {
      slot.anim.updateAnim(elapsed, true, true, false);
      if (slot.anim.isFinished())
      {
        slot.previewingAttack = false;
        slot.sprite->setTexture(*slot.idleTexture);
        slot.anim.setAnim(slot.idleTexture, slot.config->idleFrames, 0.12f);
        slot.anim.reset();
        slot.anim.updateAnim(0.0f, true, true, true);
      }
    }
    else
    {
      slot.anim.updateAnim(elapsed, true, true, true);
    }
    slot.sprite->setTextureRect(slot.anim.uvRect);
  }

  const bool leftNow = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left) ||
                       sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A);
  const bool rightNow = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right) ||
                        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D);
  const bool confirmNow = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Enter) ||
                          sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space);
  const bool cancelNow = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape);

  const bool leftPressed = leftNow && !prevLeft;
  const bool rightPressed = rightNow && !prevRight;
  const bool confirmPressed = confirmNow && !prevConfirm;
  const bool cancelPressed = cancelNow && !prevCancel;

  prevLeft = leftNow;
  prevRight = rightNow;
  prevConfirm = confirmNow;
  prevCancel = cancelNow;

  if (leftPressed)
  {
    selectedIndex = (selectedIndex + 2) % 3;
    applySelectionStyles(true);
    SoundManager::play(SoundId::MenuSelect, 55.0f);
  }
  else if (rightPressed)
  {
    selectedIndex = (selectedIndex + 1) % 3;
    applySelectionStyles(true);
    SoundManager::play(SoundId::MenuSelect, 55.0f);
  }

  if (confirmPressed)
  {
    SoundManager::play(SoundId::MenuConfirm, 65.0f);
    Global::selectedCharacter = slots[static_cast<std::size_t>(selectedIndex)].type;
    Game::getInstance().switchScene(std::make_unique<PlayScene>());
  }
  else if (cancelPressed)
  {
    SoundManager::play(SoundId::MenuSelect, 55.0f, 0.85f);
    Game::getInstance().switchScene(std::make_unique<MenuScene>());
  }
}

void CharacterSelectScene::drawStatBar(sf::RenderWindow &window,
                                       const sf::Vector2f &pos,
                                       int rating,
                                       const sf::Color &fillColor) const
{
  constexpr int maxSegments = 5;
  constexpr float segWidth = 22.0f;
  constexpr float segHeight = 12.0f;
  constexpr float segGap = 4.0f;
  const int clamped = std::clamp(rating, 0, maxSegments);

  sf::RectangleShape seg({segWidth, segHeight});
  seg.setOutlineThickness(1.0f);
  seg.setOutlineColor(sf::Color(20, 18, 22));

  for (int i = 0; i < maxSegments; ++i)
  {
    seg.setPosition({pos.x + static_cast<float>(i) * (segWidth + segGap), pos.y});
    seg.setFillColor(i < clamped ? fillColor : sf::Color(44, 48, 46, 210));
    window.draw(seg);
  }
}

void CharacterSelectScene::draw(sf::RenderWindow &w)
{
  if (bgSprite)
    w.draw(*bgSprite);
  w.draw(dimOverlay);

  BaseScene::draw(w);

  if (backButtonSprite)
    w.draw(*backButtonSprite);
  if (backKeyText)
    w.draw(*backKeyText);
  if (titleText)
    w.draw(*titleText);

  for (const auto &slot : slots)
  {
    w.draw(slot.card);
    if (slot.sprite)
      w.draw(*slot.sprite);
    if (slot.nameLabel)
      w.draw(*slot.nameLabel);
  }

  w.draw(statsPanel);
  if (selectedNameText)
    w.draw(*selectedNameText);
  if (selectedRoleText)
    w.draw(*selectedRoleText);
  if (selectedTraitText)
    w.draw(*selectedTraitText);
  if (lifeLabelText)
    w.draw(*lifeLabelText);
  if (speedLabelText)
    w.draw(*speedLabelText);
  if (powerLabelText)
    w.draw(*powerLabelText);

  const CharacterConfig &cfg = *slots[static_cast<std::size_t>(selectedIndex)].config;
  drawStatBar(w, {404.0f, 201.0f}, cfg.lifeRating, sf::Color(220, 42, 58));
  drawStatBar(w, {404.0f, 231.0f}, cfg.speedRating, sf::Color(65, 205, 135));
  drawStatBar(w, {404.0f, 261.0f}, cfg.powerRating, sf::Color(245, 165, 45));

  if (controlsHintText)
    w.draw(*controlsHintText);
}
