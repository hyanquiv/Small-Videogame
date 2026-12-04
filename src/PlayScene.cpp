#include "../headers/include/PlayScene.h"
#include "../headers/include/EndScene.h"
#include "../headers/include/Game.h"
#include "../headers/include/MenuScene.h"
#include "../headers/include/ResourceManager.h"
#include "../headers/include/SoundManager.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <memory>
#include <random>
#include <sstream>
#include <utility>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Window/Keyboard.hpp>

namespace
{
std::mt19937 &shakeRng()
{
  static std::mt19937 rng{std::random_device{}()};
  return rng;
}
} // namespace

PlayScene::PlayScene()
    : worldView(sf::FloatRect({0.0f, 0.0f}, {windowWidth, windowHeight}))
{
  auto &rm = ResourceManager::getInstance();

  worldView.setCenter({cameraX, baseViewCenterY});

  // Construye nivel expandido de 2304x324 ANTES de instanciar entidades
  buildEnvironment();

  dustTexture = &rm.getTexture("./assets/characters/4 Effects/Run_dust_8x38.png");

  pixelFontRef = &rm.getFont("./assets/font/pixelated.ttf");

  scoreText.emplace(*pixelFontRef, "PUNTAJE: 0", 21);
  scoreText->setFillColor(sf::Color::White);
  scoreText->setOutlineColor(sf::Color::Black);
  scoreText->setOutlineThickness(1.5f);
  scoreText->setPosition({10.0f, 6.0f});

  bossNameText.emplace(*pixelFontRef, "BATTLE TURTLE", 15);
  bossNameText->setFillColor(sf::Color(255, 225, 75));
  bossNameText->setOutlineColor(sf::Color::Black);
  bossNameText->setOutlineThickness(1.5f);

  comboText.emplace(*pixelFontRef, "", 19);
  comboText->setOutlineColor(sf::Color::Black);
  comboText->setOutlineThickness(1.5f);
  comboText->setPosition({10.0f, 34.0f});

  // Crea al personaje seleccionado al inicio del recorrido (x = 90, suelo y = 260)
  auto character = std::make_unique<Character>(
      sf::Vector2f{90.0f, 213.0f},
      Global::selectedCharacter,
      &terrains,
      worldWidth);
  player = character.get();
  add(std::move(character));

  cameraX = std::clamp(player->getCenter().x, windowWidth * 0.5f, worldWidth - windowWidth * 0.5f);
  worldView.setCenter({cameraX, baseViewCenterY});

  // Distribuye enemigos variados a lo largo de las 4 zonas del recorrido
  populateLevelEnemies();

  // Musica de partida
  if (!bgm.openFromFile("./assets/music/GameBGM.wav"))
  {
    std::cerr << "ERROR: no se pudo abrir ./assets/music/GameBGM.wav" << std::endl;
  }
  else
  {
    bgm.setLooping(true);
    bgm.setVolume(Global::getEffectiveVolume());
    bgm.play();
  }

  prevPauseKey = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape) ||
                 sf::Keyboard::isKeyPressed(sf::Keyboard::Key::P);
}

PlayScene::~PlayScene()
{
  bgm.stop();
}

