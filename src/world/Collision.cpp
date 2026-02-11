#include "world/Collision.h"
#include <algorithm>
#include <cmath>

bool Collision::checkAABB(const AABB& a, const AABB& b) {
    return a.left() < b.right() &&
           a.right() > b.left() &&
           a.bottom() < b.top() &&
           a.top() > b.bottom();
}

bool Collision::pointInAABB(float px, float py, const AABB& box) {
    return px >= box.left() && px <= box.right() &&
           py >= box.bottom() && py <= box.top();
}

glm::vec2 Collision::getOverlap(const AABB& a, const AABB& b) {
    float overlapX = std::min(a.right(), b.right()) - std::max(a.left(), b.left());
    float overlapY = std::min(a.top(), b.top()) - std::max(a.bottom(), b.bottom());
    return glm::vec2(overlapX, overlapY);
}

glm::vec2 Collision::resolveCollision(const AABB& a, const AABB& b) {
    if (!checkAABB(a, b)) {
        return glm::vec2(0.0f);
    }

    glm::vec2 overlap = getOverlap(a, b);
    glm::vec2 correction(0.0f);

    // Determine which axis has smaller overlap (that's where we push out)
    if (overlap.x < overlap.y) {
        // Push out horizontally
        if (a.center().x < b.center().x) {
            correction.x = -overlap.x;
        } else {
            correction.x = overlap.x;
        }
    } else {
        // Push out vertically
        if (a.center().y < b.center().y) {
            correction.y = -overlap.y;
        } else {
            correction.y = overlap.y;
        }
    }

    return correction;
}
