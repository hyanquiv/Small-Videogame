#include "../headers/include/SoundManager.h"
#include "../headers/include/Global.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <SFML/Audio/SoundChannel.hpp>

namespace
{
constexpr float kPi = 3.14159265358979323846f;
constexpr float kTwoPi = 2.0f * kPi;

float triangleWave(float phase)
{
  return (2.0f / kPi) * std::asin(std::sin(phase));
}

float sawtoothWave(float phase)
{
  const float norm = phase / kTwoPi;
  return 2.0f * (norm - std::floor(norm + 0.5f));
}

std::int16_t toPcm16(float sample)
{
  const float clamped = std::clamp(sample, -1.0f, 1.0f);
  return static_cast<std::int16_t>(std::lround(clamped * 32000.0f));
}

float fadeEnvelope(std::size_t i, std::size_t total, std::size_t fadeInSamples, std::size_t fadeOutSamples)
{
  float env = 1.0f;
  if (fadeInSamples > 0 && i < fadeInSamples)
    env *= static_cast<float>(i) / static_cast<float>(fadeInSamples);
  if (fadeOutSamples > 0 && i + fadeOutSamples > total)
    env *= static_cast<float>(total - i) / static_cast<float>(fadeOutSamples);
  return env;
}
} // namespace

SoundManager &SoundManager::getInstance()
{
  static SoundManager instance;
  return instance;
}

void SoundManager::loadBuffer(SoundId id, const std::vector<std::int16_t> &samples)
{
  const std::size_t index = static_cast<std::size_t>(id);
  const std::vector<sf::SoundChannel> monoMap = {sf::SoundChannel::Mono};
  if (!buffers[index].loadFromSamples(
          samples.data(),
          static_cast<std::uint64_t>(samples.size()),
          1,
          sampleRate,
          monoMap))
  {
    throw std::runtime_error("SoundManager: fallo al sintetizar buffer de sonido #" + std::to_string(index));
  }
}

void SoundManager::init()
{
  if (initialized)
    return;

  loadBuffer(SoundId::Parry, synthParry());
  loadBuffer(SoundId::Slash, synthSlash());
  loadBuffer(SoundId::Hit, synthHit());
  loadBuffer(SoundId::Roll, synthRoll());
  loadBuffer(SoundId::Heal, synthHeal());
  loadBuffer(SoundId::Hurt, synthHurt());
  loadBuffer(SoundId::MenuSelect, synthMenuSelect());
  loadBuffer(SoundId::MenuConfirm, synthMenuConfirm());

  // Pool de 8 canales rotativos inicializados con un buffer valido (requisito SFML 3.0)
  channels.clear();
  channels.reserve(channelPoolSize);
  for (std::size_t i = 0; i < channelPoolSize; ++i)
  {
    channels.emplace_back(buffers[0]);
  }
  nextChannel = 0;
  initialized = true;
}

void SoundManager::shutdown()
{
  for (auto &sound : channels)
    sound.stop();
  channels.clear();
  nextChannel = 0;
  initialized = false;
}

void SoundManager::playSound(SoundId id, float volume, float basePitch)
{
  if (!initialized)
    init();

  const std::size_t index = static_cast<std::size_t>(id);
  if (index >= soundCount || channels.empty())
    return;

  const float effectiveScale = Global::getEffectiveVolume() / 100.0f;
  const float scaledVolume = std::clamp(volume * effectiveScale, 0.0f, 100.0f);
  if (scaledVolume <= 0.0f)
    return;

  // Busca un canal libre; si todos estan ocupados, rota el mas antiguo
  std::size_t chosen = nextChannel;
  for (std::size_t offset = 0; offset < channels.size(); ++offset)
  {
    const std::size_t candidate = (nextChannel + offset) % channels.size();
    if (channels[candidate].getStatus() == sf::SoundSource::Status::Stopped)
    {
      chosen = candidate;
      break;
    }
  }
  nextChannel = (chosen + 1) % channels.size();

  std::uniform_real_distribution<float> pitchJitter(0.95f, 1.05f);
  sf::Sound &sound = channels[chosen];
  sound.stop();
  sound.setBuffer(buffers[index]);
  sound.setVolume(scaledVolume);
  sound.setPitch(std::max(0.25f, basePitch * pitchJitter(rng)));
  sound.play();
}

void SoundManager::play(SoundId id, float volume, float basePitch)
{
  getInstance().playSound(id, volume, basePitch);
}

// =============================================================================
// Sintetizadores procedurales (PCM 16-bit mono @ 44100 Hz)
// =============================================================================

