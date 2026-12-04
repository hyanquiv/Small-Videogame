#ifndef PLAYSCENE_H
#define PLAYSCENE_H

#include <optional>
#include <string>
#include <vector>
#include <SFML/Audio/Music.hpp>
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/Graphics/View.hpp>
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

  struct FloatingText
  {
    sf::Text text;
    float timer = 0.0f;
    float duration = 0.8f;
    sf::Vector2f velocity{0.0f, -28.0f};
  };

  struct DestructibleCrate
  {
    sf::Sprite sprite;
    sf::FloatRect hitbox;
    bool destroyed = false;
    int scoreReward = 10;
    float staminaReward = 25.0f;
  };

  struct ParryImmunity
  {
    const Enemy *enemy = nullptr;
    float timer = 0.0f;
  };

  // Escenario expandido (2304x324): parallax, props, suelo, plataformas y objetos interactivos
  std::vector<ParallaxLayer> parallaxLayers;
  std::vector<sf::Sprite> bgProps;
  std::vector<Terrain> terrains;
  std::vector<sf::Sprite> fgProps;
  std::vector<DestructibleCrate> crates;

  // Santuario interactivo al final del recorrido (Chest + Rune animados)
  std::optional<sf::Sprite> chestSprite;
  Animation chestAnim;
  std::optional<sf::Sprite> runeSprite;
  Animation runeAnim;
  sf::FloatRect shrineHitbox;
  float runeBaseY = 212.0f;
  float shrineBobTime = 0.0f;
  bool shrineClaimed = false;

  // Entidades (observadores no propietarios; propiedad en BaseScene)
  Character *player = nullptr;
  std::vector<Enemy *> enemies;
  Enemy *activeBoss = nullptr;
  std::vector<DustEffect> dustEffects;
  std::vector<FloatingText> floatingTexts;
  std::vector<ParryImmunity> parryImmunities;

  // Camara con scroll lateral, screen shake y hit-stop
  sf::View worldView;
  float cameraX = 288.0f;
  float shakeTimer = 0.0f;
  float shakeDuration = 0.0f;
  float shakeIntensity = 0.0f;
  float hitStopTimer = 0.0f;

  // Recursos compartidos / HUD / audio
  const sf::Texture *dustTexture = nullptr;
  const sf::Font *caveFontRef = nullptr;
  const sf::Font *pixelFontRef = nullptr;
  std::optional<sf::Text> scoreText;
  std::optional<sf::Text> bossNameText;
  std::optional<sf::Text> comboText;
  float comboHudTimer = 0.0f;
  float comboHudDuration = 1.2f;
  sf::Music bgm;

  // Estado de pausa y navegacion por flanco
  bool isPaused = false;
  int pauseSelectedIndex = 0;
  bool prevPauseKey = false;
  bool prevPauseUp = false;
  bool prevPauseDown = false;
  bool prevPauseLeft = false;
  bool prevPauseRight = false;
  bool prevPauseConfirm = false;
  bool prevPauseMute = false;

  // Progresion de oleadas y jefes
  float speedScale = 1.0f;
  float enemySpawnTimer = 0.0f;
  float bossCooldownTimer = 0.0f;
  int nextBossThreshold = 120;
  int spawnCounter = 0;
  float score = 0.0f;

  static constexpr float windowWidth = 576.0f;
  static constexpr float windowHeight = 324.0f;
  static constexpr float worldWidth = 2304.0f; // 4 pantallas de ancho
  static constexpr float baseViewCenterY = 162.0f;
  static constexpr float groundTopY = 260.0f;
  static constexpr float enemySpawnInterval = 9.0f;

  void buildEnvironment();
  void populateLevelEnemies();
  void spawnEnemy(EnemyType type, std::optional<sf::Vector2f> fixedSpawnPos = std::nullopt);
  EnemyType pickNextRegularEnemyType();
  int countRegularEnemies() const;
  void spawnDustEffect(const sf::Vector2f &centerPos,
                       float scale = 1.6f,
                       const sf::Color &tint = sf::Color::White);
  void spawnFloatingText(const std::string &msg,
                         const sf::Vector2f &worldPos,
                         const sf::Color &color,
                         unsigned int fontSize = 14,
                         float duration = 0.85f);
  void grantParryImmunity(const Enemy *enemy, float duration);
  bool isParryImmune(const Enemy *enemy) const;
  void triggerScreenShake(float intensity, float duration);
  void updateCamera(float elapsed);
  void showComboBanner(const std::string &label,
                       const sf::Color &color,
                       unsigned int fontSize,
                       float duration);
  void enterPause();
  void resumeFromPause();
  void updatePauseMenu();
  void drawHeart(sf::RenderWindow &window, const sf::Vector2f &pos, bool filled) const;
  void drawStaminaBar(sf::RenderWindow &window) const;
  void drawBossHud(sf::RenderWindow &window) const;
  void drawPauseOverlay(sf::RenderWindow &window) const;

public:
  PlayScene();
  ~PlayScene() override;
  void update(float) override;
  void draw(sf::RenderWindow &) override;
};

#endif
