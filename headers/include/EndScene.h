#ifndef ENDSCENE_HPP
#define ENDSCENE_HPP

#include <optional>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Text.hpp>
#include "Animation.h"
#include "BaseScene.h"

class EndScene : public BaseScene
{
  bool victory = false;
  bool isNewRecord = false;
  int finalScore = 0;

  std::optional<sf::Sprite> bgSprite;
  sf::RectangleShape dimOverlay;

  std::optional<sf::Sprite> heroSprite;
  Animation heroAnim;

  std::optional<sf::Text> titleText;
  std::optional<sf::Text> subtitleText;
  std::optional<sf::Text> runScoreText;
  std::optional<sf::Text> recordScoreText;
  std::optional<sf::Text> newRecordBadgeText;
  std::optional<sf::Text> pressStartText;
  std::optional<sf::Text> returnMenuText;

  bool prevConfirm = false;
  bool prevCancel = false;

public:
  explicit EndScene(bool isVictory = false, int achievedScore = 0, bool beatRecord = false);
  void update(float elapsed) override;
  void draw(sf::RenderWindow &w) override;
};

#endif