void PlayScene::buildEnvironment()
{
  auto &rm = ResourceManager::getInstance();

  // 5 capas de fondo parallax (576x324 cada una)
  constexpr std::array<const char *, 5> layerPaths = {
      "./assets/swamp-game-tileset/2 Background/Layers/1.png",
      "./assets/swamp-game-tileset/2 Background/Layers/2.png",
      "./assets/swamp-game-tileset/2 Background/Layers/3.png",
      "./assets/swamp-game-tileset/2 Background/Layers/4.png",
      "./assets/swamp-game-tileset/2 Background/Layers/5.png"};
  constexpr std::array<float, 5> layerFactors = {0.0f, 0.12f, 0.25f, 0.42f, 0.60f};

  parallaxLayers.reserve(layerPaths.size());
  for (std::size_t i = 0; i < layerPaths.size(); ++i)
  {
    parallaxLayers.push_back(
        ParallaxLayer{sf::Sprite(rm.getTexture(layerPaths[i])), layerFactors[i]});
  }

  // Suelo continuo a lo largo de 2304 px (74 tiles * 32 = 2368 px con margen para screen shake)
  terrains.reserve(8);
  terrains.emplace_back(
      sf::Vector2f{-32.0f, groundTopY},
      74,
      "./assets/swamp-game-tileset/1 Tiles/Tile_01.png",
      "./assets/swamp-game-tileset/1 Tiles/Tile_02.png",
      "./assets/swamp-game-tileset/1 Tiles/Tile_03.png",
      false,
      96.0f,
      "./assets/swamp-game-tileset/1 Tiles/Tile_12.png",
      2);

  // 7 plataformas elevadas one-way distribuidas en distintas alturas a lo largo de los 2304 px
  auto addPlatform = [&](float x, float y, int tilesX) {
    terrains.emplace_back(
        sf::Vector2f{x, y},
        tilesX,
        "./assets/swamp-game-tileset/1 Tiles/Tile_07.png",
        "./assets/swamp-game-tileset/1 Tiles/Tile_08.png",
        "./assets/swamp-game-tileset/1 Tiles/Tile_09.png",
        true,
        16.0f);
  };

  addPlatform(192.0f, 196.0f, 4);  // Zona 1: baja (x = 192..320)
  addPlatform(416.0f, 136.0f, 4);  // Zona 1-2: alta (x = 416..544)
  addPlatform(672.0f, 196.0f, 4);  // Zona 2: baja (x = 672..800)
  addPlatform(928.0f, 140.0f, 5);  // Zona 2: alta (x = 928..1088)
  addPlatform(1216.0f, 196.0f, 4); // Zona 3: baja (x = 1216..1344)
  addPlatform(1472.0f, 132.0f, 4); // Zona 3: alta (x = 1472..1600)
  addPlatform(1792.0f, 196.0f, 5); // Zona 4: acceso al santuario (x = 1792..1952)

  // Decoracion ambiental en segundo plano y suelo (Willows, Trees, Bushes, Fence, Pointers)
  auto addProp = [&](std::vector<sf::Sprite> &target, const char *path, float x, float surfaceY) {
    const sf::Texture &tex = rm.getTexture(path);
    sf::Sprite prop(tex);
    prop.setPosition({x, surfaceY - static_cast<float>(tex.getSize().y)});
    target.push_back(prop);
  };

  // Sauces y arboles distribuidos en las 4 pantallas
  addProp(bgProps, "./assets/swamp-game-tileset/3 Objects/Willows/1.png", -12.0f, groundTopY);
  addProp(bgProps, "./assets/swamp-game-tileset/3 Objects/Trees/1.png", 265.0f, groundTopY);
  addProp(bgProps, "./assets/swamp-game-tileset/3 Objects/Trees/2.png", 545.0f, groundTopY);
  addProp(bgProps, "./assets/swamp-game-tileset/3 Objects/Willows/2.png", 760.0f, groundTopY);
  addProp(bgProps, "./assets/swamp-game-tileset/3 Objects/Trees/3.png", 1075.0f, groundTopY);
  addProp(bgProps, "./assets/swamp-game-tileset/3 Objects/Trees/1.png", 1375.0f, groundTopY);
  addProp(bgProps, "./assets/swamp-game-tileset/3 Objects/Willows/3.png", 1605.0f, groundTopY);
  addProp(bgProps, "./assets/swamp-game-tileset/3 Objects/Trees/2.png", 1920.0f, groundTopY);
  addProp(bgProps, "./assets/swamp-game-tileset/3 Objects/Willows/1.png", 2180.0f, groundTopY);

  // Vallas, carteles indicadores y arbustos a lo largo del camino
  addProp(fgProps, "./assets/swamp-game-tileset/3 Objects/Fence/1.png", 34.0f, groundTopY);
  addProp(fgProps, "./assets/swamp-game-tileset/3 Objects/Fence/2.png", 58.0f, groundTopY);
  addProp(fgProps, "./assets/swamp-game-tileset/3 Objects/Pointers/1.png", 148.0f, groundTopY);
  addProp(fgProps, "./assets/swamp-game-tileset/3 Objects/Bushes/5.png", 330.0f, groundTopY);
  addProp(fgProps, "./assets/swamp-game-tileset/3 Objects/Bushes/4.png", 210.0f, 196.0f);

  addProp(fgProps, "./assets/swamp-game-tileset/3 Objects/Pointers/2.png", 618.0f, groundTopY);
  addProp(fgProps, "./assets/swamp-game-tileset/3 Objects/Bushes/7.png", 710.0f, groundTopY);
  addProp(fgProps, "./assets/swamp-game-tileset/3 Objects/Fence/2.png", 860.0f, groundTopY);
  addProp(fgProps, "./assets/swamp-game-tileset/3 Objects/Fence/3.png", 886.0f, groundTopY);
  addProp(fgProps, "./assets/swamp-game-tileset/3 Objects/Bushes/1.png", 1040.0f, 140.0f);

  addProp(fgProps, "./assets/swamp-game-tileset/3 Objects/Pointers/3.png", 1175.0f, groundTopY);
  addProp(fgProps, "./assets/swamp-game-tileset/3 Objects/Bushes/8.png", 1310.0f, groundTopY);
  addProp(fgProps, "./assets/swamp-game-tileset/3 Objects/Bushes/4.png", 1545.0f, 132.0f);

  addProp(fgProps, "./assets/swamp-game-tileset/3 Objects/Pointers/1.png", 1742.0f, groundTopY);
  addProp(fgProps, "./assets/swamp-game-tileset/3 Objects/Fence/1.png", 2060.0f, groundTopY);
  addProp(fgProps, "./assets/swamp-game-tileset/3 Objects/Fence/2.png", 2084.0f, groundTopY);
  addProp(fgProps, "./assets/swamp-game-tileset/3 Objects/Bushes/5.png", 2225.0f, groundTopY);

  // Cajas de madera destructibles (Boxes/1..3) para obtener puntos y estamina
  auto addCrate = [&](const char *path, float x, float surfaceY) {
    const sf::Texture &tex = rm.getTexture(path);
    sf::Sprite sp(tex);
    const float w = static_cast<float>(tex.getSize().x);
    const float h = static_cast<float>(tex.getSize().y);
    sp.setPosition({x, surfaceY - h});
    crates.push_back(DestructibleCrate{
        sp,
        sf::FloatRect({x + 2.0f, surfaceY - h + 2.0f}, {w - 4.0f, h - 2.0f}),
        false,
        10,
        25.0f});
  };

  addCrate("./assets/swamp-game-tileset/3 Objects/Boxes/1.png", 268.0f, 196.0f);
  addCrate("./assets/swamp-game-tileset/3 Objects/Boxes/2.png", 560.0f, groundTopY);
  addCrate("./assets/swamp-game-tileset/3 Objects/Boxes/3.png", 985.0f, 140.0f);
  addCrate("./assets/swamp-game-tileset/3 Objects/Boxes/1.png", 1365.0f, groundTopY);
  addCrate("./assets/swamp-game-tileset/3 Objects/Boxes/2.png", 1500.0f, 132.0f);
  addCrate("./assets/swamp-game-tileset/3 Objects/Boxes/3.png", 1865.0f, 196.0f);

  // Cofre y Runa animados al final del recorrido (x = 2165): curacion completa + bonificacion
  const sf::Texture &chestTex = rm.getTexture("./assets/swamp-game-tileset/4 Animated objects/Chest.png");
  chestSprite.emplace(chestTex);
  chestAnim.setAnim(&chestTex, 4, 0.12f);
  chestAnim.updateAnim(0.0f, true, true, false);
  chestSprite->setTextureRect(chestAnim.uvRect);
  chestSprite->setPosition({2164.0f, groundTopY - 32.0f});

  const sf::Texture &runeTex = rm.getTexture("./assets/swamp-game-tileset/4 Animated objects/Rune.png");
  runeSprite.emplace(runeTex);
  runeAnim.setAnim(&runeTex, 4, 0.14f);
  runeAnim.updateAnim(0.0f, true, true, true);
  runeSprite->setTextureRect(runeAnim.uvRect);
  runeSprite->setScale({1.3f, 1.3f});
  runeBaseY = groundTopY - 56.0f;
  runeSprite->setPosition({2170.0f, runeBaseY});

  shrineHitbox = sf::FloatRect({2160.0f, groundTopY - 58.0f}, {40.0f, 58.0f});
}

void PlayScene::populateLevelEnemies()
{
  // Zona 1 (0..576)
  spawnEnemy(EnemyType::Hyena, sf::Vector2f{410.0f, groundTopY});
  spawnEnemy(EnemyType::Vulture, sf::Vector2f{475.0f, 92.0f});

  // Zona 2 (576..1152)
  spawnEnemy(EnemyType::Scorpio, sf::Vector2f{740.0f, groundTopY});
  spawnEnemy(EnemyType::Mummy, sf::Vector2f{990.0f, 140.0f});

  // Zona 3 (1152..1728)
  spawnEnemy(EnemyType::Hyena, sf::Vector2f{1270.0f, groundTopY});
  spawnEnemy(EnemyType::Vulture, sf::Vector2f{1420.0f, 84.0f});
  spawnEnemy(EnemyType::Mummy, sf::Vector2f{1600.0f, groundTopY});

  // Zona 4 (1728..2304): guardianes del santuario final
  spawnEnemy(EnemyType::Scorpio, sf::Vector2f{1845.0f, 196.0f});
  spawnEnemy(EnemyType::Mummy, sf::Vector2f{2030.0f, groundTopY});
}

