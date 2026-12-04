#include "../headers/include/Global.h"
#include <algorithm>
#include <fstream>
#include <iostream>

int Global::highScore = 0;
CharacterType Global::selectedCharacter = CharacterType::Woodcutter;
float Global::masterVolume = 80.0f;
bool Global::isMuted = false;

float Global::getEffectiveVolume()
{
  return isMuted ? 0.0f : std::clamp(masterVolume, 0.0f, 100.0f);
}

void Global::setMasterVolume(float volume)
{
  masterVolume = std::clamp(volume, 0.0f, 100.0f);
  if (masterVolume > 0.0f)
    isMuted = false;
}

void Global::adjustMasterVolume(float delta)
{
  const float next = std::clamp(masterVolume + delta, 0.0f, 100.0f);
  masterVolume = next;
  if (masterVolume > 0.0f)
    isMuted = false;
}

void Global::toggleMute()
{
  isMuted = !isMuted;
}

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
