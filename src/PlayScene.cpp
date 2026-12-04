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

  // Precalienta Coin.png en ResourceManager para el premio final
  (void)rm.getTexture("./assets/swamp-game-tileset/4 Animated objects/Coin.png");

  scoreText.emplace(*pixelFontRef, "PUNTAJE: 0", 21);
  scoreText->setFillColor(sf::Color::White);
  scoreText->setOutlineColor(sf::Color::Black);
  scoreText->setOutlineThickness(1.5f);
  scoreText->setPosition({10.0f, 6.0f});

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

  // Coloca la cantidad fija y contada de enemigos a lo largo de las zonas 1..3 (sin respawn infinito)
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

  // Reserva capacidad exacta para evitar realocaciones (suelo + 6 plataformas + 1 plataforma temporal de jefe)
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

  auto addPlatform = [&](float x, float y, int tilesX, bool initiallyActive = true) -> std::size_t {
    terrains.emplace_back(
        sf::Vector2f{x, y},
        tilesX,
        "./assets/swamp-game-tileset/1 Tiles/Tile_07.png",
        "./assets/swamp-game-tileset/1 Tiles/Tile_08.png",
        "./assets/swamp-game-tileset/1 Tiles/Tile_09.png",
        true,
        16.0f);
    terrains.back().setActive(initiallyActive);
    return terrains.size() - 1;
  };

  // 6 plataformas elevadas one-way en las Zonas 1..3 (0..1728)
  addPlatform(192.0f, 196.0f, 4);  // Zona 1: baja (192..320)
  addPlatform(416.0f, 136.0f, 4);  // Zona 1-2: alta (416..544)
  addPlatform(672.0f, 196.0f, 4);  // Zona 2: baja (672..800)
  addPlatform(928.0f, 140.0f, 5);  // Zona 2: alta (928..1088)
  addPlatform(1216.0f, 196.0f, 4); // Zona 3: baja (1216..1344)
  addPlatform(1440.0f, 134.0f, 4); // Zona 3: alta sobre Battle Turtle (1440..1568)

  // Plataforma temporal central de la sala del jefe Centipede (1952..2080, y = 198):
  // aparece solo durante Centipede_attack4 y su aturdimiento por choque contra pared
  bossTempPlatformIndex = addPlatform(1952.0f, 198.0f, 4, false);

  // Decoracion ambiental del pantano
  auto addProp = [&](std::vector<sf::Sprite> &target, const char *path, float x, float surfaceY) {
    const sf::Texture &tex = rm.getTexture(path);
    sf::Sprite prop(tex);
    prop.setPosition({x, surfaceY - static_cast<float>(tex.getSize().y)});
    target.push_back(prop);
  };

  // Sauces y arboles de fondo en las 4 zonas
  addProp(bgProps, "./assets/swamp-game-tileset/3 Objects/Willows/1.png", -12.0f, groundTopY);
  addProp(bgProps, "./assets/swamp-game-tileset/3 Objects/Trees/1.png", 265.0f, groundTopY);
  addProp(bgProps, "./assets/swamp-game-tileset/3 Objects/Trees/2.png", 545.0f, groundTopY);
  addProp(bgProps, "./assets/swamp-game-tileset/3 Objects/Willows/2.png", 760.0f, groundTopY);
  addProp(bgProps, "./assets/swamp-game-tileset/3 Objects/Trees/3.png", 1075.0f, groundTopY);
  addProp(bgProps, "./assets/swamp-game-tileset/3 Objects/Trees/1.png", 1365.0f, groundTopY);
  addProp(bgProps, "./assets/swamp-game-tileset/3 Objects/Willows/3.png", 1605.0f, groundTopY);
  addProp(bgProps, "./assets/swamp-game-tileset/3 Objects/Trees/2.png", 1810.0f, groundTopY);
  addProp(bgProps, "./assets/swamp-game-tileset/3 Objects/Willows/1.png", 2180.0f, groundTopY);

  // Vallas, senales y arbustos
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
  addProp(fgProps, "./assets/swamp-game-tileset/3 Objects/Pointers/1.png", 1700.0f, groundTopY);
  addProp(fgProps, "./assets/swamp-game-tileset/3 Objects/Bushes/5.png", 2245.0f, groundTopY);

  // Cajas destructibles de madera (Boxes/1..3) distribuidas en las Zonas 1..3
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
  addCrate("./assets/swamp-game-tileset/3 Objects/Boxes/1.png", 1140.0f, groundTopY);
  addCrate("./assets/swamp-game-tileset/3 Objects/Boxes/2.png", 1350.0f, groundTopY);
  addCrate("./assets/swamp-game-tileset/3 Objects/Boxes/3.png", 1500.0f, 134.0f);

  // Santuario de curacion justo antes de la sala del jefe (x = 1650): vida completa + 150 pts
  const sf::Texture &chestTex = rm.getTexture("./assets/swamp-game-tileset/4 Animated objects/Chest.png");
  chestSprite.emplace(chestTex);
  chestAnim.setAnim(&chestTex, 4, 0.12f);
  chestAnim.updateAnim(0.0f, true, true, false);
  chestSprite->setTextureRect(chestAnim.uvRect);
  chestSprite->setPosition({1648.0f, groundTopY - 32.0f});

  const sf::Texture &runeTex = rm.getTexture("./assets/swamp-game-tileset/4 Animated objects/Rune.png");
  runeSprite.emplace(runeTex);
  runeAnim.setAnim(&runeTex, 4, 0.14f);
  runeAnim.updateAnim(0.0f, true, true, true);
  runeSprite->setTextureRect(runeAnim.uvRect);
  runeSprite->setScale({1.3f, 1.3f});
  runeBaseX = 1654.0f;
  runeBaseY = groundTopY - 56.0f;
  runeSprite->setPosition({runeBaseX, runeBaseY});

  shrineHitbox = sf::FloatRect({1644.0f, groundTopY - 58.0f}, {40.0f, 58.0f});
}