void PlayScene::spawnEnemy(EnemyType type, std::optional<sf::Vector2f> fixedSpawnPos)
{
  const sf::Vector2f avoidPos = (player != nullptr) ? player->getPosition() : sf::Vector2f{90.0f, 213.0f};
  auto enemy = std::make_unique<Enemy>(type, avoidPos, speedScale, &terrains, worldWidth, fixedSpawnPos);
  Enemy *rawEnemy = enemy.get();
  if (player != nullptr)
    rawEnemy->setTargetPosition(player->getCenter());

  enemies.push_back(rawEnemy);
  if (rawEnemy->isBoss())
    activeBoss = rawEnemy;

  add(std::move(enemy));
}

EnemyType PlayScene::pickNextRegularEnemyType()
{
  constexpr std::array<EnemyType, 4> cycle = {
      EnemyType::Mummy,
      EnemyType::Hyena,
      EnemyType::Scorpio,
      EnemyType::Vulture};
  const EnemyType chosen = cycle[static_cast<std::size_t>(spawnCounter) % cycle.size()];
  ++spawnCounter;
  return chosen;
}

int PlayScene::countRegularEnemies() const
{
  int count = 0;
  for (const Enemy *enemy : enemies)
  {
    if (!enemy->isBoss() && !enemy->isDying())
      ++count;
  }
  return count;
}

void PlayScene::spawnDustEffect(const sf::Vector2f &centerPos, float scale, const sf::Color &tint)
{
  if (dustTexture == nullptr)
    return;

  DustEffect fx{sf::Sprite(*dustTexture), Animation(dustTexture, 6, 0.055f)};
  fx.anim.updateAnim(0.0f, true, true, false);
  fx.sprite.setTextureRect(fx.anim.uvRect);
  fx.sprite.setOrigin({19.0f, 4.0f}); // centro de 1 frame (38x8)
  fx.sprite.setScale({scale, scale});
  fx.sprite.setColor(tint);
  fx.sprite.setPosition(centerPos);
  dustEffects.push_back(std::move(fx));
}

void PlayScene::spawnFloatingText(const std::string &msg,
                                  const sf::Vector2f &worldPos,
                                  const sf::Color &color,
                                  unsigned int fontSize,
                                  float duration)
{
  if (pixelFontRef == nullptr)
    return;

  sf::Text txt(*pixelFontRef, msg, fontSize);
  txt.setFillColor(color);
  txt.setOutlineColor(sf::Color::Black);
  txt.setOutlineThickness(1.5f);
  const float w = txt.getLocalBounds().size.x;
  txt.setPosition({worldPos.x - w * 0.5f, worldPos.y});
  floatingTexts.push_back(FloatingText{std::move(txt), duration, duration, {0.0f, -26.0f}});
}

void PlayScene::grantParryImmunity(const Enemy *enemy, float duration)
{
  if (enemy == nullptr || duration <= 0.0f)
    return;

  for (auto &entry : parryImmunities)
  {
    if (entry.enemy == enemy)
    {
      entry.timer = std::max(entry.timer, duration);
      return;
    }
  }
  parryImmunities.push_back(ParryImmunity{enemy, duration});
}

bool PlayScene::isParryImmune(const Enemy *enemy) const
{
  for (const auto &entry : parryImmunities)
  {
    if (entry.enemy == enemy && entry.timer > 0.0f)
      return true;
  }
  return false;
}

void PlayScene::triggerScreenShake(float intensity, float duration)
{
  if (intensity <= 0.0f || duration <= 0.0f)
    return;

  if (intensity >= shakeIntensity || shakeTimer <= 0.0f)
  {
    shakeIntensity = intensity;
    shakeDuration = duration;
    shakeTimer = duration;
  }
  else
  {
    shakeTimer = std::max(shakeTimer, duration);
    shakeDuration = std::max(shakeDuration, shakeTimer);
  }
}

void PlayScene::updateCamera(float elapsed)
{
  // Seguimiento horizontal suave del jugador dentro de [288, 2304 - 288]
  if (player != nullptr)
  {
    const float targetX = std::clamp(
        player->getCenter().x,
        windowWidth * 0.5f,
        worldWidth - windowWidth * 0.5f);
    const float smoothFactor = std::min(1.0f, 8.5f * elapsed);
    cameraX += (targetX - cameraX) * smoothFactor;
    cameraX = std::clamp(cameraX, windowWidth * 0.5f, worldWidth - windowWidth * 0.5f);
  }

  float offsetX = 0.0f;
  float offsetY = 0.0f;
  if (shakeTimer > 0.0f)
  {
    shakeTimer = std::max(0.0f, shakeTimer - elapsed);
    if (shakeTimer > 0.0f && shakeDuration > 0.0f)
    {
      const float decay = shakeTimer / shakeDuration;
      const float currentAmp = shakeIntensity * decay;
      std::uniform_real_distribution<float> dist(-currentAmp, currentAmp);
      auto &rng = shakeRng();
      offsetX = dist(rng);
      offsetY = dist(rng);
    }
    else
    {
      shakeIntensity = 0.0f;
      shakeDuration = 0.0f;
    }
  }

  worldView.setCenter({cameraX + offsetX, baseViewCenterY + offsetY});
}

void PlayScene::showComboBanner(const std::string &label,
                                const sf::Color &color,
                                unsigned int fontSize,
                                float duration)
{
  if (!comboText)
    return;

  comboText->setCharacterSize(fontSize);
  comboText->setString(label);
  comboText->setFillColor(color);
  comboHudDuration = duration;
  comboHudTimer = duration;
}

void PlayScene::enterPause()
{
  isPaused = true;
  pauseSelectedIndex = 0;

  if (bgm.getStatus() == sf::SoundSource::Status::Playing)
    bgm.pause();

  SoundManager::play(SoundId::MenuSelect, 60.0f);

  // Captura el estado actual de teclas para evitar pulsaciones arrastradas desde el combate
  prevPauseUp = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up) ||
                sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W);
  prevPauseDown = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down) ||
                  sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S);
  prevPauseLeft = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left) ||
                  sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A);
  prevPauseRight = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right) ||
                   sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D);
  prevPauseConfirm = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Enter);
  prevPauseMute = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::M);
}

void PlayScene::resumeFromPause()
{
  isPaused = false;
  bgm.setVolume(Global::getEffectiveVolume());
  if (bgm.getStatus() == sf::SoundSource::Status::Paused)
    bgm.play();

  SoundManager::play(SoundId::MenuConfirm, 60.0f);
}

