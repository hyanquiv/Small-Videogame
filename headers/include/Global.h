#ifndef GLOBAL_HPP
#define GLOBAL_HPP

/***
 * Clase para depositar variables globales y persistencia de puntaje maximo
 * accesibles a traves de las distintas escenas
 */
class Global
{
public:
  static constexpr const char *highScorePath = "./highscore.dat";
  static int highScore;

  static void loadHighScore();
  static void saveHighScore();
  static void updateHighScore(int newScore);
};

#endif
