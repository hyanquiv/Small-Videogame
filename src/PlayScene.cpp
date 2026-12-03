#include "../headers/include/PlayScene.h"
#include "../headers/include/EndScene.h"
#include "../headers/include/Game.h"
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <utility>

PlayScene::PlayScene()
{
  // Crear el personaje en el suelo (y = 210)
  auto character = std::make_unique<Character>(sf::Vector2f{100.0f, 210.0f});
  player = character.get();
  add(std::move(character));

  minVel = 150.0f;
  enemySpawnTimer = 0.0f;
  createNewEnemy(minVel);

  // Music
  if (!bgm.openFromFile("./assets/music/astronomia_bgm.wav"))
    std::cout << "error" << std::endl;
  else
  {
    bgm.setLooping(true);
    bgm.play();
  }

  // Puntaje
  if (!fontScoreText.openFromFile("./assets/font/Cave-Story.ttf"))
  {
    std::cerr << "ERROR: no se encontro la fuente PlayScene.cpp" << std::endl;
  }

  // Texturas de nuestro videojuego
  if (!textBackground.loadFromFile("./assets/swamp-game-tileset/2 Background/Background.png"))
  {
    std::cerr << "ERROR: no se encontro el fondo PlayScene.cpp" << std::endl;
  }
  spBackground.emplace(textBackground);

  score = 0.0f;
  scoreText.emplace(fontScoreText);
  scoreText->setFillColor(sf::Color::White);
}

PlayScene::~PlayScene()
{
  bgm.stop();
}

void PlayScene::update(float elapsed)
{
  // actualiza entidades
  BaseScene::update(elapsed);

  // creamos nuevo enemigo cada 20 segundos
  enemySpawnTimer += elapsed;
  if (enemySpawnTimer >= 20.0f)
  {
    minVel += 20.0f;
    createNewEnemy(minVel);
    enemySpawnTimer -= 20.0f;
  }

  // Colisiones entre el personaje y los enemigos
  for (const Enemy *enemy : enemies)
  {
    if (player->collidesWithEnemy(enemy))
    {
      if (static_cast<int>(score) > Global::highScore)
        Global::highScore = static_cast<int>(score);
      Game::getInstance().switchScene(std::make_unique<EndScene>());
      break;
    }
  }

  // actualiza el puntaje
  score += elapsed;
  std::stringstream tmp;
  tmp << "PUNTAJE: " << static_cast<int>(score);
  if (scoreText)
    scoreText->setString(tmp.str());
}

void PlayScene::draw(sf::RenderWindow &window)
{
  // Dibuja la escena
  if (spBackground)
    window.draw(*spBackground);
  BaseScene::draw(window);
  if (scoreText)
    window.draw(*scoreText);
}

void PlayScene::createNewEnemy(float speed)
{
  auto enemy = std::make_unique<Enemy>(player->getPosition(), speed);
  enemies.push_back(enemy.get());
  add(std::move(enemy));
}
