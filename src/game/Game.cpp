#include "game/Game.h"
#include "rendering/Texture.h"
#include "character/Inventory.h"
#include "audio/AudioManager.h"
#include <iostream>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>

// Static instance for callback
static Game* g_gameInstance = nullptr;

Game::Game()
    : m_window(nullptr)
    , m_width(800)
    , m_height(600)
    , m_state(GameState::EXPLORING)
    , m_running(false)
    , m_scrollBarrierX(0.0f)
    , m_barrierFollowDistance(300.0f)
    , m_lastFrameTime(0.0f)
    , m_deltaTime(0.0f)
    , m_score(0)
    , m_coins(0)
    , m_objectsCollected(0)
    , m_lives(3)
    , m_checkpointX(100.0f)
    , m_shardsCollected(0)
    , m_levelComplete(false)
    , m_distanceTravelled(0.0f)
    , m_maxPlayerX(0.0f)
    , m_keyW(false)
    , m_keyA(false)
    , m_keyS(false)
    , m_keyD(false)
    , m_keySpace(false)
    , m_keySpacePressed(false)
    , m_keyE(false)
    , m_keyEPressed(false)
    , m_key1(false)
    , m_key1Pressed(false)
    , m_key1JustPressed(false)
    , m_key2(false)
    , m_key2Pressed(false)
    , m_key2JustPressed(false)
    , m_key3(false)
    , m_key3Pressed(false)
    , m_key3JustPressed(false)
    , m_key4(false)
    , m_key4Pressed(false)
    , m_key4JustPressed(false)
    , m_key5(false)
    , m_key5Pressed(false)
    , m_key5JustPressed(false)
    , m_mouseX(0.0f)
    , m_mouseY(0.0f)
    , m_keyShift(false)
    , m_keyShiftPressed(false)
    , m_keyEnter(false)
    , m_shopContinuePressed(false)
    , m_maxHealthUpgrades(0)
    , m_dashCooldownUpgrades(0)
    , m_potionCapacityUpgrades(0)
    , m_wasPlayerGrounded(false)
    , m_airborneTimer(0.0f)
    , m_hitStopTimer(0.0f)
    , m_displayHealth(100.0f)
    , m_backgroundTexture(nullptr)
    , m_forestBackground(nullptr)
    , m_castleBackground(nullptr)
    , m_currentStage(GameStage::FOREST)
    , m_stageTransitionShown(false)
    , m_lavaCurrentFrame(0)
    , m_lavaFrameTimer(0.0f)
    , m_lavaFrameDuration(0.5f)    // 500ms per frame (half second)
    , m_lavaTimer(30.0f)           // First lava in 30 seconds
    , m_lavaDuration(8.0f)         // Lava lasts 8 seconds
    , m_lavaActiveTimer(0.0f)
    , m_lavaActive(false)
    , m_lavaWarningTime(5.0f)      // Warn 5 seconds before lava
    , m_lavaWarningShown(false)
    , m_lavaDamageTimer(0.0f)
    , m_bearTexture(nullptr)
    , m_bearActive(false)
    , m_bearX(0.0f)
    , m_bearY(0.0f)
    , m_bearHealth(250.0f)
    , m_bearMaxHealth(250.0f)         // Takes ~10 sword hits to kill
    , m_bearSpeed(320.0f)           // Slightly faster than player (300)
    , m_bearTimer(25.0f)           // First bear in 25 seconds
    , m_bearDuration(15.0f)        // Bear chases for 15 seconds
    , m_bearActiveTimer(0.0f)
    , m_bearWarningTime(5.0f)
    , m_bearWarningShown(false)
    , m_bearDamageTimer(0.0f)
    , m_bearHitCooldown(0.0f)
    , m_bearWidth(80.0f)
    , m_bearHeight(60.0f)
    , m_bearTiredCycleTimer(0.0f)
    , m_bearTiredTimer(0.0f)
{
    g_gameInstance = this;
    m_boss = {};
    m_boss.active = false;
    m_bossSpawned = false;
}

Game::~Game() {
    cleanup();
}

bool Game::init(int width, int height, const char* title) {
    m_width = width;
    m_height = height;

    // Initialize GLFW
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return false;
    }

    // Configure GLFW
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // Create window
    m_window = glfwCreateWindow(width, height, title, nullptr, nullptr);
    if (!m_window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return false;
    }

    glfwMakeContextCurrent(m_window);
    glfwSetKeyCallback(m_window, keyCallback);
    glfwSetCursorPosCallback(m_window, cursorPosCallback);
    glfwSetMouseButtonCallback(m_window, mouseButtonCallback);

    // Load OpenGL functions with GLAD
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD" << std::endl;
        return false;
    }

    // Enable blending for transparency
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Initialize renderer
    if (!m_renderer.init("C:/Users/class/Desktop/exploring game/shaders/vertex.glsl", "C:/Users/class/Desktop/exploring game/shaders/fragment.glsl")) {
        std::cerr << "Failed to initialize renderer" << std::endl;
        return false;
    }

    // Load background textures for different stages
    m_forestBackground = TextureManager::getInstance().loadTexture("forest_bg", "C:/Users/class/Desktop/exploring game/assets/textures/background3.png");
    if (!m_forestBackground) {
        std::cerr << "Warning: Failed to load forest background texture" << std::endl;
    }
    
    m_castleBackground = TextureManager::getInstance().loadTexture("castle_bg", "C:/Users/class/Desktop/exploring game/assets/textures/castle_background.png");
    if (!m_castleBackground) {
        std::cerr << "Warning: Failed to load castle background texture" << std::endl;
    }
    
    // Start with forest background
    m_backgroundTexture = m_forestBackground;
    m_currentStage = GameStage::FOREST;
    
    // Load animated lava textures (4 frames)
    for (int i = 0; i < LAVA_FRAME_COUNT; i++) {
        m_lavaTextures[i] = nullptr;
    }
    m_lavaTextures[0] = TextureManager::getInstance().loadTexture("lava1", "C:/Users/class/Desktop/exploring game/assets/textures/lava1.png");
    m_lavaTextures[1] = TextureManager::getInstance().loadTexture("lava2", "C:/Users/class/Desktop/exploring game/assets/textures/lava2.png");
    m_lavaTextures[2] = TextureManager::getInstance().loadTexture("lava3", "C:/Users/class/Desktop/exploring game/assets/textures/lava3.png");
    m_lavaTextures[3] = TextureManager::getInstance().loadTexture("lava4", "C:/Users/class/Desktop/exploring game/assets/textures/lava4.png");
    for (int i = 0; i < LAVA_FRAME_COUNT; i++) {
        if (!m_lavaTextures[i]) {
            std::cerr << "Warning: Failed to load lava texture " << (i + 1) << std::endl;
        }
    }
    
    // Load bear texture (Forest stage enemy)
    m_bearTexture = TextureManager::getInstance().loadTexture("bear", "C:/Users/class/Desktop/exploring game/assets/textures/bear.png");
    if (!m_bearTexture) {
        std::cerr << "Warning: Failed to load bear texture" << std::endl;
    }

    // Set up projection
    glm::mat4 projection = glm::ortho(0.0f, (float)width, 0.0f, (float)height, -1.0f, 1.0f);
    m_renderer.setProjection(projection);

    // Initialize camera
    m_camera.init((float)width, (float)height);
    m_camera.setMinX(0.0f);

    // Initialize player at a comfortable starting position on the terrain
    float startX = 100.0f;
    m_spawner.init(BASE_GROUND_Y, (float)width, (float)height);
    float startY = m_spawner.getGroundHeightAt(startX);
    m_player.init(startX, startY);
    
    // Initialize distance tracking
    m_maxPlayerX = startX;

    // Initialize scroll barrier
    m_scrollBarrierX = 0.0f;

    m_running = true;
    m_lastFrameTime = (float)glfwGetTime();
    m_particles.reserve(64);
    m_bossProjectiles.reserve(8);

    std::cout << "Game initialized successfully!" << std::endl;
    std::cout << "Controls:" << std::endl;
    std::cout << "  A/D - Move left/right" << std::endl;
    std::cout << "  Space - Jump (buffered)" << std::endl;
    std::cout << "  Shift - Dash" << std::endl;
    std::cout << "  E - Attack" << std::endl;
    std::cout << "  1/2/3 - Use item in hotbar slot" << std::endl;
    std::cout << "  R - Reset game" << std::endl;
    std::cout << "  ESC - Quit" << std::endl;
    std::cout << std::endl;
    std::cout << "Items:" << std::endl;
    std::cout << "  Sword (red) - Doubles attack damage" << std::endl;
    std::cout << "  Shield (blue) - Reduces damage by 50%" << std::endl;
    std::cout << "  Potion (green) - Restores 50 health" << std::endl;
    std::cout << std::endl;
    std::cout << "Note: You cannot go back - the world scrolls forward only!" << std::endl;

    return true;
}

void Game::run() {
    while (m_running && !glfwWindowShouldClose(m_window)) {
        // Calculate delta time
        float currentTime = (float)glfwGetTime();
        m_deltaTime = currentTime - m_lastFrameTime;
        m_lastFrameTime = currentTime;

        // Cap delta time to avoid physics issues
        if (m_deltaTime > 0.05f) {
            m_deltaTime = 0.05f;
        }

        glfwPollEvents();
        processInput();
        update(m_deltaTime);
        render();

        glfwSwapBuffers(m_window);
    }
}

