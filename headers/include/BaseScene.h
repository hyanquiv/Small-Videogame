#ifndef BASESCENE_HPP
#define BASESCENE_HPP

#include <memory>
#include <vector>
#include <SFML/Graphics/RenderWindow.hpp>
#include "Entity.h"

/***
 * Representa una escena del juego.
 * Para crear una nueva clase de escena, heredar de esta clase
 * y redefinir el comportamiento de los metodos
 */
class BaseScene
{
  std::vector<std::unique_ptr<Entity>> entities;
  std::vector<Entity *> to_delete;

protected:
  // Procesa las eliminaciones diferidas pendientes liberando memoria via unique_ptr
  void flushRemovals();

public:
  virtual ~BaseScene() = default;

  // funcion que sera invocada para actualizar la escena
  virtual void update(float);

  // funcion que sera invocada para dibujar la escena
  virtual void draw(sf::RenderWindow &);

  // agrega un nuevo actor a la escena (transfiere propiedad)
  void add(std::unique_ptr<Entity>);

  // marca un actor para eliminacion diferida
  void remove(Entity *e);
};

#endif
