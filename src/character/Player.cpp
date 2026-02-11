#include "character/Player.h"
#include "audio/AudioManager.h"
#include <algorithm>
#include <iostream>

Player::Player()
    : m_bounds(0, 0, WIDTH, HEIGHT)
    , m_velocity(0.0f)
    , m_moveLeft(false)
    , m_moveRight(false)
    , m_isGrounded(false)
    , m_facingRight(true)
    , m_jumpBufferTimer(0.0f)
    , m_coyoteTime(0.0f)
    , m_dashCooldown(0.0f)
    , m_dashDuration(0.15f)
    , m_dashTimer(0.0f)
    , m_dashSpeed(480.0f)
    , m_dashCooldownMultiplier(1.0f)
    , m_dashInvincibilityTimer(0.0f)
    , m_onWall(false)
    , m_wallOnLeft(false)
    , m_wallSlideSpeed(-80.0f)
    , m_wallJumpHorizontalSpeed(280.0f)
    , m_moveSpeed(300.0f)
    , m_jumpForce(500.0f)
    , m_gravity(1200.0f)
    , m_health(100)
    , m_maxHealth(100)
    , m_attackTimer(0.0f)
    , m_attackDuration(0.3f)
    , m_invincibilityTimer(0.0f)
    , m_baseAttackDamage(15.0f)
    , m_slowDebuffTimer(0.0f)
    , m_damageBuffTimer(0.0f)
    , m_damageTakenMultiplier(0.0f)
    , m_extraJumpBuffTimer(0.0f)
    , m_extraJumpUsed(false)
    , m_shardBuffTimer(0.0f)
    , m_texture(nullptr)
    , m_swordTexture(nullptr)
    , m_shieldTexture(nullptr)
    , m_color(0.2f, 0.6f, 0.9f)  // Blue fallback color
{
}

bool Player::loadTexture() {
    m_texture = TextureManager::getInstance().loadTexture("player", "C:/Users/class/Desktop/exploring game/assets/textures/character1.png");
    m_swordTexture = TextureManager::getInstance().loadTexture("sword", "C:/Users/class/Desktop/exploring game/assets/textures/sword.png");
    m_shieldTexture = TextureManager::getInstance().loadTexture("shield", "C:/Users/class/Desktop/exploring game/assets/textures/shield.png");
    
    if (!m_texture) {
        std::cerr << "Warning: Could not load player texture, using fallback color" << std::endl;
    }
    if (!m_swordTexture) {
        std::cerr << "Warning: Could not load sword texture for player" << std::endl;
    }
    if (!m_shieldTexture) {
        std::cerr << "Warning: Could not load shield texture for player" << std::endl;
    }
    return m_texture != nullptr;
}

void Player::init(float x, float y) {
    m_bounds.x = x;
    m_bounds.y = y;
    m_velocity = glm::vec2(0.0f);
    m_health = m_maxHealth;
    m_isGrounded = false;
    m_attackTimer = 0.0f;
    m_invincibilityTimer = 0.0f;
    m_facingRight = true;
    m_jumpBufferTimer = 0.0f;
    m_coyoteTime = 0.0f;
    m_dashTimer = 0.0f;
    m_dashCooldown = 0.0f;
    m_onWall = false;
    m_dashInvincibilityTimer = 0.0f;
    m_slowDebuffTimer = 0.0f;
    m_damageBuffTimer = 0.0f;
    m_damageTakenMultiplier = 0.0f;
    m_extraJumpBuffTimer = 0.0f;
    m_extraJumpUsed = false;
    m_shardBuffTimer = 0.0f;

    // Load texture if not already loaded
    if (!m_texture) {
        loadTexture();
    }
}

