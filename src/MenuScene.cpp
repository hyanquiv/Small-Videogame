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

  // Fondo del pantano con oscurecimiento atmosferico
  const sf::Texture &bgTex = rm.getTexture("./assets/swamp-game-tileset/2 Background/Background.png");
  bgSprite.emplace(bgTex);

  dimOverlay.setSize({windowWidth, windowHeight});
  dimOverlay.setFillColor(sf::Color(6, 12, 8, 128));

  // Unico asset PNG de menu-tiles conservado: logo Swamp Escape centrado y ampliado arriba
  const sf::Texture &logoTex = rm.getTexture("./assets/menu-tiles/swampescape-logo.png", true);
  const sf::Vector2u logoSize = logoTex.getSize();
  logoSprite.emplace(logoTex);
  logoSprite->setOrigin({static_cast<float>(logoSize.x) * 0.5f, static_cast<float>(logoSize.y) * 0.5f});
  constexpr float targetLogoHeight = 124.0f;
  const float logoScale = (logoSize.y > 0)
      ? (targetLogoHeight / static_cast<float>(logoSize.y))
      : 1.0f;
  logoSprite->setScale({logoScale, logoScale});
  logoSprite->setPosition({windowWidth * 0.5f, 66.0f});

  // Fuente pixel art unificada (setSmooth(false) desde ResourceManager)
  pixelFontRef = &rm.getFont("./assets/font/pixelated.ttf");

  navHintText.emplace(*pixelFontRef, "W/S o Flechas: Navegar  |  ENTER: Seleccionar", 16);
  navHintText->setFillColor(sf::Color(222, 236, 216));
  navHintText->setOutlineColor(sf::Color::Black);
  navHintText->setOutlineThickness(1.0f);
  navHintText->setPosition({std::floor((windowWidth - navHintText->getLocalBounds().size.x) * 0.5f), 296.0f});

  // Sprites idle en miniatura de los 3 personajes para la vista RECORDS
  const auto &allTypes = getAllCharacterTypes();
  for (std::size_t i = 0; i < recordHeroes.size(); ++i)
  {
    RecordHeroPreview &hero = recordHeroes[i];
    hero.type = allTypes[i];
    hero.config = &getCharacterConfig(hero.type);
    hero.idleTexture = &rm.getTexture(hero.config->idlePath);
    hero.sprite.emplace(*hero.idleTexture);
    hero.anim.setAnim(hero.idleTexture, hero.config->idleFrames, 0.14f);
    hero.anim.updateAnim(0.0f, true, true, true);
    hero.sprite->setTextureRect(hero.anim.uvRect);
    hero.sprite->setOrigin({15.0f, 47.0f});
    hero.sprite->setScale({1.15f, 1.15f});
  }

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

  // Inicializa flancos de teclado para evitar pulsaciones arrastradas entre escenas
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

