#ifndef GAME_HPP
#define GAME_HPP

#include <memory>
#include <string>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Clock.hpp>
#include <SFML/Window/VideoMode.hpp>
#include "BaseScene.h"

/***
 * Clase para manejar un bucle de juego con distintas escenas
 */
class Game
{
  sf::RenderWindow window;
  std::unique_ptr<BaseScene> currentScene;
  std::unique_ptr<BaseScene> nextScene;
  sf::Clock clock;
  bool initialized = false;

  void processEvents();
  void update();
  void draw();
  Game() = default;

public:
  Game(const Game &) = delete;
  Game &operator=(const Game &) = delete;

  /// comenzar el bucle de juego
  void run();

  /// cerrar la ventana y finalizar el bucle de juego
  void quit();

  /// cambiar la escena actual por otra (transfiere propiedad)
  void switchScene(std::unique_ptr<BaseScene> scene);

  /// obtener la instancia de juego (singleton)
  static Game &getInstance();

  /// crear un juego especificando el modo de video y la escena inicial
  static Game &create(const sf::VideoMode &videoMode, std::unique_ptr<BaseScene> scene, const std::string &name = "");
};

#endif
