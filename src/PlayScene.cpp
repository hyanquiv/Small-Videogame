#include "../headers/include/PlayScene.h"
#include "../headers/include/EndScene.h"
#include "../headers/include/Game.h"
#include "../headers/include/ResourceManager.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <memory>
#include <sstream>
#include <utility>
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/ConvexShape.hpp>
#include <SFML/Graphics/RectangleShape.hpp>

PlayScene::PlayScene()
{
  auto &rm = ResourceManager::getInstance();

  // Construye capas parallax, props ambientales y plataformas/suelo ANTES de instanciar entidades
  buildEnvironment();

  dustTexture = &rm.getTexture("./assets/characters/4 Effects/Run_dust_8x38.png");

  const sf::Font &scoreFont = rm.getFont("./assets/font/Cave-Story.ttf");
  scoreText.emplace(scoreFont, "PUNTAJE: 0", 28);
  scoreText->setFillColor(sf::Color::White);
  scoreText->setOutlineColor(sf::Color::Black);
  scoreText->setOutlineThickness(1.5f);
  scoreText->setPosition({10.0f, 2.0f});

  const sf::Font &pixelFont = rm.getFont("./assets/font/pixelated.ttf");
  bossNameText.emplace(pixelFont, "BATTLE TURTLE", 11);
  bossNameText->setFillColor(sf::Color(255, 225, 75));
  bossNameText->setOutlineColor(sf::Color::Black);
  bossNameText->setOutlineThickness(1.0f);

  // Crea al jugador sobre el suelo (y = 260 - 47 = 213)
  auto character = std::make_unique<Character>(sf::Vector2f{100.0f, 213.0f}, &terrains);
  player = character.get();
  add(std::move(character));

  // Oleada inicial: un volador (Vulture) y un terrestre (Hyena)
  spawnEnemy(EnemyType::Vulture);
  spawnEnemy(EnemyType::Hyena);

  // Musica de partida
  if (!bgm.openFromFile("./assets/music/GameBGM.wav"))
  {
    std::cerr << "ERROR: no se pudo abrir ./assets/music/GameBGM.wav" << std::endl;
  }
  else
  {
    bgm.setLooping(true);
    bgm.play();
  }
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
  constexpr std::array<float, 5> layerFactors = {0.0f, 0.04f, 0.09f, 0.15f, 0.22f};

  parallaxLayers.reserve(layerPaths.size());
  for (std::size_t i = 0; i < layerPaths.size(); ++i)
  {
    parallaxLayers.push_back(
        ParallaxLayer{sf::Sprite(rm.getTexture(layerPaths[i])), layerFactors[i]});
  }

  // Suelo continuo (18 tiles * 32px = 576px, y = 260..324) + 3 plataformas elevadas one-way
  terrains.reserve(4);
  terrains.emplace_back(
      sf::Vector2f{0.0f, groundTopY},
      18,
      "./assets/swamp-game-tileset/1 Tiles/Tile_01.png",
      "./assets/swamp-game-tileset/1 Tiles/Tile_02.png",
      "./assets/swamp-game-tileset/1 Tiles/Tile_03.png",
      false,
      64.0f,
      "./assets/swamp-game-tileset/1 Tiles/Tile_12.png",
      1);

  // Plataforma izquierda (x = 48..176, y = 196)
  terrains.emplace_back(
      sf::Vector2f{48.0f, 196.0f},
      4,
      "./assets/swamp-game-tileset/1 Tiles/Tile_07.png",
      "./assets/swamp-game-tileset/1 Tiles/Tile_08.png",
      "./assets/swamp-game-tileset/1 Tiles/Tile_09.png",
      true,
      16.0f);

  // Plataforma derecha (x = 400..528, y = 196)
  terrains.emplace_back(
      sf::Vector2f{400.0f, 196.0f},
      4,
      "./assets/swamp-game-tileset/1 Tiles/Tile_07.png",
      "./assets/swamp-game-tileset/1 Tiles/Tile_08.png",
      "./assets/swamp-game-tileset/1 Tiles/Tile_09.png",
      true,
      16.0f);

  // Plataforma central elevada (x = 224..352, y = 132)
  terrains.emplace_back(
      sf::Vector2f{224.0f, 132.0f},
      4,
      "./assets/swamp-game-tileset/1 Tiles/Tile_07.png",
      "./assets/swamp-game-tileset/1 Tiles/Tile_08.png",
      "./assets/swamp-game-tileset/1 Tiles/Tile_09.png",
      true,
      16.0f);

  // Elementos ambientales estaticos (arboles y sauces apoyados sobre el suelo en segundo plano)
  auto addProp = [&](std::vector<sf::Sprite> &target, const char *path, float x, float surfaceY) {
    const sf::Texture &tex = rm.getTexture(path);
    sf::Sprite prop(tex);
    prop.setPosition({x, surfaceY - static_cast<float>(tex.getSize().y)});
    target.push_back(prop);
  };

  addProp(bgProps, "./assets/swamp-game-tileset/3 Objects/Willows/1.png", -12.0f, groundTopY);
  addProp(bgProps, "./assets/swamp-game-tileset/3 Objects/Trees/1.png", 185.0f, groundTopY);
  addProp(bgProps, "./assets/swamp-game-tileset/3 Objects/Trees/2.png", 468.0f, groundTopY);

  // Arbustos decorativos sobre el suelo y plataformas (detras de las entidades)
  addProp(fgProps, "./assets/swamp-game-tileset/3 Objects/Bushes/5.png", 100.0f, groundTopY);
  addProp(fgProps, "./assets/swamp-game-tileset/3 Objects/Bushes/7.png", 345.0f, groundTopY);
  addProp(fgProps, "./assets/swamp-game-tileset/3 Objects/Bushes/4.png", 62.0f, 196.0f);
  addProp(fgProps, "./assets/swamp-game-tileset/3 Objects/Bushes/1.png", 485.0f, 196.0f);
}