void PlayScene::populateLevelEnemies()
{
  // Poblacion fija y curada en las Zonas 1..3 (sin respawn infinito).
  // Cada enemigo respeta su limite antes de la sala del jefe (x < 1712).
  auto placeLimited = [&](EnemyType type, const sf::Vector2f &pos, float minX, float maxX) {
    Enemy *e = spawnEnemy(type, pos);
    if (e != nullptr)
      e->setHorizontalBounds(minX, maxX);
  };

  // Zona 1 (0..576)
  placeLimited(EnemyType::Hyena, {395.0f, groundTopY}, 0.0f, bossRoomStartX - 16.0f);
  placeLimited(EnemyType::Vulture, {475.0f, 92.0f}, 0.0f, bossRoomStartX - 16.0f);

  // Zona 2 (576..1152)
  placeLimited(EnemyType::Scorpio, {730.0f, groundTopY}, 0.0f, bossRoomStartX - 16.0f);
  placeLimited(EnemyType::Mummy, {985.0f, 140.0f}, 0.0f, bossRoomStartX - 16.0f);
  placeLimited(EnemyType::Hyena, {1055.0f, groundTopY}, 0.0f, bossRoomStartX - 16.0f);

  // Zona 3 (1152..1728): antesala y guardian de elite Battle Turtle con doble canon
  placeLimited(EnemyType::Vulture, {1245.0f, 84.0f}, 0.0f, bossRoomStartX - 16.0f);
  placeLimited(EnemyType::Scorpio, {1310.0f, groundTopY}, 0.0f, bossRoomStartX - 16.0f);
  placeLimited(EnemyType::Mummy, {1475.0f, 134.0f}, 0.0f, bossRoomStartX - 16.0f);
  placeLimited(EnemyType::BattleTurtle, {1510.0f, groundTopY}, 1180.0f, 1695.0f);
}

Enemy *PlayScene::spawnEnemy(EnemyType type, const sf::Vector2f &fixedSpawnPos)
{
  const sf::Vector2f avoidPos = (player != nullptr) ? player->getPosition() : sf::Vector2f{90.0f, 213.0f};
  auto enemy = std::make_unique<Enemy>(type, avoidPos, 1.0f, &terrains, worldWidth, fixedSpawnPos);
  Enemy *rawEnemy = enemy.get();
  if (player != nullptr)
    rawEnemy->setTargetPosition(player->getCenter());

  enemies.push_back(rawEnemy);
  if (rawEnemy->isBoss())
    activeBoss = rawEnemy;

  add(std::move(enemy));
  return rawEnemy;
}

void PlayScene::enterBossRoom()
{
  if (bossRoomLocked)
    return;

  bossRoomLocked = true;
  bossSpawned = true;
  bossDisplayedHpRatio = 1.0f;

  // Encierra al jugador dentro de la sala dedicada de 576x324 (1728..2304)
  if (player != nullptr)
    player->setHorizontalBounds(bossRoomStartX + 8.0f, worldWidth);

  // Ningun enemigo exterior puede entrar en la sala del jefe
  for (Enemy *e : enemies)
  {
    if (!e->isBoss())
      e->setHorizontalBounds(0.0f, bossRoomStartX - 24.0f);
  }

  // Elimina proyectiles remanentes fuera de la sala
  projectiles.clear();

  // Invoca al jefe final Centipede en el extremo derecho de la arena
  Enemy *boss = spawnEnemy(EnemyType::Centipede, {2175.0f, groundTopY});
  if (boss != nullptr)
  {
    boss->setHorizontalBounds(bossRoomStartX + 8.0f, worldWidth);
    activeBoss = boss;
  }

  triggerScreenShake(5.5f, 0.26f);
  SoundManager::play(SoundId::Hurt, 76.0f, 0.56f);
  showComboBanner("JEFE FINAL: CENTIPEDE", sf::Color(255, 195, 80), 20, 2.1f);
}

void PlayScene::spawnVictoryCoin(float worldX)
{
  if (victoryCoinSpawned)
    return;

  auto &rm = ResourceManager::getInstance();
  const sf::Texture &coinTex = rm.getTexture("./assets/swamp-game-tileset/4 Animated objects/Coin.png");
  victoryCoinSprite.emplace(coinTex);
  victoryCoinAnim.setAnim(&coinTex, 4, 0.11f);
  victoryCoinAnim.updateAnim(0.0f, true, true, true);
  victoryCoinSprite->setTextureRect(victoryCoinAnim.uvRect);
  victoryCoinSprite->setOrigin({5.0f, 5.0f});
  victoryCoinSprite->setScale({2.4f, 2.4f});

  victoryCoinBaseX = std::clamp(worldX, bossRoomStartX + 96.0f, worldWidth - 96.0f);
  victoryCoinBaseY = groundTopY - 26.0f;
  victoryCoinBobTime = 0.0f;
  victoryCoinSprite->setPosition({victoryCoinBaseX, victoryCoinBaseY});
  victoryCoinHitbox = sf::FloatRect({victoryCoinBaseX - 14.0f, victoryCoinBaseY - 14.0f}, {28.0f, 28.0f});
  victoryCoinSpawned = true;

  spawnDustEffect({victoryCoinBaseX, victoryCoinBaseY}, 2.4f, sf::Color(255, 240, 120));
  spawnFloatingText("RECOGE LA MONEDA!", {victoryCoinBaseX, victoryCoinBaseY - 30.0f}, sf::Color(255, 232, 85), 18, 1.8f);
  showComboBanner("CENTIPEDE DERROTADO!", sf::Color(140, 255, 150), 20, 2.2f);
  SoundManager::play(SoundId::Heal, 82.0f, 1.08f);
}