std::vector<std::int16_t> SoundManager::synthParry()
{
  // Choque metalico agudo y resonante (~0.28s): 1480 Hz + 2210 Hz + transitorio metalico de 15 ms
  constexpr float duration = 0.28f;
  const std::size_t count = static_cast<std::size_t>(duration * static_cast<float>(sampleRate));
  std::vector<std::int16_t> out(count);

  std::mt19937 noiseRng(0x50A21u);
  std::uniform_real_distribution<float> noiseDist(-1.0f, 1.0f);

  float phaseA = 0.0f;
  float phaseB = 0.0f;
  float phaseC = 0.0f;
  float hpPrevIn = 0.0f;
  float hpPrevOut = 0.0f;

  for (std::size_t i = 0; i < count; ++i)
  {
    const float t = static_cast<float>(i) / static_cast<float>(sampleRate);
    phaseA += kTwoPi * 1480.0f / static_cast<float>(sampleRate);
    phaseB += kTwoPi * 2210.0f / static_cast<float>(sampleRate);
    phaseC += kTwoPi * 3190.0f / static_cast<float>(sampleRate);

    const float toneA = 0.60f * std::sin(phaseA) + 0.40f * triangleWave(phaseA);
    const float toneB = 0.45f * std::sin(phaseB) + 0.55f * triangleWave(phaseB);
    const float toneC = std::sin(phaseC);
    const float ringEnv = std::exp(-t * 11.5f);
    const float metalRing = (0.48f * toneA + 0.38f * toneB + 0.14f * toneC) * ringEnv;

    // Transitorio de ruido metalico agudo en los primeros 15 ms
    float transient = 0.0f;
    if (t < 0.015f)
    {
      const float rawNoise = noiseDist(noiseRng);
      const float highPassed = 0.85f * (hpPrevOut + rawNoise - hpPrevIn);
      hpPrevIn = rawNoise;
      hpPrevOut = highPassed;
      transient = highPassed * std::exp(-t / 0.0045f) * 0.65f;
    }

    const float env = fadeEnvelope(i, count, 60, 440);
    out[i] = toPcm16((metalRing * 0.82f + transient) * env);
  }

  return out;
}

std::vector<std::int16_t> SoundManager::synthSlash()
{
  // Corte de arma (~0.11s): barrido triangular 420 Hz -> 110 Hz + ruido blanco filtrado
  constexpr float duration = 0.11f;
  const std::size_t count = static_cast<std::size_t>(duration * static_cast<float>(sampleRate));
  std::vector<std::int16_t> out(count);

  std::mt19937 noiseRng(0x51A54u);
  std::uniform_real_distribution<float> noiseDist(-1.0f, 1.0f);

  float phase = 0.0f;
  float lpNoise = 0.0f;

  for (std::size_t i = 0; i < count; ++i)
  {
    const float progress = static_cast<float>(i) / static_cast<float>(count);
    const float t = static_cast<float>(i) / static_cast<float>(sampleRate);

    const float freq = 420.0f + (110.0f - 420.0f) * std::pow(progress, 0.8f);
    phase += kTwoPi * freq / static_cast<float>(sampleRate);

    const float alpha = 0.42f - 0.30f * progress;
    lpNoise += alpha * (noiseDist(noiseRng) - lpNoise);

    const float tri = triangleWave(phase);
    const float decay = std::exp(-t * 17.0f);
    const float env = fadeEnvelope(i, count, 180, 320);

    out[i] = toPcm16((0.52f * lpNoise + 0.44f * tri) * decay * env);
  }

  return out;
}

std::vector<std::int16_t> SoundManager::synthHit()
{
  // Impacto seco (~0.10s): golpe grave 140 Hz -> 45 Hz + chasquido breve
  constexpr float duration = 0.10f;
  const std::size_t count = static_cast<std::size_t>(duration * static_cast<float>(sampleRate));
  std::vector<std::int16_t> out(count);

  std::mt19937 noiseRng(0x41701u);
  std::uniform_real_distribution<float> noiseDist(-1.0f, 1.0f);

  float phase = 0.0f;
  float lpSnap = 0.0f;

  for (std::size_t i = 0; i < count; ++i)
  {
    const float progress = static_cast<float>(i) / static_cast<float>(count);
    const float t = static_cast<float>(i) / static_cast<float>(sampleRate);

    const float freq = 140.0f + (45.0f - 140.0f) * std::pow(progress, 0.7f);
    phase += kTwoPi * freq / static_cast<float>(sampleRate);

    const float thud = std::sin(phase) * std::exp(-t * 22.0f);

    lpSnap += 0.35f * (noiseDist(noiseRng) - lpSnap);
    const float snap = (t < 0.022f) ? (lpSnap * std::exp(-t / 0.006f) * 0.60f) : 0.0f;

    const float env = fadeEnvelope(i, count, 45, 240);
    out[i] = toPcm16(std::tanh((thud * 0.85f + snap) * 1.35f) * env);
  }

  return out;
}

std::vector<std::int16_t> SoundManager::synthRoll()
{
  // Whoosh de esquiva (~0.18s): ruido filtrado suave + tono grave con fade-in/fade-out rapido
  constexpr float duration = 0.18f;
  const std::size_t count = static_cast<std::size_t>(duration * static_cast<float>(sampleRate));
  std::vector<std::int16_t> out(count);

  std::mt19937 noiseRng(0x8011u);
  std::uniform_real_distribution<float> noiseDist(-1.0f, 1.0f);

  float lp1 = 0.0f;
  float lp2 = 0.0f;
  float phase = 0.0f;

  for (std::size_t i = 0; i < count; ++i)
  {
    const float progress = static_cast<float>(i) / static_cast<float>(count);

    // Envolvente de campana suave (ataque rapido, caida limpia)
    const float bell = std::pow(std::sin(kPi * progress), 1.15f);
    const float cutoff = 0.06f + 0.12f * bell;

    lp1 += cutoff * (noiseDist(noiseRng) - lp1);
    lp2 += cutoff * (lp1 - lp2);

    const float freq = 135.0f - 55.0f * progress;
    phase += kTwoPi * freq / static_cast<float>(sampleRate);
    const float lowTone = std::sin(phase) * 0.22f;

    out[i] = toPcm16((lp2 * 1.45f + lowTone) * bell * 0.78f);
  }

  return out;
}