void Game::processInput() {
    // Shop: only handle buy (1/2/3) and continue (Enter/Space)
    if (m_state == GameState::SHOP) {
        // Clear JustPressed so they don't fire when returning to EXPLORING
        m_key1JustPressed = false;
        m_key2JustPressed = false;
        m_key3JustPressed = false;
        m_key4JustPressed = false;
        m_key5JustPressed = false;
        static constexpr int COST_HP = 15;
        static constexpr int COST_DASH = 20;
        static constexpr int COST_POTION = 25;
        if (m_key1 && !m_key1Pressed) {
            m_key1Pressed = true;
            if (m_maxHealthUpgrades < 2 && m_coins >= COST_HP) {
                m_coins -= COST_HP;
                m_maxHealthUpgrades++;
                applyShopUpgradesToPlayer();
                AudioManager::getInstance().playPickup();
            }
        }
        if (!m_key1) m_key1Pressed = false;
        if (m_key2 && !m_key2Pressed) {
            m_key2Pressed = true;
            if (m_dashCooldownUpgrades < 1 && m_coins >= COST_DASH) {
                m_coins -= COST_DASH;
                m_dashCooldownUpgrades++;
                applyShopUpgradesToPlayer();
                AudioManager::getInstance().playPickup();
            }
        }
        if (!m_key2) m_key2Pressed = false;
        if (m_key3 && !m_key3Pressed) {
            m_key3Pressed = true;
            if (m_potionCapacityUpgrades < 2 && m_coins >= COST_POTION) {
                m_coins -= COST_POTION;
                m_potionCapacityUpgrades++;
                applyShopUpgradesToPlayer();
                AudioManager::getInstance().playPickup();
            }
        }
        if (!m_key3) m_key3Pressed = false;
        // Keys 4 and 5 do nothing in shop (only 3 upgrades)
        if ((m_keyEnter || m_keySpace) && !m_shopContinuePressed) {
            m_shopContinuePressed = true;
            transitionToStage(GameStage::CASTLE);
            float startX = CASTLE_STAGE_DISTANCE + 150.0f;
            float startY = m_spawner.getGroundHeightAt(startX);
            m_player.init(startX, startY);
            m_player.heal(m_player.getMaxHealth());
            applyShopUpgradesToPlayer();
            m_camera.setPosition(glm::vec2(startX + m_width / 2.0f, (float)m_height / 2.0f));
            m_camera.setTarget(m_player.getPosition());
            m_state = GameState::EXPLORING;
            m_levelComplete = false;
            std::cout << "*** Continuing to Castle! ***" << std::endl;
        }
        if (!m_keyEnter && !m_keySpace) m_shopContinuePressed = false;
        return;
    }
    
    // Player movement
    m_player.setMoveLeft(m_keyA);
    m_player.setMoveRight(m_keyD);

    // Jump (single press)
    if (m_keySpace && !m_keySpacePressed) {
        m_player.jump();
        m_keySpacePressed = true;
    }
    if (!m_keySpace) {
        m_keySpacePressed = false;
    }

    // Attack (single press)
    if (m_keyE && !m_keyEPressed) {
        m_player.attack();
        m_keyEPressed = true;
    }
    if (!m_keyE) {
        m_keyEPressed = false;
    }
    
    // Item hotbar keys (event-driven: JustPressed flags survive even if key released same frame)
    if (m_key1JustPressed) {
        m_player.useItemInSlot(0);
        m_key1JustPressed = false;
    }
    if (m_key2JustPressed) {
        m_player.useItemInSlot(1);
        m_key2JustPressed = false;
    }
    if (m_key3JustPressed) {
        m_player.useItemInSlot(2);
        m_key3JustPressed = false;
    }
    if (m_key4JustPressed) {
        m_player.useItemInSlot(3);
        m_key4JustPressed = false;
    }
    if (m_key5JustPressed) {
        m_player.useItemInSlot(4);
        m_key5JustPressed = false;
    }

    // Dash (Shift, single press)
    if (m_keyShift && !m_keyShiftPressed) {
        m_player.tryStartDash();
        m_keyShiftPressed = true;
    }
    if (!m_keyShift) {
        m_keyShiftPressed = false;
    }
}

void Game::update(float deltaTime) {
    if (m_state == GameState::GAME_OVER || m_state == GameState::PAUSED) {
        return;
    }

    // Hit-stop: freeze game briefly on hit
    if (m_hitStopTimer > 0.0f) {
        m_hitStopTimer -= deltaTime;
        if (m_hitStopTimer > 0.0f) {
            deltaTime = 0.0f;
        } else {
            deltaTime = -m_hitStopTimer;
            m_hitStopTimer = 0.0f;
        }
    }

    if (m_state == GameState::EXPLORING) {
        // Update player
        m_player.update(deltaTime);

        // Track distance travelled (only counts forward progress)
        float currentX = m_player.getPosition().x;
        if (currentX > m_maxPlayerX) {
            m_distanceTravelled += (currentX - m_maxPlayerX);
            m_maxPlayerX = currentX;
        }
        
        // Check for stage transition
        checkStageTransition();

        // Checkpoint: update when player passes checkpoint X
        float px = m_player.getPosition().x;
        if (px > m_checkpointX) {
            m_checkpointX = std::floor(px / CHECKPOINT_SPACING) * CHECKPOINT_SPACING + CHECKPOINT_SPACING;
        }
        // Check exit (level complete when player reaches end of forest)
        if (!m_levelComplete && m_currentStage == GameStage::FOREST && px >= CASTLE_STAGE_DISTANCE - 100.0f) {
            m_levelComplete = true;
            m_state = GameState::SHOP;
            std::cout << "*** LEVEL COMPLETE! Entering shop. Shards: " << m_shardsCollected << "/" << SHARDS_PER_LEVEL << " ***" << std::endl;
        }

        // Handle terrain collision (hills)
        handleTerrainCollision();
        if (m_player.isGrounded()) {
            m_player.grantCoyoteTime();
        }

        // Wall collision (wall slide / wall jump)
        handleWallCollision();
        handleMovingPlatformCollision();
        handleSwitchAndDoors();

        // Consume jump buffer if we're grounded or on wall
        m_player.applyBufferedJumpIfPending();

        // Track airborne time (for filtering shake on small drops)
        if (!m_player.isGrounded()) {
            m_airborneTimer += deltaTime;
        }

        // Landing: shake + dust + sound only if airborne long enough (skip 1-tile hill drops)
        if (!m_wasPlayerGrounded && m_player.isGrounded()) {
            if (m_airborneTimer > 0.2f) {
                if (m_currentStage == GameStage::CASTLE) {
                    m_camera.addShake(1.5f, 0.04f);
                } else {
                    m_camera.addShake(4.0f, 0.08f);
                }
                AudioManager::getInstance().playLand();
                float footX = m_player.getPosition().x + m_player.getBounds().width / 2.0f;
                float footY = m_player.getPosition().y;
                spawnLandingDust(footX, footY);
            }
        }
        if (m_player.isGrounded()) {
            m_airborneTimer = 0.0f;
        }
        m_wasPlayerGrounded = m_player.isGrounded();

        // Update camera to follow player
        m_camera.setTarget(m_player.getPosition());
        m_camera.update(deltaTime);

        // Update object spawner (with deltaTime and player position for zombies)
        m_spawner.update(m_camera.getPosition().x, (float)m_width, deltaTime, m_player.getPosition());

        // Handle object collisions
        handleCollisions();
        
        // Handle zombie combat
        handleZombieCollisions();
        handleSlimeCollisions();
        
        // Mini-boss (castle only): spawn when player reaches boss area
        if (m_currentStage == GameStage::CASTLE && px >= BOSS_SPAWN_X && !m_bossSpawned) {
            spawnBoss();
        }
        if (m_boss.active) {
            updateBoss(deltaTime);
            handleBossCollisions();
        }

        // Update particles
        updateParticles(deltaTime);
        // HP bar tween
        float targetH = static_cast<float>(m_player.getHealth());
        m_displayHealth += (targetH - m_displayHealth) * std::min(1.0f, deltaTime / 0.15f);
        
        // Handle stage-specific hazards
        // Lava disabled - updateLavaFloor(deltaTime);
        updateBearChase(deltaTime);   // Forest stage only

    } else if (m_state == GameState::IN_MINIGAME) {
        // Update player
        m_player.update(deltaTime);

        // Keep player grounded in minigame
        AABB pBounds = m_player.getBounds();
        float groundY = m_minigame.getArenaGroundY();
        if (pBounds.y < groundY) {
            m_player.setPosition(pBounds.x, groundY);
            m_player.setGrounded(true);
        }

        // Update minigame
        MinigameResult result = m_minigame.update(deltaTime, m_player);

        if (result == MinigameResult::WON) {
            std::cout << "Minigame won!" << std::endl;
            endMinigame(true);
        } else if (result == MinigameResult::LOST) {
            std::cout << "Game Over!" << std::endl;
            m_state = GameState::GAME_OVER;
        }
    }

    if (!m_player.isAlive()) {
        AudioManager::getInstance().playDeath();
        m_lives--;
        if (m_lives > 0) {
            float respawnX = std::max(100.0f, m_checkpointX - CHECKPOINT_SPACING);
            float respawnY = m_spawner.getGroundHeightAt(respawnX);
            m_player.init(respawnX, respawnY);
            m_player.heal(m_player.getMaxHealth());
            m_camera.setPosition(glm::vec2(respawnX + m_width / 2.0f, m_height / 2.0f));
            std::cout << "Respawn! Lives: " << m_lives << std::endl;
        } else {
            m_state = GameState::GAME_OVER;
        }
    }
}

void Game::handleTerrainCollision() {
    AABB pBounds = m_player.getBounds();
    
    // Get ground height at player's center X position
    float playerCenterX = pBounds.x + pBounds.width / 2.0f;
    
    ObjectSpawner::GroundInfo groundInfo = m_spawner.getGroundInfoAt(playerCenterX);
    if (m_currentStage == GameStage::CASTLE && groundInfo.isHole) {
        // Player is over a hole - check if they've fallen below ground level
        if (pBounds.y < BASE_GROUND_Y - 20.0f) {
            std::cout << "*** FELL INTO A PIT! ***" << std::endl;
            m_player.takeDamage(9999);  // Instant death
            m_camera.addShake(15.0f, 0.2f);
            return;
        }
        // Let player fall (don't set grounded)
        return;
    }
    
    float groundHeight = groundInfo.surfaceY;
    if (groundHeight < -500.0f) return;

    bool canLandOneWay = !groundInfo.oneWay || (pBounds.y + pBounds.height >= groundHeight - 3.0f && m_player.getVelocity().y <= 5.0f);
    if (pBounds.y <= groundHeight && canLandOneWay) {
        m_player.setPosition(pBounds.x, groundHeight);
        m_player.setGrounded(true);
    }
    float groundAhead = m_spawner.getGroundInfoAt(pBounds.right()).surfaceY;
    float groundBehind = m_spawner.getGroundInfoAt(pBounds.x).surfaceY;
    if (groundAhead > -500.0f && groundBehind > -500.0f) {
        float maxGround = std::max({groundHeight, groundAhead, groundBehind});
        ObjectSpawner::GroundInfo infoAhead = m_spawner.getGroundInfoAt(pBounds.right());
        ObjectSpawner::GroundInfo infoBehind = m_spawner.getGroundInfoAt(pBounds.x);
        bool oneWayBlock = (maxGround == groundHeight && groundInfo.oneWay && !canLandOneWay) ||
            (maxGround == groundAhead && infoAhead.oneWay && (pBounds.y + pBounds.height < groundAhead - 3.0f || m_player.getVelocity().y > 5.0f)) ||
            (maxGround == groundBehind && infoBehind.oneWay && (pBounds.y + pBounds.height < groundBehind - 3.0f || m_player.getVelocity().y > 5.0f));
        if (pBounds.y < maxGround && !oneWayBlock) {
            m_player.setPosition(pBounds.x, maxGround);
            m_player.setGrounded(true);
        }
    }
}

void Game::handleMovingPlatformCollision() {
    AABB pBounds = m_player.getBounds();
    float vy = m_player.getVelocity().y;
    for (const auto& plat : m_spawner.getMovingPlatforms()) {
        if (!Collision::checkAABB(pBounds, plat.bounds)) continue;
        float platformTop = plat.bounds.y + plat.bounds.height;
        if (pBounds.y + pBounds.height >= platformTop - 8.0f && (vy <= 2.0f || pBounds.y + pBounds.height <= platformTop + 5.0f)) {
            m_player.setPosition(pBounds.x, platformTop);
            m_player.setGrounded(true);
            break;
        }
    }
}

void Game::handleSwitchAndDoors() {
    AABB playerBounds = m_player.getBounds();
    for (auto& sw : m_spawner.getSwitches()) {
        if (Collision::checkAABB(playerBounds, sw.bounds)) {
            sw.pressed = true;
            for (auto& d : m_spawner.getDoors()) {
                if (d.id == sw.doorId) d.open = true;
            }
        }
    }
    for (const auto& d : m_spawner.getDoors()) {
        if (d.open) continue;
        if (!Collision::checkAABB(playerBounds, d.bounds)) continue;
        glm::vec2 overlap = Collision::getOverlap(playerBounds, d.bounds);
        if (std::abs(overlap.x) < std::abs(overlap.y)) {
            m_player.setPosition(m_player.getPosition().x + overlap.x, m_player.getPosition().y);
        }
    }
}