void PlayScene::spawnProjectile(const ProjectileSpawnRequest &req)
{
  auto &rm = ResourceManager::getInstance();
  const sf::Texture &tex = rm.getTexture(req.texturePath);
  const sf::Vector2u sz = tex.getSize();
  const int w = static_cast<int>(sz.x);
  const int h = static_cast<int>(sz.y);

  sf::Sprite sp(tex);
  // Bullet1..4 apuntan nativamente hacia la IZQUIERDA; se invierten horizontalmente al disparar a la derecha
  if (req.faceRight)
    sp.setTextureRect(sf::IntRect({w, 0}, {-w, h}));
  else
    sp.setTextureRect(sf::IntRect({0, 0}, {w, h}));

  sp.setOrigin({static_cast<float>(w) * 0.5f, static_cast<float>(h) * 0.5f});
  constexpr float scale = 1.35f;
  sp.setScale({scale, scale});
  sp.setPosition(req.position);

  const float hbW = std::max(8.0f, static_cast<float>(w) * scale * 0.78f);
  const float hbH = std::max(8.0f, static_cast<float>(h) * scale * 0.78f);
  sf::FloatRect hb({req.position.x - hbW * 0.5f, req.position.y - hbH * 0.5f}, {hbW, hbH});

  projectiles.push_back(Projectile{
      std::move(sp),
      req.velocity,
      hb,
      false,
      true,
      req.isBackgroundLayer,
      3.2f,
      req.owner});

  spawnDustEffect(
      req.position,
      req.isBackgroundLayer ? 0.80f : 0.95f,
      req.isBackgroundLayer ? sf::Color(215, 175, 115) : sf::Color(255, 220, 140));
  SoundManager::play(SoundId::Hit, req.isBackgroundLayer ? 48.0f : 58.0f, req.isBackgroundLayer ? 1.14f : 1.34f);
}

