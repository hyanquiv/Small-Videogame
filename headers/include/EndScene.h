#ifndef ENDSCENE_HPP
#define ENDSCENE_HPP

#include <optional>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Text.hpp>
#include "BaseScene.h"

class EndScene : public BaseScene
{
  sf::Font titleFont;
  std::optional<sf::Text> titleText;
  std::optional<sf::Text> scoreText;
  std::optional<sf::Text> pressStartText;
  std::optional<sf::Text> returnMenuText;

public:
  EndScene();
  void update(float elapsed) override;
  void draw(sf::RenderWindow &w) override;
};

#endif