void Player::update(float deltaTime) {
    // Coyote time and jump buffer: count down when airborne (coyote granted by Game after collision when grounded)
    if (!m_isGrounded) {
        m_coyoteTime -= deltaTime;
        m_jumpBufferTimer -= deltaTime;
    }

    // Dash: during dash, override velocity and skip normal movement
    if (m_dashTimer > 0.0f) {
        m_dashTimer -= deltaTime;
        float dashX = m_facingRight ? m_dashSpeed : -m_dashSpeed;
        m_velocity.x = dashX;
        m_velocity.y = 0.0f;
        m_bounds.x += m_velocity.x * deltaTime;
        if (m_dashInvincibilityTimer > 0.0f) {
            m_dashInvincibilityTimer -= deltaTime;
        }
    } else {
        // Normal movement (or wall slide applied by Game after collision)
        m_dashCooldown -= deltaTime;
        if (m_dashCooldown < 0.0f) m_dashCooldown = 0.0f;

        if (!m_onWall) {
            float effectiveSpeed = (m_slowDebuffTimer > 0.0f) ? (m_moveSpeed * 0.6f) : m_moveSpeed;
            if (m_shardBuffTimer > 0.0f) effectiveSpeed = m_moveSpeed * 1.3f;
            m_velocity.x = 0.0f;
            if (m_moveLeft) {
                m_velocity.x -= effectiveSpeed;
                m_facingRight = false;
            }
            if (m_moveRight) {
                m_velocity.x += effectiveSpeed;
                m_facingRight = true;
            }
        } else {
            m_velocity.y = m_wallSlideSpeed;
        }
        if (!m_isGrounded && !m_onWall) {
            m_velocity.y -= m_gravity * deltaTime;
        }

        // Update position
        m_bounds.x += m_velocity.x * deltaTime;
        m_bounds.y += m_velocity.y * deltaTime;
    }

    // Update timers
    if (m_attackTimer > 0.0f) m_attackTimer -= deltaTime;
    if (m_invincibilityTimer > 0.0f) m_invincibilityTimer -= deltaTime;
    if (m_slowDebuffTimer > 0.0f) m_slowDebuffTimer -= deltaTime;
    if (m_damageBuffTimer > 0.0f) m_damageBuffTimer -= deltaTime;
    if (m_damageBuffTimer <= 0.0f) m_damageTakenMultiplier = 0.0f;
    if (m_extraJumpBuffTimer > 0.0f) m_extraJumpBuffTimer -= deltaTime;
    if (m_shardBuffTimer > 0.0f) m_shardBuffTimer -= deltaTime;
    if (m_isGrounded) m_extraJumpUsed = false;

    // Reset grounded (collision will set again). Wall state is set only by Game::handleWallCollision.
    m_isGrounded = false;
}