void PlayScene::spawnDustEffect(const sf::Vector2f &centerPos, float scale, const sf::Color &tint)
{
  if (dustTexture == nullptr)
    return;

  DustEffect fx{sf::Sprite(*dustTexture), Animation(dustTexture, 6, 0.055f)};
  fx.anim.updateAnim(0.0f, true, true, false);
  fx.sprite.setTextureRect(fx.anim.uvRect);
  fx.sprite.setOrigin({19.0f, 4.0f});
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
  if (bossRoomLocked)
  {
    const float smoothFactor = std::min(1.0f, 6.5f * elapsed);
    cameraX += (bossArenaCenterX - cameraX) * smoothFactor;
    if (std::abs(bossArenaCenterX - cameraX) < 0.5f)
      cameraX = bossArenaCenterX;
  }
  else if (player != nullptr)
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

void PlayScene::updateProjectiles(float elapsed,
                                  const sf::FloatRect &playerBox,
                                  const std::optional<sf::FloatRect> &attackBox)
{
  for (auto &proj : projectiles)
  {
    if (!proj.active)
      continue;

    proj.lifetime -= elapsed;
    if (proj.lifetime <= 0.0f)
    {
      proj.active = false;
      continue;
    }

    proj.sprite.move(proj.velocity * elapsed);
    const sf::Vector2f pos = proj.sprite.getPosition();
    proj.hitbox.position = {pos.x - proj.hitbox.size.x * 0.5f, pos.y - proj.hitbox.size.y * 0.5f};

    // Destruccion al salir de los limites del nivel o impactar el suelo
    const float maxAllowedX = bossRoomLocked ? worldWidth : (bossRoomStartX + 40.0f);
    if (pos.x < -20.0f || pos.x > maxAllowedX || pos.y < -30.0f || pos.y > groundTopY + 4.0f)
    {
      if (pos.y > groundTopY + 4.0f)
        spawnDustEffect({pos.x, groundTopY - 2.0f}, 0.9f, sf::Color(220, 195, 145));
      proj.active = false;
      continue;
    }

    // 1. PARRY / DESVIO DE PROYECTIL (evaluado ANTES del dano al jugador)
    if (!proj.reflected && attackBox.has_value() && attackBox->findIntersection(proj.hitbox).has_value())
    {
      proj.reflected = true;
      proj.velocity = {-proj.velocity.x * 1.38f, -proj.velocity.y * 1.38f};
      proj.lifetime = 2.4f;

      const sf::Vector2u sz = proj.sprite.getTexture().getSize();
      const int w = static_cast<int>(sz.x);
      const int h = static_cast<int>(sz.y);
      const bool goingRight = (proj.velocity.x >= 0.0f);
      const bool goingDown = (proj.velocity.y > 10.0f);
      const int left = goingRight ? w : 0;
      const int rectW = goingRight ? -w : w;
      const int top = goingDown ? h : 0;
      const int rectH = goingDown ? -h : h;
      proj.sprite.setTextureRect(sf::IntRect({left, top}, {rectW, rectH}));
      proj.sprite.setColor(sf::Color(255, 245, 150));

      player->restoreStamina(15.0f);
      SoundManager::play(SoundId::Parry, 82.0f, 1.08f);
      triggerScreenShake(4.8f, 0.12f);
      hitStopTimer = std::max(hitStopTimer, 0.030f);
      spawnDustEffect(pos, 1.9f, sf::Color(255, 245, 160));
      spawnFloatingText("PARRY!", {pos.x, pos.y - 22.0f}, sf::Color(255, 235, 95), 18, 0.85f);
      showComboBanner("PROYECTIL DESVIADO!", sf::Color(255, 235, 95), 18, 1.15f);
      continue;
    }

    // 2. Proyectil desviado golpea a los enemigos (con bonificacion de Parry Kill x2)
    if (proj.reflected)
    {
      for (Enemy *enemy : enemies)
      {
        if (enemy->isDying())
          continue;

        const sf::FloatRect enemyBox = enemy->getHitbox();
        if (!proj.hitbox.findIntersection(enemyBox).has_value())
          continue;

        const float knockDir = (proj.velocity.x >= 0.0f) ? 1.0f : -1.0f;
        enemy->markParryBonus(2.0f);
        if (enemy->takeDamage(3, knockDir, 1.35f, 0))
        {
          SoundManager::play(SoundId::Hit, 80.0f, 0.92f);
          triggerScreenShake(5.0f, 0.13f);
          spawnDustEffect(pos, 2.0f, sf::Color(255, 235, 125));

          if (enemy->isDying())
          {
            const int pts = enemy->getScoreValue() * 2;
            score += static_cast<float>(pts);
            spawnFloatingText(
                "+" + std::to_string(pts) + " PARRY KILL!",
                {enemyBox.position.x + enemyBox.size.x * 0.5f, enemyBox.position.y - 24.0f},
                sf::Color(255, 230, 75),
                18,
                1.15f);
            showComboBanner("PARRY KILL! x2", sf::Color(255, 230, 75), 20, 1.35f);

            if (player->heal(1))
            {
              SoundManager::play(SoundId::Heal, 66.0f);
              const sf::Vector2f pc = player->getCenter();
              spawnFloatingText("+1 HP", {pc.x, playerBox.position.y - 16.0f}, sf::Color(115, 255, 135), 16, 0.80f);
            }
          }
        }

        proj.active = false;
        break;
      }
      continue;
    }

    // 3. Proyectil enemigo impacta al jugador (se esquiva rodando gracias a los i-frames)
    if (!player->isDead() && !player->isRollingNow() && playerBox.findIntersection(proj.hitbox).has_value())
    {
      proj.active = false;
      spawnDustEffect(pos, 1.5f, sf::Color(255, 165, 110));
      if (player->takeDamage(1))
      {
        const float dirX = (proj.velocity.x >= 0.0f) ? 1.0f : -1.0f;
        player->applyKnockback(dirX, 220.0f, -120.0f, true);
        triggerScreenShake(4.2f, 0.12f);
      }
    }
  }

  projectiles.erase(
      std::remove_if(
          projectiles.begin(),
          projectiles.end(),
          [](const Projectile &p) { return !p.active; }),
      projectiles.end());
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

  if (justPressedPause && player != nullptr && !player->isDead() && !victoryTriggered)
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

  bossGateAnimTime += elapsed;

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

  // Comprueba entrada a la sala final del jefe (x >= 1728)
  if (!bossRoomLocked && player != nullptr && !player->isDead() &&
      player->getCenter().x >= bossRoomStartX + 18.0f)
  {
    enterBossRoom();
  }

  // Actualiza objetivo de persecucion para todos los enemigos
  if (player != nullptr)
  {
    const sf::Vector2f playerCenter = player->getCenter();
    for (Enemy *enemy : enemies)
      enemy->setTargetPosition(playerCenter);
  }

  // Actualiza entidades (Character y Enemies)
  BaseScene::update(elapsed);

  // Recolecta proyectiles disparados por Battle Turtle
  for (Enemy *enemy : enemies)
  {
    auto spawned = enemy->consumePendingProjectiles();
    for (const auto &req : spawned)
      spawnProjectile(req);
  }

  // Sincroniza plataforma temporal y eventos especiales del jefe Centipede
  if (activeBoss != nullptr && activeBoss->getType() == EnemyType::Centipede)
  {
    const float targetHpRatio = std::clamp(
        static_cast<float>(activeBoss->getHP()) / static_cast<float>(std::max(1, activeBoss->getMaxHP())),
        0.0f,
        1.0f);
    if (bossDisplayedHpRatio > targetHpRatio)
      bossDisplayedHpRatio = std::max(targetHpRatio, bossDisplayedHpRatio - 0.55f * elapsed);
    else
      bossDisplayedHpRatio = targetHpRatio;

    const bool shouldShowTempPlatform = activeBoss->wantsTemporaryBossPlatform();
    if (bossTempPlatformIndex < terrains.size())
    {
      terrains[bossTempPlatformIndex].setActive(shouldShowTempPlatform);
      if (shouldShowTempPlatform != bossTempPlatformWasActive)
      {
        bossTempPlatformWasActive = shouldShowTempPlatform;
        const sf::Color puffColor = shouldShowTempPlatform
            ? sf::Color(160, 245, 130)
            : sf::Color(180, 190, 170);
        for (float px = 1968.0f; px <= 2064.0f; px += 32.0f)
          spawnDustEffect({px, 202.0f}, 1.35f, puffColor);

        if (shouldShowTempPlatform)
          spawnFloatingText("PLATAFORMA!", {2016.0f, 168.0f}, sf::Color(150, 250, 145), 16, 1.0f);
      }
    }

    const sf::FloatRect bossBox = activeBoss->getHitbox();
    const sf::Vector2f bossCenter = activeBoss->getCenter();

    if (activeBoss->consumeChargeStartEvent())
    {
      SoundManager::play(SoundId::Hurt, 74.0f, 0.68f);
      triggerScreenShake(3.2f, 0.22f);
      spawnFloatingText("CARGA!", {bossCenter.x, bossBox.position.y - 26.0f}, sf::Color(255, 170, 65), 20, 1.05f);
    }

    if (activeBoss->isTrainCharging())
    {
      bossChargeDustTimer -= elapsed;
      if (bossChargeDustTimer <= 0.0f)
      {
        bossChargeDustTimer = 0.065f;
        spawnDustEffect({bossCenter.x, groundTopY - 4.0f}, 1.3f, sf::Color(215, 200, 155));
        triggerScreenShake(2.2f, 0.08f);
      }
    }

    if (activeBoss->consumeWallCrashEvent())
    {
      SoundManager::play(SoundId::Hit, 92.0f, 0.62f);
      triggerScreenShake(8.2f, 0.30f);
      spawnDustEffect(bossCenter, 2.7f, sf::Color(255, 225, 140));
      spawnFloatingText("ATURDIDO!", {bossCenter.x, bossBox.position.y - 26.0f}, sf::Color(255, 235, 85), 20, 1.45f);
      showComboBanner("CENTIPEDE ATURDIDO!", sf::Color(255, 235, 85), 19, 1.55f);
    }
  }
  else if (bossTempPlatformIndex < terrains.size() && bossTempPlatformWasActive)
  {
    terrains[bossTempPlatformIndex].setActive(false);
    bossTempPlatformWasActive = false;
  }

  // Actualiza animaciones del santuario (Runa y Cofre)
  if (!shrineClaimed && runeSprite)
  {
    shrineBobTime += elapsed;
    runeAnim.updateAnim(elapsed, true, true, true);
    runeSprite->setTextureRect(runeAnim.uvRect);
    runeSprite->setPosition({runeBaseX, runeBaseY + std::sin(shrineBobTime * 3.5f) * 3.5f});
  }
  else if (shrineClaimed && chestSprite)
  {
    chestAnim.updateAnim(elapsed, true, true, false);
    chestSprite->setTextureRect(chestAnim.uvRect);
  }

  // Actualiza animacion de la moneda de victoria si ya aparecio
  if (victoryCoinSpawned && victoryCoinSprite)
  {
    victoryCoinBobTime += elapsed;
    victoryCoinAnim.updateAnim(elapsed, true, true, true);
    victoryCoinSprite->setTextureRect(victoryCoinAnim.uvRect);
    const float bobY = victoryCoinBaseY + std::sin(victoryCoinBobTime * 4.2f) * 4.0f;
    victoryCoinSprite->setPosition({victoryCoinBaseX, bobY});
    victoryCoinHitbox.position = {victoryCoinBaseX - 14.0f, bobY - 14.0f};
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

  // Elimina enemigos que finalizaron su animacion de muerte (y suelta la Moneda al morir Centipede)
  bool removedDead = false;
  for (auto it = enemies.begin(); it != enemies.end();)
  {
    Enemy *enemy = *it;
    if (enemy->isDeathAnimFinished())
    {
      const bool wasFinalBoss = (enemy == activeBoss && enemy->getType() == EnemyType::Centipede);
      const float deathCenterX = enemy->getCenter().x;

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

      if (wasFinalBoss)
        spawnVictoryCoin(deathCenterX);
    }
    else
    {
      ++it;
    }
  }
  if (removedDead)
    flushRemovals();

  // Si termino la animacion de muerte del jugador, guarda record del personaje y pasa a EndScene (Game Over)
  if (player->isDeathAnimFinished())
  {
    const int finalScore = static_cast<int>(std::round(score));
    const bool beatRecord = Global::updateHighScore(Global::selectedCharacter, finalScore);
    Game::getInstance().switchScene(std::make_unique<EndScene>(false, finalScore, beatRecord));
    return;
  }

  if (!player->isDead())
  {
    const sf::FloatRect playerBox = player->getHitbox();
    const sf::Vector2f playerCenter = player->getCenter();
    const auto attackBox = player->getAttackHitbox();

    // =========================================================================
    // 1. PRIORIDAD ABSOLUTA DE ATAQUE DEL JUGADOR (PARRY / CLASH + COMBO)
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
      bool anyParryKill = false;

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

        const bool hadParryBonus = enemy->isParryBonusActive();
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
            grantParryImmunity(enemy, 0.25f);
            player->restoreStamina(20.0f);
            if (!enemy->isDying())
            {
              enemy->applyParryStun(knockDir, 0.65f);
            }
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
            const bool parryKill = isParryClash || hadParryBonus;
            if (parryKill)
            {
              anyParryKill = true;
              const int pts = enemy->getScoreValue() * 2;
              score += static_cast<float>(pts);
              spawnFloatingText(
                  "+" + std::to_string(pts) + " PARRY KILL!",
                  {enemyCenter.x, enemyBox.position.y - 26.0f},
                  sf::Color(255, 230, 75),
                  18,
                  1.20f);
            }
            else
            {
              const float scoreMult = (comboStep == 3) ? 1.5f : 1.0f;
              const int pts = static_cast<int>(std::round(static_cast<float>(enemy->getScoreValue()) * scoreMult));
              score += static_cast<float>(pts);
              if (comboStep == 3)
                finisherKill = true;
            }

            if (enemy->isBoss())
            {
              triggerScreenShake(9.0f, 0.35f);
              hitStopTimer = std::max(hitStopTimer, 0.08f);
              spawnDustEffect(enemyCenter, 3.0f, sf::Color(255, 220, 120));
            }

            // Curacion por baja (Rally): +1 HP hasta maxHP
            if (player->heal(1))
            {
              SoundManager::play(SoundId::Heal, 66.0f);
              spawnFloatingText("+1 HP", {playerCenter.x, playerBox.position.y - 16.0f}, sf::Color(115, 255, 135), 16, 0.80f);
            }
          }
        }
      }

      if (anyParryKill)
      {
        SoundManager::play(SoundId::Parry, 90.0f, 1.08f);
        triggerScreenShake(7.2f, 0.18f);
        hitStopTimer = std::max(hitStopTimer, 0.050f);
        showComboBanner("PARRY KILL! x2 PTS", sf::Color(255, 230, 75), 20, 1.40f);
      }
      else if (triggeredParry)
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

      // Cajas destructibles de madera (Boxes/1..3): +10 pts y +25 estamina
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

    // Actualiza proyectiles de Battle Turtle (incluyendo desvio por Parry y esquiva con Dodge Roll)
    updateProjectiles(elapsed, playerBox, attackBox);

    // Santuario de curacion antes de la sala del jefe: curacion completa y +150 puntos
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

    // Recoleccion de la Moneda animada final -> Victoria + guardado de record del personaje
    if (victoryCoinSpawned && !victoryTriggered &&
        playerBox.findIntersection(victoryCoinHitbox).has_value())
    {
      victoryTriggered = true;
      score += 300.0f;
      const int finalScore = static_cast<int>(std::round(score));
      const bool beatRecord = Global::updateHighScore(Global::selectedCharacter, finalScore);
      bgm.stop();
      Game::getInstance().switchScene(std::make_unique<EndScene>(true, finalScore, beatRecord));
      return;
    }

    // =========================================================================
    // 2. COLISION / ATAQUE ENEMIGO -> JUGADOR (omitida en Dodge Roll i-frames)
    // =========================================================================
    if (!player->isDead() && !player->isRollingNow())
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

        if (bodyIntersection.has_value() && !enemy->isTrainCharging())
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
            player->displace(dirX * remaining);
        }

        const bool immuneFromParry = isParryImmune(enemy);
        const bool tookDamage = !immuneFromParry && enemy->canDealDamage() && player->takeDamage(1);
        if (tookDamage)
        {
          triggerScreenShake(enemy->isTrainCharging() ? 6.5f : 4.5f, 0.14f);
          if (player->isDead())
          {
            Global::updateHighScore(Global::selectedCharacter, static_cast<int>(std::round(score)));
            break;
          }
        }

        if (!player->isDead() && !immuneFromParry && (bodyIntersection.has_value() || tookDamage))
        {
          player->applyKnockback(dirX, enemy->isTrainCharging() ? 310.0f : 260.0f, -140.0f, true);
          enemy->applyRepulsion(-dirX, 130.0f);
        }
        break;
      }
    }
  }

  std::stringstream tmp;
  tmp << "PUNTAJE: " << static_cast<int>(std::round(score));
  if (scoreText)
    scoreText->setString(tmp.str());
}

