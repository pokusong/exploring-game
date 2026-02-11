#include "minigame/Minigame.h"
#include "character/Inventory.h"
#include <algorithm>
#include <cmath>
#include <iostream>

Minigame::Minigame()
    : m_active(false)
    , m_type(MinigameType::NONE)
    , m_timer(0.0f)
    , m_arenaGroundY(100.0f)
    , m_arenaWidth(600.0f)
    , m_arenaHeight(400.0f)
    , m_zombiesToSpawn(0)
    , m_zombiesKilled(0)
    , m_spawnTimer(0.0f)
    , m_spawnInterval(2.0f)
    , m_waveNumber(1)
    , m_rng(std::random_device{}())
{
}

void Minigame::start(MinigameType type, float playerX, float groundY) {
    m_active = true;
    m_type = type;
    m_timer = 0.0f;
    m_arenaGroundY = groundY;

    // Set up arena centered around player
    float arenaX = playerX - m_arenaWidth / 2.0f;
    m_arenaBounds = AABB(arenaX, m_arenaGroundY, m_arenaWidth, m_arenaHeight);

    switch (type) {
        case MinigameType::ZOMBIE_FIGHT:
            m_zombies.clear();
            m_zombiesToSpawn = 5;  // 5 zombies per wave
            m_zombiesKilled = 0;
            m_spawnTimer = 0.0f;
            m_spawnInterval = 1.5f;  // Faster spawning
            m_waveNumber = 1;
            // Spawn first zombie immediately!
            spawnZombie();
            m_zombiesToSpawn--;
            std::cout << "=== ZOMBIE FIGHT! ===" << std::endl;
            std::cout << "Press E to ATTACK!" << std::endl;
            std::cout << "Use 1/2/3 to equip items!" << std::endl;
            break;
        default:
            break;
    }
}

MinigameResult Minigame::update(float deltaTime, Player& player) {
    if (!m_active) {
        return MinigameResult::IN_PROGRESS;
    }

    m_timer += deltaTime;

    switch (m_type) {
        case MinigameType::ZOMBIE_FIGHT:
            updateZombieFight(deltaTime, player);
            break;
        default:
            break;
    }

    // Check win condition (all zombies killed and none left to spawn)
    if (m_type == MinigameType::ZOMBIE_FIGHT) {
        int activeZombies = 0;
        for (const auto& z : m_zombies) {
            if (z.active) activeZombies++;
        }

        if (activeZombies == 0 && m_zombiesToSpawn <= 0) {
            return MinigameResult::WON;
        }

        // Check lose condition
        if (!player.isAlive()) {
            return MinigameResult::LOST;
        }
    }

    return MinigameResult::IN_PROGRESS;
}

void Minigame::updateZombieFight(float deltaTime, Player& player) {
    // Spawn zombies
    if (m_zombiesToSpawn > 0) {
        m_spawnTimer += deltaTime;
        if (m_spawnTimer >= m_spawnInterval) {
            m_spawnTimer = 0.0f;
            spawnZombie();
            m_zombiesToSpawn--;
        }
    }

    // Update zombies
    float zombieSpeed = 60.0f + (m_waveNumber * 10.0f);
    AABB playerBounds = player.getBounds();
    glm::vec2 playerCenter = playerBounds.center();

    for (auto& zombie : m_zombies) {
        if (!zombie.active) continue;

        // Move towards player
        glm::vec2 zombieCenter = zombie.bounds.center();
        glm::vec2 direction = playerCenter - zombieCenter;
        float distance = glm::length(direction);

        if (distance > 0.0f) {
            direction = glm::normalize(direction);
            zombie.velocity.x = direction.x * zombieSpeed;
        }

        // Update position
        zombie.bounds.x += zombie.velocity.x * deltaTime;

        // Keep zombie in arena
        if (zombie.bounds.x < m_arenaBounds.x) {
            zombie.bounds.x = m_arenaBounds.x;
        }
        if (zombie.bounds.right() > m_arenaBounds.right()) {
            zombie.bounds.x = m_arenaBounds.right() - zombie.bounds.width;
        }

        // Attack cooldown
        if (zombie.attackCooldown > 0.0f) {
            zombie.attackCooldown -= deltaTime;
        }

        // Check collision with player
        if (Collision::checkAABB(zombie.bounds, playerBounds)) {
            if (zombie.attackCooldown <= 0.0f) {
                player.takeDamage(10);
                zombie.attackCooldown = 1.0f;  // 1 second cooldown
            }
        }

        // Check if player is attacking this zombie
        if (player.isAttacking()) {
            AABB attackBounds = player.getAttackBounds();
            if (Collision::checkAABB(attackBounds, zombie.bounds)) {
                // Use player's attack damage (affected by sword)
                float damage = player.getAttackDamage();
                zombie.health -= damage;
                
                // Show damage feedback
                if (player.getInventory().hasSwordEquipped()) {
                    std::cout << "CRITICAL HIT! " << damage << " damage!" << std::endl;
                }
                
                if (zombie.health <= 0.0f) {
                    zombie.active = false;
                    m_zombiesKilled++;
                    std::cout << "Zombie killed! (" << m_zombiesKilled << "/5)" << std::endl;
                }
            }
        }
    }

    // Contain player in arena
    AABB pBounds = player.getBounds();
    if (pBounds.x < m_arenaBounds.x) {
        player.setPosition(m_arenaBounds.x, pBounds.y);
    }
    if (pBounds.right() > m_arenaBounds.right()) {
        player.setPosition(m_arenaBounds.right() - pBounds.width, pBounds.y);
    }
}