void PlayScene::spawnEnemy(EnemyType type)
{
  const sf::Vector2f avoidPos = (player != nullptr) ? player->getPosition() : sf::Vector2f{100.0f, 213.0f};
  auto enemy = std::make_unique<Enemy>(type, avoidPos, speedScale, &terrains);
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
  constexpr std::array<EnemyType, 3> cycle = {
      EnemyType::Scorpio,
      EnemyType::Vulture,
      EnemyType::Hyena};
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

void PlayScene::spawnDustEffect(const sf::Vector2f &centerPos, float scale)
{
  if (dustTexture == nullptr)
    return;

  DustEffect fx{sf::Sprite(*dustTexture), Animation(dustTexture, 6, 0.055f)};
  fx.anim.updateAnim(0.0f, true, true, false);
  fx.sprite.setTextureRect(fx.anim.uvRect);
  fx.sprite.setOrigin({19.0f, 4.0f}); // centro de 1 frame (38x8)
  fx.sprite.setScale({scale, scale});
  fx.sprite.setPosition(centerPos);
  dustEffects.push_back(std::move(fx));
}

void PlayScene::update(float elapsed)
{
  // Actualiza objetivo de persecucion para los enemigos antes de actualizar entidades
  if (player != nullptr)
  {
    const sf::Vector2f playerCenter = player->getCenter();
    for (Enemy *enemy : enemies)
      enemy->setTargetPosition(playerCenter);
  }

  // Actualiza entidades (Character y Enemies)
  BaseScene::update(elapsed);

  // Actualiza y limpia efectos breves de polvo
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
    // Combate: hitbox de ataque del jugador contra enemigos y jefe
    if (const auto attackBox = player->getAttackHitbox())
    {
      const sf::Vector2f playerCenter = player->getCenter();
      for (Enemy *enemy : enemies)
      {
        if (enemy->isDying())
          continue;

        if (attackBox->findIntersection(enemy->getHitbox()).has_value())
        {
          const sf::FloatRect enemyBox = enemy->getHitbox();
          const sf::Vector2f enemyCenter{
              enemyBox.position.x + enemyBox.size.x * 0.5f,
              enemyBox.position.y + enemyBox.size.y * 0.5f};
          const float knockDir = (enemyCenter.x >= playerCenter.x) ? 1.0f : -1.0f;

          if (enemy->takeDamage(1, knockDir))
          {
            spawnDustEffect(enemyCenter, enemy->isBoss() ? 2.1f : 1.6f);
            if (enemy->isDying())
            {
              score += static_cast<float>(enemy->getScoreValue());
              if (enemy->isBoss())
              {
                bossCooldownTimer = 2.5f;
              }
            }
          }
        }
      }
    }

    // Colision enemigo -> jugador
    for (const Enemy *enemy : enemies)
    {
      if (player->collidesWithEnemy(enemy))
      {
        if (player->takeDamage(1))
        {
          if (player->isDead())
          {
            Global::updateHighScore(static_cast<int>(score));
          }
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

    // Spawn periodico de enemigos regulares (Vulture, Hyena, Scorpio)
    const int maxRegular = (activeBoss != nullptr) ? 3 : 5;
    const int regularCount = countRegularEnemies();
    enemySpawnTimer += elapsed;

    // Si la arena queda vacia sin jefe activo, acelera el siguiente spawn
    if (regularCount == 0 && activeBoss == nullptr && enemySpawnTimer < enemySpawnInterval - 2.0f)
    {
      enemySpawnTimer = enemySpawnInterval - 2.0f;
    }

    if (enemySpawnTimer >= enemySpawnInterval)
    {
      enemySpawnTimer -= enemySpawnInterval;
      if (regularCount < maxRegular)
      {
        speedScale = std::min(1.55f, speedScale + 0.03f);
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
  const sf::Color fillColor = filled ? sf::Color(225, 45, 60) : sf::Color(55, 55, 60, 190);
  const sf::Color outlineColor(20, 15, 20, 230);

  auto drawShapeSet = [&](const sf::Vector2f &offset, const sf::Color &color, float expand) {
    sf::CircleShape leftLobe(5.0f + expand);
    leftLobe.setFillColor(color);
    leftLobe.setPosition({pos.x + offset.x - expand, pos.y + offset.y - expand});

    sf::CircleShape rightLobe(5.0f + expand);
    rightLobe.setFillColor(color);
    rightLobe.setPosition({pos.x + 8.0f + offset.x - expand, pos.y + offset.y - expand});

    sf::ConvexShape bottomTip(3);
    bottomTip.setFillColor(color);
    bottomTip.setPoint(0, {pos.x + 0.6f + offset.x - expand, pos.y + 7.2f + offset.y});
    bottomTip.setPoint(1, {pos.x + 17.4f + offset.x + expand, pos.y + 7.2f + offset.y});
    bottomTip.setPoint(2, {pos.x + 9.0f + offset.x, pos.y + 17.0f + offset.y + expand});

    window.draw(leftLobe);
    window.draw(rightLobe);
    window.draw(bottomTip);
  };

  drawShapeSet({0.0f, 0.0f}, outlineColor, 1.4f);
  drawShapeSet({0.0f, 0.0f}, fillColor, 0.0f);
}

void PlayScene::drawBossHud(sf::RenderWindow &window) const
{
  if (activeBoss == nullptr || activeBoss->isDying())
    return;

  constexpr float barWidth = 200.0f;
  constexpr float barHeight = 10.0f;
  const float barX = (windowWidth - barWidth) * 0.5f;
  constexpr float barY = 18.0f;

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
    label.setPosition({(windowWidth - label.getLocalBounds().size.x) * 0.5f, 3.0f});
    window.draw(label);
  }
}

void PlayScene::draw(sf::RenderWindow &window)
{
  // 1. Fondo parallax de 5 capas vinculado a la posicion X del jugador
  const float playerDeltaX = (player != nullptr) ? (player->getCenter().x - windowWidth * 0.5f) : 0.0f;
  for (auto &layer : parallaxLayers)
  {
    if (layer.factor <= 0.0f)
    {
      layer.sprite.setPosition({0.0f, 0.0f});
      window.draw(layer.sprite);
    }
    else
    {
      float wrapped = std::fmod(-playerDeltaX * layer.factor, windowWidth);
      if (wrapped > 0.0f)
        wrapped -= windowWidth;

      layer.sprite.setPosition({wrapped, 0.0f});
      window.draw(layer.sprite);
      layer.sprite.setPosition({wrapped + windowWidth, 0.0f});
      window.draw(layer.sprite);
    }
  }

  // 2. Arboles y sauces de fondo
  for (const auto &prop : bgProps)
    window.draw(prop);

  // 3. Suelo continuo y plataformas elevadas
  for (const auto &terrain : terrains)
    terrain.draw(window);

  // 4. Arbustos sobre el suelo y plataformas
  for (const auto &prop : fgProps)
    window.draw(prop);

  // 5. Entidades (jugador, enemigos y jefe)
  BaseScene::draw(window);

  // 6. Efectos breves de polvo
  for (const auto &fx : dustEffects)
    window.draw(fx.sprite);

  // 7. HUD: puntaje, barra de vida del jefe y corazones
  if (scoreText)
    window.draw(*scoreText);

  drawBossHud(window);

  if (player != nullptr)
  {
    const int maxHearts = player->getMaxHP();
    const int currentHP = player->getHP();
    constexpr float heartSpacing = 24.0f;
    const float startX = windowWidth - 14.0f - static_cast<float>(maxHearts) * heartSpacing + 6.0f;
    constexpr float heartY = 12.0f;

    for (int i = 0; i < maxHearts; ++i)
    {
      drawHeart(window, {startX + static_cast<float>(i) * heartSpacing, heartY}, i < currentHP);
    }
  }
}