void PlayScene::drawBossGate(sf::RenderWindow &window) const
{
  const float pulse = 0.5f + 0.5f * std::sin(bossGateAnimTime * 5.0f);
  if (bossRoomLocked)
  {
    // Barrera luminosa sellando el acceso izquierdo de la sala del jefe (x = 1728)
    sf::RectangleShape wallOuter({8.0f, groundTopY});
    wallOuter.setPosition({bossRoomStartX, 0.0f});
    wallOuter.setFillColor(sf::Color(28, 18, 30, 225));
    window.draw(wallOuter);

    const std::uint8_t glowAlpha = static_cast<std::uint8_t>(140.0f + 85.0f * pulse);
    sf::RectangleShape wallCore({4.0f, groundTopY});
    wallCore.setPosition({bossRoomStartX + 2.0f, 0.0f});
    wallCore.setFillColor(sf::Color(155, 225, 95, glowAlpha));
    window.draw(wallCore);
  }
  else
  {
    // Niebla sutil estilo Souls marcando el umbral de la sala del jefe
    const std::uint8_t fogAlpha = static_cast<std::uint8_t>(45.0f + 35.0f * pulse);
    sf::RectangleShape fog({6.0f, groundTopY});
    fog.setPosition({bossRoomStartX + 2.0f, 0.0f});
    fog.setFillColor(sf::Color(175, 225, 135, fogAlpha));
    window.draw(fog);
  }
}