void Game::handleWallCollision() {
    m_player.setOnWall(false, false);
    if (m_player.isGrounded()) return;
    AABB pBounds = m_player.getBounds();
    float playerCenterX = pBounds.x + pBounds.width / 2.0f;

    const auto& walls = m_spawner.getWallSegments();
    for (const auto& wall : walls) {
        if (!Collision::checkAABB(pBounds, wall.bounds)) continue;

        bool wallOnLeft = (playerCenterX > wall.bounds.x + wall.bounds.width / 2.0f);
        glm::vec2 overlap = Collision::getOverlap(pBounds, wall.bounds);
        float pushX = wallOnLeft ? overlap.x : -overlap.x;
        m_player.setPosition(pBounds.x + pushX, pBounds.y);
        m_player.setOnWall(true, wallOnLeft);
        m_player.setVelocityY(m_player.getWallSlideSpeed());
        break;
    }
}

void Game::spawnLandingDust(float x, float y) {
    for (int i = 0; i < 8; i++) {
        if (m_particles.size() >= 60) break;
        Particle p;
        p.pos = glm::vec2(x, y);
        float angle = (i / 8.0f) * 6.28f;
        p.vel = glm::vec2(std::cos(angle) * 55.0f, -35.0f - i * 4.0f);
        p.life = 0.35f;
        p.color = glm::vec3(0.55f, 0.48f, 0.42f);
        p.size = 5.0f + (i % 3);
        m_particles.push_back(p);
    }
}

void Game::spawnHitParticles(float x, float y, const glm::vec3& color) {
    for (int i = 0; i < 6; i++) {
        if (m_particles.size() >= 60) break;
        Particle p;
        p.pos = glm::vec2(x, y);
        float angle = (i / 6.0f) * 6.28f;
        p.vel = glm::vec2(std::cos(angle) * 120.0f, 80.0f - i * 15.0f);
        p.life = 0.25f;
        p.color = color;
        p.size = 4.0f;
        m_particles.push_back(p);
    }
}

void Game::spawnDeathParticles(float x, float y, const glm::vec3& color) {
    for (int i = 0; i < 14; i++) {
        if (m_particles.size() >= 60) break;
        Particle p;
        p.pos = glm::vec2(x, y);
        float angle = (i / 14.0f) * 6.28f;
        p.vel = glm::vec2(std::cos(angle) * 180.0f, 100.0f + (i % 5) * 20.0f);
        p.life = 0.4f;
        p.color = color;
        p.size = 5.0f + (i % 3);
        m_particles.push_back(p);
    }
}

void Game::updateParticles(float deltaTime) {
    const float dt = deltaTime;
    for (auto& p : m_particles) {
        p.pos += p.vel * dt;
        p.life -= dt;
    }
    m_particles.erase(
        std::remove_if(m_particles.begin(), m_particles.end(),
            [](const Particle& p) { return p.life <= 0.0f; }),
        m_particles.end());
}

void Game::renderParticles() {
    for (const auto& p : m_particles) {
        float alpha = p.life / 0.35f;
        if (p.life < 0.25f) alpha = p.life / 0.25f;
        glm::vec3 c = p.color * alpha;
        m_renderer.drawRect(p.pos.x - p.size / 2.0f, p.pos.y - p.size / 2.0f, p.size, p.size, c);
    }
}

void Game::handleCollisions() {
    AABB playerBounds = m_player.getBounds();

    // Check collision with objects
    const auto& objects = m_spawner.getObjects();
    for (size_t i = 0; i < objects.size(); i++) {
        const auto& obj = objects[i];
        if (!obj.active) continue;

        if (Collision::checkAABB(playerBounds, obj.bounds)) {
            ObjectType type = m_spawner.getObjectType(i);
            Inventory& inv = m_player.getInventory();

            AudioManager::getInstance().playPickup();
            switch (type) {
                case ObjectType::SWORD:
                    // Add sword to inventory and auto-equip it
                    if (inv.addItem(ItemType::SWORD)) {
                        m_spawner.removeObject(i);
                        m_objectsCollected++;
                        inv.equipSword();
                    }
                    break;

                case ObjectType::POTION:
                    if (inv.addItem(ItemType::POTION)) {
                        m_spawner.removeObject(i);
                        m_objectsCollected++;
                    }
                    break;
                case ObjectType::POTION_GREEN:
                    if (inv.addItem(ItemType::POTION_GREEN)) {
                        m_spawner.removeObject(i);
                        m_objectsCollected++;
                    }
                    break;
                case ObjectType::POTION_RED:
                    if (inv.addItem(ItemType::POTION_RED)) {
                        m_spawner.removeObject(i);
                        m_objectsCollected++;
                    }
                    break;
                case ObjectType::POTION_BLUE:
                    if (inv.addItem(ItemType::POTION_BLUE)) {
                        m_spawner.removeObject(i);
                        m_objectsCollected++;
                    }
                    break;

                case ObjectType::COIN:
                    m_coins += 1;
                    m_spawner.removeObject(i);
                    m_objectsCollected++;
                    break;

                case ObjectType::SHARD:
                    m_shardsCollected++;
                    m_spawner.removeObject(i);
                    m_objectsCollected++;
                    m_player.activateShardBuff(8.0f);  // Speed + invincibility + damage for 8s
                    break;

                case ObjectType::SHIELD:
                    // Add shield to inventory and auto-equip it
                    if (inv.addItem(ItemType::SHIELD)) {
                        m_spawner.removeObject(i);
                        m_objectsCollected++;
                        // Auto-equip the shield
                        inv.equipShield();
                    }
                    break;
            }
        }
    }
}

void Game::handleZombieCollisions() {
    AABB playerBounds = m_player.getBounds();
    Inventory& inv = m_player.getInventory();
    
    auto& zombies = m_spawner.getZombies();
    
    for (size_t i = 0; i < zombies.size(); i++) {
        auto& zombie = zombies[i];
        if (!zombie.active) continue;
        
        // Update zombie hit cooldown
        if (zombie.hitCooldown > 0.0f) {
            zombie.hitCooldown -= m_deltaTime;
        }
        
        // Check if player is attacking and hits zombie (requires sword)
        if (m_player.isAttacking() && inv.hasSwordEquipped() && zombie.hitCooldown <= 0.0f) {
            AABB attackBounds = m_player.getAttackBounds();
            if (Collision::checkAABB(attackBounds, zombie.bounds)) {
                // Deal damage to zombie (25 damage per hit)
                zombie.health -= 25.0f;
                zombie.hitCooldown = 0.4f;  // Can only be hit once per 0.4 seconds
                
                // Use sword durability
                inv.useSwordHit();
                
                // Check if zombie died
                if (zombie.health <= 0.0f) {
                    float zx = zombie.bounds.x + zombie.bounds.width / 2.0f;
                    float zy = zombie.bounds.y + zombie.bounds.height / 2.0f;
                    spawnDeathParticles(zx, zy, zombie.color);
                    zombie.active = false;
                    m_score += 25;
                }
                m_hitStopTimer = 0.06f;
            }
        }
        
        // Check if zombie hits player
        if (Collision::checkAABB(zombie.bounds, playerBounds)) {
            if (zombie.attackCooldown <= 0.0f) {
                int baseDamage = 15;
                float zombieCenterX = zombie.bounds.x + zombie.bounds.width / 2.0f;
                m_player.takeDamageFromSource(baseDamage, zombieCenterX);
                zombie.attackCooldown = 1.0f;  // 1 second between attacks
                m_camera.addShake(10.0f, 0.12f);
                m_hitStopTimer = 0.08f;
                AudioManager::getInstance().playHit();
                float px = m_player.getPosition().x + m_player.getBounds().width / 2.0f;
                float py = m_player.getPosition().y + m_player.getBounds().height / 2.0f;
                spawnHitParticles(px, py, glm::vec3(0.8f, 0.2f, 0.2f));
                // Shield blocks some damage (handled by Player::takeDamageFromSource)
            }
        }
    }
}

void Game::handleSlimeCollisions() {
    AABB playerBounds = m_player.getBounds();
    Inventory& inv = m_player.getInventory();
    auto& slimes = m_spawner.getSlimes();

    for (size_t i = 0; i < slimes.size(); i++) {
        auto& slime = slimes[i];
        if (!slime.active) continue;

        if (slime.hitCooldown > 0.0f) continue;

        if (m_player.isAttacking() && inv.hasSwordEquipped()) {
            AABB attackBounds = m_player.getAttackBounds();
            if (Collision::checkAABB(attackBounds, slime.bounds)) {
                float sx = slime.bounds.x + slime.bounds.width / 2.0f;
                float sy = slime.bounds.y + slime.bounds.height / 2.0f;
                glm::vec3 sc = slime.color;
                spawnHitParticles(sx, sy, sc);
                m_hitStopTimer = 0.06f;
                inv.useSwordHit();
                bool wasAlive = slime.active;
                m_spawner.damageSlime(i, 25.0f);
                if (wasAlive && !slime.active) {
                    spawnDeathParticles(sx, sy, sc);
                    m_score += 15;
                }
            }
        }

        if (Collision::checkAABB(slime.bounds, playerBounds) && slime.bumpCooldown <= 0.0f) {
            slime.bumpCooldown = 1.2f;
            float slimeCenterX = slime.bounds.x + slime.bounds.width / 2.0f;
            m_player.takeDamageFromSource(8, slimeCenterX);
            m_camera.addShake(6.0f, 0.08f);
            m_hitStopTimer = 0.05f;
            float px = m_player.getPosition().x + m_player.getBounds().width / 2.0f;
            float py = m_player.getPosition().y + m_player.getBounds().height / 2.0f;
            spawnHitParticles(px, py, glm::vec3(0.3f, 0.7f, 0.3f));
        }
    }
}

void Game::spawnBoss() {
    m_bossSpawned = true;
    m_boss.x = BOSS_SPAWN_X;
    m_boss.groundY = m_spawner.getGroundHeightAt(BOSS_SPAWN_X);
    m_boss.y = m_boss.groundY;
    m_boss.width = 70.0f;
    m_boss.height = 90.0f;
    m_boss.vx = 0.0f;
    m_boss.vy = 0.0f;
    m_boss.maxHealth = 400.0f;
    m_boss.health = m_boss.maxHealth;
    m_boss.phase = 1;
    m_boss.state = 0;  // moving
    m_boss.actionTimer = 0.5f;
    m_boss.moveSpeed = 160.0f;
    m_boss.jumpForce = 420.0f;
    m_boss.hitCooldown = 0.0f;
    m_boss.contactCooldown = 0.0f;
    m_boss.shockwaveTimer = 0.0f;
    m_boss.phase2WillThrow = true;  // First action in phase 2 is throw
    m_boss.active = true;
    m_bossProjectiles.clear();
}

