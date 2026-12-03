#ifndef ANIMATION_H
#define ANIMATION_H

#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/Texture.hpp>

class Animation
{
private:
  /*Variables Miembro*/
  const sf::Texture *currentTexture = nullptr;
  int nFrames = 1;
  int currentFrame = 0;
  float totalTime = 0.0f;
  float switchTime = 0.0f;

public:
  /*Variables Miembro*/
  sf::IntRect uvRect;
  /*Funciones Miembro*/
  Animation();
  Animation(const sf::Texture *, int, float);
  ~Animation();
  void setAnim(const sf::Texture *, int, float);
  void setnFrames(int);
  void updateAnim(float deltaTime, bool faceRight, bool nativeFacesRight = true);
};

#endif