void PlayScene::updatePauseMenu()
{
  const bool upNow = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up) ||
                     sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W);
  const bool downNow = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down) ||
                       sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S);
  const bool leftNow = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left) ||
                       sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A);
  const bool rightNow = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right) ||
                        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D);
  const bool confirmNow = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Enter);
  const bool muteNow = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::M);

  const bool upPressed = upNow && !prevPauseUp;
  const bool downPressed = downNow && !prevPauseDown;
  const bool leftPressed = leftNow && !prevPauseLeft;
  const bool rightPressed = rightNow && !prevPauseRight;
  const bool confirmPressed = confirmNow && !prevPauseConfirm;
  const bool mutePressed = muteNow && !prevPauseMute;

  prevPauseUp = upNow;
  prevPauseDown = downNow;
  prevPauseLeft = leftNow;
  prevPauseRight = rightNow;
  prevPauseConfirm = confirmNow;
  prevPauseMute = muteNow;

  if (upPressed)
  {
    pauseSelectedIndex = (pauseSelectedIndex + 3) % 4;
    SoundManager::play(SoundId::MenuSelect, 55.0f);
  }
  else if (downPressed)
  {
    pauseSelectedIndex = (pauseSelectedIndex + 1) % 4;
    SoundManager::play(SoundId::MenuSelect, 55.0f);
  }

  if (mutePressed)
  {
    Global::toggleMute();
    bgm.setVolume(Global::getEffectiveVolume());
    SoundManager::play(SoundId::MenuConfirm, 60.0f);
  }

  if (pauseSelectedIndex == 1)
  {
    if (leftPressed)
    {
      Global::adjustMasterVolume(-10.0f);
      bgm.setVolume(Global::getEffectiveVolume());
      SoundManager::play(SoundId::MenuSelect, 60.0f, 0.92f);
    }
    else if (rightPressed)
    {
      Global::adjustMasterVolume(10.0f);
      bgm.setVolume(Global::getEffectiveVolume());
      SoundManager::play(SoundId::MenuSelect, 60.0f, 1.08f);
    }
  }

  if (confirmPressed)
  {
    if (pauseSelectedIndex == 0)
    {
      resumeFromPause();
    }
    else if (pauseSelectedIndex == 1)
    {
      Global::toggleMute();
      bgm.setVolume(Global::getEffectiveVolume());
      SoundManager::play(SoundId::MenuConfirm, 60.0f);
    }
    else if (pauseSelectedIndex == 2)
    {
      SoundManager::play(SoundId::MenuConfirm, 65.0f);
      bgm.stop();
      Game::getInstance().switchScene(std::make_unique<PlayScene>());
    }
    else if (pauseSelectedIndex == 3)
    {
      SoundManager::play(SoundId::MenuConfirm, 65.0f);
      bgm.stop();
      Game::getInstance().switchScene(std::make_unique<MenuScene>());
    }
  }
}