void Game::updateBoss(float deltaTime) {
    if (!m_boss.active) return;
    
    // Update phase from health
    float pct = m_boss.health / m_boss.maxHealth;
    if (pct > 0.66f) m_boss.phase = 1;
    else if (pct > 0.33f) m_boss.phase = 2;
    else m_boss.phase = 3;
    
    // Enraged (phase 3): faster
    float moveSpeed = m_boss.moveSpeed;
    float jumpForce = m_boss.jumpForce;
    if (m_boss.phase == 3) {
        moveSpeed = 220.0f;
        jumpForce = 520.0f;
    }
    
    // Shockwave countdown
    if (m_boss.shockwaveTimer > 0.0f) {
        m_boss.shockwaveTimer -= deltaTime;
    }
    
    // Hit cooldown (player sword)
    if (m_boss.hitCooldown > 0.0f) {
        m_boss.hitCooldown -= deltaTime;
    }
    if (m_boss.contactCooldown > 0.0f) {
        m_boss.contactCooldown -= deltaTime;
    }
    
    // Ground under boss (for landing)
    m_boss.groundY = m_spawner.getGroundHeightAt(m_boss.x + m_boss.width / 2.0f);
    
    if (m_boss.state == 0) {
        // Moving: walk toward player, then jump after short delay
        float playerX = m_player.getPosition().x + m_player.getBounds().width / 2.0f;
        float bossCenterX = m_boss.x + m_boss.width / 2.0f;
        if (bossCenterX < playerX - 30.0f) {
            m_boss.vx = moveSpeed;
        } else if (bossCenterX > playerX + 30.0f) {
            m_boss.vx = -moveSpeed;
        } else {
            m_boss.vx = 0.0f;
        }
        m_boss.x += m_boss.vx * deltaTime;
        m_boss.y = m_boss.groundY;
        m_boss.vy = 0.0f;
        
        m_boss.actionTimer -= deltaTime;
        if (m_boss.actionTimer <= 0.0f) {
            m_boss.state = 1;  // jump
            m_boss.vy = jumpForce;
        }
    } else if (m_boss.state == 1) {
        // Jumping: apply gravity
        m_boss.vy -= 1200.0f * deltaTime;  // gravity
        m_boss.x += m_boss.vx * deltaTime;
        m_boss.y += m_boss.vy * deltaTime;
        if (m_boss.y <= m_boss.groundY) {
            m_boss.y = m_boss.groundY;
            m_boss.vy = 0.0f;
            m_boss.vx = 0.0f;
            m_boss.shockwaveTimer = 0.25f;
            m_boss.shockwaveHitPlayer = false;
            m_camera.addShake(12.0f, 0.15f);
            m_boss.state = 2;
            m_boss.actionTimer = (m_boss.phase == 2 ? 0.8f : 1.2f);
        }
    } else if (m_boss.state == 2) {
        // Cooldown after land (or after throw)
        m_boss.x += m_boss.vx * deltaTime;
        m_boss.y = m_boss.groundY;
        m_boss.actionTimer -= deltaTime;
        if (m_boss.actionTimer <= 0.0f) {
            if (m_boss.phase == 2 && m_boss.phase2WillThrow) {
                m_boss.state = 3;
                m_boss.actionTimer = 0.5f;
                m_boss.phase2WillThrow = false;
            } else {
                m_boss.state = 0;
                m_boss.actionTimer = 0.5f;
                if (m_boss.phase == 2) m_boss.phase2WillThrow = true;
            }
        }
    } else if (m_boss.state == 3) {
        // Throwing (phase 2): spawn 3 projectiles toward player
        m_boss.y = m_boss.groundY;
        m_boss.actionTimer -= deltaTime;
        if (m_boss.actionTimer <= 0.0f) {
            float px = m_player.getPosition().x + m_player.getBounds().width / 2.0f;
            float py = m_player.getPosition().y + m_player.getBounds().height / 2.0f;
            float bx = m_boss.x + m_boss.width / 2.0f;
            float by = m_boss.y + m_boss.height * 0.7f;
            float dx = px - bx;
            float dy = py - by;
            float len = std::sqrt(dx * dx + dy * dy);
            if (len < 1.0f) len = 1.0f;
            float speed = 280.0f;
            for (int i = -1; i <= 1; i++) {
                float angle = std::atan2(dy, dx) + (float)i * 0.25f;
                BossProjectile p;
                p.x = bx;
                p.y = by;
                p.vx = std::cos(angle) * speed;
                p.vy = std::sin(angle) * speed;
                p.width = 20.0f;
                p.height = 20.0f;
                p.damage = 15;
                p.active = true;
                m_bossProjectiles.push_back(p);
                if ((int)m_bossProjectiles.size() >= MAX_BOSS_PROJECTILES) break;
            }
            m_boss.state = 2;
            m_boss.actionTimer = 2.0f;
        }
    }
    
    // Update projectiles
    for (auto& p : m_bossProjectiles) {
        if (!p.active) continue;
        p.x += p.vx * deltaTime;
        p.y += p.vy * deltaTime;
        float camLeft = m_camera.getPosition().x - (float)m_width;
        float camRight = m_camera.getPosition().x + (float)m_width * 2.0f;
        if (p.x < camLeft - 50.0f || p.x > camRight + 50.0f || p.y < -100.0f) {
            p.active = false;
        }
    }
}

void Game::handleBossCollisions() {
    if (!m_boss.active) return;
    
    AABB playerBounds = m_player.getBounds();
    AABB bossBounds(m_boss.x, m_boss.y, m_boss.width, m_boss.height);
    Inventory& inv = m_player.getInventory();
    
    // Player sword hits boss
    if (m_player.isAttacking() && inv.hasSwordEquipped() && m_boss.hitCooldown <= 0.0f) {
        AABB attackBounds = m_player.getAttackBounds();
        if (Collision::checkAABB(attackBounds, bossBounds)) {
            float dmg = m_player.getAttackDamage();
            m_boss.health -= dmg;
            m_boss.hitCooldown = 0.35f;
            float bx = m_boss.x + m_boss.width / 2.0f;
            float by = m_boss.y + m_boss.height / 2.0f;
            spawnHitParticles(bx, by, glm::vec3(0.9f, 0.3f, 0.1f));
            m_hitStopTimer = 0.07f;
            inv.useSwordHit();
            if (m_boss.health <= 0.0f) {
                spawnDeathParticles(bx, by, glm::vec3(0.8f, 0.2f, 0.1f));
                m_boss.active = false;
                m_score += 500;
            }
        }
    }
    
    // Boss body contact damages player (with cooldown)
    if (Collision::checkAABB(playerBounds, bossBounds) && m_boss.contactCooldown <= 0.0f) {
        m_boss.contactCooldown = 0.9f;
        float bossCenterX = m_boss.x + m_boss.width / 2.0f;
        m_player.takeDamageFromSource(20, bossCenterX);
        m_camera.addShake(10.0f, 0.12f);
        m_hitStopTimer = 0.08f;
        AudioManager::getInstance().playHit();
        float px = m_player.getPosition().x + m_player.getBounds().width / 2.0f;
        float py = m_player.getPosition().y + m_player.getBounds().height / 2.0f;
        spawnHitParticles(px, py, glm::vec3(0.8f, 0.2f, 0.2f));
    }
    
    // Shockwave: horizontal line at boss feet, damages once per landing if player overlapping
    if (m_boss.shockwaveTimer > 0.0f && !m_boss.shockwaveHitPlayer) {
        float swW = 320.0f;
        float swX = m_boss.x + m_boss.width / 2.0f - swW / 2.0f;
        float swY = m_boss.y;
        float swH = 25.0f;
        AABB shockwave(swX, swY, swW, swH);
        if (Collision::checkAABB(playerBounds, shockwave)) {
            m_boss.shockwaveHitPlayer = true;
            m_player.takeDamageFromSource(18, m_boss.x + m_boss.width / 2.0f);
            m_camera.addShake(14.0f, 0.14f);
            m_hitStopTimer = 0.1f;
            AudioManager::getInstance().playHit();
            float px = m_player.getPosition().x + m_player.getBounds().width / 2.0f;
            float py = m_player.getPosition().y;
            spawnHitParticles(px, py, glm::vec3(0.9f, 0.5f, 0.1f));
        }
    }
    
    // Boss projectiles hit player
    for (auto& p : m_bossProjectiles) {
        if (!p.active) continue;
        AABB projBounds(p.x, p.y, p.width, p.height);
        if (Collision::checkAABB(playerBounds, projBounds)) {
            p.active = false;
            m_player.takeDamageFromSource(p.damage, p.x + p.width / 2.0f);
            m_camera.addShake(8.0f, 0.1f);
            m_hitStopTimer = 0.06f;
            AudioManager::getInstance().playHit();
            spawnHitParticles(p.x + p.width / 2.0f, p.y + p.height / 2.0f, glm::vec3(0.9f, 0.4f, 0.1f));
        }
    }
}

void Game::renderBoss() {
    if (!m_boss.active) return;
    
    glm::vec2 camPos = m_camera.getPosition();
    float vLeft = camPos.x - (float)m_width * 0.5f;
    float vRight = camPos.x + (float)m_width * 1.5f;
    if (m_boss.x + m_boss.width < vLeft || m_boss.x > vRight) return;
    
    // Boss body (dark red/purple) - world coordinates
    m_renderer.drawRect(m_boss.x, m_boss.y, m_boss.width, m_boss.height, glm::vec3(0.5f, 0.15f, 0.2f));
    m_renderer.drawRect(m_boss.x + m_boss.width * 0.2f, m_boss.y + m_boss.height * 0.65f, 12.0f, 10.0f, glm::vec3(0.9f, 0.2f, 0.2f));
    m_renderer.drawRect(m_boss.x + m_boss.width * 0.55f, m_boss.y + m_boss.height * 0.65f, 12.0f, 10.0f, glm::vec3(0.9f, 0.2f, 0.2f));
    
    if (m_boss.shockwaveTimer > 0.0f) {
        float swW = 320.0f;
        float swX = m_boss.x + m_boss.width / 2.0f - swW / 2.0f;
        m_renderer.drawRect(swX, m_boss.y, swW, 25.0f, glm::vec3(0.9f, 0.4f, 0.1f));
    }
    
    for (const auto& p : m_bossProjectiles) {
        if (!p.active) continue;
        m_renderer.drawRect(p.x, p.y, p.width, p.height, glm::vec3(0.9f, 0.5f, 0.1f));
    }
}

