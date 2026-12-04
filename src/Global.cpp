#include "../headers/include/Global.h"
#include <algorithm>
#include <cstddef>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

std::array<int, 3> Global::highScores = {0, 0, 0};
CharacterType Global::selectedCharacter = CharacterType::Woodcutter;
float Global::masterVolume = 80.0f;
bool Global::isMuted = false;

namespace
{
std::size_t toIndex(CharacterType type)
{
  const std::size_t idx = static_cast<std::size_t>(type);
  return (idx < 3) ? idx : 0;
}

const char *keyForType(CharacterType type)
{
  switch (type)
  {
    case CharacterType::GraveRobber:
      return "GRAVEROBBER";
    case CharacterType::SteamMan:
      return "STEAMMAN";
    case CharacterType::Woodcutter:
    default:
      return "WOODCUTTER";
  }
}
} // namespace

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

int Global::getHighScore(CharacterType type)
{
  return highScores[toIndex(type)];
}

int Global::getSelectedCharacterHighScore()
{
  return getHighScore(selectedCharacter);
}

int Global::getBestHighScore()
{
  return *std::max_element(highScores.begin(), highScores.end());
}

void Global::loadHighScore()
{
  highScores = {0, 0, 0};

  std::ifstream in(highScorePath);
  if (!in.is_open())
  {
    return;
  }

  std::string line;
  bool parsedAnyKeyValue = false;
  int legacySingleValue = -1;

  while (std::getline(in, line))
  {
    std::istringstream iss(line);
    std::string token;
    if (!(iss >> token))
      continue;

    int value = 0;
    if (iss >> value)
    {
      if (value < 0)
        value = 0;
      if (token == "WOODCUTTER")
      {
        highScores[toIndex(CharacterType::Woodcutter)] = value;
        parsedAnyKeyValue = true;
      }
      else if (token == "GRAVEROBBER")
      {
        highScores[toIndex(CharacterType::GraveRobber)] = value;
        parsedAnyKeyValue = true;
      }
      else if (token == "STEAMMAN")
      {
        highScores[toIndex(CharacterType::SteamMan)] = value;
        parsedAnyKeyValue = true;
      }
    }
    else if (!parsedAnyKeyValue && legacySingleValue < 0)
    {
      // Compatibilidad con el formato legado de una sola linea numerica
      try
      {
        const int parsed = std::stoi(token);
        if (parsed > 0)
          legacySingleValue = parsed;
      }
      catch (...)
      {
      }
    }
  }

  if (!parsedAnyKeyValue && legacySingleValue > 0)
  {
    highScores[toIndex(CharacterType::Woodcutter)] = legacySingleValue;
  }
}

void Global::saveHighScore()
{
  std::ofstream out(highScorePath, std::ios::trunc);
  if (!out.is_open())
  {
    std::cerr << "ERROR: no se pudo guardar los puntajes maximos en " << highScorePath << std::endl;
    return;
  }

  for (CharacterType type : getAllCharacterTypes())
  {
    out << keyForType(type) << ' ' << getHighScore(type) << '\n';
  }
}

bool Global::updateHighScore(CharacterType type, int newScore)
{
  const std::size_t idx = toIndex(type);
  if (newScore > highScores[idx])
  {
    highScores[idx] = newScore;
    saveHighScore();
    return true;
  }
  return false;
}

bool Global::updateHighScore(int newScore)
{
  return updateHighScore(selectedCharacter, newScore);
}
