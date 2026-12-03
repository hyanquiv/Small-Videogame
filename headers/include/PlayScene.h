#ifndef PLAYSCENE_H
#define PLAYSCENE_H

#include <optional>
#include <string>
#include <vector>
#include <SFML/Audio/Music.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/Graphics/Texture.hpp>
#include "BaseScene.h"
#include "Character.h"
#include "Enemy.h"
#include "Global.h"

class PlayScene : public BaseScene
{
  Character *player = nullptr;            // observador no propietario (propiedad en BaseScene)
  std::vector<Enemy *> enemies;           // observadores no propietarios (propiedad en BaseScene)
  float minVel = 150.0f;                  // velocidad base para nuevos enemigos (px/s)
  float enemySpawnTimer = 0.0f;           // acumulador de tiempo para spawn de enemigos
  float score = 0.0f;                     // puntaje
  sf::Font fontScoreText;                 // fuente del texto
  std::optional<sf::Text> scoreText;      // texto para mostrar el puntaje
  sf::Texture textBackground;             // textura del fondo
  std::optional<sf::Sprite> spBackground; // sprite del fondo
  sf::Music bgm;

  void createNewEnemy(float); // crear un nuevo enemigo

public:
  PlayScene();
  ~PlayScene() override;
  void update(float) override;
  void draw(sf::RenderWindow &) override;
};

#endif
