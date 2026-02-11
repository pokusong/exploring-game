#pragma once

#include "world/Collision.h"
#include "rendering/Renderer.h"
#include "rendering/Texture.h"
#include "character/Inventory.h"
#include <glm/glm.hpp>

class Player {
public:
    Player();
    ~Player() = default;

    void init(float x, float y);
    void update(float deltaTime);
    void render(Renderer& renderer);

    // Load player texture
    bool loadTexture();

    // Input handling
    void setMoveLeft(bool value) { m_moveLeft = value; }
    void setMoveRight(bool value) { m_moveRight = value; }
    void jump();           // Call when jump key pressed (buffers if not grounded)
    void tryStartDash();   // Call when dash key pressed
    void applyBufferedJumpIfPending();  // Call after collision; consumes buffer if grounded/coyote/wall
    void attack();

    // Position and collision
    glm::vec2 getPosition() const { return glm::vec2(m_bounds.x, m_bounds.y); }
    void setPosition(float x, float y);
    const AABB& getBounds() const { return m_bounds; }

    // Ground collision
    void setGrounded(bool grounded) { m_isGrounded = grounded; }
    bool isGrounded() const { return m_isGrounded; }
    void grantCoyoteTime() { m_coyoteTime = 0.12f; }  // Call after collision when grounded

    // Wall (for wall slide / wall jump)
    void setOnWall(bool onWall, bool wallOnLeft);
    bool isOnWall() const { return m_onWall; }

    // Apply collision correction
    void applyCorrection(const glm::vec2& correction);

    // Combat
    int getHealth() const { return m_health; }
    int getMaxHealth() const { return m_maxHealth; }
    void setMaxHealth(int maxH);  // For shop upgrades
    void takeDamage(int damage);
    void takeDamageFromSource(int damage, float sourceX);  // Damage + knockback away from source
    void heal(int amount);
    bool isAttacking() const { return m_attackTimer > 0.0f; }
    AABB getAttackBounds() const;
    float getAttackDamage() const;  // Returns damage modified by equipped items + red potion

    // State
    bool isAlive() const { return m_health > 0; }
    void reset();
    
    // Inventory
    Inventory& getInventory() { return m_inventory; }
    const Inventory& getInventory() const { return m_inventory; }
    void useItemInSlot(int slot);  // Use item in specific hotbar slot
    void activateShardBuff(float duration);  // Speed + invincibility + damage boost

    // Velocity access (for camera smoothing, etc.)
    glm::vec2 getVelocity() const { return m_velocity; }
    void setVelocityY(float y) { m_velocity.y = y; }
    void setDashCooldownMultiplier(float mult);  // For shop upgrades (e.g. 0.8 = 20% faster)
    float getWallSlideSpeed() const { return m_wallSlideSpeed; }

private:
    AABB m_bounds;
    glm::vec2 m_velocity;

    // Movement
    bool m_moveLeft;
    bool m_moveRight;
    bool m_isGrounded;
    bool m_facingRight;  // For flipping sprite

    // Jump buffer and coyote time
    float m_jumpBufferTimer;   // When > 0, try to jump on next update if grounded/coyote
    float m_coyoteTime;        // Grace period after leaving ground (allow jump)

    // Dash
    float m_dashCooldown;
    float m_dashDuration;
    float m_dashTimer;
    float m_dashSpeed;
    float m_dashCooldownMultiplier;   // 1.0 = 1.5s CD; shop upgrade can reduce (e.g. 0.8)
    float m_dashInvincibilityTimer;  // Brief invincibility during dash

    // Wall slide / wall jump
    bool m_onWall;
    bool m_wallOnLeft;
    float m_wallSlideSpeed;
    float m_wallJumpHorizontalSpeed;

    // Physics constants
    float m_moveSpeed;
    float m_jumpForce;
    float m_gravity;

    // Combat
    int m_health;
    int m_maxHealth;
    float m_attackTimer;
    float m_attackDuration;
    float m_invincibilityTimer;
    float m_baseAttackDamage;

    // Potion buffs/debuffs
    float m_slowDebuffTimer;       // Green: moveSpeed * 0.6 for 3s
    float m_damageBuffTimer;       // Red: +50% attack for 10s
    float m_damageTakenMultiplier; // Red: take +25% damage for 10s
    float m_extraJumpBuffTimer;    // Blue: one extra mid-air jump for 15s
    bool m_extraJumpUsed;          // Consumed the extra jump this air time

    // Shard power-up buff (speed + invincibility + damage for duration)
    float m_shardBuffTimer;

    // Inventory
    Inventory m_inventory;

    // Visual
    Texture* m_texture;
    Texture* m_swordTexture;
    Texture* m_shieldTexture;
    glm::vec3 m_color;  // Fallback color if no texture
    static constexpr float WIDTH = 40.0f;
    static constexpr float HEIGHT = 60.0f;
};
