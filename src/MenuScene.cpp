#include "../headers/include/MenuScene.h"
#include "../headers/include/CharacterSelectScene.h"
#include "../headers/include/Game.h"
#include "../headers/include/Global.h"
#include "../headers/include/ResourceManager.h"
#include "../headers/include/SoundManager.h"
#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include <SFML/Window/Keyboard.hpp>

MenuScene::MenuScene()
{
  auto &rm = ResourceManager::getInstance();

  // Fondo con leve oscurecimiento para resaltar el logo ampliado y los botones
  const sf::Texture &bgTex = rm.getTexture("./assets/swamp-game-tileset/2 Background/Background.png");
  bgSprite.emplace(bgTex);

  dimOverlay.setSize({windowWidth, windowHeight});
  dimOverlay.setFillColor(sf::Color(0, 0, 0, 115));

  // Logo Swamp Escape ampliado (250x125; caja opaca [18..192] x [6..103], centro visual {105, 54.5})
  const sf::Texture &logoTex = rm.getTexture("./assets/menu-tiles/swampescape-logo.png");
  logoSprite.emplace(logoTex);
  logoSprite->setOrigin({105.0f, 54.5f});
  constexpr float logoScale = 1.35f;
  logoSprite->setScale({logoScale, logoScale});
  logoSprite->setPosition({288.0f, 68.0f});

  // Los 4 botones del menu principal (160x80; tabla opaca [3..154] x [8..70], centro {78.5, 39})
  selectedTextures = {
      &rm.getTexture("./assets/menu-tiles/play-sel.png"),
      &rm.getTexture("./assets/menu-tiles/records-sel.png"),
      &rm.getTexture("./assets/menu-tiles/controls-sel.png"),
      &rm.getTexture("./assets/menu-tiles/exit-sel.png")};
  unselectedTextures = {
      &rm.getTexture("./assets/menu-tiles/play-unsel.png"),
      &rm.getTexture("./assets/menu-tiles/records-unsel.png"),
      &rm.getTexture("./assets/menu-tiles/controls-unsel.png"),
      &rm.getTexture("./assets/menu-tiles/exit-unsel.png")};

  constexpr float buttonScale = 0.52f;
  constexpr std::array<float, mainOptionCount> buttonCenterYs = {158.0f, 195.0f, 232.0f, 269.0f};
  for (std::size_t i = 0; i < buttonSprites.size(); ++i)
  {
    buttonSprites[i].emplace(*unselectedTextures[i]);
    buttonSprites[i]->setOrigin({78.5f, 39.0f});
    buttonSprites[i]->setScale({buttonScale, buttonScale});
    buttonSprites[i]->setPosition({288.0f, buttonCenterYs[i]});
  }
  refreshButtonTextures();

  // Fuente unificada pixelated.ttf con setSmooth(false) desde ResourceManager
  pixelFontRef = &rm.getFont("./assets/font/pixelated.ttf");

  navHintText.emplace(*pixelFontRef, "W/S o Flechas: Navegar  |  ENTER: Seleccionar", 16);
  navHintText->setFillColor(sf::Color(225, 238, 220));
  navHintText->setOutlineColor(sf::Color::Black);
  navHintText->setOutlineThickness(1.0f);
  navHintText->setPosition({std::floor((windowWidth - navHintText->getLocalBounds().size.x) * 0.5f), 296.0f});

  // Overlay de Records debajo del logo ampliado
  recordsPanel.setSize({416.0f, 168.0f});
  recordsPanel.setPosition({(windowWidth - 416.0f) * 0.5f, 142.0f});
  recordsPanel.setFillColor(sf::Color(18, 28, 20, 236));
  recordsPanel.setOutlineThickness(2.0f);
  recordsPanel.setOutlineColor(sf::Color(165, 200, 95));

  recordsTitleText.emplace(*pixelFontRef, "RECORDS", 32);
  recordsTitleText->setFillColor(sf::Color(255, 225, 65));
  recordsTitleText->setOutlineColor(sf::Color::Black);
  recordsTitleText->setOutlineThickness(1.5f);
  recordsTitleText->setPosition({std::floor((windowWidth - recordsTitleText->getLocalBounds().size.x) * 0.5f), 148.0f});

  recordsScoreText.emplace(*pixelFontRef, "", 24);
  recordsScoreText->setFillColor(sf::Color::White);
  recordsScoreText->setOutlineColor(sf::Color::Black);
  recordsScoreText->setOutlineThickness(1.0f);
  refreshRecordsText();

  const sf::Texture &backTex = rm.getTexture("./assets/menu-tiles/back-sel.png");
  backButtonSprite.emplace(backTex);
  backButtonSprite->setOrigin({78.5f, 39.0f});
  backButtonSprite->setScale({0.56f, 0.56f});
  backButtonSprite->setPosition({288.0f, 252.0f});

  recordsHintText.emplace(*pixelFontRef, "Presione ENTER o ESC para volver", 16);
  recordsHintText->setFillColor(sf::Color(215, 228, 210));
  recordsHintText->setOutlineColor(sf::Color::Black);
  recordsHintText->setOutlineThickness(1.0f);
  recordsHintText->setPosition({std::floor((windowWidth - recordsHintText->getLocalBounds().size.x) * 0.5f), 280.0f});

  // Boton de regreso para el panel de Controles
  controlsBackSprite.emplace(backTex);
  controlsBackSprite->setOrigin({78.5f, 39.0f});
  controlsBackSprite->setScale({0.52f, 0.52f});
  controlsBackSprite->setPosition({288.0f, 267.0f});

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
  prevBackspace = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Backspace);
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
  recordsScoreText->setPosition({std::floor((windowWidth - recordsScoreText->getLocalBounds().size.x) * 0.5f), 192.0f});
}

