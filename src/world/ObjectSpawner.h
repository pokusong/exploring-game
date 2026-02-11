#pragma once

#include "world/Collision.h"
#include "rendering/Renderer.h"
#include "rendering/Texture.h"
#include <vector>
#include <deque>
#include <random>
#include <string>

// Types of collectible objects
enum class ObjectType {
    SWORD,
    SHIELD,
    POTION,       // Legacy (green)
    POTION_GREEN, // Heal + slow 3s
    POTION_RED,   // +damage 10s, +25% damage taken
    POTION_BLUE,  // Extra mid-air jump 15s
    COIN,
    SHARD  // Optional collectible per level (3 per level)
};

// Slime enemy: patrols, bumps player, dies in 1-2 hits
struct SlimeEnemy {
    AABB bounds;
    float health;
    float maxHealth;
    float speed;
    float patrolLeft;
    float patrolRight;
    float bumpCooldown;
    float hitCooldown;
    bool active;
    glm::vec3 color;

    SlimeEnemy()
        : bounds(0, 0, 32, 28)
        , health(20.0f)
        , maxHealth(20.0f)
        , speed(45.0f)
        , patrolLeft(0.0f)
        , patrolRight(0.0f)
        , bumpCooldown(0.0f)
        , hitCooldown(0.0f)
        , active(false)
        , color(0.2f, 0.7f, 0.3f)
    {}
};

// Zombie enemy structure
struct ZombieEnemy {
    AABB bounds;
    float health;
    float maxHealth;
    float speed;
    float attackCooldown;
    float hitCooldown;      // Cooldown before zombie can be hit again
    bool active;
    bool facingRight;
    glm::vec3 color;
    
    ZombieEnemy() 
        : bounds(0, 0, 40, 55)
        , health(30.0f)
        , maxHealth(30.0f)
        , speed(80.0f)
        , attackCooldown(0.0f)
        , hitCooldown(0.0f)
        , active(false)
        , facingRight(false)
        , color(0.4f, 0.55f, 0.3f)  // Zombie green
    {}
};

struct GameObject {
    AABB bounds;
    ObjectType type;
    bool active;
    glm::vec3 color;

    GameObject() : bounds(), type(ObjectType::SWORD), active(false), color(1.0f) {}
};

// Ground segment with variable height for hills
struct GroundSegment {
    float x;
    float surfaceY;     // The Y level of the ground surface
    float width;
    bool active;
    bool isHole;        // If true, this is a deadly hole (no ground)
    bool oneWay;        // If true, only solid when landing from above

    GroundSegment() : x(0), surfaceY(100.0f), width(32.0f), active(false), isHole(false), oneWay(false) {}
};

// Wall segment for wall slide / wall jump (vertical face)
struct WallSegment {
    AABB bounds;        // Full wall AABB
    bool leftFace;      // true = wall on left of player (player touches right side of wall)

    WallSegment() : bounds(), leftFace(false) {}
};

// Moving platform (vertical or horizontal)
struct MovingPlatform {
    AABB bounds;
    float startX, endX;
    float startY, endY;
    float phase;
    float speed;
    bool vertical;  // true = move Y, false = move X

    MovingPlatform() : bounds(), startX(0), endX(0), startY(0), endY(0), phase(0), speed(1.0f), vertical(true) {}
};

// Switch and door (switch opens door by id)
struct SwitchPlate {
    AABB bounds;
    bool pressed;
    int doorId;
    SwitchPlate() : bounds(), pressed(false), doorId(0) {}
};
struct Door {
    AABB bounds;
    int id;
    bool open;
    Door() : bounds(), id(0), open(false) {}
};

class ObjectSpawner {
public:
    ObjectSpawner();
    ~ObjectSpawner() = default;

    void init(float baseGroundY, float screenWidth, float screenHeight);
    void update(float cameraX, float screenWidth, float deltaTime, const glm::vec2& playerPos);
    void render(Renderer& renderer, float cameraX, float screenWidth);

    // Load terrain textures
    bool loadTextures();

    // Get all active ground segments for collision
    const std::deque<GroundSegment>& getGroundSegments() const { return m_groundSegments; }

    // Get all active objects for collision
    const std::vector<GameObject>& getObjects() const { return m_objects; }

    // Remove object by index (when collected)
    void removeObject(size_t index);

    // Get object type at index
    ObjectType getObjectType(size_t index) const;

    // Get ground height at a specific X position (for player collision)
    float getGroundHeightAt(float x) const;
    // Get ground info (for one-way platform check)
    struct GroundInfo { float surfaceY; bool isHole; bool oneWay; };
    GroundInfo getGroundInfoAt(float x) const;

