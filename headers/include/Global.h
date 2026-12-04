#ifndef GLOBAL_HPP
#define GLOBAL_HPP

#include <array>
#include "CharacterData.h"

/***
 * Clase para depositar variables globales, personaje seleccionado,
 * volumen maestro y persistencia de puntajes maximos por personaje
 */
class Global
{
public:
  static constexpr const char *highScorePath = "./highscore.dat";
  static std::array<int, 3> highScores; // Indexado por CharacterType (Woodcutter, GraveRobber, SteamMan)
  static CharacterType selectedCharacter;
  static float masterVolume; // 0.0f .. 100.0f
  static bool isMuted;

  static float getEffectiveVolume();
  static void setMasterVolume(float volume);
  static void adjustMasterVolume(float delta);
  static void toggleMute();

  static int getHighScore(CharacterType type);
  static int getSelectedCharacterHighScore();
  static int getBestHighScore();

  static void loadHighScore();
  static void saveHighScore();
  static bool updateHighScore(CharacterType type, int newScore);
  static bool updateHighScore(int newScore);
};

#endif