void MenuScene::update(float /*elapsed*/)
{
  const bool upNow = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up) ||
                     sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W);
  const bool downNow = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down) ||
                       sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S);
  const bool confirmNow = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Enter);
  const bool cancelNow = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape);
  const bool backspaceNow = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Backspace);

  const bool upPressed = upNow && !prevUp;
  const bool downPressed = downNow && !prevDown;
  const bool confirmPressed = confirmNow && !prevConfirm;
  const bool cancelPressed = cancelNow && !prevCancel;
  const bool backspacePressed = backspaceNow && !prevBackspace;

  prevUp = upNow;
  prevDown = downNow;
  prevConfirm = confirmNow;
  prevCancel = cancelNow;
  prevBackspace = backspaceNow;

  if (state == MenuSubState::Records)
  {
    if (confirmPressed || backspacePressed)
    {
      SoundManager::play(SoundId::MenuConfirm, 62.0f);
      state = MenuSubState::Main;
    }
    else if (cancelPressed)
    {
      SoundManager::play(SoundId::MenuSelect, 55.0f, 0.85f);
      state = MenuSubState::Main;
    }
    return;
  }

  if (state == MenuSubState::Controls)
  {
    if (confirmPressed || cancelPressed || backspacePressed)
    {
      SoundManager::play(SoundId::MenuConfirm, 62.0f);
      state = MenuSubState::Main;
    }
    return;
  }

  if (upPressed)
  {
    selectedIndex = (selectedIndex + mainOptionCount - 1) % mainOptionCount;
    refreshButtonTextures();
    SoundManager::play(SoundId::MenuSelect, 55.0f);
  }
  else if (downPressed)
  {
    selectedIndex = (selectedIndex + 1) % mainOptionCount;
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
      state = MenuSubState::Records;
    }
    else if (selectedIndex == 2)
    {
      state = MenuSubState::Controls;
    }
    else if (selectedIndex == 3)
    {
      Game::getInstance().quit();
    }
  }
}