    // Base ground level
    float getBaseGroundY() const { return m_baseGroundY; }
    
    // Zombie management
    std::vector<ZombieEnemy>& getZombies() { return m_zombies; }
    const std::vector<ZombieEnemy>& getZombies() const { return m_zombies; }
    void damageZombie(size_t index, float damage);
    void removeZombie(size_t index);

    // Slime management
    std::vector<SlimeEnemy>& getSlimes() { return m_slimes; }
    const std::vector<SlimeEnemy>& getSlimes() const { return m_slimes; }
    void damageSlime(size_t index, float damage);
    
    // Difficulty settings for different stages
    void setDifficulty(float zombieSpawnChance, float minSpacing, float maxSpacing, float zombieSpeedMult);
    void setZombieHealthMultiplier(float mult) { m_zombieHealthMult = mult; }
    
    // Stage-based ground texture and holes
    void setCastleStage(bool isCastle);
    void flattenExistingTerrain();  // Flatten all existing terrain for castle stage
    
    // Check if position is over a hole (for castle stage death pits)
    bool isOverHole(float x) const;

    // Wall segments for wall slide / wall jump
    const std::vector<WallSegment>& getWallSegments() const { return m_wallSegments; }
    const std::vector<MovingPlatform>& getMovingPlatforms() const { return m_movingPlatforms; }
    const std::vector<SwitchPlate>& getSwitches() const { return m_switches; }
    std::vector<SwitchPlate>& getSwitches() { return m_switches; }
    const std::vector<Door>& getDoors() const { return m_doors; }
    std::vector<Door>& getDoors() { return m_doors; }

private:
    void generateTerrain(float startX, float endX);
    void spawnGroundSegment(float startX);
    void spawnObject(float x);
    void spawnZombie(float x);
    void spawnSlime(float x);
    void spawnShard(float x);
    void updateZombies(float deltaTime, const glm::vec2& playerPos);
    void updateSlimes(float deltaTime, const glm::vec2& playerPos);
    void cleanupBehindCamera(float cameraX);
    float calculateTerrainHeight(float x) const;
    void spawnWallsForCastle(float startX, float endX);

    std::deque<GroundSegment> m_groundSegments;
    std::vector<WallSegment> m_wallSegments;
    std::vector<MovingPlatform> m_movingPlatforms;
    std::vector<SwitchPlate> m_switches;
    std::vector<Door> m_doors;
    std::vector<GameObject> m_objects;
    std::vector<SlimeEnemy> m_slimes;
    std::vector<ZombieEnemy> m_zombies;

    // Textures
    Texture* m_grassTexture;
    Texture* m_dirtTexture;
    Texture* m_castleGroundTexture;  // Castle stage walking surface
    Texture* m_castleBrickTexture;   // Castle stage foundation/walls below
    Texture* m_swordTexture;
    Texture* m_shieldTexture;
    Texture* m_potionTexture;
    Texture* m_zombieTexture;
    Texture* m_coinTexture;
    bool m_texturesLoaded;
    bool m_isCastleStage;  // Whether to use castle textures
    
    // Hole spawning for castle stage
    float m_lastHoleX;          // X position of last hole
    float m_holeSpawnChance;    // Chance to spawn a hole
    int m_currentHoleWidth;     // Width of current hole being generated (in tiles)

    // Tile size for textures
    float m_tileSize;

    float m_baseGroundY;              // Base Y position of ground
    float m_furthestGroundX;          // Furthest X where ground has been generated

    // Hill generation parameters
    float m_hillAmplitude;            // Maximum hill height variation
    float m_hillFrequency;            // How often hills occur

    float m_minObjectSpacing;         // Minimum distance between objects
    float m_maxObjectSpacing;         // Maximum distance between objects
    float m_lastObjectX;              // X position of last spawned object
    float m_startSpawningAfterX;      // Don't spawn objects until player has traveled this far
    
    // Wall spawning (castle)
    float m_lastWallX;               // X position of last spawned wall

    // Slime spawning (forest)
    float m_lastSlimeX;
    // Shards (3 per level, forest)
    bool m_shard1Spawned, m_shard2Spawned, m_shard3Spawned;

    // Zombie spawning
    float m_lastZombieX;              // X position of last spawned zombie
    float m_zombieSpawnChance;        // Chance to spawn zombie per spawn point
    float m_zombieSpeedMult;          // Multiplier for zombie speed
    float m_zombieHealthMult;         // Multiplier for zombie health

    std::mt19937 m_rng;
    std::uniform_real_distribution<float> m_spacingDist;
    std::uniform_int_distribution<int> m_typeDist;
};