void Game::updateLavaFloor(float deltaTime) {
    // Lava only happens in Castle stage
    if (m_currentStage != GameStage::CASTLE) {
        return;
    }
    
    if (m_lavaActive) {
        // Lava is active
        m_lavaActiveTimer += deltaTime;
        
        // Animate lava texture
        m_lavaFrameTimer += deltaTime;
        if (m_lavaFrameTimer >= m_lavaFrameDuration) {
            m_lavaFrameTimer -= m_lavaFrameDuration;
            m_lavaCurrentFrame = (m_lavaCurrentFrame + 1) % LAVA_FRAME_COUNT;
        }
        
        // Lava fills from ground level up - check if player is submerged
        float lavaTopY = BASE_GROUND_Y + 50.0f;  // How high the lava reaches
        AABB playerBounds = m_player.getBounds();
        
        // Player takes damage if ANY part of them is in the lava (below lava top)
        bool playerInLava = playerBounds.y < lavaTopY;
        
        if (playerInLava) {
            m_lavaDamageTimer += deltaTime;
            // Deal MASSIVE damage every 0.15 seconds while in lava - it's LAVA!
            // Even jumping won't save you if you're still in the lava zone
            if (m_lavaDamageTimer >= 0.15f) {
                m_lavaDamageTimer = 0.0f;
                m_player.takeDamage(40);  // 40 damage per tick
                m_camera.addShake(8.0f, 0.1f);
            }
        } else {
            m_lavaDamageTimer = 0.0f;  // Reset damage timer when above lava
        }
        
        // Check if lava duration is over
        if (m_lavaActiveTimer >= m_lavaDuration) {
            m_lavaActive = false;
            // Reset timer - shorter in castle stage
            m_lavaTimer = (m_currentStage == GameStage::CASTLE) ? 20.0f : 30.0f;
            m_lavaWarningShown = false;
        }
    } else {
        // Countdown to next lava event
        m_lavaTimer -= deltaTime;
        
        // Show warning 5 seconds before lava
        if (m_lavaTimer <= m_lavaWarningTime && !m_lavaWarningShown) {
            m_lavaWarningShown = true;
        }
        
        // Activate lava
        if (m_lavaTimer <= 0.0f) {
            m_lavaActive = true;
            m_lavaActiveTimer = 0.0f;
            m_lavaDamageTimer = 0.0f;
        }
    }
}

void Game::updateBearChase(float deltaTime) {
    // Bear only appears in Forest stage
    if (m_currentStage != GameStage::FOREST) {
        m_bearActive = false;
        return;
    }
    
    if (m_bearActive) {
        m_bearActiveTimer += deltaTime;
        
        // Tired mechanic: every 5 seconds bear gets tired for 1 second (half speed)
        m_bearTiredCycleTimer += deltaTime;
        if (m_bearTiredCycleTimer >= 5.0f) {
            m_bearTiredTimer = 1.0f;
            m_bearTiredCycleTimer = 0.0f;
        }
        if (m_bearTiredTimer > 0.0f) {
            m_bearTiredTimer -= deltaTime;
        }
        float effectiveSpeed = (m_bearTiredTimer > 0.0f) ? (m_bearSpeed * 0.5f) : m_bearSpeed;
        
        // Bear chases the player
        AABB playerBounds = m_player.getBounds();
        float playerCenterX = playerBounds.x + playerBounds.width / 2.0f;
        
        // Move bear towards player
        if (m_bearX < playerCenterX - 50.0f) {
            m_bearX += effectiveSpeed * deltaTime;
        } else if (m_bearX > playerCenterX + 50.0f) {
            m_bearX -= effectiveSpeed * deltaTime;
        }
        
        // Keep bear on ground
        m_bearY = m_spawner.getGroundHeightAt(m_bearX);
        
        // Create bear collision bounds
        AABB bearBounds(m_bearX, m_bearY, m_bearWidth, m_bearHeight);
        
        // Check collision with player - bear damages player
        if (Collision::checkAABB(playerBounds, bearBounds)) {
            m_bearDamageTimer += deltaTime;
            if (m_bearDamageTimer >= 0.5f) {  // Damage every 0.5 seconds
                m_bearDamageTimer = 0.0f;
                float bearCenterX = m_bearX + m_bearWidth / 2.0f;
                m_player.takeDamageFromSource(20, bearCenterX);
                m_camera.addShake(12.0f, 0.15f);
                m_hitStopTimer = 0.1f;
                float px = m_player.getPosition().x + m_player.getBounds().width / 2.0f;
                float py = m_player.getPosition().y + m_player.getBounds().height / 2.0f;
                spawnHitParticles(px, py, glm::vec3(0.6f, 0.2f, 0.1f));
            }
        } else {
            m_bearDamageTimer = 0.0f;
        }
        
        // Update bear hit cooldown
        if (m_bearHitCooldown > 0.0f) {
            m_bearHitCooldown -= deltaTime;
        }
        
        // Check if player is attacking the bear with sword
        Inventory& inv = m_player.getInventory();
        if (m_player.isAttacking() && inv.hasSwordEquipped() && m_bearHitCooldown <= 0.0f) {
            AABB attackBounds = m_player.getAttackBounds();
            if (Collision::checkAABB(attackBounds, bearBounds)) {
                float bx = m_bearX + m_bearWidth / 2.0f;
                float by = m_bearY + m_bearHeight / 2.0f;
                spawnHitParticles(bx, by, glm::vec3(0.5f, 0.25f, 0.15f));
                m_bearHealth -= 25.0f;  // Sword does 25 damage to bear
                m_bearHitCooldown = 0.4f;  // Can only hit bear once per 0.4 seconds
                m_hitStopTimer = 0.08f;
                inv.useSwordHit();
                
                if (m_bearHealth <= 0.0f) {
                    spawnDeathParticles(bx, by, glm::vec3(0.5f, 0.2f, 0.1f));
                    m_bearActive = false;
                    m_bearTimer = 10.0f;  // Next bear in 10 seconds
                    m_score += 100;  // Bonus for defeating bear
                }
            }
        }
        
        // Bear is persistent - stays until killed (no duration despawn)
    } else {
        // Countdown to next bear attack
        m_bearTimer -= deltaTime;
        
        // Show warning before bear appears
        if (m_bearTimer <= m_bearWarningTime && !m_bearWarningShown) {
            m_bearWarningShown = true;
        }
        
        // Spawn bear
        if (m_bearTimer <= 0.0f) {
            m_bearActive = true;
            m_bearActiveTimer = 0.0f;
            m_bearDamageTimer = 0.0f;
            m_bearHitCooldown = 0.0f;
            m_bearHealth = m_bearMaxHealth;
            m_bearWarningShown = false;
            m_bearTiredCycleTimer = 0.0f;
            m_bearTiredTimer = 0.0f;
            
            // Spawn bear behind the player
            m_bearX = m_player.getPosition().x - 300.0f;
            m_bearY = m_spawner.getGroundHeightAt(m_bearX);
        }
    }
}

void Game::renderBear() {
    if (!m_bearActive || m_currentStage != GameStage::FOREST) {
        return;
    }
    
    // Draw bear
    if (m_bearTexture && m_bearTexture->isValid()) {
        m_renderer.drawSprite(m_bearX, m_bearY, m_bearWidth, m_bearHeight, m_bearTexture);
    } else {
        // Fallback brown rectangle
        m_renderer.drawRect(m_bearX, m_bearY, m_bearWidth, m_bearHeight, glm::vec3(0.4f, 0.2f, 0.1f));
    }
    
    // Draw bear health bar above it
    float healthBarWidth = m_bearWidth;
    float healthBarHeight = 6.0f;
    float healthBarY = m_bearY + m_bearHeight + 5.0f;
    
    // Background
    m_renderer.drawRect(m_bearX, healthBarY, healthBarWidth, healthBarHeight, glm::vec3(0.2f, 0.2f, 0.2f));
    // Health fill
    float healthPercent = m_bearHealth / m_bearMaxHealth;
    m_renderer.drawRect(m_bearX, healthBarY, healthBarWidth * healthPercent, healthBarHeight, glm::vec3(0.8f, 0.2f, 0.2f));
}

void Game::startMinigame(MinigameType type) {
    m_state = GameState::IN_MINIGAME;
    float groundY = m_spawner.getGroundHeightAt(m_player.getPosition().x);
    m_minigame.start(type, m_player.getPosition().x + m_player.getBounds().width / 2.0f, groundY);
}

void Game::endMinigame(bool won) {
    m_minigame.end();
    m_state = GameState::EXPLORING;

    if (won) {
        m_score += 100;
        std::cout << "Score: " << m_score << std::endl;
    }
}

void Game::resetGame() {
    float startX = 100.0f;
    m_spawner.init(BASE_GROUND_Y, (float)m_width, (float)m_height);
    float startY = m_spawner.getGroundHeightAt(startX);
    m_player.init(startX, startY);
    m_camera.init((float)m_width, (float)m_height);
    m_minigame.end();
    m_state = GameState::EXPLORING;
    m_score = 0;
    m_coins = 0;
    m_objectsCollected = 0;
    m_lives = 3;
    m_checkpointX = 100.0f;
    m_maxHealthUpgrades = 0;
    m_dashCooldownUpgrades = 0;
    m_potionCapacityUpgrades = 0;
    m_shardsCollected = 0;
    m_levelComplete = false;
    m_distanceTravelled = 0.0f;
    m_maxPlayerX = startX;
    m_scrollBarrierX = 0.0f;
    m_wasPlayerGrounded = false;
    m_airborneTimer = 0.0f;
    m_particles.clear();
    m_particles.reserve(64);
    m_hitStopTimer = 0.0f;
    m_displayHealth = static_cast<float>(m_player.getMaxHealth());
    
    // Reset lava timer
    m_lavaTimer = 30.0f;
    m_lavaActive = false;
    m_lavaActiveTimer = 0.0f;
    m_lavaWarningShown = false;
    m_lavaDamageTimer = 0.0f;
    
    // Reset bear (forest stage hazard)
    m_bearTimer = 25.0f;
    m_bearActive = false;
    m_bearActiveTimer = 0.0f;
    m_bearWarningShown = false;
    m_bearDamageTimer = 0.0f;
    m_bearHealth = m_bearMaxHealth;
    m_bearHitCooldown = 0.0f;
    m_bearTiredCycleTimer = 0.0f;
    m_bearTiredTimer = 0.0f;
    
    // Reset stage to forest
    m_currentStage = GameStage::FOREST;
    m_backgroundTexture = m_forestBackground;
    m_stageTransitionShown = false;
    
    // Reset mini-boss
    m_boss.active = false;
    m_bossSpawned = false;
    m_bossProjectiles.clear();
    m_bossProjectiles.reserve(8);
    
    // Reset spawner to easy difficulty and forest ground
    m_spawner.setCastleStage(false);
    m_spawner.setDifficulty(0.4f, 300.0f, 500.0f, 1.0f);
    m_spawner.setZombieHealthMultiplier(1.0f);
    
    applyShopUpgradesToPlayer();
    
    std::cout << "Game reset!" << std::endl;
}

void Game::checkStageTransition() {
    // Check if player has reached the castle stage threshold (2000 meters = 20000 units)
    if (m_currentStage == GameStage::FOREST && m_distanceTravelled >= CASTLE_STAGE_DISTANCE) {
        transitionToStage(GameStage::CASTLE);
    }
}

void Game::applyShopUpgradesToPlayer() {
    // Max HP: base 100 + 20 per upgrade (max 2)
    int maxH = 100 + m_maxHealthUpgrades * 20;
    m_player.setMaxHealth(maxH);
    m_player.heal(999);
    // Dash: 1.0 or 0.8x cooldown (one upgrade)
    float dashMult = (m_dashCooldownUpgrades >= 1) ? 0.8f : 1.0f;
    m_player.setDashCooldownMultiplier(dashMult);
    // Potion stack: 1000 per slot
    int maxStack = 1000;
    m_player.getInventory().setMaxPotionStack(maxStack);
}

