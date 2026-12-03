#include "../headers/include/BaseScene.h"
#include <algorithm>
#include <utility>

void BaseScene::update(float elapsed)
{
  for (const auto &e : entities)
    e->update(elapsed);

  // elimina actores diferidos liberando su memoria via unique_ptr
  for (Entity *d : to_delete)
  {
    auto it = std::find_if(
        entities.begin(),
        entities.end(),
        [d](const std::unique_ptr<Entity> &ptr) { return ptr.get() == d; });
    if (it != entities.end())
      entities.erase(it);
  }
  to_delete.clear();
}

void BaseScene::draw(sf::RenderWindow &w)
{
  for (const auto &e : entities)
    e->draw(w);
}

void BaseScene::add(std::unique_ptr<Entity> e)
{
  if (e)
    entities.push_back(std::move(e));
}

void BaseScene::remove(Entity *e)
{
  if (e != nullptr)
    to_delete.push_back(e);
}
