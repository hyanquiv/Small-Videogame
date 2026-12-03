#ifndef ENDSCENE_HPP
#define ENDSCENE_HPP

#include <optional>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Text.hpp>
#include "BaseScene.h"

class EndScene : public BaseScene
{
  std::optional<sf::Sprite> bgSprite;
  sf::RectangleShape dimOverlay;
  std::optional<sf::Text> titleText;
  std::optional<sf::Text> scoreText;
  std::optional<sf::Text> pressStartText;
  std::optional<sf::Text> returnMenuText;

  bool prevConfirm = false;
  bool prevCancel = false;

public:
  EndScene();
  void update(float elapsed) override;
  void draw(sf::RenderWindow &w) override;
};

#endif
