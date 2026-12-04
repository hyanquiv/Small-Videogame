#ifndef GLOBAL_HPP
#define GLOBAL_HPP

#include "CharacterData.h"

/***
 * Clase para depositar variables globales, personaje seleccionado,
 * volumen maestro y persistencia de puntaje maximo accesibles entre escenas
 */
class Global
{
public:
  static constexpr const char *highScorePath = "./highscore.dat";
  static int highScore;
  static CharacterType selectedCharacter;
  static float masterVolume; // 0.0f .. 100.0f
  static bool isMuted;

  static float getEffectiveVolume();
  static void setMasterVolume(float volume);
  static void adjustMasterVolume(float delta);
  static void toggleMute();

  static void loadHighScore();
  static void saveHighScore();
  static void updateHighScore(int newScore);
};

#endif