std::vector<std::int16_t> SoundManager::synthHeal()
{
  // Arpegio ascendente limpio de 3 notas cortas (Do5 -> Mi5 -> Sol5, ~0.07s c/u)
  constexpr std::array<float, 3> notes = {523.25f, 659.25f, 783.99f};
  constexpr float noteDuration = 0.072f;
  const std::size_t samplesPerNote = static_cast<std::size_t>(noteDuration * static_cast<float>(sampleRate));
  std::vector<std::int16_t> out(samplesPerNote * notes.size(), 0);

  for (std::size_t n = 0; n < notes.size(); ++n)
  {
    const float freq = notes[n];
    float phase = 0.0f;

    for (std::size_t i = 0; i < samplesPerNote; ++i)
    {
      const float t = static_cast<float>(i) / static_cast<float>(sampleRate);
      phase += kTwoPi * freq / static_cast<float>(sampleRate);

      const float tone = 0.85f * std::sin(phase) + 0.15f * std::sin(phase * 2.0f);
      const float decay = std::exp(-t * 9.0f);
      const float env = fadeEnvelope(i, samplesPerNote, 160, 260);
      out[n * samplesPerNote + i] = toPcm16(tone * decay * env * 0.75f);
    }
  }

  return out;
}

std::vector<std::int16_t> SoundManager::synthHurt()
{
  // Diente de sierra grave descendente (190 Hz -> 65 Hz) con ligera distorsion (~0.22s)
  constexpr float duration = 0.22f;
  const std::size_t count = static_cast<std::size_t>(duration * static_cast<float>(sampleRate));
  std::vector<std::int16_t> out(count);

  std::mt19937 noiseRng(0x4027u);
  std::uniform_real_distribution<float> noiseDist(-1.0f, 1.0f);

  float phase = 0.0f;
  float lp = 0.0f;

  for (std::size_t i = 0; i < count; ++i)
  {
    const float progress = static_cast<float>(i) / static_cast<float>(count);
    const float t = static_cast<float>(i) / static_cast<float>(sampleRate);

    const float freq = 190.0f + (65.0f - 190.0f) * std::pow(progress, 0.85f);
    phase += kTwoPi * freq / static_cast<float>(sampleRate);

    const float saw = sawtoothWave(phase);
    const float grit = noiseDist(noiseRng) * 0.14f;
    const float driven = std::tanh((saw + grit) * 2.1f);
    lp += 0.35f * (driven - lp);

    const float decay = std::exp(-t * 8.5f);
    const float env = fadeEnvelope(i, count, 80, 400);
    out[i] = toPcm16(lp * decay * env * 0.80f);
  }

  return out;
}

std::vector<std::int16_t> SoundManager::synthMenuSelect()
{
  // Blip breve de navegacion UI (660 Hz, ~0.05s)
  constexpr float duration = 0.05f;
  const std::size_t count = static_cast<std::size_t>(duration * static_cast<float>(sampleRate));
  std::vector<std::int16_t> out(count);

  float phase = 0.0f;
  for (std::size_t i = 0; i < count; ++i)
  {
    const float t = static_cast<float>(i) / static_cast<float>(sampleRate);
    phase += kTwoPi * 660.0f / static_cast<float>(sampleRate);

    const float wave = 0.70f * std::sin(phase) + 0.30f * triangleWave(phase);
    const float decay = std::exp(-t * 28.0f);
    const float env = fadeEnvelope(i, count, 100, 220);
    out[i] = toPcm16(wave * decay * env * 0.72f);
  }

  return out;
}

std::vector<std::int16_t> SoundManager::synthMenuConfirm()
{
  // Blip breve de confirmacion UI (880 Hz brillante, ~0.06s)
  constexpr float duration = 0.06f;
  const std::size_t count = static_cast<std::size_t>(duration * static_cast<float>(sampleRate));
  std::vector<std::int16_t> out(count);

  float phase = 0.0f;
  for (std::size_t i = 0; i < count; ++i)
  {
    const float t = static_cast<float>(i) / static_cast<float>(sampleRate);
    const float freq = (t < 0.018f) ? 660.0f : 880.0f;
    phase += kTwoPi * freq / static_cast<float>(sampleRate);

    const float wave = 0.72f * std::sin(phase) + 0.28f * triangleWave(phase);
    const float decay = std::exp(-t * 19.0f);
    const float env = fadeEnvelope(i, count, 90, 260);
    out[i] = toPcm16(wave * decay * env * 0.78f);
  }

  return out;
}
