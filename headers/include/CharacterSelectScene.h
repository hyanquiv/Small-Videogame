#ifndef CHARACTERSELECTSCENE_HPP
#define CHARACTERSELECTSCENE_HPP

#include <array>
#include <optional>
#include <SFML/Audio/Music.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/Graphics/Texture.hpp>
#include "Animation.h"
#include "BaseScene.h"
#include "CharacterData.h"

class CharacterSelectScene : public BaseScene
{
  struct CharacterSlot
  {
    CharacterType type = CharacterType::Woodcutter;
    const CharacterConfig *config = nullptr;
    const sf::Texture *idleTexture = nullptr;
    const sf::Texture *attackTexture = nullptr;
    std::optional<sf::Sprite> sprite;
    Animation anim;
    bool previewingAttack = false;
    sf::RectangleShape card;
    std::optional<sf::Text> nameLabel;
  };

  static constexpr float windowWidth = 576.0f;

  int selectedIndex = 0;
  std::array<CharacterSlot, 3> slots;

  const sf::Font *pixelFontRef = nullptr;

  // Fondo, paneles y controles visuales
  std::optional<sf::Sprite> bgSprite;
  sf::RectangleShape dimOverlay;
  std::optional<sf::Text> titleText;

  // Panel inferior de estadisticas del personaje enfocado
  sf::RectangleShape statsPanel;
  std::optional<sf::Text> selectedNameText;
  std::optional<sf::Text> selectedRoleText;
  std::optional<sf::Text> selectedTraitText;
  std::optional<sf::Text> selectedRecordText;
  std::optional<sf::Text> lifeLabelText;
  std::optional<sf::Text> speedLabelText;
  std::optional<sf::Text> powerLabelText;
  std::optional<sf::Text> controlsHintText;

  sf::Music bgm;

  // Deteccion por flanco de subida para navegacion limpia
  bool prevLeft = false;
  bool prevRight = false;
  bool prevConfirm = false;
  bool prevCancel = false;

  void applySelectionStyles(bool triggerAttackOnSelected);
  void triggerAttackPreview(CharacterSlot &slot);
  void drawBackBadge(sf::RenderWindow &window) const;
  void drawStatBar(sf::RenderWindow &window,
                   const sf::Vector2f &pos,
                   int rating,
                   const sf::Color &fillColor) const;

public:
  CharacterSelectScene();
  ~CharacterSelectScene() override;
  void update(float elapsed) override;
  void draw(sf::RenderWindow &w) override;
};

#endif
