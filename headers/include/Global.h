#ifndef GLOBAL_HPP
#define GLOBAL_HPP

#include "CharacterData.h"

/***
 * Clase para depositar variables globales, personaje seleccionado
 * y persistencia de puntaje maximo accesibles entre escenas
 */
class Global
{
public:
  static constexpr const char *highScorePath = "./highscore.dat";
  static int highScore;
  static CharacterType selectedCharacter;

  static void loadHighScore();
  static void saveHighScore();
  static void updateHighScore(int newScore);
};

#endif
