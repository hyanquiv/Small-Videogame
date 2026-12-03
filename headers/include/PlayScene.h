#ifndef PLAYSCENE_H
#define PLAYSCENE_H

#include <optional>
#include <vector>
#include <SFML/Audio/Music.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Vector2.hpp>
#include "Animation.h"
#include "BaseScene.h"
#include "Character.h"
#include "Enemy.h"
#include "Global.h"
#include "Terrain.h"

class PlayScene : public BaseScene
{
  struct ParallaxLayer
  {
    sf::Sprite sprite;
    float factor = 0.0f;
  };

  struct DustEffect
  {
    sf::Sprite sprite;
    Animation anim;
  };

  // Escenario: parallax, props estaticos y plataformas/suelo
  std::vector<ParallaxLayer> parallaxLayers;
  std::vector<sf::Sprite> bgProps;
  std::vector<Terrain> terrains;
  std::vector<sf::Sprite> fgProps;

  // Entidades (observadores no propietarios; propiedad en BaseScene)
  Character *player = nullptr;
  std::vector<Enemy *> enemies;
  Enemy *activeBoss = nullptr;
  std::vector<DustEffect> dustEffects;

  // Recursos compartidos / HUD / audio
  const sf::Texture *dustTexture = nullptr;
  std::optional<sf::Text> scoreText;
  std::optional<sf::Text> bossNameText;
  sf::Music bgm;

  // Progresion de oleadas y jefes
  float speedScale = 1.0f;
  float enemySpawnTimer = 0.0f;
  float bossCooldownTimer = 0.0f;
  int nextBossThreshold = 120;
  int spawnCounter = 0;
  float score = 0.0f;

  static constexpr float windowWidth = 576.0f;
  static constexpr float groundTopY = 260.0f;
  static constexpr float enemySpawnInterval = 6.5f;

  void buildEnvironment();
  void spawnEnemy(EnemyType type);
  EnemyType pickNextRegularEnemyType();
  int countRegularEnemies() const;
  void spawnDustEffect(const sf::Vector2f &centerPos, float scale = 1.6f);
  void drawHeart(sf::RenderWindow &window, const sf::Vector2f &pos, bool filled) const;
  void drawBossHud(sf::RenderWindow &window) const;

public:
  PlayScene();
  ~PlayScene() override;
  void update(float) override;
  void draw(sf::RenderWindow &) override;
};

#endif