void PlayScene::update(float elapsed)
{
  // Alternar pausa con Escape o P (por flanco de subida, solo mientras el jugador vive)
  const bool pauseKeyNow = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape) ||
                           sf::Keyboard::isKeyPressed(sf::Keyboard::Key::P);
  const bool justPressedPause = pauseKeyNow && !prevPauseKey;
  prevPauseKey = pauseKeyNow;

  if (justPressedPause && player != nullptr && !player->isDead())
  {
    if (!isPaused)
      enterPause();
    else
      resumeFromPause();
    return;
  }

  if (isPaused)
  {
    updatePauseMenu();
    return;
  }

  // Camara, screen shake y textos siempre avanzan en tiempo real
  updateCamera(elapsed);

  if (comboHudTimer > 0.0f)
    comboHudTimer = std::max(0.0f, comboHudTimer - elapsed);

  for (auto &ft : floatingTexts)
  {
    ft.timer = std::max(0.0f, ft.timer - elapsed);
    ft.text.move(ft.velocity * elapsed);
  }
  floatingTexts.erase(
      std::remove_if(
          floatingTexts.begin(),
          floatingTexts.end(),
          [](const FloatingText &ft) { return ft.timer <= 0.0f; }),
      floatingTexts.end());

  // Hit-stop dramatico al impactar o hacer Parry
  if (hitStopTimer > 0.0f)
  {
    hitStopTimer = std::max(0.0f, hitStopTimer - elapsed);
    return;
  }

  // Actualiza ventanas breves de inmunidad por Parry (0.25 s)
  for (auto &imm : parryImmunities)
    imm.timer = std::max(0.0f, imm.timer - elapsed);
  parryImmunities.erase(
      std::remove_if(
          parryImmunities.begin(),
          parryImmunities.end(),
          [](const ParryImmunity &imm) { return imm.timer <= 0.0f; }),
      parryImmunities.end());

  // Actualiza objetivo de persecucion para los enemigos
  if (player != nullptr)
  {
    const sf::Vector2f playerCenter = player->getCenter();
    for (Enemy *enemy : enemies)
      enemy->setTargetPosition(playerCenter);
  }

  // Actualiza entidades (Character y Enemies)
  BaseScene::update(elapsed);

  // Actualiza animaciones del santuario (Runa y Cofre)
  if (!shrineClaimed && runeSprite)
  {
    shrineBobTime += elapsed;
    runeAnim.updateAnim(elapsed, true, true, true);
    runeSprite->setTextureRect(runeAnim.uvRect);
    runeSprite->setPosition({2170.0f, runeBaseY + std::sin(shrineBobTime * 3.5f) * 3.5f});
  }
  else if (shrineClaimed && chestSprite)
  {
    chestAnim.updateAnim(elapsed, true, true, false);
    chestSprite->setTextureRect(chestAnim.uvRect);
  }

  // Actualiza y limpia efectos breves de polvo / destello de Parry
  for (auto &fx : dustEffects)
  {
    fx.anim.updateAnim(elapsed, true, true, false);
    fx.sprite.setTextureRect(fx.anim.uvRect);
  }
  dustEffects.erase(
      std::remove_if(
          dustEffects.begin(),
          dustEffects.end(),
          [](const DustEffect &fx) { return fx.anim.isFinished(); }),
      dustEffects.end());

  // Elimina enemigos que finalizaron su animacion de muerte
  bool removedDead = false;
  for (auto it = enemies.begin(); it != enemies.end();)
  {
    Enemy *enemy = *it;
    if (enemy->isDeathAnimFinished())
    {
      parryImmunities.erase(
          std::remove_if(
              parryImmunities.begin(),
              parryImmunities.end(),
              [enemy](const ParryImmunity &imm) { return imm.enemy == enemy; }),
          parryImmunities.end());
      if (enemy == activeBoss)
        activeBoss = nullptr;
      remove(enemy);
      it = enemies.erase(it);
      removedDead = true;
    }
    else
    {
      ++it;
    }
  }
  if (removedDead)
    flushRemovals();

  // Si termino la animacion de muerte del jugador, pasa a EndScene
  if (player->isDeathAnimFinished())
  {
    Global::updateHighScore(static_cast<int>(score));
    Game::getInstance().switchScene(std::make_unique<EndScene>());
    return;
  }

  if (bossCooldownTimer > 0.0f)
    bossCooldownTimer = std::max(0.0f, bossCooldownTimer - elapsed);

  if (!player->isDead())
  {
    const sf::FloatRect playerBox = player->getHitbox();
    const sf::Vector2f playerCenter = player->getCenter();
    const auto attackBox = player->getAttackHitbox();

    // =========================================================================
    // 1. PRIORIDAD ABSOLUTA DE ATAQUE DEL JUGADOR (PARRY / CLASH + COMBO)
    //    Se evalua ANTES que cualquier dano de contacto o ataque enemigo.
    // =========================================================================
    if (attackBox.has_value())
    {
      const int comboStep = player->getActiveComboStep();
      const int damage = player->getCurrentAttackDamage();
      const float knockMultiplier = player->getCurrentAttackKnockbackMultiplier();
      const std::uint32_t swingId = player->getAttackSwingId();

      bool landedNormalHit = false;
      bool triggeredParry = false;
      bool finisherKill = false;

      for (Enemy *enemy : enemies)
      {
        if (enemy->isDying())
          continue;

        const sf::FloatRect enemyBox = enemy->getHitbox();
        const auto enemyAtkBox = enemy->getAttackHitbox();
        const bool hitBody = attackBox->findIntersection(enemyBox).has_value();
        const bool hitEnemySwing =
            enemyAtkBox.has_value() && attackBox->findIntersection(*enemyAtkBox).has_value();

        if (!hitBody && !hitEnemySwing)
          continue;

        const sf::Vector2f enemyCenter{
            enemyBox.position.x + enemyBox.size.x * 0.5f,
            enemyBox.position.y + enemyBox.size.y * 0.5f};
        const float knockDir = (enemyCenter.x >= playerCenter.x) ? 1.0f : -1.0f;

        // Detecta choque simultaneo (enemigo atacando o intentando danar al jugador en este frame)
        const bool enemyAttemptingDamage =
            enemy->isAttackThreatening() ||
            playerBox.findIntersection(enemyBox).has_value() ||
            (enemyAtkBox.has_value() && playerBox.findIntersection(*enemyAtkBox).has_value());
        const bool isParryClash = enemyAttemptingDamage && !enemy->isStunned();

        if (enemy->takeDamage(damage, knockDir, knockMultiplier, swingId))
        {
          if (isParryClash)
          {
            triggeredParry = true;
            // 1. Anula dano y otorga inmunidad breve (0.25 s) frente a este enemigo
            grantParryImmunity(enemy, 0.25f);
            // 2. Reembolsa +20 de estamina y aplica stun de 0.65 s si sobrevive
            player->restoreStamina(20.0f);
            if (!enemy->isDying())
            {
              enemy->applyParryStun(knockDir, 0.65f);
            }
            // 3. Destello blanco/dorado en el punto de choque y texto flotante "PARRY!"
            const sf::Vector2f clashPos{
                (playerCenter.x + enemyCenter.x) * 0.5f,
                (playerCenter.y + enemyCenter.y) * 0.5f - 6.0f};
            spawnDustEffect(clashPos, 2.35f, sf::Color(255, 245, 160));
            spawnFloatingText("PARRY!", {clashPos.x, clashPos.y - 24.0f}, sf::Color(255, 235, 95), 20, 0.90f);
          }
          else
          {
            landedNormalHit = true;
            const float dustScale = (comboStep == 3)
                ? (enemy->isBoss() ? 2.5f : 2.1f)
                : (enemy->isBoss() ? 2.0f : 1.6f);
            spawnDustEffect(enemyCenter, dustScale);
          }

          if (enemy->isDying())
          {
            const float scoreMult = (comboStep == 3) ? 1.5f : 1.0f;
            score += std::round(static_cast<float>(enemy->getScoreValue()) * scoreMult);
            if (comboStep == 3)
              finisherKill = true;
            if (enemy->isBoss())
              bossCooldownTimer = 2.5f;

            // Curacion al matar (Rally / Lifesteal): +1 HP hasta maxHP + destello verde
            if (player->heal(1))
            {
              SoundManager::play(SoundId::Heal, 66.0f);
              spawnFloatingText("+1 HP", {playerCenter.x, playerBox.position.y - 16.0f}, sf::Color(115, 255, 135), 16, 0.80f);
            }
          }
        }
      }

      if (triggeredParry)
      {
        SoundManager::play(SoundId::Parry, 86.0f);
        triggerScreenShake(6.5f, 0.16f);
        hitStopTimer = std::max(hitStopTimer, 0.040f);
        showComboBanner("PARRY! +20 STA", sf::Color(255, 235, 95), 20, 1.25f);
      }
      else if (landedNormalHit)
      {
        SoundManager::play(
            SoundId::Hit,
            comboStep == 3 ? 82.0f : 70.0f,
            comboStep == 3 ? 0.84f : 1.0f);
        if (comboStep == 3)
        {
          triggerScreenShake(7.0f, 0.18f);
          hitStopTimer = std::max(hitStopTimer, 0.052f);
          showComboBanner(
              finisherKill ? "COMBO x3! +50%" : "COMBO x3!",
              sf::Color(255, 110, 45),
              20,
              1.40f);
        }
        else if (comboStep == 2)
        {
          triggerScreenShake(4.0f, 0.11f);
          hitStopTimer = std::max(hitStopTimer, 0.030f);
          showComboBanner("COMBO x2", sf::Color(255, 225, 70), 19, 1.15f);
        }
        else
        {
          triggerScreenShake(2.5f, 0.08f);
          hitStopTimer = std::max(hitStopTimer, 0.018f);
        }
      }

      // Cajas destructibles de madera (Boxes/1..3): otorgan puntos y estamina
      for (auto &crate : crates)
      {
        if (crate.destroyed)
          continue;

        if (attackBox->findIntersection(crate.hitbox).has_value())
        {
          crate.destroyed = true;
          score += static_cast<float>(crate.scoreReward);
          player->restoreStamina(crate.staminaReward);
          const sf::Vector2f crateCenter{
              crate.hitbox.position.x + crate.hitbox.size.x * 0.5f,
              crate.hitbox.position.y + crate.hitbox.size.y * 0.5f};
          spawnDustEffect(crateCenter, 1.85f, sf::Color(235, 195, 130));
          spawnFloatingText("+25 STA", {crateCenter.x, crateCenter.y - 20.0f}, sf::Color(115, 240, 145), 15, 0.75f);
          SoundManager::play(SoundId::Hit, 64.0f, 1.12f);
          triggerScreenShake(2.2f, 0.07f);
        }
      }
    }

    // Santuario animado al final del nivel (Chest + Rune): curacion completa y +150 puntos
    if (!shrineClaimed)
    {
      const bool touchedShrine =
          playerBox.findIntersection(shrineHitbox).has_value() ||
          (attackBox.has_value() && attackBox->findIntersection(shrineHitbox).has_value());
      if (touchedShrine)
      {
        shrineClaimed = true;
        player->healFull();
        SoundManager::play(SoundId::Heal, 82.0f, 1.12f);
        score += 150.0f;
        const sf::Vector2f shrineCenter{
            shrineHitbox.position.x + shrineHitbox.size.x * 0.5f,
            shrineHitbox.position.y + shrineHitbox.size.y * 0.4f};
        spawnDustEffect(shrineCenter, 2.3f, sf::Color(175, 255, 120));
        spawnFloatingText("SANTUARIO! +150", {shrineCenter.x, shrineCenter.y - 26.0f}, sf::Color(180, 255, 115), 18, 1.35f);
        showComboBanner("VIDA COMPLETA!", sf::Color(120, 255, 140), 19, 1.40f);
        triggerScreenShake(3.5f, 0.10f);
      }
    }

    // =========================================================================
    // 2. COLISION / ATAQUE ENEMIGO -> JUGADOR
    //    Se omite por completo si el jugador esta rodando (Dodge Roll i-frames).
    // =========================================================================
    if (!player->isRollingNow())
    {
      for (Enemy *enemy : enemies)
      {
        if (enemy->isDying())
          continue;

        const sf::FloatRect freshPlayerBox = player->getHitbox();
        const sf::FloatRect enemyBox = enemy->getHitbox();
        const auto bodyIntersection = freshPlayerBox.findIntersection(enemyBox);
        const auto enemyAtkBox = enemy->getAttackHitbox();
        const bool hitByEnemyAttack =
            enemyAtkBox.has_value() && freshPlayerBox.findIntersection(*enemyAtkBox).has_value();

        if (!bodyIntersection.has_value() && !hitByEnemyAttack)
          continue;

        const float playerCenterX = freshPlayerBox.position.x + freshPlayerBox.size.x * 0.5f;
        const float enemyCenterX = enemyBox.position.x + enemyBox.size.x * 0.5f;
        const float dirX = (playerCenterX >= enemyCenterX) ? 1.0f : -1.0f;

        // 1. Separacion fisica inmediata si las hitboxes corporales se superponen
        if (bodyIntersection.has_value())
        {
          const float totalSeparation = bodyIntersection->size.x + 2.0f;
          const float halfSeparation = totalSeparation * 0.5f;

          const float playerBeforeX = player->getHitbox().position.x;
          player->displace(dirX * halfSeparation);
          const float playerMoved = std::abs(player->getHitbox().position.x - playerBeforeX);

          const float enemyNeeded = totalSeparation - playerMoved;
          const float enemyBeforeX = enemy->getHitbox().position.x;
          enemy->displace(-dirX * enemyNeeded);
          const float enemyMoved = std::abs(enemy->getHitbox().position.x - enemyBeforeX);

          const float remaining = totalSeparation - (playerMoved + enemyMoved);
          if (remaining > 0.0f)
          {
            player->displace(dirX * remaining);
          }
        }

        // 2. Aplica dano solo si el enemigo no fue parreado recientemente y puede danar
        const bool immuneFromParry = isParryImmune(enemy);
        const bool tookDamage = !immuneFromParry && enemy->canDealDamage() && player->takeDamage(1);
        if (tookDamage)
        {
          triggerScreenShake(4.5f, 0.12f);
          if (player->isDead())
          {
            Global::updateHighScore(static_cast<int>(score));
            break;
          }
        }

        // 3. Knockback mutuo y orientacion automatica hacia el enemigo (salvo si fue parreado)
        if (!player->isDead() && !immuneFromParry && (bodyIntersection.has_value() || tookDamage))
        {
          player->applyKnockback(dirX, 260.0f, -140.0f, true);
          enemy->applyRepulsion(-dirX, 130.0f);
        }
        break;
      }
    }

    // Aparicion del jefe del pantano al alcanzar cada multiplo de 120 puntos
    if (activeBoss == nullptr &&
        bossCooldownTimer <= 0.0f &&
        static_cast<int>(score) >= nextBossThreshold)
    {
      spawnEnemy(EnemyType::BattleTurtle);
      while (nextBossThreshold <= static_cast<int>(score))
        nextBossThreshold += 120;
    }

    // Refuerzos periodicos si baja la poblacion de enemigos en el recorrido
    const int maxRegular = (activeBoss != nullptr) ? 5 : 9;
    const int regularCount = countRegularEnemies();
    enemySpawnTimer += elapsed;

    if (regularCount < 3 && activeBoss == nullptr && enemySpawnTimer < enemySpawnInterval - 2.5f)
    {
      enemySpawnTimer = enemySpawnInterval - 2.5f;
    }

    if (enemySpawnTimer >= enemySpawnInterval)
    {
      enemySpawnTimer -= enemySpawnInterval;
      if (regularCount < maxRegular)
      {
        speedScale = std::min(1.50f, speedScale + 0.025f);
        spawnEnemy(pickNextRegularEnemyType());
      }
    }

    // Puntaje por supervivencia
    score += elapsed;
  }

  std::stringstream tmp;
  tmp << "PUNTAJE: " << static_cast<int>(score);
  if (scoreText)
    scoreText->setString(tmp.str());
}

