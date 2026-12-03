#ifndef MENUSCENE_HPP
#define MENUSCENE_HPP

#include <optional>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Text.hpp>
#include "BaseScene.h"

class MenuScene : public BaseScene
{
  sf::Font titleFont;
  std::optional<sf::Text> titleText;
  std::optional<sf::Text> scoreText;
  std::optional<sf::Text> pressStartText;

public:
  MenuScene();
  void update(float elapsed) override;
  void draw(sf::RenderWindow &w) override;
};

#endif
