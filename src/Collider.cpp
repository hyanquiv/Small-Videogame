#include "../headers/include/Collider.h"

Collider::Collider(const sf::FloatRect &bounds, bool oneWay)
    : bounds(bounds), oneWay(oneWay)
{
}

bool Collider::intersects(const sf::FloatRect &other) const
{
  return bounds.findIntersection(other).has_value();
}

bool Collider::resolveLanding(const sf::FloatRect &entityHitbox,
                              float prevBottom,
                              float velocityY,
                              float &outSurfaceTop) const
{
  if (velocityY < 0.0f)
    return false;

  constexpr float edgeMargin = 2.0f;
  const float entityLeft = entityHitbox.position.x;
  const float entityRight = entityHitbox.position.x + entityHitbox.size.x;
  const float entityBottom = entityHitbox.position.y + entityHitbox.size.y;

  const bool horizOverlap =
      (entityRight > left() + edgeMargin) && (entityLeft < right() - edgeMargin);
  if (!horizOverlap)
    return false;

  const float surfaceTop = top();
  constexpr float landingTolerance = 6.0f;

  if (prevBottom <= surfaceTop + landingTolerance && entityBottom >= surfaceTop)
  {
    outSurfaceTop = surfaceTop;
    return true;
  }

  return false;
}