void PlayScene::drawHeart(sf::RenderWindow &window, const sf::Vector2f &pos, bool filled) const
{
  // Corazon pixel art nitido 9x8 (interior 7x6 + borde oscuro de 1 px + brillo blanco de 1 px)
  static constexpr std::array<const char *, 8> pattern = {
      ".OO...OO.",
      "OHRO.ORRO",
      "ORRRORRSO",
      "ORRRRRRSO",
      ".ORRRRSO.",
      "..ORRSO..",
      "...OSO...",
      "....O...."};

  constexpr float pixelSize = 2.0f; // escala entera 2x -> 18x16 px
  const float originX = std::floor(pos.x);
  const float originY = std::floor(pos.y);

  const sf::Color outlineColor(22, 14, 22, 240);
  const sf::Color fillColor = filled ? sf::Color(220, 32, 52) : sf::Color(58, 56, 66, 215);
  const sf::Color shadeColor = filled ? sf::Color(166, 18, 38) : sf::Color(42, 40, 48, 215);
  const sf::Color shineColor = filled ? sf::Color(255, 242, 242) : sf::Color(74, 72, 82, 215);

  sf::RectangleShape pixel({pixelSize, pixelSize});
  for (std::size_t row = 0; row < pattern.size(); ++row)
  {
    for (std::size_t col = 0; col < 9; ++col)
    {
      const char cell = pattern[row][col];
      if (cell == '.')
        continue;

      switch (cell)
      {
        case 'O':
          pixel.setFillColor(outlineColor);
          break;
        case 'H':
          pixel.setFillColor(shineColor);
          break;
        case 'S':
          pixel.setFillColor(shadeColor);
          break;
        case 'R':
        default:
          pixel.setFillColor(fillColor);
          break;
      }

      pixel.setPosition({originX + static_cast<float>(col) * pixelSize,
                         originY + static_cast<float>(row) * pixelSize});
      window.draw(pixel);
    }
  }
}

