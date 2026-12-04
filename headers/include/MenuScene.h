#ifndef MENUSCENE_HPP
#define MENUSCENE_HPP

#include <array>
#include <optional>
#include <string>
#include <SFML/Audio/Music.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Vector2.hpp>
#include "Animation.h"
#include "BaseScene.h"
#include "CharacterData.h"

class MenuScene : public BaseScene
{
  enum class MenuSubState
  {
    Main,
    Records,
    Controls
  };

  struct RecordHeroPreview
  {
    CharacterType type = CharacterType::Woodcutter;
    const CharacterConfig *config = nullptr;
    const sf::Texture *idleTexture = nullptr;
    std::optional<sf::Sprite> sprite;
    Animation anim;
  };

  static constexpr float windowWidth = 576.0f;
  static constexpr float windowHeight = 324.0f;
  static constexpr int mainOptionCount = 4; // 0: JUGAR, 1: RECORDS, 2: CONTROLES, 3: SALIR

  MenuSubState state = MenuSubState::Main;
  int selectedIndex = 0;
  float animTime = 0.0f;

  // Referencia no propietaria a la fuente unificada gestionada por ResourceManager
  const sf::Font *pixelFontRef = nullptr;

  // Fondo, logo original ampliado y texto de ayuda
  std::optional<sf::Sprite> bgSprite;
  sf::RectangleShape dimOverlay;
  std::optional<sf::Sprite> logoSprite;
  std::optional<sf::Text> navHintText;

  // Previsualizaciones animadas de los 3 personajes para la vista RECORDS
  std::array<RecordHeroPreview, 3> recordHeroes;

  sf::Music bgm;

  // Deteccion por flanco de subida para navegacion precisa
  bool prevUp = false;
  bool prevDown = false;
  bool prevConfirm = false;
  bool prevCancel = false;
  bool prevBackspace = false;

  void drawPixelPanel(sf::RenderWindow &w,
                      float panelX,
                      float panelY,
                      float panelW,
                      float panelH) const;
  void drawPixelButton(sf::RenderWindow &w,
                       const sf::Vector2f &center,
                       float width,
                       float height,
                       const std::string &label,
                       bool selected) const;
  void drawRecordsPanel(sf::RenderWindow &w) const;
  void drawControlsPanel(sf::RenderWindow &w) const;

public:
  MenuScene();
  ~MenuScene() override;
  void update(float elapsed) override;
  void draw(sf::RenderWindow &w) override;
};

#endif