void PlayScene::drawEliteHealthBar(sf::RenderWindow &window, const Enemy &enemy) const
{
  if (!enemy.isElite() || enemy.isDying() || enemy.getHP() >= enemy.getMaxHP())
    return;

  const sf::FloatRect hb = enemy.getHitbox();
  constexpr float barW = 54.0f;
  constexpr float barH = 6.0f;
  const float barX = std::floor(hb.position.x + (hb.size.x - barW) * 0.5f);
  const float barY = std::floor(hb.position.y - 12.0f);

  sf::RectangleShape frame({barW + 2.0f, barH + 2.0f});
  frame.setPosition({barX - 1.0f, barY - 1.0f});
  frame.setFillColor(sf::Color(18, 14, 20, 235));
  window.draw(frame);

  sf::RectangleShape bg({barW, barH});
  bg.setPosition({barX, barY});
  bg.setFillColor(sf::Color(46, 32, 36, 220));
  window.draw(bg);

  const float ratio = std::clamp(
      static_cast<float>(enemy.getHP()) / static_cast<float>(std::max(1, enemy.getMaxHP())),
      0.0f,
      1.0f);
  sf::RectangleShape fill({std::floor(barW * ratio), barH});
  fill.setPosition({barX, barY});
  fill.setFillColor(sf::Color(225, 165, 45));
  window.draw(fill);
}