void Game::renderShopUI() {
    // Semi-transparent overlay
    m_renderer.drawRect(0.0f, 0.0f, (float)m_width, (float)m_height, glm::vec3(0.05f, 0.05f, 0.15f));
    
    float panelW = 400.0f;
    float panelH = 320.0f;
    float panelX = ((float)m_width - panelW) / 2.0f;
    float panelY = ((float)m_height - panelH) / 2.0f;
    
    m_renderer.drawRect(panelX - 4.0f, panelY - 4.0f, panelW + 8.0f, panelH + 8.0f, glm::vec3(0.3f, 0.25f, 0.2f));
    m_renderer.drawRect(panelX, panelY, panelW, panelH, glm::vec3(0.12f, 0.1f, 0.08f));
    
    float digitSize = 18.0f;
    float y = panelY + panelH - 40.0f;
    float left = panelX + 20.0f;
    
    m_renderer.drawRect(panelX + 80.0f, y, 240.0f, 35.0f, glm::vec3(0.7f, 0.6f, 0.1f));
    y -= 50.0f;
    
    m_renderer.drawRect(left, y, 120.0f, 28.0f, glm::vec3(0.2f, 0.18f, 0.1f));
    drawNumber(left + 60.0f, y + 4.0f, m_coins, digitSize, glm::vec3(1.0f, 0.85f, 0.2f));
    y -= 45.0f;
    
    m_renderer.drawRect(left, y, 360.0f, 32.0f, m_maxHealthUpgrades >= 2 ? glm::vec3(0.15f, 0.15f, 0.12f) : glm::vec3(0.22f, 0.18f, 0.12f));
    drawDigit(left + 8.0f, y + 6.0f, 1, digitSize, glm::vec3(0.9f, 0.8f, 0.5f));
    drawNumber(left + 35.0f, y + 6.0f, 15, digitSize - 2.0f, glm::vec3(1.0f, 0.85f, 0.2f));
    drawNumber(left + 100.0f, y + 6.0f, m_maxHealthUpgrades, digitSize - 2.0f, glm::vec3(0.6f, 0.9f, 0.6f));
    drawNumber(left + 125.0f, y + 6.0f, 2, digitSize - 2.0f, glm::vec3(0.5f, 0.5f, 0.5f));
    y -= 42.0f;
    
    m_renderer.drawRect(left, y, 360.0f, 32.0f, m_dashCooldownUpgrades >= 1 ? glm::vec3(0.15f, 0.15f, 0.12f) : glm::vec3(0.22f, 0.18f, 0.12f));
    drawDigit(left + 8.0f, y + 6.0f, 2, digitSize, glm::vec3(0.9f, 0.8f, 0.5f));
    drawNumber(left + 35.0f, y + 6.0f, 20, digitSize - 2.0f, glm::vec3(1.0f, 0.85f, 0.2f));
    drawNumber(left + 100.0f, y + 6.0f, m_dashCooldownUpgrades, digitSize - 2.0f, glm::vec3(0.6f, 0.9f, 0.6f));
    drawDigit(left + 125.0f, y + 6.0f, 1, digitSize - 2.0f, glm::vec3(0.5f, 0.5f, 0.5f));
    y -= 42.0f;
    
    m_renderer.drawRect(left, y, 360.0f, 32.0f, m_potionCapacityUpgrades >= 2 ? glm::vec3(0.15f, 0.15f, 0.12f) : glm::vec3(0.22f, 0.18f, 0.12f));
    drawDigit(left + 8.0f, y + 6.0f, 3, digitSize, glm::vec3(0.9f, 0.8f, 0.5f));
    drawNumber(left + 35.0f, y + 6.0f, 25, digitSize - 2.0f, glm::vec3(1.0f, 0.85f, 0.2f));
    drawNumber(left + 100.0f, y + 6.0f, m_potionCapacityUpgrades, digitSize - 2.0f, glm::vec3(0.6f, 0.9f, 0.6f));
    drawNumber(left + 125.0f, y + 6.0f, 2, digitSize - 2.0f, glm::vec3(0.5f, 0.5f, 0.5f));
    y -= 55.0f;
    
    m_renderer.drawRect(panelX + 100.0f, panelY + 15.0f, 200.0f, 36.0f, glm::vec3(0.2f, 0.5f, 0.2f));
}

void Game::handleShopClick(float screenX, float screenY) {
    float panelW = 400.0f;
    float panelH = 320.0f;
    float panelX = ((float)m_width - panelW) / 2.0f;
    float panelY = ((float)m_height - panelH) / 2.0f;
    float left = panelX + 20.0f;
    static constexpr int COST_HP = 15, COST_DASH = 20, COST_POTION = 25;
    
    // Upgrade row positions (bottom-left origin): y from bottom
    float rowH = 32.0f;
    float rowW = 360.0f;
    float y1 = panelY + panelH - 40.0f - 50.0f - 45.0f;           // upgrade 1
    float y2 = y1 - 42.0f;                                         // upgrade 2
    float y3 = y2 - 42.0f;                                         // upgrade 3
    float continueY = panelY + 15.0f;
    float continueX = panelX + 100.0f;
    float continueW = 200.0f;
    float continueH = 36.0f;
    
    auto inRect = [](float px, float py, float rx, float ry, float rw, float rh) {
        return px >= rx && px <= rx + rw && py >= ry && py <= ry + rh;
    };
    
    if (inRect(screenX, screenY, left, y1, rowW, rowH) && m_maxHealthUpgrades < 2 && m_coins >= COST_HP) {
        m_coins -= COST_HP;
        m_maxHealthUpgrades++;
        applyShopUpgradesToPlayer();
        AudioManager::getInstance().playPickup();
        return;
    }
    if (inRect(screenX, screenY, left, y2, rowW, rowH) && m_dashCooldownUpgrades < 1 && m_coins >= COST_DASH) {
        m_coins -= COST_DASH;
        m_dashCooldownUpgrades++;
        applyShopUpgradesToPlayer();
        AudioManager::getInstance().playPickup();
        return;
    }
    if (inRect(screenX, screenY, left, y3, rowW, rowH) && m_potionCapacityUpgrades < 2 && m_coins >= COST_POTION) {
        m_coins -= COST_POTION;
        m_potionCapacityUpgrades++;
        applyShopUpgradesToPlayer();
        AudioManager::getInstance().playPickup();
        return;
    }
    if (inRect(screenX, screenY, continueX, continueY, continueW, continueH)) {
        m_shopContinuePressed = true;
        transitionToStage(GameStage::CASTLE);
        float startX = CASTLE_STAGE_DISTANCE + 150.0f;
        float startY = m_spawner.getGroundHeightAt(startX);
        m_player.init(startX, startY);
        m_player.heal(m_player.getMaxHealth());
        applyShopUpgradesToPlayer();
        m_camera.setPosition(glm::vec2(startX + m_width / 2.0f, (float)m_height / 2.0f));
        m_camera.setTarget(m_player.getPosition());
        m_state = GameState::EXPLORING;
        m_levelComplete = false;
        std::cout << "*** Continuing to Castle! ***" << std::endl;
    }
}

void Game::transitionToStage(GameStage newStage) {
    if (newStage == m_currentStage) return;
    
    m_currentStage = newStage;
    
    switch (newStage) {
        case GameStage::CASTLE:
            std::cout << "================================================" << std::endl;
            std::cout << "*** ENTERING THE CASTLE STAGE! ***" << std::endl;
            std::cout << "*** DIFFICULTY INCREASED! ***" << std::endl;
            std::cout << "  - Zombies spawn more frequently" << std::endl;
            std::cout << "  - Zombies are faster and stronger" << std::endl;
            std::cout << "  - Lava is more frequent!" << std::endl;
            std::cout << "================================================" << std::endl;
            
            // Switch to castle background and ground
            m_backgroundTexture = m_castleBackground;
            m_spawner.setCastleStage(true);
            
            // Increase difficulty significantly
            // More zombies (70% spawn chance), closer spawns, 1.5x faster
            m_spawner.setDifficulty(0.7f, 200.0f, 350.0f, 1.5f);
            m_spawner.setZombieHealthMultiplier(1.5f);
            
            // More frequent lava (every 20 seconds instead of 30)
            m_lavaTimer = std::min(m_lavaTimer, 15.0f);
            m_lavaDuration = 10.0f;  // Lava lasts longer
            
            // Bonus score for reaching castle
            m_score += 500;
            std::cout << "+500 SCORE for reaching the Castle!" << std::endl;
            break;
            
        case GameStage::FOREST:
            // Reset to forest (used on game reset)
            m_backgroundTexture = m_forestBackground;
            m_spawner.setCastleStage(false);
            m_spawner.setDifficulty(0.4f, 300.0f, 500.0f, 1.0f);
            m_spawner.setZombieHealthMultiplier(1.0f);
            m_lavaTimer = 30.0f;
            m_lavaDuration = 8.0f;
            break;
    }
    
    m_stageTransitionShown = true;
}

