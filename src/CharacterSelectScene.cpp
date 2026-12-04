#include "../headers/include/CharacterSelectScene.h"
#include "../headers/include/Game.h"
#include "../headers/include/Global.h"
#include "../headers/include/MenuScene.h"
#include "../headers/include/PlayScene.h"
#include "../headers/include/ResourceManager.h"
#include "../headers/include/SoundManager.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include <SFML/Window/Keyboard.hpp>

CharacterSelectScene::CharacterSelectScene()
{
  auto &rm = ResourceManager::getInstance();

  // Fondo del pantano con oscurecimiento suave
  const sf::Texture &bgTex = rm.getTexture("./assets/swamp-game-tileset/2 Background/Background.png");
  bgSprite.emplace(bgTex);

  dimOverlay.setSize({windowWidth, 324.0f});
  dimOverlay.setFillColor(sf::Color(0, 0, 0, 128));

  pixelFontRef = &rm.getFont("./assets/font/pixelated.ttf");
  const sf::Font &pixelFont = *pixelFontRef;

  // Titulo principal unificado en pixelated.ttf
  titleText.emplace(pixelFont, "ELIGE TU PERSONAJE", 28);
  titleText->setFillColor(sf::Color(255, 225, 65));
  titleText->setOutlineColor(sf::Color::Black);
  titleText->setOutlineThickness(1.5f);
  titleText->setPosition({std::floor((windowWidth - titleText->getLocalBounds().size.x) * 0.5f + 22.0f), 10.0f});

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
    slot.sprite->setOrigin({15.0f, 47.0f});
    slot.sprite->setPosition({cardXs[i] + cardWidth * 0.5f, cardTop + 94.0f});

    slot.nameLabel.emplace(pixelFont, slot.config->name, 16);
    slot.nameLabel->setOutlineColor(sf::Color::Black);
    slot.nameLabel->setOutlineThickness(1.0f);
    slot.nameLabel->setPosition(
        {std::floor(cardXs[i] + (cardWidth - slot.nameLabel->getLocalBounds().size.x) * 0.5f), cardTop + 95.0f});
  }

  // Panel inferior de estadisticas
  statsPanel.setSize({520.0f, 108.0f});
  statsPanel.setPosition({28.0f, 184.0f});
  statsPanel.setFillColor(sf::Color(18, 28, 20, 234));
  statsPanel.setOutlineThickness(2.0f);
  statsPanel.setOutlineColor(sf::Color(160, 195, 95));

  selectedNameText.emplace(pixelFont, "", 22);
  selectedNameText->setFillColor(sf::Color(255, 225, 65));
  selectedNameText->setOutlineColor(sf::Color::Black);
  selectedNameText->setOutlineThickness(1.0f);
  selectedNameText->setPosition({42.0f, 189.0f});

  selectedRoleText.emplace(pixelFont, "", 16);
  selectedRoleText->setFillColor(sf::Color(235, 245, 230));
  selectedRoleText->setOutlineColor(sf::Color::Black);
  selectedRoleText->setOutlineThickness(1.0f);
  selectedRoleText->setPosition({42.0f, 218.0f});

  selectedTraitText.emplace(pixelFont, "", 14);
  selectedTraitText->setFillColor(sf::Color(185, 215, 175));
  selectedTraitText->setPosition({42.0f, 243.0f});

  selectedRecordText.emplace(pixelFont, "", 15);
  selectedRecordText->setFillColor(sf::Color(145, 245, 155));
  selectedRecordText->setOutlineColor(sf::Color::Black);
  selectedRecordText->setOutlineThickness(1.0f);
  selectedRecordText->setPosition({42.0f, 266.0f});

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
  controlsHintText->setPosition({std::floor((windowWidth - controlsHintText->getLocalBounds().size.x) * 0.5f), 299.0f});

  applySelectionStyles(true);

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

  const CharacterSlot &sel = slots[static_cast<std::size_t>(selectedIndex)];
  const CharacterConfig &cfg = *sel.config;
  if (selectedNameText)
    selectedNameText->setString(cfg.name);
  if (selectedRoleText)
    selectedRoleText->setString(cfg.role);
  if (selectedTraitText)
    selectedTraitText->setString(cfg.traitSummary);
  if (selectedRecordText)
  {
    const int best = Global::getHighScore(sel.type);
    selectedRecordText->setString(
        best > 0 ? ("RECORD: " + std::to_string(best) + " PTS") : "RECORD: ---");
  }
}

void CharacterSelectScene::update(float elapsed)
{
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

void CharacterSelectScene::drawBackBadge(sf::RenderWindow &window) const
{
  constexpr float x = 14.0f;
  constexpr float y = 14.0f;
  constexpr float w = 104.0f;
  constexpr float h = 24.0f;

  sf::RectangleShape outer({w + 4.0f, h + 4.0f});
  outer.setPosition({x - 2.0f, y - 2.0f});
  outer.setFillColor(sf::Color(12, 10, 14, 245));
  window.draw(outer);

  sf::RectangleShape border({w, h});
  border.setPosition({x, y});
  border.setFillColor(sf::Color(140, 174, 82));
  window.draw(border);

  sf::RectangleShape bg({w - 4.0f, h - 4.0f});
  bg.setPosition({x + 2.0f, y + 2.0f});
  bg.setFillColor(sf::Color(24, 40, 30, 240));
  window.draw(bg);

  if (pixelFontRef != nullptr)
  {
    sf::Text txt(*pixelFontRef, "< ESC VOLVER", 14);
    txt.setFillColor(sf::Color(245, 232, 115));
    txt.setOutlineColor(sf::Color::Black);
    txt.setOutlineThickness(1.0f);
    const sf::FloatRect tb = txt.getLocalBounds();
    txt.setPosition({
        std::floor(x + (w - tb.size.x) * 0.5f - tb.position.x),
        std::floor(y + (h - tb.size.y) * 0.5f - tb.position.y - 1.0f)});
    window.draw(txt);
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

  drawBackBadge(w);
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
  if (selectedRecordText)
    w.draw(*selectedRecordText);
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
