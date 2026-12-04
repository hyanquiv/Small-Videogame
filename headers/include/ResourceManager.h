#ifndef RESOURCEMANAGER_H
#define RESOURCEMANAGER_H

#include <string>
#include <unordered_map>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Texture.hpp>

class ResourceManager
{
private:
  std::unordered_map<std::string, sf::Texture> textures;
  std::unordered_map<std::string, sf::Font> fonts;

  ResourceManager() = default;

public:
  ResourceManager(const ResourceManager &) = delete;
  ResourceManager &operator=(const ResourceManager &) = delete;

  static ResourceManager &getInstance();

  const sf::Texture &getTexture(const std::string &path, bool smooth = false);
  const sf::Font &getFont(const std::string &path);

  void clear();
};

#endif