void Player::render(Renderer& renderer) {
    // Flash white during invincibility (skip some frames)
    if (m_invincibilityTimer > 0.0f) {
        if (static_cast<int>(m_invincibilityTimer * 10) % 2 == 0) {
            // Skip rendering on some frames for flicker effect
            if (static_cast<int>(m_invincibilityTimer * 20) % 2 == 0) {
                return;  // Don't render this frame
            }
        }
    }

    // Draw player sprite or fallback rectangle
    if (m_texture && m_texture->isValid()) {
        // Draw the character sprite
        // Note: If facing left, we'd need shader support for flipping
        // For now, just draw normally
        renderer.drawSprite(m_bounds.x, m_bounds.y, m_bounds.width, m_bounds.height, m_texture);
    } else {
        // Fallback to colored rectangle
        glm::vec3 color = m_color;
        if (m_invincibilityTimer > 0.0f && static_cast<int>(m_invincibilityTimer * 10) % 2 == 0) {
            color = glm::vec3(1.0f, 1.0f, 1.0f);
        }
        renderer.drawRect(m_bounds.x, m_bounds.y, m_bounds.width, m_bounds.height, color);
    }

    // Draw sword when equipped (player holds it)
    if (m_inventory.hasSwordEquipped()) {
        float swordWidth = 35.0f;
        float swordHeight = 45.0f;
        float swordX, swordY;
        
        if (m_facingRight) {
            swordX = m_bounds.x + m_bounds.width - 5.0f;  // Sword on right side
        } else {
            swordX = m_bounds.x - swordWidth + 5.0f;  // Sword on left side
        }
        swordY = m_bounds.y + m_bounds.height * 0.3f;  // Hold at waist level
        
        // If attacking, extend sword forward
        if (m_attackTimer > 0.0f) {
            if (m_facingRight) {
                swordX += 20.0f;  // Swing forward
            } else {
                swordX -= 20.0f;  // Swing forward
            }
        }
        
        if (m_swordTexture && m_swordTexture->isValid()) {
            renderer.drawSprite(swordX, swordY, swordWidth, swordHeight, m_swordTexture);
        } else {
            // Fallback red rectangle for sword
            renderer.drawRect(swordX, swordY, swordWidth, swordHeight, glm::vec3(0.9f, 0.2f, 0.2f));
        }
    }
    
    // Draw attack indicator (only for punching when no sword)
    if (m_attackTimer > 0.0f && !m_inventory.hasSwordEquipped()) {
        AABB attack = getAttackBounds();
        renderer.drawRect(attack.x, attack.y, attack.width, attack.height, 
                         glm::vec3(1.0f, 0.8f, 0.2f));  // Yellow for punch
    }
    
    // Draw shield when equipped
    if (m_inventory.hasShieldEquipped()) {
        float shieldWidth = 28.0f;
        float shieldHeight = 36.0f;
        float shieldX = m_facingRight ? (m_bounds.x - shieldWidth + 6.0f)
                                      : (m_bounds.x + m_bounds.width - 6.0f);
        float shieldY = m_bounds.y + m_bounds.height * 0.35f;

        if (m_shieldTexture && m_shieldTexture->isValid()) {
            renderer.drawSprite(shieldX, shieldY, shieldWidth, shieldHeight, m_shieldTexture);
        }
    }
}

void Player::setPosition(float x, float y) {
    m_bounds.x = x;
    m_bounds.y = y;
}

void Player::applyCorrection(const glm::vec2& correction) {
    m_bounds.x += correction.x;
    m_bounds.y += correction.y;

    // If corrected upward, we're on ground
    if (correction.y > 0.0f) {
        m_isGrounded = true;
        m_velocity.y = 0.0f;
    }
    // If corrected downward, hit ceiling
    if (correction.y < 0.0f) {
        m_velocity.y = 0.0f;
    }
}

void Player::jump() {
    // Buffer the jump (will be consumed in update if we land / coyote / wall)
    m_jumpBufferTimer = 0.12f;
}

void Player::tryStartDash() {
    if (m_dashCooldown > 0.0f || m_dashTimer > 0.0f) return;
    m_dashTimer = m_dashDuration;
    m_dashCooldown = 1.5f * m_dashCooldownMultiplier;
    m_dashInvincibilityTimer = 0.08f;
}

void Player::setOnWall(bool onWall, bool wallOnLeft) {
    m_onWall = onWall;
    m_wallOnLeft = wallOnLeft;
}

// Consume jump buffer: call at end of collision phase when we know grounded/coyote/wall state
void Player::applyBufferedJumpIfPending() {
    if (m_jumpBufferTimer <= 0.0f) return;
    if (m_isGrounded || (m_coyoteTime > 0.0f) || m_onWall) {
        AudioManager::getInstance().playJump();
        if (m_onWall) {
            m_velocity.y = m_jumpForce;
            m_velocity.x = m_wallOnLeft ? m_wallJumpHorizontalSpeed : -m_wallJumpHorizontalSpeed;
            m_onWall = false;
        } else {
            m_velocity.y = m_jumpForce;
            m_isGrounded = false;
            m_coyoteTime = 0.0f;
        }
        m_jumpBufferTimer = 0.0f;
        return;
    }
    if (!m_isGrounded && !m_onWall && m_extraJumpBuffTimer > 0.0f && !m_extraJumpUsed) {
        AudioManager::getInstance().playJump();
        m_velocity.y = m_jumpForce;
        m_extraJumpUsed = true;
        m_jumpBufferTimer = 0.0f;
    }
}