void PlayScene::drawStaminaBar(sf::RenderWindow &window) const
{
  if (player == nullptr)
    return;

  constexpr float barWidth = 84.0f;
  constexpr float barHeight = 8.0f;
  constexpr float border = 2.0f;
  const float barX = std::floor(windowWidth - 12.0f - barWidth);
  constexpr float barY = 30.0f;

  // Marco pixel art oscuro (multiplo entero 2 px)
  sf::RectangleShape frame({barWidth + border * 2.0f, barHeight + border * 2.0f});
  frame.setPosition({barX - border, barY - border});
  frame.setFillColor(sf::Color(22, 14, 22, 240));
  window.draw(frame);

  sf::RectangleShape bg({barWidth, barHeight});
  bg.setPosition({barX, barY});
  bg.setFillColor(sf::Color(34, 42, 36, 230));
  window.draw(bg);

  const float ratio = std::clamp(player->getStamina() / std::max(1.0f, player->getMaxStamina()), 0.0f, 1.0f);
  const float fillWidth = std::floor(barWidth * ratio * 0.5f) * 2.0f; // cuantizado a 2 px nitidos
  if (fillWidth > 0.0f)
  {
    const bool lowStamina = (player->getStamina() < 20.0f);
    const sf::Color mainGreen = lowStamina ? sf::Color(225, 165, 45) : sf::Color(48, 200, 92);
    const sf::Color topHighlight = lowStamina ? sf::Color(255, 220, 120) : sf::Color(132, 248, 158);
    const sf::Color bottomShade = lowStamina ? sf::Color(165, 110, 24) : sf::Color(28, 138, 62);

    sf::RectangleShape fill({fillWidth, barHeight});
    fill.setPosition({barX, barY});
    fill.setFillColor(mainGreen);
    window.draw(fill);

    sf::RectangleShape hi({fillWidth, 2.0f});
    hi.setPosition({barX, barY});
    hi.setFillColor(topHighlight);
    window.draw(hi);

    sf::RectangleShape lo({fillWidth, 2.0f});
    lo.setPosition({barX, barY + barHeight - 2.0f});
    lo.setFillColor(bottomShade);
    window.draw(lo);
  }
}

void PlayScene::drawBossHud(sf::RenderWindow &window) const
{
  if (activeBoss == nullptr || activeBoss->isDying())
    return;

  constexpr float barWidth = 200.0f;
  constexpr float barHeight = 10.0f;
  const float barX = (windowWidth - barWidth) * 0.5f;
  constexpr float barY = 22.0f;

  sf::RectangleShape barBg({barWidth, barHeight});
  barBg.setPosition({barX, barY});
  barBg.setFillColor(sf::Color(25, 18, 22, 220));
  barBg.setOutlineThickness(1.5f);
  barBg.setOutlineColor(sf::Color(235, 195, 70));

  const float hpRatio = std::clamp(
      static_cast<float>(activeBoss->getHP()) / static_cast<float>(std::max(1, activeBoss->getMaxHP())),
      0.0f,
      1.0f);

  sf::RectangleShape barFill({barWidth * hpRatio, barHeight});
  barFill.setPosition({barX, barY});
  barFill.setFillColor(sf::Color(210, 35, 50));

  window.draw(barBg);
  window.draw(barFill);

  if (bossNameText)
  {
    sf::Text label = *bossNameText;
    label.setString(activeBoss->getDisplayName());
    label.setPosition({std::floor((windowWidth - label.getLocalBounds().size.x) * 0.5f), 2.0f});
    window.draw(label);
  }
}

void PlayScene::drawPauseOverlay(sf::RenderWindow &window) const
{
  // Velo oscuro semitransparente sobre toda la ventana (576x324)
  sf::RectangleShape veil({windowWidth, windowHeight});
  veil.setFillColor(sf::Color(10, 14, 12, 185));
  window.draw(veil);

  // Panel centrado estilo pixel art con borde doble (coordenadas enteras)
  constexpr float panelX = 76.0f;
  constexpr float panelY = 30.0f;
  constexpr float panelW = 424.0f;
  constexpr float panelH = 242.0f;

  sf::RectangleShape outerDark({panelW + 8.0f, panelH + 8.0f});
  outerDark.setPosition({panelX - 4.0f, panelY - 4.0f});
  outerDark.setFillColor(sf::Color(14, 10, 16, 248));
  window.draw(outerDark);

  sf::RectangleShape outerGold({panelW + 4.0f, panelH + 4.0f});
  outerGold.setPosition({panelX - 2.0f, panelY - 2.0f});
  outerGold.setFillColor(sf::Color(175, 205, 95));
  window.draw(outerGold);

  sf::RectangleShape innerDark({panelW, panelH});
  innerDark.setPosition({panelX, panelY});
  innerDark.setFillColor(sf::Color(18, 14, 20, 248));
  window.draw(innerDark);

  sf::RectangleShape panelBg({panelW - 4.0f, panelH - 4.0f});
  panelBg.setPosition({panelX + 2.0f, panelY + 2.0f});
  panelBg.setFillColor(sf::Color(20, 30, 24, 244));
  window.draw(panelBg);

  // Remaches pixel art en las 4 esquinas interiores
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
    window.draw(rivet);
  }

  if (pixelFontRef == nullptr)
    return;

  // Titulo "PAUSA" en pixelated.ttf
  sf::Text title(*pixelFontRef, "PAUSA", 34);
  title.setFillColor(sf::Color(255, 225, 70));
  title.setOutlineColor(sf::Color::Black);
  title.setOutlineThickness(1.5f);
  const sf::FloatRect titleBounds = title.getLocalBounds();
  title.setPosition({
      std::floor((windowWidth - titleBounds.size.x) * 0.5f - titleBounds.position.x),
      panelY + 8.0f});
  window.draw(title);

  // Divisor horizontal pixel art bajo el titulo
  sf::RectangleShape divider({panelW - 40.0f, 2.0f});
  divider.setPosition({panelX + 20.0f, panelY + 50.0f});
  divider.setFillColor(sf::Color(110, 140, 75, 210));
  window.draw(divider);

  // Etiquetas de las 4 opciones
  const int volPercent = static_cast<int>(std::lround(Global::masterVolume));
  const bool muted = Global::isMuted || volPercent <= 0;
  const std::string volumeLabel = Global::isMuted
      ? "VOLUMEN: SILENCIADO"
      : ("VOLUMEN: < " + std::to_string(volPercent) + "% >");

  const std::array<std::string, 4> labels = {
      "CONTINUAR",
      volumeLabel,
      "REINICIAR",
      "VOLVER AL MENU"};

  constexpr float rowStartY = panelY + 64.0f;
  constexpr float rowStepY = 40.0f;

  for (int i = 0; i < 4; ++i)
  {
    const bool selected = (i == pauseSelectedIndex);
    const float rowY = rowStartY + static_cast<float>(i) * rowStepY;

    if (selected)
    {
      sf::RectangleShape rowHighlight({panelW - 28.0f, 30.0f});
      rowHighlight.setPosition({panelX + 14.0f, rowY - 3.0f});
      rowHighlight.setFillColor(sf::Color(42, 68, 46, 205));
      rowHighlight.setOutlineThickness(1.0f);
      rowHighlight.setOutlineColor(sf::Color(185, 215, 100, 210));
      window.draw(rowHighlight);
    }

    const std::string display = (selected ? "> " : "  ") + labels[static_cast<std::size_t>(i)];
    sf::Text opt(*pixelFontRef, display, 19);
    opt.setOutlineColor(sf::Color::Black);
    opt.setOutlineThickness(1.0f);
    if (selected)
    {
      opt.setFillColor((i == 1 && Global::isMuted) ? sf::Color(255, 140, 110) : sf::Color(255, 230, 80));
    }
    else
    {
      opt.setFillColor((i == 1 && Global::isMuted) ? sf::Color(190, 110, 105) : sf::Color(210, 224, 210));
    }
    const sf::FloatRect ob = opt.getLocalBounds();
    opt.setPosition({
        panelX + 24.0f,
        std::floor(rowY + (24.0f - ob.size.y) * 0.5f - ob.position.y - 1.0f)});
    window.draw(opt);

    // Barra visual pixel art de volumen (10 segmentos) junto a la opcion de audio
    if (i == 1)
    {
      constexpr int segments = 10;
      constexpr float segW = 6.0f;
      constexpr float segH = 12.0f;
      constexpr float segGap = 2.0f;
      constexpr float barTotalW = segments * segW + (segments - 1) * segGap;
      const float barX = panelX + panelW - 24.0f - barTotalW;
      const float barY = rowY + 6.0f;

      sf::RectangleShape barFrame({barTotalW + 4.0f, segH + 4.0f});
      barFrame.setPosition({barX - 2.0f, barY - 2.0f});
      barFrame.setFillColor(sf::Color(16, 12, 18, 240));
      window.draw(barFrame);

      const int filledSegments = muted ? 0 : std::clamp(volPercent / 10, 0, segments);
      sf::RectangleShape seg({segW, segH});
      for (int s = 0; s < segments; ++s)
      {
        seg.setPosition({barX + static_cast<float>(s) * (segW + segGap), barY});
        if (s < filledSegments)
        {
          seg.setFillColor(selected ? sf::Color(105, 230, 120) : sf::Color(60, 190, 95));
        }
        else
        {
          seg.setFillColor(sf::Color(46, 52, 48, 225));
        }
        window.draw(seg);
      }
    }
  }

  // Pie breve con controles de navegacion del menu de pausa
  sf::Text hint(*pixelFontRef, "ARRIBA/ABAJO: Mover  |  IZQ/DER: Volumen  |  ENTER: Elegir  |  M: Mutear", 14);
  hint.setFillColor(sf::Color(220, 234, 215));
  hint.setOutlineColor(sf::Color::Black);
  hint.setOutlineThickness(1.0f);
  hint.setPosition({std::floor((windowWidth - hint.getLocalBounds().size.x) * 0.5f), panelY + panelH + 14.0f});
  window.draw(hint);
}

