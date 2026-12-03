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

class PlayScene : public BaseScene
{
  struct DustEffect
  {
    sf::Sprite sprite;
    Animation anim;
  };

  Character *player = nullptr;             // observador no propietario (propiedad en BaseScene)
  std::vector<Enemy *> enemies;            // observadores no propietarios (propiedad en BaseScene)
  std::vector<DustEffect> dustEffects;     // efectos breves al derrotar enemigos

  const sf::Texture *dustTexture = nullptr; // gestionada por ResourceManager
  std::optional<sf::Sprite> spBackground;
  std::optional<sf::Text> scoreText;
  sf::Music bgm;

  float minVel = 150.0f;         // velocidad base para nuevos enemigos (px/s)
  float enemySpawnTimer = 0.0f;  // acumulador de tiempo para spawn de enemigos
  float score = 0.0f;            // puntaje

  void createNewEnemy(float);
  void spawnDustEffect(const sf::Vector2f &centerPos);
  void drawHeart(sf::RenderWindow &window, const sf::Vector2f &pos, bool filled) const;

public:
  PlayScene();
  ~PlayScene() override;
  void update(float) override;
  void draw(sf::RenderWindow &) override;
};

#endif
