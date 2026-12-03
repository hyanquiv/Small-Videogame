#ifndef ANIMATION_H
#define ANIMATION_H

#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/Texture.hpp>

class Animation
{
private:
  const sf::Texture *currentTexture = nullptr;
  int nFrames = 1;
  int currentFrame = 0;
  float totalTime = 0.0f;
  float switchTime = 0.0f;
  bool finished = false;

public:
  sf::IntRect uvRect;

  Animation();
  Animation(const sf::Texture *, int, float);

  void setAnim(const sf::Texture *, int, float);
  void setnFrames(int);
  void reset();
  void updateAnim(float deltaTime, bool faceRight, bool nativeFacesRight = true, bool loop = true);

  int getCurrentFrame() const { return currentFrame; }
  bool isFinished() const { return finished; }
};

#endif