void PlayScene::draw(sf::RenderWindow &window)
{
  // Capa 1 (cielo) en la vista por defecto para evitar bordes negros durante el screen shake
  window.setView(window.getDefaultView());
  if (!parallaxLayers.empty())
  {
    parallaxLayers[0].sprite.setPosition({0.0f, 0.0f});
    window.draw(parallaxLayers[0].sprite);
  }

  // Vista del mundo con scroll lateral y sacudida de camara (screen shake)
  window.setView(worldView);

  // 1. Capas parallax 2..5 vinculadas a la posicion X de la camara (ancladas al viewport actual)
  const float camLeft = cameraX - windowWidth * 0.5f;
  for (std::size_t i = 1; i < parallaxLayers.size(); ++i)
  {
    auto &layer = parallaxLayers[i];
    float wrapped = std::fmod(-camLeft * layer.factor, windowWidth);
    if (wrapped > 0.0f)
      wrapped -= windowWidth;

    const float baseX = camLeft + wrapped;
    layer.sprite.setPosition({baseX - windowWidth, 0.0f});
    window.draw(layer.sprite);
    layer.sprite.setPosition({baseX, 0.0f});
    window.draw(layer.sprite);
    layer.sprite.setPosition({baseX + windowWidth, 0.0f});
    window.draw(layer.sprite);
  }

  // 2. Arboles y sauces de fondo
  for (const auto &prop : bgProps)
    window.draw(prop);

  // 3. Suelo continuo (2304 px) y 7 plataformas elevadas
  for (const auto &terrain : terrains)
    terrain.draw(window);

  // 4. Vallas, carteles, arbustos, cajas destructibles y santuario animado
  for (const auto &prop : fgProps)
    window.draw(prop);

  for (const auto &crate : crates)
  {
    if (!crate.destroyed)
      window.draw(crate.sprite);
  }

  if (chestSprite)
    window.draw(*chestSprite);
  if (!shrineClaimed && runeSprite)
    window.draw(*runeSprite);

  // 5. Entidades (jugador, enemigos distribuidos y jefe)
  BaseScene::draw(window);

  // 6. Efectos de polvo / destello de Parry y textos flotantes en mundo
  for (const auto &fx : dustEffects)
    window.draw(fx.sprite);

  for (const auto &ft : floatingTexts)
  {
    sf::Text txt = ft.text;
    const float fadeRatio = std::clamp(ft.timer / 0.30f, 0.0f, 1.0f);
    const std::uint8_t alpha = static_cast<std::uint8_t>(255.0f * fadeRatio);
    sf::Color fill = txt.getFillColor();
    fill.a = alpha;
    txt.setFillColor(fill);
    txt.setOutlineColor(sf::Color(0, 0, 0, alpha));
    window.draw(txt);
  }

  // 7. HUD fijo en pantalla usando window.getDefaultView()
  window.setView(window.getDefaultView());

  if (scoreText)
    window.draw(*scoreText);

  if (comboText && comboHudTimer > 0.0f && comboHudDuration > 0.0f)
  {
    sf::Text banner = *comboText;
    const float fadeRatio = std::clamp(comboHudTimer / 0.35f, 0.0f, 1.0f);
    const std::uint8_t alpha = static_cast<std::uint8_t>(255.0f * fadeRatio);
    sf::Color fill = banner.getFillColor();
    fill.a = alpha;
    banner.setFillColor(fill);
    banner.setOutlineColor(sf::Color(0, 0, 0, alpha));

    const float age = comboHudDuration - comboHudTimer;
    const float pop = (age < 0.09f) ? (1.18f - (age / 0.09f) * 0.18f) : 1.0f;
    banner.setScale({pop, pop});
    window.draw(banner);
  }

  drawBossHud(window);

  if (player != nullptr)
  {
    const int maxHearts = player->getMaxHP();
    const int currentHP = player->getHP();
    constexpr float heartWidth = 18.0f;   // 9 * 2 px
    constexpr float heartSpacing = 22.0f; // 4 px de separacion entera
    const float totalWidth = static_cast<float>(maxHearts - 1) * heartSpacing + heartWidth;
    const float startX = windowWidth - 12.0f - totalWidth;
    constexpr float heartY = 10.0f;

    for (int i = 0; i < maxHearts; ++i)
    {
      drawHeart(window, {startX + static_cast<float>(i) * heartSpacing, heartY}, i < currentHP);
    }

    drawStaminaBar(window);
  }

  // 8. Overlay de pausa fijo sobre la vista por defecto cuando el juego esta pausado
  if (isPaused)
  {
    drawPauseOverlay(window);
  }
}