void Game::render() {
    // Set view matrix from camera
    m_renderer.setView(m_camera.getViewMatrix());

    // Begin frame
    m_renderer.beginFrame();

    // Draw tiled background
    if (m_backgroundTexture) {
        m_renderer.drawTiledBackground(m_backgroundTexture, m_camera.getPosition().x, (float)m_width, (float)m_height);
    }

    if (m_state == GameState::IN_MINIGAME) {
        // Render minigame
        m_minigame.render(m_renderer);
    } else {
        // Render world
        m_spawner.render(m_renderer, m_camera.getPosition().x, (float)m_width);
        
        // Lava disabled
    }
    
    // Render bear (forest stage only) - before player so player appears on top
    renderBear();
    
    // Render mini-boss (castle stage only)
    renderBoss();

    // Render player
    m_player.render(m_renderer);

    // Render particles (world space, same view as world)
    renderParticles();

    // Render UI - in screen space
    m_renderer.setView(glm::mat4(1.0f));  // Reset view for UI
    
    // === BOSS HEALTH BAR (top, when boss active) ===
    if (m_boss.active) {
        float bossBarW = (float)m_width * 0.6f;
        float bossBarH = 22.0f;
        float bossBarX = ((float)m_width - bossBarW) / 2.0f;
        float bossBarY = (float)m_height - 50.0f;
        m_renderer.drawRect(bossBarX - 3.0f, bossBarY - 3.0f, bossBarW + 6.0f, bossBarH + 6.0f, glm::vec3(0.3f, 0.2f, 0.1f));
        m_renderer.drawRect(bossBarX, bossBarY, bossBarW, bossBarH, glm::vec3(0.3f, 0.1f, 0.1f));
        float bossPct = std::clamp(m_boss.health / m_boss.maxHealth, 0.0f, 1.0f);
        m_renderer.drawRect(bossBarX, bossBarY, bossBarW * bossPct, bossBarH, glm::vec3(0.9f, 0.2f, 0.1f));
    }
    
    // === BOTTOM LEFT: Health Bar ===
    float healthBarX = 10.0f;
    float healthBarY = 10.0f;
    float healthBarWidth = 200.0f;
    float healthBarHeight = 25.0f;
    
    // Health bar border
    m_renderer.drawRect(healthBarX - 2.0f, healthBarY - 2.0f, 
                       healthBarWidth + 4.0f, healthBarHeight + 4.0f, 
                       glm::vec3(0.2f, 0.2f, 0.2f));
    
    // Health bar background
    m_renderer.drawRect(healthBarX, healthBarY, healthBarWidth, healthBarHeight, 
                       glm::vec3(0.4f, 0.1f, 0.1f));
    
    // Health bar fill
    float healthPercent = m_displayHealth / (float)m_player.getMaxHealth();
    healthPercent = std::clamp(healthPercent, 0.0f, 1.0f);
    glm::vec3 healthColor = healthPercent > 0.5f ? glm::vec3(0.2f, 0.8f, 0.2f) :
                            healthPercent > 0.25f ? glm::vec3(0.9f, 0.7f, 0.1f) :
                            glm::vec3(0.9f, 0.2f, 0.2f);
    m_renderer.drawRect(healthBarX, healthBarY, healthBarWidth * healthPercent, healthBarHeight, healthColor);
    
    // === BOTTOM CENTER: Item Hotbar (5 slots) ===
    float slotSize = 50.0f;
    float slotSpacing = 5.0f;
    float hotbarWidth = (slotSize * Inventory::HOTBAR_SIZE) + (slotSpacing * (Inventory::HOTBAR_SIZE - 1));
    float hotbarX = ((float)m_width - hotbarWidth) / 2.0f;
    float hotbarY = 10.0f;
    
    const Inventory& inv = m_player.getInventory();
    
    for (int i = 0; i < Inventory::HOTBAR_SIZE; i++) {
        float slotX = hotbarX + i * (slotSize + slotSpacing);
        
        // Slot border
        m_renderer.drawRect(slotX - 2.0f, hotbarY - 2.0f, 
                           slotSize + 4.0f, slotSize + 4.0f, 
                           glm::vec3(0.3f, 0.3f, 0.3f));
        
        // Slot background
        m_renderer.drawRect(slotX, hotbarY, slotSize, slotSize, 
                           glm::vec3(0.15f, 0.15f, 0.2f));
        
        // Draw item in slot
        const Item& item = inv.getItem(i);
        if (!item.isEmpty()) {
            float iconPadding = 6.0f;
            float iconSize = slotSize - (iconPadding * 2);
            
            // Draw item icon - use texture for sword, colored rect for others
            if (item.type == ItemType::SWORD) {
                Texture* swordTex = TextureManager::getInstance().getTexture("sword");
                if (swordTex && swordTex->isValid()) {
                    m_renderer.drawSprite(slotX + iconPadding, hotbarY + iconPadding, 
                                         iconSize, iconSize, swordTex);
                } else {
                    m_renderer.drawRect(slotX + iconPadding, hotbarY + iconPadding, 
                                       iconSize, iconSize, glm::vec3(0.9f, 0.3f, 0.3f));
                }
                
                // Draw durability bar for sword if equipped
                if (inv.hasSwordEquipped()) {
                    float durPercent = (float)inv.getSwordDurability() / (float)inv.getMaxSwordDurability();
                    float durBarWidth = slotSize - 4.0f;
                    float durBarHeight = 4.0f;
                    // Background
                    m_renderer.drawRect(slotX + 2.0f, hotbarY + 2.0f, durBarWidth, durBarHeight, 
                                       glm::vec3(0.2f, 0.2f, 0.2f));
                    // Durability fill
                    glm::vec3 durColor = durPercent > 0.5f ? glm::vec3(0.2f, 0.8f, 0.2f) :
                                        durPercent > 0.25f ? glm::vec3(0.9f, 0.7f, 0.1f) :
                                        glm::vec3(0.9f, 0.2f, 0.2f);
                    m_renderer.drawRect(slotX + 2.0f, hotbarY + 2.0f, durBarWidth * durPercent, durBarHeight, durColor);
                }
            } else if (item.type == ItemType::SHIELD) {
                Texture* shieldTex = TextureManager::getInstance().getTexture("shield");
                if (shieldTex && shieldTex->isValid()) {
                    m_renderer.drawSprite(slotX + iconPadding, hotbarY + iconPadding,
                                         iconSize, iconSize, shieldTex);
                }
            } else if (item.type == ItemType::POTION || item.type == ItemType::POTION_GREEN ||
                       item.type == ItemType::POTION_RED || item.type == ItemType::POTION_BLUE) {
                Texture* potionTex = TextureManager::getInstance().getTexture("potion");
                if (potionTex && potionTex->isValid()) {
                    m_renderer.drawSprite(slotX + iconPadding, hotbarY + iconPadding,
                                         iconSize, iconSize, potionTex);
                }
            }
            
            // Draw quantity indicator if more than 1
            if (item.quantity > 1) {
                float qSize = 12.0f;
                m_renderer.drawRect(slotX + slotSize - qSize - 2.0f, hotbarY + slotSize - qSize - 2.0f, 
                                   qSize, qSize, glm::vec3(0.1f, 0.1f, 0.1f));
            }
            
            // Equipped indicator (golden border)
            bool isEquipped = (item.type == ItemType::SWORD && inv.hasSwordEquipped()) ||
                             (item.type == ItemType::SHIELD && inv.hasShieldEquipped());
            if (isEquipped) {
                float borderWidth = 3.0f;
                glm::vec3 goldColor(1.0f, 0.85f, 0.0f);
                // Top
                m_renderer.drawRect(slotX, hotbarY + slotSize - borderWidth, slotSize, borderWidth, goldColor);
                // Bottom
                m_renderer.drawRect(slotX, hotbarY, slotSize, borderWidth, goldColor);
                // Left
                m_renderer.drawRect(slotX, hotbarY, borderWidth, slotSize, goldColor);
                // Right
                m_renderer.drawRect(slotX + slotSize - borderWidth, hotbarY, borderWidth, slotSize, goldColor);
            }
        }
        
        // Slot number (1-5) in corner
        float numSize = 14.0f;
        float numX = slotX + slotSize - numSize - 2.0f;
        float numY = hotbarY + 2.0f;
        if (i + 1 <= 9) {
            drawDigit(numX, numY, i + 1, numSize, glm::vec3(0.9f, 0.9f, 0.9f));
        }
    }
    
    // === TOP BAR Y POSITION (consistent for all top UI elements) ===
    float topBarY = (float)m_height - 45.0f;
    float topBarHeight = 25.0f;
    float digitSize = 20.0f;
    
    // === TOP RIGHT: Coins and Score ===
    float coinsBoxWidth = 80.0f;
    float scoreBoxWidth = 120.0f;
    float scoreBoxX = (float)m_width - scoreBoxWidth - 10.0f;
    float coinsBoxX = scoreBoxX - coinsBoxWidth - 8.0f;
    
    m_renderer.drawRect(coinsBoxX - 2.0f, topBarY - 2.0f, coinsBoxWidth + 4.0f, topBarHeight + 4.0f, glm::vec3(0.2f, 0.2f, 0.2f));
    m_renderer.drawRect(coinsBoxX, topBarY, coinsBoxWidth, topBarHeight, glm::vec3(0.15f, 0.12f, 0.05f));
    drawNumber(coinsBoxX + 10.0f, topBarY + 3.0f, m_coins, digitSize, glm::vec3(1.0f, 0.85f, 0.2f));
    
    // Shards: optional collectibles (3 per level) — purple = shards
    float shardsBoxWidth = 70.0f;
    float shardsBoxX = coinsBoxX - shardsBoxWidth - 8.0f;
    m_renderer.drawRect(shardsBoxX - 2.0f, topBarY - 2.0f, shardsBoxWidth + 4.0f, topBarHeight + 4.0f, glm::vec3(0.2f, 0.2f, 0.2f));
    m_renderer.drawRect(shardsBoxX, topBarY, shardsBoxWidth, topBarHeight, glm::vec3(0.15f, 0.08f, 0.2f));
    drawNumber(shardsBoxX + 5.0f, topBarY + 3.0f, m_shardsCollected, digitSize - 2.0f, glm::vec3(0.7f, 0.5f, 1.0f));
    m_renderer.drawRect(shardsBoxX + 38.0f, topBarY + 5.0f, 8.0f, 8.0f, glm::vec3(0.6f, 0.4f, 1.0f));
    drawNumber(shardsBoxX + 50.0f, topBarY + 3.0f, SHARDS_PER_LEVEL, digitSize - 2.0f, glm::vec3(0.5f, 0.4f, 0.6f));
    
    m_renderer.drawRect(scoreBoxX - 2.0f, topBarY - 2.0f, 
                       scoreBoxWidth + 4.0f, topBarHeight + 4.0f, 
                       glm::vec3(0.2f, 0.2f, 0.2f));
    m_renderer.drawRect(scoreBoxX, topBarY, scoreBoxWidth, topBarHeight, 
                       glm::vec3(0.1f, 0.1f, 0.15f));
    drawNumber(scoreBoxX + 10.0f, topBarY + 3.0f, m_score, digitSize, glm::vec3(1.0f, 0.85f, 0.0f));
    
    // === TOP CENTER: Distance with number ===
    float distBoxWidth = 140.0f;
    float distBoxX = ((float)m_width - distBoxWidth) / 2.0f;
    
    // Distance box background
    m_renderer.drawRect(distBoxX - 2.0f, topBarY - 2.0f, 
                       distBoxWidth + 4.0f, topBarHeight + 4.0f, 
                       glm::vec3(0.2f, 0.2f, 0.2f));
    m_renderer.drawRect(distBoxX, topBarY, distBoxWidth, topBarHeight, 
                       glm::vec3(0.1f, 0.1f, 0.15f));
    
    // Draw distance number (cyan/light blue color) - convert to meters (divide by 10)
    int distanceMeters = (int)(m_distanceTravelled / 10.0f);
    drawNumber(distBoxX + 10.0f, topBarY + 3.0f, distanceMeters, digitSize, glm::vec3(0.3f, 0.9f, 1.0f));
    
    // Small "m" indicator using rectangles
    float mX = distBoxX + distBoxWidth - 25.0f;
    float mY = topBarY + 5.0f;
    m_renderer.drawRect(mX, mY, 3.0f, 15.0f, glm::vec3(0.3f, 0.9f, 1.0f));
    m_renderer.drawRect(mX + 8.0f, mY, 3.0f, 15.0f, glm::vec3(0.3f, 0.9f, 1.0f));
    m_renderer.drawRect(mX + 16.0f, mY, 3.0f, 15.0f, glm::vec3(0.3f, 0.9f, 1.0f));
    m_renderer.drawRect(mX, mY + 12.0f, 19.0f, 3.0f, glm::vec3(0.3f, 0.9f, 1.0f));
    
    // === STAGE INDICATOR (below distance) ===
    float stageBoxWidth = 80.0f;
    float stageBoxHeight = 15.0f;
    float stageBoxX = distBoxX + (distBoxWidth - stageBoxWidth) / 2.0f;
    float stageBoxY = topBarY - stageBoxHeight - 5.0f;
    
    // Stage indicator color based on current stage
    glm::vec3 stageColor;
    if (m_currentStage == GameStage::CASTLE) {
        // Castle stage - red/orange pulsing
        float pulse = 0.8f + 0.2f * std::sin((float)glfwGetTime() * 3.0f);
        stageColor = glm::vec3(0.9f * pulse, 0.3f * pulse, 0.1f);
    } else {
        // Forest stage - green
        stageColor = glm::vec3(0.2f, 0.7f, 0.3f);
    }
    
    m_renderer.drawRect(stageBoxX - 2.0f, stageBoxY - 2.0f, 
                       stageBoxWidth + 4.0f, stageBoxHeight + 4.0f, 
                       glm::vec3(0.2f, 0.2f, 0.2f));
    m_renderer.drawRect(stageBoxX, stageBoxY, stageBoxWidth, stageBoxHeight, stageColor);
    
    // === TOP LEFT: Hazard Warning/Status (Bear in Forest, Lava in Castle) ===
    float hazardBoxWidth = 180.0f;
    float hazardBoxX = 10.0f;
    
    if (m_currentStage == GameStage::FOREST) {
        // FOREST STAGE - Bear hazard indicator
        if (m_bearActive) {
            // BEAR ACTIVE - brown flashing warning
            float flash = 0.5f + 0.5f * std::sin(m_bearActiveTimer * 8.0f);
            glm::vec3 warningColor(0.6f * flash, 0.3f * flash, 0.1f);
            
            m_renderer.drawRect(hazardBoxX - 2.0f, topBarY - 2.0f, 
                               hazardBoxWidth + 4.0f, topBarHeight + 4.0f, 
                               glm::vec3(0.3f, 0.15f, 0.05f));
            m_renderer.drawRect(hazardBoxX, topBarY, hazardBoxWidth, topBarHeight, warningColor);
            
            // Bear health bar below
            float bearHealthPct = m_bearHealth / m_bearMaxHealth;
            m_renderer.drawRect(hazardBoxX, topBarY - 7.0f, hazardBoxWidth, 5.0f, 
                               glm::vec3(0.2f, 0.2f, 0.2f));
            m_renderer.drawRect(hazardBoxX, topBarY - 7.0f, hazardBoxWidth * bearHealthPct, 5.0f, 
                               glm::vec3(0.8f, 0.3f, 0.1f));
        } else if (m_bearTimer <= m_bearWarningTime) {
            // WARNING - bear coming soon (yellow/brown pulsing)
            float pulse = 0.5f + 0.5f * std::sin(m_bearTimer * 8.0f);
            glm::vec3 warningColor(0.7f * pulse, 0.5f * pulse, 0.1f);
            
            m_renderer.drawRect(hazardBoxX - 2.0f, topBarY - 2.0f, 
                               hazardBoxWidth + 4.0f, topBarHeight + 4.0f, 
                               glm::vec3(0.3f, 0.2f, 0.1f));
            m_renderer.drawRect(hazardBoxX, topBarY, hazardBoxWidth, topBarHeight, warningColor);
            
            // Countdown bar below
            float countdown = m_bearTimer / m_bearWarningTime;
            m_renderer.drawRect(hazardBoxX, topBarY - 7.0f, hazardBoxWidth * countdown, 5.0f, 
                               glm::vec3(0.7f, 0.5f, 0.2f));
        } else {
            // Safe - show time until next bear (green bar)
            float safeTime = (m_bearTimer - m_bearWarningTime) / (25.0f - m_bearWarningTime);
            m_renderer.drawRect(hazardBoxX - 2.0f, topBarY - 2.0f, 
                               hazardBoxWidth + 4.0f, topBarHeight + 4.0f, 
                               glm::vec3(0.1f, 0.2f, 0.1f));
            m_renderer.drawRect(hazardBoxX, topBarY, hazardBoxWidth, topBarHeight, 
                               glm::vec3(0.1f, 0.2f, 0.1f));
            m_renderer.drawRect(hazardBoxX, topBarY, hazardBoxWidth * safeTime, topBarHeight, 
                               glm::vec3(0.2f, 0.6f, 0.3f));
        }
    } else {
        // CASTLE STAGE - No hazard timer, just show holes warning
        // Dark red/purple indicator for castle danger (holes)
        m_renderer.drawRect(hazardBoxX - 2.0f, topBarY - 2.0f, 
                           hazardBoxWidth + 4.0f, topBarHeight + 4.0f, 
                           glm::vec3(0.2f, 0.1f, 0.2f));
        m_renderer.drawRect(hazardBoxX, topBarY, hazardBoxWidth, topBarHeight, 
                           glm::vec3(0.4f, 0.15f, 0.3f));  // Purple for castle danger
    }

    // Game over overlay
    if (m_state == GameState::GAME_OVER) {
        // Semi-transparent overlay
        m_renderer.drawRect(0.0f, 0.0f, (float)m_width, (float)m_height, glm::vec3(0.0f, 0.0f, 0.0f));
        
        // "Game Over" indicator (red rectangle)
        m_renderer.drawRect((float)m_width / 2.0f - 100.0f, (float)m_height / 2.0f - 25.0f, 
                           200.0f, 50.0f, glm::vec3(0.8f, 0.2f, 0.2f));
    }
    
    // Shop overlay (between levels)
    if (m_state == GameState::SHOP) {
        renderShopUI();
    }

    m_renderer.endFrame();
}

