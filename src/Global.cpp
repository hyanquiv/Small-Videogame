#include "../headers/include/Global.h"
#include <fstream>
#include <iostream>

int Global::highScore = 0;
CharacterType Global::selectedCharacter = CharacterType::Woodcutter;

void Global::loadHighScore()
{
  std::ifstream in(highScorePath);
  if (!in.is_open())
  {
    highScore = 0;
    return;
  }

  int loadedScore = 0;
  if (in >> loadedScore && loadedScore > 0)
  {
    highScore = loadedScore;
  }
  else
  {
    highScore = 0;
  }
}

void Global::saveHighScore()
{
  std::ofstream out(highScorePath, std::ios::trunc);
  if (!out.is_open())
  {
    std::cerr << "ERROR: no se pudo guardar el puntaje maximo en " << highScorePath << std::endl;
    return;
  }

  out << highScore << '\n';
}

void Global::updateHighScore(int newScore)
{
  if (newScore > highScore)
  {
    highScore = newScore;
    saveHighScore();
  }
}
