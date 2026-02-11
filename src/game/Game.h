#pragma once

#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include "rendering/Renderer.h"
#include "character/Player.h"
#include "rendering/Camera.h"
#include "world/ObjectSpawner.h"
#include "minigame/Minigame.h"
#include "world/Collision.h"
#include "rendering/Texture.h"
#include <vector>
#include <glm/glm.hpp>

// Simple particle for juice
struct Particle {
    glm::vec2 pos;
    glm::vec2 vel;
    float life;
    glm::vec3 color;
    float size;
};

// Mini-boss projectile (Phase 2)
struct BossProjectile {
    float x, y;
    float vx, vy;
    float width, height;
    int damage;
    bool active;
};

// Mini-boss (castle stage)
struct Boss {
    float x, y;
    float width, height;
    float vx, vy;
    float health;
    float maxHealth;
    int phase;           // 1: jump stomp + shockwave, 2: fireballs, 3: enraged speed
    int state;           // 0=moving, 1=jumping, 2=cooldown, 3=throwing
    float actionTimer;
    float moveSpeed;
    float jumpForce;
    float groundY;
    float hitCooldown;   // Player sword hit cooldown
    float contactCooldown;  // Don't damage player every frame on body contact
    float shockwaveTimer;  // When > 0, shockwave active (damages player)
    bool shockwaveHitPlayer;  // Only damage once per landing
    bool phase2WillThrow;  // Alternate move vs throw in phase 2
    bool active;
};

// Game states
enum class GameState {
    EXPLORING,      // Normal side-scrolling
    IN_MINIGAME,    // Playing a minigame
    GAME_OVER,      // Player died
    PAUSED,
    SHOP            // Between levels - spend coins on upgrades
};

// Game stages/levels
enum class GameStage {
    FOREST,         // Starting area (0-2000m)
    CASTLE          // Castle stage (1000m+) - harder!
};

class Game {
public:
    Game();
    ~Game();

    bool init(int width, int height, const char* title);
    void run();
    void cleanup();

private:
    // Main loop functions
    void processInput();
    void update(float deltaTime);
    void render();

    // State management
    void startMinigame(MinigameType type);
    void endMinigame(bool won);
    void resetGame();

    // Collision handling
    void handleCollisions();
    void handleTerrainCollision();
    void handleWallCollision();
    void handleMovingPlatformCollision();
    void handleSwitchAndDoors();
    void handleZombieCollisions();
    void handleSlimeCollisions();
    void handleBossCollisions();

    // Particles (juice)
    void spawnLandingDust(float x, float y);
    void spawnHitParticles(float x, float y, const glm::vec3& color);
    void spawnDeathParticles(float x, float y, const glm::vec3& color);
    void updateParticles(float deltaTime);
    void renderParticles();
    
    // Lava floor (Castle stage)
    void updateLavaFloor(float deltaTime);
    bool isLavaActive() const { return m_lavaActive; }
    
    // Bear chase (Forest stage)
    void updateBearChase(float deltaTime);
    void renderBear();
    
    // Mini-boss (Castle stage)
    void spawnBoss();
    void updateBoss(float deltaTime);
    void renderBoss();
    
    // Stage management
    void checkStageTransition();
    void transitionToStage(GameStage newStage);
    
    // Shop (between levels)
    void applyShopUpgradesToPlayer();
    void renderShopUI();
    
    // UI helpers
    void drawDigit(float x, float y, int digit, float size, const glm::vec3& color);
    void drawNumber(float x, float y, int number, float digitSize, const glm::vec3& color);

    // Input callbacks (static for GLFW)
    static void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
    static void cursorPosCallback(GLFWwindow* window, double x, double y);
    static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
    void handleShopClick(float screenX, float screenY);  // Screen coords (bottom-left origin)

    // Window
    GLFWwindow* m_window;
    int m_width;
    int m_height;

    // Core systems
    Renderer m_renderer;
    Player m_player;
    Camera m_camera;
    ObjectSpawner m_spawner;
    Minigame m_minigame;
    
    // Backgrounds for different stages
    Texture* m_backgroundTexture;      // Current active background
    Texture* m_forestBackground;       // Forest stage background
    Texture* m_castleBackground;       // Castle stage background
    
    // Stage system
    GameStage m_currentStage;
    static constexpr float CASTLE_STAGE_DISTANCE = 20000.0f;  // 2000 meters (distance / 10)
    static constexpr int SHARDS_PER_LEVEL = 3;
    int m_shardsCollected;
    bool m_levelComplete;  // Player reached exit (door at level end)
    static constexpr float CHECKPOINT_SPACING = 800.0f;  // Activate checkpoint every 800 units
    bool m_stageTransitionShown;
    