// 5x7 pixel font for typed-looking digits (each row = 5 bits, 7 rows per digit)
static const unsigned char DIGIT_5X7[10][7] = {
    { 0x1F, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1F }, // 0
    { 0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E }, // 1
    { 0x1F, 0x01, 0x01, 0x1F, 0x10, 0x10, 0x1F }, // 2
    { 0x1F, 0x01, 0x01, 0x1F, 0x01, 0x01, 0x1F }, // 3
    { 0x11, 0x11, 0x11, 0x1F, 0x01, 0x01, 0x01 }, // 4
    { 0x1F, 0x10, 0x10, 0x1F, 0x01, 0x01, 0x1F }, // 5
    { 0x1F, 0x10, 0x10, 0x1F, 0x11, 0x11, 0x1F }, // 6
    { 0x1F, 0x01, 0x01, 0x02, 0x04, 0x04, 0x04 }, // 7
    { 0x1F, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x1F }, // 8
    { 0x1F, 0x11, 0x11, 0x1F, 0x01, 0x01, 0x1F }, // 9
};

void Game::drawDigit(float x, float y, int digit, float size, const glm::vec3& color) {
    if (digit < 0 || digit > 9) digit = 0;
    const unsigned char* rows = DIGIT_5X7[digit];
    float cellH = size / 7.0f;     // 7 rows
    float cellW = size * 0.2f;     // 5 columns, proportional
    for (int row = 0; row < 7; row++) {
        unsigned char r = rows[6 - row];  // Draw bottom row first (y is bottom-up)
        for (int col = 0; col < 5; col++) {
            if ((r >> (4 - col)) & 1) {
                m_renderer.drawRect(x + col * cellW, y + row * cellH, cellW, cellH, color);
            }
        }
    }
}

void Game::drawNumber(float x, float y, int number, float digitSize, const glm::vec3& color) {
    if (number < 0) number = 0;
    
    // Convert number to string to get digits
    std::string numStr = std::to_string(number);
    
    // Draw each digit from left to right
    float digitSpacing = digitSize * 1.1f;
    for (size_t i = 0; i < numStr.length(); i++) {
        int digit = numStr[i] - '0';
        drawDigit(x + i * digitSpacing, y, digit, digitSize, color);
    }
}

void Game::cleanup() {
    m_renderer.cleanup();

    if (m_window) {
        glfwDestroyWindow(m_window);
        m_window = nullptr;
    }

    glfwTerminate();
}

void Game::keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (!g_gameInstance) return;

    bool pressed = (action == GLFW_PRESS || action == GLFW_REPEAT);
    bool released = (action == GLFW_RELEASE);

    switch (key) {
        case GLFW_KEY_W:
            if (pressed) g_gameInstance->m_keyW = true;
            if (released) g_gameInstance->m_keyW = false;
            break;
        case GLFW_KEY_A:
            if (pressed) g_gameInstance->m_keyA = true;
            if (released) g_gameInstance->m_keyA = false;
            break;
        case GLFW_KEY_S:
            if (pressed) g_gameInstance->m_keyS = true;
            if (released) g_gameInstance->m_keyS = false;
            break;
        case GLFW_KEY_D:
            if (pressed) g_gameInstance->m_keyD = true;
            if (released) g_gameInstance->m_keyD = false;
            break;
        case GLFW_KEY_SPACE:
            if (pressed) g_gameInstance->m_keySpace = true;
            if (released) g_gameInstance->m_keySpace = false;
            break;
        case GLFW_KEY_E:
            if (pressed) g_gameInstance->m_keyE = true;
            if (released) g_gameInstance->m_keyE = false;
            break;
        case GLFW_KEY_1:
        case GLFW_KEY_KP_1:
            if (action == GLFW_PRESS) { g_gameInstance->m_key1 = true; g_gameInstance->m_key1JustPressed = true; }
            if (action == GLFW_RELEASE) g_gameInstance->m_key1 = false;
            break;
        case GLFW_KEY_2:
        case GLFW_KEY_KP_2:
            if (action == GLFW_PRESS) { g_gameInstance->m_key2 = true; g_gameInstance->m_key2JustPressed = true; }
            if (action == GLFW_RELEASE) g_gameInstance->m_key2 = false;
            break;
        case GLFW_KEY_3:
        case GLFW_KEY_KP_3:
            if (action == GLFW_PRESS) { g_gameInstance->m_key3 = true; g_gameInstance->m_key3JustPressed = true; }
            if (action == GLFW_RELEASE) g_gameInstance->m_key3 = false;
            break;
        case GLFW_KEY_4:
        case GLFW_KEY_KP_4:
            if (action == GLFW_PRESS) { g_gameInstance->m_key4 = true; g_gameInstance->m_key4JustPressed = true; }
            if (action == GLFW_RELEASE) g_gameInstance->m_key4 = false;
            break;
        case GLFW_KEY_5:
        case GLFW_KEY_KP_5:
            if (action == GLFW_PRESS) { g_gameInstance->m_key5 = true; g_gameInstance->m_key5JustPressed = true; }
            if (action == GLFW_RELEASE) g_gameInstance->m_key5 = false;
            break;
        case GLFW_KEY_ENTER:
        case GLFW_KEY_KP_ENTER:
            if (pressed) g_gameInstance->m_keyEnter = true;
            if (released) g_gameInstance->m_keyEnter = false;
            break;
        case GLFW_KEY_LEFT_SHIFT:
        case GLFW_KEY_RIGHT_SHIFT:
            if (pressed) g_gameInstance->m_keyShift = true;
            if (released) g_gameInstance->m_keyShift = false;
            break;
        case GLFW_KEY_R:
            if (action == GLFW_PRESS) {
                g_gameInstance->resetGame();
            }
            break;
        case GLFW_KEY_ESCAPE:
            if (action == GLFW_PRESS) {
                g_gameInstance->m_running = false;
            }
            break;
    }
}

void Game::cursorPosCallback(GLFWwindow* window, double x, double y) {
    if (!g_gameInstance) return;
    g_gameInstance->m_mouseX = (float)x;
    // GLFW y is top-down; our rendering uses bottom-left origin
    g_gameInstance->m_mouseY = (float)g_gameInstance->m_height - (float)y;
}

void Game::mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    if (!g_gameInstance) return;
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS &&
        g_gameInstance->m_state == GameState::SHOP) {
        g_gameInstance->handleShopClick(g_gameInstance->m_mouseX, g_gameInstance->m_mouseY);
    }
}
