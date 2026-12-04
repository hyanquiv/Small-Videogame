#ifndef SOUNDMANAGER_H
#define SOUNDMANAGER_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <random>
#include <vector>
#include <SFML/Audio/Sound.hpp>
#include <SFML/Audio/SoundBuffer.hpp>

enum class SoundId : std::size_t
{
  Parry = 0,
  Slash,
  Hit,
  Roll,
  Heal,
  Hurt,
  MenuSelect,
  MenuConfirm,
  Count
};

class SoundManager
{
private:
  static constexpr unsigned int sampleRate = 44100;
  static constexpr std::size_t channelPoolSize = 8;
  static constexpr std::size_t soundCount = static_cast<std::size_t>(SoundId::Count);

  // buffers debe declararse ANTES que channels para garantizar destruccion segura
  std::array<sf::SoundBuffer, soundCount> buffers;
  std::vector<sf::Sound> channels;
  std::size_t nextChannel = 0;
  std::mt19937 rng{std::random_device{}()};
  bool initialized = false;

  SoundManager() = default;

  void loadBuffer(SoundId id, const std::vector<std::int16_t> &samples);

  static std::vector<std::int16_t> synthParry();
  static std::vector<std::int16_t> synthSlash();
  static std::vector<std::int16_t> synthHit();
  static std::vector<std::int16_t> synthRoll();
  static std::vector<std::int16_t> synthHeal();
  static std::vector<std::int16_t> synthHurt();
  static std::vector<std::int16_t> synthMenuSelect();
  static std::vector<std::int16_t> synthMenuConfirm();

public:
  SoundManager(const SoundManager &) = delete;
  SoundManager &operator=(const SoundManager &) = delete;

  static SoundManager &getInstance();

  /// Sintetiza todos los SFX en memoria e inicializa el pool de canales sf::Sound
  void init();

  /// Detiene y libera los canales activos antes de cerrar el contexto de audio SFML
  void shutdown();

  /// Reproduce un efecto en un canal disponible del pool con variacion sutil de tono (0.95..1.05)
  void playSound(SoundId id, float volume = 72.0f, float basePitch = 1.0f);

  /// Atajo estatico conveniente: SoundManager::play(SoundId::Parry)
  static void play(SoundId id, float volume = 72.0f, float basePitch = 1.0f);
};

#endif
