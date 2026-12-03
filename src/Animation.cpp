#include "../headers/include/Animation.h"
#include <cstdlib>

Animation::Animation() = default;

Animation::Animation(const sf::Texture *texture, int nFrames, float switchTime)
{
  setAnim(texture, nFrames, switchTime);
}

void Animation::setAnim(const sf::Texture *texture, int nFrames, float switchTime)
{
  if (texture == nullptr || nFrames <= 0)
    return;

  this->switchTime = switchTime;

  // Reiniciar frame y acumulador cuando cambia la textura activa o la cantidad de frames
  if (currentTexture != texture || this->nFrames != nFrames)
  {
    currentTexture = texture;
    this->nFrames = nFrames;
    totalTime = 0.0f;
    currentFrame = 0;
    finished = false;

    const int frameWidth = static_cast<int>(texture->getSize().x) / nFrames;
    const int frameHeight = static_cast<int>(texture->getSize().y);
    uvRect = sf::IntRect({0, 0}, {frameWidth, frameHeight});
  }
}

void Animation::setnFrames(int nFrames)
{
  if (nFrames <= 0)
    return;

  if (this->nFrames != nFrames)
  {
    this->nFrames = nFrames;
    currentFrame = 0;
    totalTime = 0.0f;
    finished = false;

    if (currentTexture != nullptr)
    {
      const int frameWidth = static_cast<int>(currentTexture->getSize().x) / nFrames;
      const int frameHeight = static_cast<int>(currentTexture->getSize().y);
      uvRect = sf::IntRect({0, 0}, {frameWidth, frameHeight});
    }
  }
}

void Animation::reset()
{
  currentFrame = 0;
  totalTime = 0.0f;
  finished = false;
}

void Animation::updateAnim(float deltaTime, bool faceRight, bool nativeFacesRight, bool loop)
{
  if (nFrames <= 0)
    return;

  if (!finished || loop)
  {
    totalTime += deltaTime;
    if (switchTime > 0.0f)
    {
      while (totalTime >= switchTime)
      {
        totalTime -= switchTime;
        currentFrame++;

        if (currentFrame >= nFrames)
        {
          if (loop)
          {
            currentFrame = 0;
          }
          else
          {
            currentFrame = nFrames - 1;
            totalTime = 0.0f;
            finished = true;
            break;
          }
        }
      }
    }
  }

  if (currentFrame >= nFrames)
    currentFrame = nFrames - 1;

  uvRect.position.y = 0;

  const int frameWidth = std::abs(uvRect.size.x);
  const bool shouldFlip = (faceRight != nativeFacesRight);

  if (!shouldFlip)
  {
    uvRect.position.x = currentFrame * frameWidth;
    uvRect.size.x = frameWidth;
  }
  else
  {
    uvRect.position.x = (currentFrame + 1) * frameWidth;
    uvRect.size.x = -frameWidth;
  }
}