void MenuScene::drawControlsPanel(sf::RenderWindow &w) const
{
  // Velo extra para enfocar el panel de controles sobre el fondo del pantano
  sf::RectangleShape veil({windowWidth, windowHeight});
  veil.setFillColor(sf::Color(8, 14, 10, 125));
  w.draw(veil);

  // Panel centrado estilo pixel art con borde doble (528 x 300)
  constexpr float panelX = 24.0f;
  constexpr float panelY = 12.0f;
  constexpr float panelW = 528.0f;
  constexpr float panelH = 300.0f;

  sf::RectangleShape outerDark({panelW + 8.0f, panelH + 8.0f});
  outerDark.setPosition({panelX - 4.0f, panelY - 4.0f});
  outerDark.setFillColor(sf::Color(14, 10, 16, 248));
  w.draw(outerDark);

  sf::RectangleShape outerAccent({panelW + 4.0f, panelH + 4.0f});
  outerAccent.setPosition({panelX - 2.0f, panelY - 2.0f});
  outerAccent.setFillColor(sf::Color(170, 200, 95));
  w.draw(outerAccent);

  sf::RectangleShape innerDark({panelW, panelH});
  innerDark.setPosition({panelX, panelY});
  innerDark.setFillColor(sf::Color(16, 12, 18, 248));
  w.draw(innerDark);

  sf::RectangleShape panelBg({panelW - 4.0f, panelH - 4.0f});
  panelBg.setPosition({panelX + 2.0f, panelY + 2.0f});
  panelBg.setFillColor(sf::Color(18, 28, 22, 242));
  w.draw(panelBg);

  // Remaches pixel art en las 4 esquinas
  constexpr std::array<sf::Vector2f, 4> corners = {
      sf::Vector2f{panelX + 6.0f, panelY + 6.0f},
      sf::Vector2f{panelX + panelW - 10.0f, panelY + 6.0f},
      sf::Vector2f{panelX + 6.0f, panelY + panelH - 10.0f},
      sf::Vector2f{panelX + panelW - 10.0f, panelY + panelH - 10.0f}};
  sf::RectangleShape rivet({4.0f, 4.0f});
  rivet.setFillColor(sf::Color(135, 165, 80));
  for (const auto &c : corners)
  {
    rivet.setPosition(c);
    w.draw(rivet);
  }

  if (pixelFontRef != nullptr)
  {
    // Titulo superior "CONTROLES" con tipografia robusta pixelated.ttf
    sf::Text title(*pixelFontRef, "CONTROLES", 32);
    title.setFillColor(sf::Color(255, 225, 65));
    title.setOutlineColor(sf::Color::Black);
    title.setOutlineThickness(1.5f);
    const sf::FloatRect titleBounds = title.getLocalBounds();
    title.setPosition({
        std::floor((windowWidth - titleBounds.size.x) * 0.5f - titleBounds.position.x),
        panelY + 8.0f});
    w.draw(title);

    // Divisor horizontal bajo el titulo
    sf::RectangleShape divider({panelW - 36.0f, 2.0f});
    divider.setPosition({panelX + 18.0f, panelY + 46.0f});
    divider.setFillColor(sf::Color(110, 140, 75, 215));
    w.draw(divider);

    struct ControlRow
    {
      const char *keys;
      const char *action;
    };

    static constexpr std::array<ControlRow, 5> rows = {{
        {"A / D  o  IZQ / DER", "MOVERSE"},
        {"W / ESPACIO / ARR", "SALTAR"},
        {"SHIFT / K", "RODAR (I-FRAMES / COSTE ESTAMINA)"},
        {"J (x3)", "COMBO 3 GOLPES / PARRY AL CHOCAR"},
        {"ESC / P", "PAUSAR PARTIDA"}}};

    constexpr float badgeX = panelX + 18.0f;
    constexpr float badgeW = 178.0f;
    constexpr float badgeH = 22.0f;
    constexpr float actionX = badgeX + badgeW + 14.0f;
    constexpr float startY = panelY + 56.0f;
    constexpr float rowPitch = 29.0f;

    for (std::size_t i = 0; i < rows.size(); ++i)
    {
      const float rowY = startY + static_cast<float>(i) * rowPitch;

      // Insignia / recuadro pixel art para la combinacion de teclas
      sf::RectangleShape keyFrame({badgeW + 2.0f, badgeH + 2.0f});
      keyFrame.setPosition({badgeX - 1.0f, rowY - 1.0f});
      keyFrame.setFillColor(sf::Color(12, 10, 14, 245));
      w.draw(keyFrame);

      sf::RectangleShape keyBg({badgeW, badgeH});
      keyBg.setPosition({badgeX, rowY});
      keyBg.setFillColor(sf::Color(36, 54, 42, 235));
      w.draw(keyBg);

      sf::RectangleShape keyBevel({badgeW, 2.0f});
      keyBevel.setPosition({badgeX, rowY + badgeH - 2.0f});
      keyBevel.setFillColor(sf::Color(22, 34, 26));
      w.draw(keyBevel);

      sf::Text keyText(*pixelFontRef, rows[i].keys, 15);
      keyText.setFillColor(sf::Color(255, 232, 95));
      keyText.setOutlineColor(sf::Color::Black);
      keyText.setOutlineThickness(1.0f);
      const sf::FloatRect kb = keyText.getLocalBounds();
      keyText.setPosition({
          std::floor(badgeX + (badgeW - kb.size.x) * 0.5f - kb.position.x),
          std::floor(rowY + (badgeH - kb.size.y) * 0.5f - kb.position.y - 1.0f)});
      w.draw(keyText);

      // Accion y detalle mecanico a la derecha
      sf::Text actionText(*pixelFontRef, rows[i].action, 16);
      actionText.setFillColor(sf::Color(232, 242, 228));
      actionText.setOutlineColor(sf::Color::Black);
      actionText.setOutlineThickness(1.0f);
      const sf::FloatRect ab = actionText.getLocalBounds();
      actionText.setPosition({
          actionX,
          std::floor(rowY + (badgeH - ab.size.y) * 0.5f - ab.position.y - 1.0f)});
      w.draw(actionText);
    }

    // Franja inferior destacando la regla Souls (Rally + Parry)
    constexpr float tipY = panelY + 205.0f;
    sf::RectangleShape tipBg({panelW - 36.0f, 24.0f});
    tipBg.setPosition({panelX + 18.0f, tipY});
    tipBg.setFillColor(sf::Color(28, 46, 30, 228));
    tipBg.setOutlineThickness(1.0f);
    tipBg.setOutlineColor(sf::Color(135, 185, 90, 215));
    w.draw(tipBg);

    sf::Text soulsTip(*pixelFontRef, "MATAR ENEMIGOS RESTAURA +1 HP  |  PARRY RECUPERA ESTAMINA", 14);
    soulsTip.setFillColor(sf::Color(150, 245, 160));
    soulsTip.setOutlineColor(sf::Color::Black);
    soulsTip.setOutlineThickness(1.0f);
    const sf::FloatRect tb = soulsTip.getLocalBounds();
    soulsTip.setPosition({
        std::floor((windowWidth - tb.size.x) * 0.5f - tb.position.x),
        std::floor(tipY + (24.0f - tb.size.y) * 0.5f - tb.position.y - 1.0f)});
    w.draw(soulsTip);

    // Pie con teclas de salida
    sf::Text backHint(*pixelFontRef, "ENTER / ESC / BACKSPACE para volver", 15);
    backHint.setFillColor(sf::Color(210, 226, 205));
    backHint.setOutlineColor(sf::Color::Black);
    backHint.setOutlineThickness(1.0f);
    const sf::FloatRect hb = backHint.getLocalBounds();
    backHint.setPosition({
        std::floor((windowWidth - hb.size.x) * 0.5f - hb.position.x),
        panelY + panelH - 22.0f});
    w.draw(backHint);
  }

  // Boton back-sel.png en la parte inferior
  if (controlsBackSprite)
    w.draw(*controlsBackSprite);
}

void MenuScene::draw(sf::RenderWindow &w)
{
  if (bgSprite)
    w.draw(*bgSprite);
  w.draw(dimOverlay);

  BaseScene::draw(w);

  if (state == MenuSubState::Controls)
  {
    drawControlsPanel(w);
    return;
  }

  if (logoSprite)
    w.draw(*logoSprite);

  if (state == MenuSubState::Main)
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