void PlayScene::drawHeart(sf::RenderWindow &window, const sf::Vector2f &pos, bool filled) const
{
  static constexpr std::array<const char *, 8> pattern = {
      ".OO...OO.",
      "OHRO.ORRO",
      "ORRRORRSO",
      "ORRRRRRSO",
      ".ORRRRSO.",
      "..ORRSO..",
      "...OSO...",
      "....O...."};

  constexpr float pixelSize = 2.0f;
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

  sf::RectangleShape frame({barWidth + border * 2.0f, barHeight + border * 2.0f});
  frame.setPosition({barX - border, barY - border});
  frame.setFillColor(sf::Color(22, 14, 22, 240));
  window.draw(frame);

  sf::RectangleShape bg({barWidth, barHeight});
  bg.setPosition({barX, barY});
  bg.setFillColor(sf::Color(34, 42, 36, 230));
  window.draw(bg);

  const float ratio = std::clamp(player->getStamina() / std::max(1.0f, player->getMaxStamina()), 0.0f, 1.0f);
  const float fillWidth = std::floor(barWidth * ratio * 0.5f) * 2.0f;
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
  // Barra de vida larga estilo Souls en la parte INFERIOR de la pantalla para CENTIPEDE
  if (activeBoss == nullptr || activeBoss->isDying())
    return;

  constexpr float barWidth = 420.0f;
  constexpr float barHeight = 12.0f;
  const float barX = std::floor((windowWidth - barWidth) * 0.5f);
  constexpr float barY = 300.0f;

  // Doble marco pixel art oscuro + dorado
  sf::RectangleShape outerDark({barWidth + 8.0f, barHeight + 8.0f});
  outerDark.setPosition({barX - 4.0f, barY - 4.0f});
  outerDark.setFillColor(sf::Color(12, 10, 14, 245));
  window.draw(outerDark);

  sf::RectangleShape goldBorder({barWidth + 4.0f, barHeight + 4.0f});
  goldBorder.setPosition({barX - 2.0f, barY - 2.0f});
  goldBorder.setFillColor(sf::Color(195, 168, 76));
  window.draw(goldBorder);

  sf::RectangleShape barBg({barWidth, barHeight});
  barBg.setPosition({barX, barY});
  barBg.setFillColor(sf::Color(28, 18, 22, 242));
  window.draw(barBg);

  const float hpRatio = std::clamp(
      static_cast<float>(activeBoss->getHP()) / static_cast<float>(std::max(1, activeBoss->getMaxHP())),
      0.0f,
      1.0f);

  // Barra de dano retardado (estela amarilla estilo Souls)
  const float trailWidth = std::floor(barWidth * std::max(hpRatio, bossDisplayedHpRatio));
  if (trailWidth > 0.0f)
  {
    sf::RectangleShape trail({trailWidth, barHeight});
    trail.setPosition({barX, barY});
    trail.setFillColor(sf::Color(235, 195, 85, 220));
    window.draw(trail);
  }

  // Relleno carmesi con bisel superior e inferior
  const float fillWidth = std::floor(barWidth * hpRatio);
  if (fillWidth > 0.0f)
  {
    sf::RectangleShape fill({fillWidth, barHeight});
    fill.setPosition({barX, barY});
    fill.setFillColor(sf::Color(186, 26, 40));
    window.draw(fill);

    sf::RectangleShape hi({fillWidth, 2.0f});
    hi.setPosition({barX, barY});
    hi.setFillColor(sf::Color(238, 72, 82));
    window.draw(hi);

    sf::RectangleShape lo({fillWidth, 2.0f});
    lo.setPosition({barX, barY + barHeight - 2.0f});
    lo.setFillColor(sf::Color(115, 14, 24));
    window.draw(lo);
  }

  if (pixelFontRef != nullptr)
  {
    sf::Text nameTxt(*pixelFontRef, activeBoss->getDisplayName(), 18);
    nameTxt.setFillColor(sf::Color(250, 232, 165));
    nameTxt.setOutlineColor(sf::Color::Black);
    nameTxt.setOutlineThickness(1.5f);
    nameTxt.setPosition({barX, barY - 24.0f});
    window.draw(nameTxt);

    const std::string hpLabel =
        std::to_string(activeBoss->getHP()) + " / " + std::to_string(activeBoss->getMaxHP());
    sf::Text hpTxt(*pixelFontRef, hpLabel, 15);
    hpTxt.setFillColor(sf::Color(235, 222, 195));
    hpTxt.setOutlineColor(sf::Color::Black);
    hpTxt.setOutlineThickness(1.5f);
    const sf::FloatRect hb = hpTxt.getLocalBounds();
    hpTxt.setPosition({std::floor(barX + barWidth - hb.size.x - hb.position.x), barY - 21.0f});
    window.draw(hpTxt);
  }
}

