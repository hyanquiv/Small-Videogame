#ifndef MENUSCENE_HPP
#define MENUSCENE_HPP

#include <array>
#include <optional>
#include <SFML/Audio/Music.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/Graphics/Texture.hpp>
#include "BaseScene.h"

class MenuScene : public BaseScene
{
  enum class MenuSubState
  {
    Main,
    Records,
    Controls
  };

  static constexpr float windowWidth = 576.0f;
  static constexpr float windowHeight = 324.0f;
  static constexpr int mainOptionCount = 4; // 0: PLAY, 1: RECORDS, 2: CONTROLES, 3: EXIT

  MenuSubState state = MenuSubState::Main;
  int selectedIndex = 0;

  // Referencias no propietarias a recursos gestionados por ResourceManager
  const sf::Font *pixelFontRef = nullptr;

  // Sprites de los 4 botones en assets/menu-tiles/ (PLAY, RECORDS, CONTROLES, EXIT)
  std::array<const sf::Texture *, mainOptionCount> selectedTextures{};
  std::array<const sf::Texture *, mainOptionCount> unselectedTextures{};
  std::array<std::optional<sf::Sprite>, mainOptionCount> buttonSprites;

  // Fondo, logo ampliado y texto de ayuda
  std::optional<sf::Sprite> bgSprite;
  sf::RectangleShape dimOverlay;
  std::optional<sf::Sprite> logoSprite;
  std::optional<sf::Text> navHintText;

  // Subvista de Records
  sf::RectangleShape recordsPanel;
  std::optional<sf::Text> recordsTitleText;
  std::optional<sf::Text> recordsScoreText;
  std::optional<sf::Sprite> backButtonSprite;
  std::optional<sf::Text> recordsHintText;

  // Boton de regreso para el panel de Controles
  std::optional<sf::Sprite> controlsBackSprite;

  sf::Music bgm;

  // Deteccion por flanco de subida para navegacion precisa
  bool prevUp = false;
  bool prevDown = false;
  bool prevConfirm = false;
  bool prevCancel = false;
  bool prevBackspace = false;

  void refreshButtonTextures();
  void refreshRecordsText();
  void drawControlsPanel(sf::RenderWindow &w) const;

public:
  MenuScene();
  ~MenuScene() override;
  void update(float elapsed) override;
  void draw(sf::RenderWindow &w) override;
};

#endif
