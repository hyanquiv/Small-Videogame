#ifndef ENEMY_H
#define ENEMY_H

#include <optional>
#include <string>
#include <vector>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Vector2.hpp>
#include "Animation.h"
#include "Entity.h"
#include "Terrain.h"

enum class EnemyType
{
  Vulture,
  Hyena,
  Scorpio,
  BattleTurtle
};

struct EnemySpec;

class Enemy : public Entity
{
private:
  EnemyType type = EnemyType::Vulture;
  const EnemySpec *spec = nullptr;

  // Texturas compartidas gestionadas por ResourceManager
  const sf::Texture *walkTexture = nullptr;
  const sf::Texture *attackTexture = nullptr;
  const sf::Texture *hurtTexture = nullptr;
  const sf::Texture *deathTexture = nullptr;
  const sf::Texture *activeTexture = nullptr;

  std::optional<sf::Sprite> spEnemy;
  const std::vector<Terrain> *terrains = nullptr;

  // Fisica e IA
  sf::Vector2f velocity{0.0f, 0.0f};
  sf::Vector2f targetPos{100.0f, 213.0f};
  float speedMultiplier = 1.0f;
  float patrolDir = -1.0f;
  bool isGrounded = false;
  float hopCooldownTimer = 0.0f;

  // Combate y estado
  int hp = 1;
  int maxHP = 1;
  float attackCooldownTimer = 0.0f;
  float hurtTimer = 0.0f;
  float hitInvulnTimer = 0.0f;
  float recoilTimer = 0.0f;
  bool isAttacking = false;
  bool dying = false;

  // Animacion
  Animation enemyAnim;
  bool faceR = true;

  static constexpr float windowWidth = 576.0f;
  static constexpr float flyingMaxY = 205.0f;
  static constexpr float defaultGroundTopY = 260.0f;
  static constexpr float gravity = 980.0f;
  static constexpr float minSpawnDistance = 160.0f;

  void setActiveTexture(const sf::Texture *texture);
  void updateFlying(float elapsed, float maxX);
  void updateGround(float elapsed, float maxX);
  void updateAnimation(float elapsed);

public:
  explicit Enemy(EnemyType enemyType = EnemyType::Vulture,
                 const sf::Vector2f &avoidPos = {100.0f, 213.0f},
                 float speedScale = 1.0f,
                 const std::vector<Terrain> *worldTerrains = nullptr);

  void setTargetPosition(const sf::Vector2f &pos) { targetPos = pos; }

  // Manejo de escena
  void update(float elapsed) override;
  void draw(sf::RenderWindow &) override;

  // Combate y consultas
  bool takeDamage(int amount = 1, float knockbackDirX = 0.0f);
  void displace(float dx);
  void applyRepulsion(float pushDirX, float speed = 130.0f);
  bool canDealDamage() const { return !dying && hurtTimer <= 0.0f; }
  bool isDying() const { return dying; }
  bool isDeathAnimFinished() const { return dying && enemyAnim.isFinished(); }
  bool isBoss() const;

  EnemyType getType() const { return type; }
  std::string getDisplayName() const;
  int getHP() const { return hp; }
  int getMaxHP() const { return maxHP; }
  int getScoreValue() const;

  sf::Sprite getSprite() const;
  sf::FloatRect getHitbox() const;
};

#endif