void Player::attack() {
    // Can only attack if sword is equipped
    if (m_attackTimer <= 0.0f && m_inventory.hasSwordEquipped()) {
        m_attackTimer = m_attackDuration;
    }
}

void Player::takeDamage(int damage) {
    takeDamageFromSource(damage, m_bounds.x - 100.0f);
}

void Player::takeDamageFromSource(int damage, float sourceX) {
    if (m_shardBuffTimer > 0.0f) return;  // Invincible during shard buff
    if (m_invincibilityTimer <= 0.0f && m_dashInvincibilityTimer <= 0.0f) {
        float reduction = m_inventory.getDamageReduction();
        float dmg = damage * (1.0f - reduction) * (1.0f + m_damageTakenMultiplier);
        int actualDamage = static_cast<int>(dmg);
        m_health = std::max(0, m_health - actualDamage);
        m_invincibilityTimer = 1.0f;

        // Knockback away from source
        float playerCenterX = m_bounds.x + m_bounds.width / 2.0f;
        float dir = (playerCenterX > sourceX) ? 1.0f : -1.0f;
        float knockbackX = 220.0f;
        float knockbackY = 180.0f;
        m_velocity.x = dir * knockbackX;
        m_velocity.y = knockbackY;
    }
}

void Player::heal(int amount) {
    m_health = std::min(m_maxHealth, m_health + amount);
}

void Player::setMaxHealth(int maxH) {
    if (maxH < 1) maxH = 1;
    m_maxHealth = maxH;
    if (m_health > m_maxHealth) m_health = m_maxHealth;
}

void Player::setDashCooldownMultiplier(float mult) {
    m_dashCooldownMultiplier = std::max(0.5f, std::min(1.0f, mult));
}

float Player::getAttackDamage() const {
    float mult = m_inventory.getAttackMultiplier();
    if (m_damageBuffTimer > 0.0f) mult *= 1.5f;
    if (m_shardBuffTimer > 0.0f) mult *= 2.0f;
    return m_baseAttackDamage * mult;
}

void Player::useItemInSlot(int slot) {
    if (slot < 0 || slot >= Inventory::HOTBAR_SIZE) return;
    
    const Item& item = m_inventory.getItem(slot);
    if (item.isEmpty()) return;
    
    ItemType t = item.type;
    if (t == ItemType::POTION || t == ItemType::POTION_GREEN || t == ItemType::POTION_RED || t == ItemType::POTION_BLUE) {
        int healAmount = m_inventory.usePotion(slot);
        if (healAmount > 0) heal(healAmount);
        ItemType used = m_inventory.getLastUsedPotionType();
        if (used == ItemType::POTION_GREEN || used == ItemType::POTION) {
            // Green potion heals only - no speed penalty
        } else if (used == ItemType::POTION_RED) {
            m_damageBuffTimer = 10.0f;
            m_damageTakenMultiplier = 0.25f;
        } else if (used == ItemType::POTION_BLUE) {
            m_extraJumpBuffTimer = 15.0f;
        }
    } else {
        m_inventory.useItem(slot);
    }
}

AABB Player::getAttackBounds() const {
    // Attack extends in front of player
    float attackWidth = 50.0f;
    float attackHeight = 40.0f;
    
    // Attack in the direction player is facing
    float attackX;
    if (m_facingRight) {
        attackX = m_bounds.x + m_bounds.width;
    } else {
        attackX = m_bounds.x - attackWidth;
    }
    
    float attackY = m_bounds.y + (m_bounds.height - attackHeight) / 2.0f;
    
    return AABB(attackX, attackY, attackWidth, attackHeight);
}

void Player::activateShardBuff(float duration) {
    m_shardBuffTimer = duration;
}

void Player::reset() {
    m_health = m_maxHealth;
    m_velocity = glm::vec2(0.0f);
    m_attackTimer = 0.0f;
    m_invincibilityTimer = 0.0f;
    m_shardBuffTimer = 0.0f;
    m_inventory.reset();
}
