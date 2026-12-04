#include "../headers/include/ResourceManager.h"
#include <stdexcept>
#include <utility>

ResourceManager &ResourceManager::getInstance()
{
  static ResourceManager instance;
  return instance;
}

const sf::Texture &ResourceManager::getTexture(const std::string &path)
{
  auto it = textures.find(path);
  if (it != textures.end())
    return it->second;

  sf::Texture texture;
  if (!texture.loadFromFile(path))
  {
    throw std::runtime_error("ResourceManager: no se pudo cargar la textura '" + path + "'");
  }

  auto [insertedIt, inserted] = textures.emplace(path, std::move(texture));
  return insertedIt->second;
}

const sf::Font &ResourceManager::getFont(const std::string &path)
{
  auto it = fonts.find(path);
  if (it != fonts.end())
    return it->second;

  sf::Font font;
  if (!font.openFromFile(path))
  {
    throw std::runtime_error("ResourceManager: no se pudo cargar la fuente '" + path + "'");
  }
  font.setSmooth(false);

  auto [insertedIt, inserted] = fonts.emplace(path, std::move(font));
  return insertedIt->second;
}

void ResourceManager::clear()
{
  textures.clear();
  fonts.clear();
}