    // Animated lava textures (4 frames)
    static constexpr int LAVA_FRAME_COUNT = 4;
    Texture* m_lavaTextures[LAVA_FRAME_COUNT];
    int m_lavaCurrentFrame;
    float m_lavaFrameTimer;
    float m_lavaFrameDuration;  // Time per frame

    // Game state
    GameState m_state;
    bool m_running;

    // One-way scrolling barrier
    float m_scrollBarrierX;           // Player cannot go left of this
    float m_barrierFollowDistance;    // How far behind camera the barrier is

    // Timing
    float m_lastFrameTime;
    float m_deltaTime;

    // Score/stats
    int m_score;
    int m_coins;  // Currency for shop
    int m_objectsCollected;
    int m_lives;  // 3 lives per run
    // Shop upgrades (persist during run)
    int m_maxHealthUpgrades;      // 0..2, each +20 max HP
    int m_dashCooldownUpgrades;   // 0..1, 1 = 0.8x cooldown
    int m_potionCapacityUpgrades; // 0..2, each +2 max potion stack
    float m_checkpointX;  // Respawn at last checkpoint
    float m_distanceTravelled;
    float m_maxPlayerX;  // Track furthest X position reached
    bool m_wasPlayerGrounded;  // For landing detection (shake + dust)
    float m_airborneTimer;     // Time player has been in the air (skip shake for small drops)

    // Particles
    std::vector<Particle> m_particles;

    // Hit-stop (freeze frame on hit)
    float m_hitStopTimer;
    // HP bar tween (lerp display health)
    float m_displayHealth;

    // Input state (for polling)
    bool m_keyW;
    bool m_keyA;
    bool m_keyS;
    bool m_keyD;
    bool m_keySpace;
    bool m_keySpacePressed;  // For single press detection
    bool m_keyE;
    bool m_keyEPressed;
    
    // Item hotbar keys (1, 2, 3, 4, 5)
    bool m_key1;
    bool m_key1Pressed;
    bool m_key1JustPressed;
    bool m_key2;
    bool m_key2Pressed;
    bool m_key2JustPressed;
    bool m_key3;
    bool m_key3Pressed;
    bool m_key3JustPressed;
    bool m_key4;
    bool m_key4Pressed;
    bool m_key4JustPressed;
    bool m_key5;
    bool m_key5Pressed;
    bool m_key5JustPressed;
    bool m_keyShift;
    bool m_keyShiftPressed;  // Dash (single press)
    bool m_keyEnter;
    bool m_shopContinuePressed;  // Prevent repeat when continuing from shop
    float m_mouseX;              // Screen X (left = 0)
    float m_mouseY;              // Screen Y (bottom = 0, OpenGL style)

    // Ground level
    static constexpr float BASE_GROUND_Y = 100.0f;
    
    // Lava floor mechanic (Castle stage only)
    float m_lavaTimer;              // Time until next lava event
    float m_lavaDuration;           // How long lava lasts
    float m_lavaActiveTimer;        // Current time lava has been active
    bool m_lavaActive;              // Is lava currently active
    float m_lavaWarningTime;        // Time to warn before lava
    bool m_lavaWarningShown;        // Has warning been shown
    float m_lavaDamageTimer;        // Timer for lava damage ticks
    
    // Bear chase mechanic (Forest stage only)
    Texture* m_bearTexture;
    bool m_bearActive;              // Is bear currently chasing
    float m_bearX;                  // Bear X position
    float m_bearY;                  // Bear Y position
    float m_bearHealth;             // Bear health (can be fought)
    float m_bearMaxHealth;
    float m_bearSpeed;              // How fast bear chases
    float m_bearTimer;              // Time until next bear attack
    float m_bearDuration;           // How long bear chases
    float m_bearActiveTimer;        // Current time bear has been active
    float m_bearWarningTime;        // Time to warn before bear
    bool m_bearWarningShown;
    float m_bearDamageTimer;        // Timer for bear damage ticks
    float m_bearHitCooldown;        // Cooldown before bear can be hit again
    float m_bearWidth;
    float m_bearHeight;
    // Bear tired mechanic: gets tired every 5s, slow (half speed) for 1s
    float m_bearTiredCycleTimer;   // Counts up to 5s, then bear gets tired
    float m_bearTiredTimer;        // When > 0 bear is tired (half speed), counts down from 1s
    
    // Mini-boss (Castle stage only)
    static constexpr float BOSS_SPAWN_X = 22000.0f;  // Spawn boss 2000 units into castle
    Boss m_boss;
    std::vector<BossProjectile> m_bossProjectiles;
    bool m_bossSpawned;
    static constexpr int MAX_BOSS_PROJECTILES = 8;
};