void PlayScene::drawPauseOverlay(sf::RenderWindow &window) const
{
  sf::RectangleShape veil({windowWidth, windowHeight});
  veil.setFillColor(sf::Color(10, 14, 12, 185));
  window.draw(veil);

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

  sf::Text title(*pixelFontRef, "PAUSA", 34);
  title.setFillColor(sf::Color(255, 225, 70));
  title.setOutlineColor(sf::Color::Black);
  title.setOutlineThickness(1.5f);
  const sf::FloatRect titleBounds = title.getLocalBounds();
  title.setPosition({
      std::floor((windowWidth - titleBounds.size.x) * 0.5f - titleBounds.position.x),
      panelY + 8.0f});
  window.draw(title);

  sf::RectangleShape divider({panelW - 40.0f, 2.0f});
  divider.setPosition({panelX + 20.0f, panelY + 50.0f});
  divider.setFillColor(sf::Color(110, 140, 75, 210));
  window.draw(divider);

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
      opt.setFillColor((i == 1 && Global::isMuted) ? sf::Color(255, 140, 110) : sf::Color(255, 230, 80));
    else
      opt.setFillColor((i == 1 && Global::isMuted) ? sf::Color(190, 110, 105) : sf::Color(210, 224, 210));
    const sf::FloatRect ob = opt.getLocalBounds();
    opt.setPosition({
        panelX + 24.0f,
        std::floor(rowY + (24.0f - ob.size.y) * 0.5f - ob.position.y - 1.0f)});
    window.draw(opt);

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
          seg.setFillColor(selected ? sf::Color(105, 230, 120) : sf::Color(60, 190, 95));
        else
          seg.setFillColor(sf::Color(46, 52, 48, 225));
        window.draw(seg);
      }
    }
  }

  sf::Text hint(*pixelFontRef, "ARRIBA/ABAJO: Mover  |  IZQ/DER: Volumen  |  ENTER: Elegir  |  M: Mutear", 14);
  hint.setFillColor(sf::Color(220, 234, 215));
  hint.setOutlineColor(sf::Color::Black);
  hint.setOutlineThickness(1.0f);
  hint.setPosition({std::floor((windowWidth - hint.getLocalBounds().size.x) * 0.5f), panelY + panelH + 14.0f});
  window.draw(hint);
}

void PlayScene::draw(sf::RenderWindow &window)
{
  // Capa 1 (cielo) fija en la vista por defecto para evitar bordes negros durante el screen shake
  window.setView(window.getDefaultView());
  if (!parallaxLayers.empty())
  {
    parallaxLayers[0].sprite.setPosition({0.0f, 0.0f});
    window.draw(parallaxLayers[0].sprite);
  }

  // Vista del mundo con scroll lateral / arena bloqueada + screen shake
  window.setView(worldView);

  // 1. Capas parallax 2..5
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

  // 3. Suelo continuo, plataformas permanentes y plataforma temporal de la sala del jefe
  for (const auto &terrain : terrains)
    terrain.draw(window);

  // 4. Vallas, carteles, arbustos, barrera de sala de jefe, cajas, santuario y moneda final
  for (const auto &prop : fgProps)
    window.draw(prop);

  drawBossGate(window);

  for (const auto &crate : crates)
  {
    if (!crate.destroyed)
      window.draw(crate.sprite);
  }

  if (chestSprite)
    window.draw(*chestSprite);
  if (!shrineClaimed && runeSprite)
    window.draw(*runeSprite);

  if (victoryCoinSpawned && victoryCoinSprite)
    window.draw(*victoryCoinSprite);

  // 5. Entidades (jugador, enemigos, Battle Turtle y jefe Centipede)
  BaseScene::draw(window);

  // Barra compacta de vida para enemigos de elite (Battle Turtle)
  for (const Enemy *enemy : enemies)
  {
    if (enemy != nullptr)
      drawEliteHealthBar(window, *enemy);
  }

  // 6. Proyectiles de doble canon (primero capa trasera/opaca, luego capa delantera/clara para reforzar profundidad)
  for (const auto &proj : projectiles)
  {
    if (proj.active && proj.isBackgroundLayer)
      window.draw(proj.sprite);
  }
  for (const auto &proj : projectiles)
  {
    if (proj.active && !proj.isBackgroundLayer)
      window.draw(proj.sprite);
  }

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
    constexpr float heartWidth = 18.0f;
    constexpr float heartSpacing = 22.0f;
    const float totalWidth = static_cast<float>(maxHearts - 1) * heartSpacing + heartWidth;
    const float startX = windowWidth - 12.0f - totalWidth;
    constexpr float heartY = 10.0f;

    for (int i = 0; i < maxHearts; ++i)
      drawHeart(window, {startX + static_cast<float>(i) * heartSpacing, heartY}, i < currentHP);

    drawStaminaBar(window);
  }

  // 8. Overlay de pausa fijo sobre la vista por defecto
  if (isPaused)
    drawPauseOverlay(window);
}
