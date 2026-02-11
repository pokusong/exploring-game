#pragma once

#include "world/Collision.h"
#include "rendering/Renderer.h"
#include "character/Player.h"
#include <vector>
#include <random>
#include <string>

// Forward declaration
class Player;

// Enemy (Zombie) structure
struct Zombie {
    AABB bounds;
    float health;
    float maxHealth;
    glm::vec2 velocity;
    bool active;
    float attackCooldown;
    glm::vec3 color;

    Zombie() 
        : bounds(0, 0, 35, 50)
        , health(30.0f)
        , maxHealth(30.0f)
        , velocity(0.0f)
        , active(false)
        , attackCooldown(0.0f)
        , color(0.4f, 0.6f, 0.3f)  // Zombie green
    {}
};

// Minigame types
enum class MinigameType {
    NONE,
    ZOMBIE_FIGHT,
    DEFENSE,      // Future expansion
    PUZZLE        // Future expansion
};

// Minigame result
enum class MinigameResult {
    IN_PROGRESS,
    WON,
    LOST
};

class Minigame {
public:
    Minigame();
    ~Minigame() = default;

    // Start a specific minigame
    void start(MinigameType type, float playerX, float groundY);

    // Update the active minigame
    MinigameResult update(float deltaTime, Player& player);

    // Render the minigame
    void render(Renderer& renderer);

    // Check if a minigame is active
    bool isActive() const { return m_active; }

    // Get current minigame type
    MinigameType getType() const { return m_type; }

    // End the minigame
    void end();

    // Get minigame bounds (for keeping player contained)
    AABB getArenaBounds() const { return m_arenaBounds; }
    float getArenaGroundY() const { return m_arenaGroundY; }

private:
    // Zombie fight specific
    void updateZombieFight(float deltaTime, Player& player);
    void spawnZombie();
    void renderZombieFight(Renderer& renderer);

    bool m_active;
    MinigameType m_type;
    float m_timer;

    // Arena bounds
    AABB m_arenaBounds;
    float m_arenaGroundY;
    float m_arenaWidth;
    float m_arenaHeight;

    // Zombie fight data
    std::vector<Zombie> m_zombies;
    int m_zombiesToSpawn;
    int m_zombiesKilled;
    float m_spawnTimer;
    float m_spawnInterval;
    int m_waveNumber;

    // RNG
    std::mt19937 m_rng;
};