void MenuScene::update(float elapsed)
{
  animTime += elapsed;

  if (state == MenuSubState::Records)
  {
    for (auto &hero : recordHeroes)
    {
      hero.anim.updateAnim(elapsed, true, true, true);
      if (hero.sprite)
        hero.sprite->setTextureRect(hero.anim.uvRect);
    }
  }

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

  if (state == MenuSubState::Records || state == MenuSubState::Controls)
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

  if (upPressed)
  {
    selectedIndex = (selectedIndex + mainOptionCount - 1) % mainOptionCount;
    SoundManager::play(SoundId::MenuSelect, 55.0f);
  }
  else if (downPressed)
  {
    selectedIndex = (selectedIndex + 1) % mainOptionCount;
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

void MenuScene::drawPixelPanel(sf::RenderWindow &w,
                               float panelX,
                               float panelY,
                               float panelW,
                               float panelH) const
{
  // Sombra proyectada
  sf::RectangleShape shadow({panelW + 8.0f, panelH + 8.0f});
  shadow.setPosition({panelX - 1.0f, panelY - 1.0f});
  shadow.setFillColor(sf::Color(5, 8, 6, 175));
  w.draw(shadow);

  // Marco exterior oscuro -> borde verde-dorado -> marco interior -> fondo pantano
  sf::RectangleShape outerDark({panelW + 8.0f, panelH + 8.0f});
  outerDark.setPosition({panelX - 4.0f, panelY - 4.0f});
  outerDark.setFillColor(sf::Color(12, 10, 14, 248));
  w.draw(outerDark);

  sf::RectangleShape outerAccent({panelW + 4.0f, panelH + 4.0f});
  outerAccent.setPosition({panelX - 2.0f, panelY - 2.0f});
  outerAccent.setFillColor(sf::Color(168, 202, 92));
  w.draw(outerAccent);

  sf::RectangleShape innerDark({panelW, panelH});
  innerDark.setPosition({panelX, panelY});
  innerDark.setFillColor(sf::Color(14, 12, 16, 248));
  w.draw(innerDark);

  sf::RectangleShape panelBg({panelW - 4.0f, panelH - 4.0f});
  panelBg.setPosition({panelX + 2.0f, panelY + 2.0f});
  panelBg.setFillColor(sf::Color(17, 28, 21, 244));
  w.draw(panelBg);

  // Remaches pixel art en las 4 esquinas
  const std::array<sf::Vector2f, 4> corners = {
      sf::Vector2f{panelX + 6.0f, panelY + 6.0f},
      sf::Vector2f{panelX + panelW - 10.0f, panelY + 6.0f},
      sf::Vector2f{panelX + 6.0f, panelY + panelH - 10.0f},
      sf::Vector2f{panelX + panelW - 10.0f, panelY + panelH - 10.0f}};
  sf::RectangleShape rivet({4.0f, 4.0f});
  rivet.setFillColor(sf::Color(140, 176, 82));
  for (const auto &c : corners)
  {
    rivet.setPosition(c);
    w.draw(rivet);
  }
}

void MenuScene::drawPixelButton(sf::RenderWindow &w,
                                const sf::Vector2f &center,
                                float width,
                                float height,
                                const std::string &label,
                                bool selected) const
{
  const float left = std::floor(center.x - width * 0.5f);
  const float top = std::floor(center.y - height * 0.5f);

  // Sombra inferior pixel art
  sf::RectangleShape shadow({width + 4.0f, height + 4.0f});
  shadow.setPosition({left, top + 2.0f});
  shadow.setFillColor(sf::Color(6, 10, 8, 205));
  w.draw(shadow);

  // Borde exterior oscuro recortado (2 px)
  sf::RectangleShape outerDark({width + 4.0f, height + 4.0f});
  outerDark.setPosition({left - 2.0f, top - 2.0f});
  outerDark.setFillColor(sf::Color(12, 10, 14, 248));
  w.draw(outerDark);

  // Borde luminoso o madera/pantano sobria segun seleccion
  sf::RectangleShape border({width, height});
  border.setPosition({left, top});
  border.setFillColor(selected ? sf::Color(225, 224, 92) : sf::Color(78, 104, 72));
  w.draw(border);

  // Marco interior oscuro (1 px) para efecto doble borde
  sf::RectangleShape innerOutline({width - 4.0f, height - 4.0f});
  innerOutline.setPosition({left + 2.0f, top + 2.0f});
  innerOutline.setFillColor(sf::Color(16, 22, 18, 248));
  w.draw(innerOutline);

  // Cuerpo del boton
  sf::RectangleShape body({width - 6.0f, height - 6.0f});
  body.setPosition({left + 3.0f, top + 3.0f});
  body.setFillColor(selected ? sf::Color(40, 74, 44, 246) : sf::Color(24, 38, 29, 236));
  w.draw(body);

  // Bisel superior iluminado y sombreado inferior
  sf::RectangleShape topBevel({width - 6.0f, 2.0f});
  topBevel.setPosition({left + 3.0f, top + 3.0f});
  topBevel.setFillColor(selected ? sf::Color(92, 146, 78, 235) : sf::Color(44, 66, 50, 210));
  w.draw(topBevel);

  sf::RectangleShape botShade({width - 6.0f, 2.0f});
  botShade.setPosition({left + 3.0f, top + height - 5.0f});
  botShade.setFillColor(selected ? sf::Color(22, 44, 26, 235) : sf::Color(14, 24, 18, 220));
  w.draw(botShade);

  // Remaches laterales sutiles en el interior del boton
  sf::RectangleShape dot({2.0f, 2.0f});
  dot.setFillColor(selected ? sf::Color(255, 232, 95) : sf::Color(98, 124, 88));
  dot.setPosition({left + 7.0f, std::floor(center.y - 1.0f)});
  w.draw(dot);
  dot.setPosition({left + width - 9.0f, std::floor(center.y - 1.0f)});
  w.draw(dot);

  if (pixelFontRef != nullptr)
  {
    sf::Text txt(*pixelFontRef, label, 20);
    txt.setFillColor(selected ? sf::Color(255, 238, 105) : sf::Color(208, 222, 202));
    txt.setOutlineColor(sf::Color::Black);
    txt.setOutlineThickness(1.5f);
    const sf::FloatRect tb = txt.getLocalBounds();
    txt.setPosition({
        std::floor(center.x - tb.size.x * 0.5f - tb.position.x),
        std::floor(center.y - tb.size.y * 0.5f - tb.position.y - 1.0f)});
    w.draw(txt);

    // Indicadores animados '>' y '<' a los costados cuando la opcion esta seleccionada
    if (selected)
    {
      const float bob = std::round(std::sin(animTime * 7.5f) * 2.5f);

      sf::Text leftArrow(*pixelFontRef, ">", 22);
      leftArrow.setFillColor(sf::Color(255, 225, 70));
      leftArrow.setOutlineColor(sf::Color::Black);
      leftArrow.setOutlineThickness(1.5f);
      const sf::FloatRect lab = leftArrow.getLocalBounds();
      leftArrow.setPosition({
          std::floor(left - 18.0f - bob - lab.position.x),
          std::floor(center.y - lab.size.y * 0.5f - lab.position.y - 1.0f)});
      w.draw(leftArrow);

      sf::Text rightArrow(*pixelFontRef, "<", 22);
      rightArrow.setFillColor(sf::Color(255, 225, 70));
      rightArrow.setOutlineColor(sf::Color::Black);
      rightArrow.setOutlineThickness(1.5f);
      const sf::FloatRect rab = rightArrow.getLocalBounds();
      rightArrow.setPosition({
          std::floor(left + width + 10.0f + bob - rab.position.x),
          std::floor(center.y - rab.size.y * 0.5f - rab.position.y - 1.0f)});
      w.draw(rightArrow);
    }
  }
}

void MenuScene::drawRecordsPanel(sf::RenderWindow &w) const
{
  sf::RectangleShape veil({windowWidth, windowHeight});
  veil.setFillColor(sf::Color(6, 12, 8, 130));
  w.draw(veil);

  constexpr float panelX = 36.0f;
  constexpr float panelY = 14.0f;
  constexpr float panelW = 504.0f;
  constexpr float panelH = 296.0f;
  drawPixelPanel(w, panelX, panelY, panelW, panelH);

  if (pixelFontRef != nullptr)
  {
    sf::Text title(*pixelFontRef, "RECORDS POR PERSONAJE", 28);
    title.setFillColor(sf::Color(255, 225, 65));
    title.setOutlineColor(sf::Color::Black);
    title.setOutlineThickness(1.5f);
    const sf::FloatRect tb = title.getLocalBounds();
    title.setPosition({
        std::floor((windowWidth - tb.size.x) * 0.5f - tb.position.x),
        panelY + 10.0f});
    w.draw(title);

    sf::RectangleShape divider({panelW - 36.0f, 2.0f});
    divider.setPosition({panelX + 18.0f, panelY + 46.0f});
    divider.setFillColor(sf::Color(115, 148, 78, 220));
    w.draw(divider);

    constexpr float rowX = panelX + 20.0f;
    constexpr float rowW = panelW - 40.0f;
    constexpr float rowH = 50.0f;
    constexpr float startY = panelY + 58.0f;
    constexpr float pitchY = 58.0f;

    for (std::size_t i = 0; i < recordHeroes.size(); ++i)
    {
      const RecordHeroPreview &hero = recordHeroes[i];
      const float rowY = startY + static_cast<float>(i) * pitchY;
      const int charBest = Global::getHighScore(hero.type);
      const bool hasScore = (charBest > 0);

      // Fila con marco pixel art sobrio
      sf::RectangleShape rowBg({rowW, rowH});
      rowBg.setPosition({rowX, rowY});
      rowBg.setFillColor(sf::Color(24, 38, 29, 232));
      rowBg.setOutlineThickness(1.5f);
      rowBg.setOutlineColor(hasScore ? sf::Color(145, 186, 86, 220) : sf::Color(72, 92, 68, 200));
      w.draw(rowBg);

      // Retrato en miniatura con sprite idle animado
      sf::RectangleShape portrait({44.0f, 40.0f});
      portrait.setPosition({rowX + 8.0f, rowY + 5.0f});
      portrait.setFillColor(sf::Color(15, 22, 18, 240));
      portrait.setOutlineThickness(1.0f);
      portrait.setOutlineColor(sf::Color(102, 132, 76));
      w.draw(portrait);

      if (hero.sprite)
      {
        sf::Sprite sp = *hero.sprite;
        sp.setPosition({rowX + 30.0f, rowY + 43.0f});
        w.draw(sp);
      }

      // Nombre y rol del personaje
      sf::Text nameTxt(*pixelFontRef, hero.config->name, 20);
      nameTxt.setFillColor(sf::Color(255, 232, 98));
      nameTxt.setOutlineColor(sf::Color::Black);
      nameTxt.setOutlineThickness(1.0f);
      nameTxt.setPosition({rowX + 64.0f, rowY + 4.0f});
      w.draw(nameTxt);

      sf::Text roleTxt(*pixelFontRef, hero.config->role, 14);
      roleTxt.setFillColor(sf::Color(186, 214, 176));
      roleTxt.setOutlineColor(sf::Color::Black);
      roleTxt.setOutlineThickness(1.0f);
      roleTxt.setPosition({rowX + 64.0f, rowY + 28.0f});
      w.draw(roleTxt);

      // Insignia con puntaje maximo del personaje
      const std::string scoreLabel = hasScore ? (std::to_string(charBest) + " PTS") : "SIN RECORD";
      sf::Text scoreTxt(*pixelFontRef, scoreLabel, hasScore ? 22 : 16);
      scoreTxt.setFillColor(hasScore ? sf::Color(145, 250, 155) : sf::Color(148, 160, 145));
      scoreTxt.setOutlineColor(sf::Color::Black);
      scoreTxt.setOutlineThickness(1.5f);
      const sf::FloatRect sb = scoreTxt.getLocalBounds();
      scoreTxt.setPosition({
          std::floor(rowX + rowW - 14.0f - sb.size.x - sb.position.x),
          std::floor(rowY + (rowH - sb.size.y) * 0.5f - sb.position.y - 1.0f)});
      w.draw(scoreTxt);
    }

    // Boton VOLVER construido con el mismo diseno homogeneo del menu principal
    drawPixelButton(w, {windowWidth * 0.5f, panelY + 250.0f}, 152.0f, 28.0f, "VOLVER", true);

    sf::Text hint(*pixelFontRef, "ENTER / ESC / BACKSPACE para volver", 14);
    hint.setFillColor(sf::Color(208, 224, 204));
    hint.setOutlineColor(sf::Color::Black);
    hint.setOutlineThickness(1.0f);
    const sf::FloatRect hb = hint.getLocalBounds();
    hint.setPosition({
        std::floor((windowWidth - hb.size.x) * 0.5f - hb.position.x),
        panelY + panelH - 22.0f});
    w.draw(hint);
  }
}

void MenuScene::drawControlsPanel(sf::RenderWindow &w) const
{
  sf::RectangleShape veil({windowWidth, windowHeight});
  veil.setFillColor(sf::Color(6, 12, 8, 130));
  w.draw(veil);

  constexpr float panelX = 24.0f;
  constexpr float panelY = 12.0f;
  constexpr float panelW = 528.0f;
  constexpr float panelH = 300.0f;
  drawPixelPanel(w, panelX, panelY, panelW, panelH);

  if (pixelFontRef != nullptr)
  {
    sf::Text title(*pixelFontRef, "CONTROLES", 30);
    title.setFillColor(sf::Color(255, 225, 65));
    title.setOutlineColor(sf::Color::Black);
    title.setOutlineThickness(1.5f);
    const sf::FloatRect titleBounds = title.getLocalBounds();
    title.setPosition({
        std::floor((windowWidth - titleBounds.size.x) * 0.5f - titleBounds.position.x),
        panelY + 8.0f});
    w.draw(title);

    sf::RectangleShape divider({panelW - 36.0f, 2.0f});
    divider.setPosition({panelX + 18.0f, panelY + 44.0f});
    divider.setFillColor(sf::Color(115, 148, 78, 215));
    w.draw(divider);

    struct ControlRow
    {
      const char *keys;
      const char *action;
    };

    static constexpr std::array<ControlRow, 5> rows = {{
        {"A / D  o  IZQ / DER", "MOVERSE"},
        {"W / ESPACIO / ARR", "SALTAR  (S / ABAJO: BAJAR)"},
        {"SHIFT / K", "RODAR (I-FRAMES / ESQUIVA PROYECTILES)"},
        {"J (x3)", "COMBO 3 GOLPES / PARRY Y DESVIO"},
        {"ESC / P", "PAUSAR PARTIDA"}}};

    constexpr float badgeX = panelX + 18.0f;
    constexpr float badgeW = 174.0f;
    constexpr float badgeH = 22.0f;
    constexpr float actionX = badgeX + badgeW + 12.0f;
    constexpr float startY = panelY + 54.0f;
    constexpr float rowPitch = 28.0f;

    for (std::size_t i = 0; i < rows.size(); ++i)
    {
      const float rowY = startY + static_cast<float>(i) * rowPitch;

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

      sf::Text actionText(*pixelFontRef, rows[i].action, 15);
      actionText.setFillColor(sf::Color(232, 242, 228));
      actionText.setOutlineColor(sf::Color::Black);
      actionText.setOutlineThickness(1.0f);
      const sf::FloatRect ab = actionText.getLocalBounds();
      actionText.setPosition({
          actionX,
          std::floor(rowY + (badgeH - ab.size.y) * 0.5f - ab.position.y - 1.0f)});
      w.draw(actionText);
    }

    // Franja destacando las reglas Souls (Rally + Parry Kill 2x)
    constexpr float tipY = panelY + 198.0f;
    sf::RectangleShape tipBg({panelW - 36.0f, 24.0f});
    tipBg.setPosition({panelX + 18.0f, tipY});
    tipBg.setFillColor(sf::Color(28, 46, 30, 228));
    tipBg.setOutlineThickness(1.0f);
    tipBg.setOutlineColor(sf::Color(135, 185, 90, 215));
    w.draw(tipBg);

    sf::Text soulsTip(*pixelFontRef, "BAJAS CURAN +1 HP  |  PARRY KILL: x2 PUNTOS Y +ESTAMINA", 14);
    soulsTip.setFillColor(sf::Color(150, 245, 160));
    soulsTip.setOutlineColor(sf::Color::Black);
    soulsTip.setOutlineThickness(1.0f);
    const sf::FloatRect tb = soulsTip.getLocalBounds();
    soulsTip.setPosition({
        std::floor((windowWidth - tb.size.x) * 0.5f - tb.position.x),
        std::floor(tipY + (24.0f - tb.size.y) * 0.5f - tb.position.y - 1.0f)});
    w.draw(soulsTip);

    // Boton VOLVER pixel art unificado
    drawPixelButton(w, {windowWidth * 0.5f, panelY + 252.0f}, 152.0f, 28.0f, "VOLVER", true);

    sf::Text backHint(*pixelFontRef, "ENTER / ESC / BACKSPACE para volver", 14);
    backHint.setFillColor(sf::Color(210, 226, 205));
    backHint.setOutlineColor(sf::Color::Black);
    backHint.setOutlineThickness(1.0f);
    const sf::FloatRect hb = backHint.getLocalBounds();
    backHint.setPosition({
        std::floor((windowWidth - hb.size.x) * 0.5f - hb.position.x),
        panelY + panelH - 22.0f});
    w.draw(backHint);
  }
}

void MenuScene::draw(sf::RenderWindow &w)
{
  if (bgSprite)
    w.draw(*bgSprite);
  w.draw(dimOverlay);

  BaseScene::draw(w);

  if (state == MenuSubState::Records)
  {
    drawRecordsPanel(w);
    return;
  }

  if (state == MenuSubState::Controls)
  {
    drawControlsPanel(w);
    return;
  }

  // Pantalla principal: logo original ampliado arriba + 4 botones pixel art 100% homogeneos
  if (logoSprite)
    w.draw(*logoSprite);

  static constexpr std::array<const char *, mainOptionCount> optionLabels = {
      "JUGAR",
      "RECORDS",
      "CONTROLES",
      "SALIR"};
  static constexpr std::array<float, mainOptionCount> buttonCenterYs = {
      152.0f,
      188.0f,
      224.0f,
      260.0f};

  for (int i = 0; i < mainOptionCount; ++i)
  {
    drawPixelButton(
        w,
        {windowWidth * 0.5f, buttonCenterYs[static_cast<std::size_t>(i)]},
        196.0f,
        30.0f,
        optionLabels[static_cast<std::size_t>(i)],
        i == selectedIndex);
  }

  if (navHintText)
    w.draw(*navHintText);
}
