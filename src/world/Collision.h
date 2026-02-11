#pragma once

#include <glm/glm.hpp>

struct AABB {
    float x, y;         // Position (bottom-left)
    float width, height;

    AABB() : x(0), y(0), width(0), height(0) {}
    AABB(float x, float y, float w, float h) : x(x), y(y), width(w), height(h) {}

    float left() const { return x; }
    float right() const { return x + width; }
    float bottom() const { return y; }
    float top() const { return y + height; }

    glm::vec2 center() const {
        return glm::vec2(x + width / 2.0f, y + height / 2.0f);
    }
};

class Collision {
public:
    // Check if two AABBs are overlapping
    static bool checkAABB(const AABB& a, const AABB& b);

    // Check if point is inside AABB
    static bool pointInAABB(float px, float py, const AABB& box);

    // Get overlap amount (for collision resolution)
    static glm::vec2 getOverlap(const AABB& a, const AABB& b);

    // Resolve collision by moving 'a' out of 'b' (returns correction vector)
    static glm::vec2 resolveCollision(const AABB& a, const AABB& b);
};
