#ifndef CHARACTERDATA_H
#define CHARACTERDATA_H

#include <array>

enum class CharacterType
{
  Woodcutter = 0,
  GraveRobber = 1,
  SteamMan = 2
};

struct CharacterConfig
{
  CharacterType type;
  const char *name;
  const char *role;
  const char *traitSummary;

  const char *idlePath;
  const char *runPath;
  const char *attack1Path;
  const char *attack2Path;
  const char *attack3Path;
  const char *jumpPath;
  const char *hurtPath;
  const char *deathPath;

  int idleFrames;
  int runFrames;
  int attack1Frames;
  int attack2Frames;
  int attack3Frames;
  int jumpFrames;
  int hurtFrames;
  int deathFrames;

  // Estadisticas diferenciadas
  int maxHP;
  float moveSpeed;
  float jumpSpeed;
  int attackDamage;
  float attackCooldown;
  float attackFrameTime;
  int activeAttackStartFrame;
  int activeAttackEndFrame;

  // Hitbox corporal (48x48, orientacion nativa derecha)
  float hitboxOffsetX;
  float hitboxOffsetY;
  float hitboxWidth;
  float hitboxHeight;
  float feetOffsetY;

  // Hitbox de ataque base (48x48, orientacion nativa derecha)
  float attackOffsetX;
  float attackOffsetY;
  float attackWidth;
  float attackHeight;

  // Efecto extra de vapor (SteamMan)
  bool hasSteamEffect;
  const char *steamEffectPath;
  int steamEffectFrames;

  // Escala visual 1..5 para barras de estadisticas en CharacterSelectScene
  int lifeRating;
  int speedRating;
  int powerRating;
};

inline const std::array<CharacterType, 3> &getAllCharacterTypes()
{
  static constexpr std::array<CharacterType, 3> types = {
      CharacterType::Woodcutter,
      CharacterType::GraveRobber,
      CharacterType::SteamMan};
  return types;
}

inline const CharacterConfig &getCharacterConfig(CharacterType type)
{
  static constexpr CharacterConfig woodcutterConfig{
      CharacterType::Woodcutter,
      "WOODCUTTER",
      "Equilibrado / Tanque",
      "4 corazones  |  Combo equilibrado",
      "./assets/characters/1 Woodcutter/Woodcutter_idle.png",
      "./assets/characters/1 Woodcutter/Woodcutter_run.png",
      "./assets/characters/1 Woodcutter/Woodcutter_attack1.png",
      "./assets/characters/1 Woodcutter/Woodcutter_attack2.png",
      "./assets/characters/1 Woodcutter/Woodcutter_attack3.png",
      "./assets/characters/1 Woodcutter/Woodcutter_jump.png",
      "./assets/characters/1 Woodcutter/Woodcutter_hurt.png",
      "./assets/characters/1 Woodcutter/Woodcutter_death.png",
      4, 6, 6, 6, 6, 6, 3, 6,
      4, 180.0f, -420.0f, 2, 0.35f, 0.065f, 3, 4,
      6.0f, 17.0f, 18.0f, 30.0f, 47.0f,
      22.0f, 12.0f, 26.0f, 34.0f,
      false, "", 0,
      5, 3, 3};

  static constexpr CharacterConfig graveRobberConfig{
      CharacterType::GraveRobber,
      "GRAVEROBBER",
      "Agil / Veloz",
      "Salto alto  |  Combo ultrarrapido",
      "./assets/characters/2 GraveRobber/GraveRobber_idle.png",
      "./assets/characters/2 GraveRobber/GraveRobber_run.png",
      "./assets/characters/2 GraveRobber/GraveRobber_attack1.png",
      "./assets/characters/2 GraveRobber/GraveRobber_attack2.png",
      "./assets/characters/2 GraveRobber/GraveRobber_attack3.png",
      "./assets/characters/2 GraveRobber/GraveRobber_jump.png",
      "./assets/characters/2 GraveRobber/GraveRobber_hurt.png",
      "./assets/characters/2 GraveRobber/GraveRobber_death.png",
      4, 6, 6, 6, 6, 6, 3, 6,
      3, 235.0f, -460.0f, 1, 0.25f, 0.050f, 3, 4,
      6.0f, 16.0f, 18.0f, 31.0f, 47.0f,
      20.0f, 10.0f, 25.0f, 36.0f,
      false, "", 0,
      3, 5, 2};

  static constexpr CharacterConfig steamManConfig{
      CharacterType::SteamMan,
      "STEAMMAN",
      "Fuerte / Pesado",
      "Gran alcance  |  Remate de vapor",
      "./assets/characters/3 SteamMan/SteamMan_idle.png",
      "./assets/characters/3 SteamMan/SteamMan_run.png",
      "./assets/characters/3 SteamMan/SteamMan_attack1.png",
      "./assets/characters/3 SteamMan/SteamMan_attack2.png",
      "./assets/characters/3 SteamMan/SteamMan_attack3.png",
      "./assets/characters/3 SteamMan/SteamMan_jump.png",
      "./assets/characters/3 SteamMan/SteamMan_hurt.png",
      "./assets/characters/3 SteamMan/SteamMan_death.png",
      4, 6, 6, 6, 6, 6, 3, 6,
      3, 155.0f, -395.0f, 3, 0.42f, 0.075f, 3, 4,
      5.0f, 13.0f, 19.0f, 34.0f, 47.0f,
      20.0f, 8.0f, 36.0f, 38.0f,
      true, "./assets/characters/4 Effects/SteamMan_steam_14x28.png", 4,
      3, 2, 5};

  switch (type)
  {
    case CharacterType::GraveRobber:
      return graveRobberConfig;
    case CharacterType::SteamMan:
      return steamManConfig;
    case CharacterType::Woodcutter:
    default:
      return woodcutterConfig;
  }
}

#endif