void Minigame::spawnZombie() {
    Zombie zombie;
    
    // Spawn on either left or right edge of arena
    std::uniform_int_distribution<int> sideDist(0, 1);
    bool spawnLeft = sideDist(m_rng) == 0;

    if (spawnLeft) {
        zombie.bounds.x = m_arenaBounds.x;
    } else {
        zombie.bounds.x = m_arenaBounds.right() - zombie.bounds.width;
    }
    zombie.bounds.y = m_arenaGroundY;
    zombie.active = true;
    zombie.health = zombie.maxHealth;

    m_zombies.push_back(zombie);
}

void Minigame::render(Renderer& renderer) {
    if (!m_active) return;

    switch (m_type) {
        case MinigameType::ZOMBIE_FIGHT:
            renderZombieFight(renderer);
            break;
        default:
            break;
    }
}

void Minigame::renderZombieFight(Renderer& renderer) {
    // Draw arena background (darker area)
    renderer.drawRect(m_arenaBounds.x, m_arenaGroundY - 20.0f, 
                     m_arenaBounds.width, m_arenaBounds.height + 20.0f,
                     glm::vec3(0.15f, 0.1f, 0.1f));

    // Draw arena floor
    renderer.drawRect(m_arenaBounds.x, 0.0f, 
                     m_arenaBounds.width, m_arenaGroundY,
                     glm::vec3(0.25f, 0.2f, 0.15f));

    // Draw arena borders
    float borderWidth = 10.0f;
    glm::vec3 borderColor(0.5f, 0.3f, 0.2f);

    // Left border
    renderer.drawRect(m_arenaBounds.x - borderWidth, 0.0f, 
                     borderWidth, m_arenaBounds.height + m_arenaGroundY,
                     borderColor);
    // Right border
    renderer.drawRect(m_arenaBounds.right(), 0.0f, 
                     borderWidth, m_arenaBounds.height + m_arenaGroundY,
                     borderColor);

    // Draw zombies
    for (const auto& zombie : m_zombies) {
        if (!zombie.active) continue;

        renderer.drawRect(zombie.bounds.x, zombie.bounds.y,
                         zombie.bounds.width, zombie.bounds.height,
                         zombie.color);

        // Health bar above zombie
        float healthBarWidth = zombie.bounds.width;
        float healthBarHeight = 5.0f;
        float healthPercent = zombie.health / zombie.maxHealth;

        // Background
        renderer.drawRect(zombie.bounds.x, zombie.bounds.top() + 5.0f,
                         healthBarWidth, healthBarHeight,
                         glm::vec3(0.3f, 0.0f, 0.0f));
        // Health
        renderer.drawRect(zombie.bounds.x, zombie.bounds.top() + 5.0f,
                         healthBarWidth * healthPercent, healthBarHeight,
                         glm::vec3(0.0f, 0.8f, 0.0f));
    }
}

void Minigame::end() {
    m_active = false;
    m_type = MinigameType::NONE;
    m_zombies.clear();
}
