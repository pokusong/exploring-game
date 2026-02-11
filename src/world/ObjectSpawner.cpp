#include "world/ObjectSpawner.h"
#include <algorithm>
#include <cmath>
#include <iostream>

ObjectSpawner::ObjectSpawner()
    : m_grassTexture(nullptr)
    , m_dirtTexture(nullptr)
    , m_castleGroundTexture(nullptr)
    , m_castleBrickTexture(nullptr)
    , m_swordTexture(nullptr)
    , m_shieldTexture(nullptr)
    , m_potionTexture(nullptr)
    , m_zombieTexture(nullptr)
    , m_coinTexture(nullptr)
    , m_texturesLoaded(false)
    , m_isCastleStage(false)
    , m_lastHoleX(0.0f)
    , m_holeSpawnChance(0.15f)  // 15% chance per spawn check
    , m_currentHoleWidth(0)
    , m_tileSize(32.0f)               // Each tile is 32x32 pixels
    , m_baseGroundY(128.0f)           // Base height (4 tiles)
    , m_furthestGroundX(0.0f)
    , m_hillAmplitude(64.0f)          // Hills vary by 2 tiles max (64 pixels)
    , m_hillFrequency(0.003f)         // Very gentle, wide hills
    , m_minObjectSpacing(300.0f)      // Closer item spawning
    , m_maxObjectSpacing(500.0f)
    , m_lastObjectX(0.0f)
    , m_startSpawningAfterX(300.0f)   // Start spawning earlier
    , m_lastZombieX(0.0f)
    , m_lastWallX(0.0f)
    , m_lastSlimeX(0.0f)
    , m_zombieSpawnChance(0.4f)       // 40% chance per spawn point
    , m_zombieSpeedMult(1.0f)
    , m_zombieHealthMult(1.0f)
    , m_rng(std::random_device{}())
    , m_spacingDist(300.0f, 500.0f)
    , m_typeDist(0, 3)
{
}

void ObjectSpawner::setDifficulty(float zombieSpawnChance, float minSpacing, float maxSpacing, float zombieSpeedMult) {
    m_zombieSpawnChance = zombieSpawnChance;
    m_minObjectSpacing = minSpacing;
    m_maxObjectSpacing = maxSpacing;
    m_zombieSpeedMult = zombieSpeedMult;
    m_spacingDist = std::uniform_real_distribution<float>(minSpacing, maxSpacing);
    std::cout << "Difficulty updated: Zombie spawn chance=" << zombieSpawnChance 
              << ", Speed mult=" << zombieSpeedMult << std::endl;
}

bool ObjectSpawner::loadTextures() {
    TextureManager& tm = TextureManager::getInstance();
    
    m_grassTexture = tm.loadTexture("grass", "C:/Users/class/Desktop/exploring game/assets/textures/grassblock.png");
    m_dirtTexture = tm.loadTexture("dirt", "C:/Users/class/Desktop/exploring game/assets/textures/dirtblock.png");
    m_castleGroundTexture = tm.loadTexture("castle_ground", "C:/Users/class/Desktop/exploring game/assets/textures/castle_ground.png");
    m_castleBrickTexture = tm.loadTexture("castle_brick", "C:/Users/class/Desktop/exploring game/assets/textures/castle_brick.png");
    m_swordTexture = tm.loadTexture("sword", "C:/Users/class/Desktop/exploring game/assets/textures/sword.png");
    m_shieldTexture = tm.loadTexture("shield", "C:/Users/class/Desktop/exploring game/assets/textures/shield.png");
    m_potionTexture = tm.loadTexture("potion", "C:/Users/class/Desktop/exploring game/assets/textures/potion.png");
    m_zombieTexture = tm.loadTexture("zombie", "C:/Users/class/Desktop/exploring game/assets/textures/zombie.png");
    m_coinTexture = tm.loadTexture("coin", "C:/Users/class/Desktop/exploring game/assets/textures/coin.png");

    if (!m_grassTexture) {
        std::cerr << "Warning: Could not load grass texture, using fallback colors" << std::endl;
    }
    if (!m_dirtTexture) {
        std::cerr << "Warning: Could not load dirt texture, using fallback colors" << std::endl;
    }
    if (!m_castleGroundTexture) {
        std::cerr << "Warning: Could not load castle ground texture, using fallback colors" << std::endl;
    }
    if (!m_castleBrickTexture) {
        std::cerr << "Warning: Could not load castle brick texture, using fallback colors" << std::endl;
    }
    if (!m_swordTexture) {
        std::cerr << "Warning: Could not load sword texture, using fallback colors" << std::endl;
    }
    if (!m_shieldTexture) {
        std::cerr << "Warning: Could not load shield texture, using fallback colors" << std::endl;
    }
    if (!m_potionTexture) {
        std::cerr << "Warning: Could not load potion texture, using fallback colors" << std::endl;
    }
    if (!m_zombieTexture) {
        std::cerr << "Warning: Could not load zombie texture, using fallback colors" << std::endl;
    }
    if (!m_coinTexture) {
        std::cerr << "Warning: Could not load coin texture, using fallback colors" << std::endl;
    }

    m_texturesLoaded = (m_grassTexture != nullptr && m_dirtTexture != nullptr);
    return m_texturesLoaded;
}

void ObjectSpawner::init(float baseGroundY, float screenWidth, float screenHeight) {
    m_baseGroundY = baseGroundY;
    m_groundSegments.clear();
    m_objects.clear();
    m_slimes.clear();
    m_zombies.clear();
    m_furthestGroundX = -m_tileSize;
    m_lastObjectX = m_startSpawningAfterX;
    m_lastZombieX = m_startSpawningAfterX + 200.0f;
    m_lastSlimeX = m_startSpawningAfterX + 400.0f;
    m_shard1Spawned = m_shard2Spawned = m_shard3Spawned = false;

    // Load textures if not already loaded
    if (!m_texturesLoaded) {
        loadTextures();
    }

    // Pre-generate ground for initial view
    float generateUntil = screenWidth + m_tileSize * 10;
    generateTerrain(-m_tileSize, generateUntil);
    // deque does not need reserve - efficient front/back operations
}

float ObjectSpawner::calculateTerrainHeight(float x) const {
    // Castle stage has flat ground
    if (m_isCastleStage) {
        return m_baseGroundY;
    }
    
    // Forest stage: Use very slow, smooth waves for gentle rolling hills
    // Quantize X to create plateau-style terrain (multiple tiles at same height)
    float plateauWidth = m_tileSize * 4.0f;  // Hills change every 4 tiles minimum
    float quantizedX = std::floor(x / plateauWidth) * plateauWidth;
    
    float height = m_baseGroundY;
    
    // Single smooth sine wave for gentle hills
    height += std::sin(quantizedX * m_hillFrequency) * m_hillAmplitude;
    
    // Ensure minimum ground height
    height = std::max(height, m_tileSize * 3);
    
    // Snap to tile boundaries
    height = std::floor(height / m_tileSize) * m_tileSize;

    return height;
}

void ObjectSpawner::generateTerrain(float startX, float endX) {
    // Snap startX to tile grid
    float x = std::floor(std::max(startX, m_furthestGroundX) / m_tileSize) * m_tileSize;
    
    while (x < endX) {
        spawnGroundSegment(x);
        x += m_tileSize;
    }
    
    m_furthestGroundX = x;
}

void ObjectSpawner::spawnWallsForCastle(float startX, float endX) {
    const float wallSpacing = 950.0f;   // Fewer walls, more room to move
    const float wallWidth = 32.0f;
    const float wallHeight = 160.0f;    // Short enough to jump over / wall-jump, not full barriers
    float x = m_lastWallX > 0 ? m_lastWallX + wallSpacing : 20500.0f;
    if (x < 20500.0f) x = 20500.0f;
    while (x < endX) {
        WallSegment w;
        w.bounds = AABB(x, m_baseGroundY, wallWidth, wallHeight);
        w.leftFace = false;
        m_wallSegments.push_back(w);
        m_lastWallX = x;
        x += wallSpacing;
    }
}

void ObjectSpawner::update(float cameraX, float screenWidth, float deltaTime, const glm::vec2& playerPos) {
    // Generate terrain ahead of camera
    float generateUntil = cameraX + screenWidth + m_tileSize * 10;
    if (m_furthestGroundX < generateUntil) {
        generateTerrain(m_furthestGroundX, generateUntil);
    }

    // Spawn objects ahead of camera
    float spawnUntil = cameraX + screenWidth + 200.0f;
    while (m_lastObjectX < spawnUntil) {
        float spacing = m_spacingDist(m_rng);
        m_lastObjectX += spacing;
        if (m_lastObjectX > m_startSpawningAfterX) {
            spawnObject(m_lastObjectX);
        }
    }
    
    // Spawn zombies ahead of camera
    float zombieSpawnUntil = cameraX + screenWidth + 300.0f;
    while (m_lastZombieX < zombieSpawnUntil) {
        float spacing = m_spacingDist(m_rng) * 1.5f;  // Zombies slightly more spaced
        m_lastZombieX += spacing;
        if (m_lastZombieX > m_startSpawningAfterX + 200.0f) {
            // Random chance to spawn zombie
            std::uniform_real_distribution<float> chanceDist(0.0f, 1.0f);
            if (chanceDist(m_rng) < m_zombieSpawnChance) {
                spawnZombie(m_lastZombieX);
            }
        }
    }
    
    // Spawn shards (3 per level, forest only)
    if (!m_isCastleStage) {
        const float shardX1 = 4500.0f, shardX2 = 11500.0f, shardX3 = 18500.0f;
        if (!m_shard1Spawned && m_furthestGroundX > shardX1) { spawnShard(shardX1); m_shard1Spawned = true; }
        if (!m_shard2Spawned && m_furthestGroundX > shardX2) { spawnShard(shardX2); m_shard2Spawned = true; }
        if (!m_shard3Spawned && m_furthestGroundX > shardX3) { spawnShard(shardX3); m_shard3Spawned = true; }
    }

    // Spawn slimes (forest only, lower density)
    if (!m_isCastleStage) {
        float slimeSpawnUntil = cameraX + screenWidth + 400.0f;
        while (m_lastSlimeX < slimeSpawnUntil) {
            m_lastSlimeX += 600.0f + (m_spacingDist(m_rng) * 0.5f);
            if (m_lastSlimeX > m_startSpawningAfterX + 400.0f) {
                std::uniform_real_distribution<float> chanceDist(0.0f, 1.0f);
                if (chanceDist(m_rng) < 0.25f) {
                    spawnSlime(m_lastSlimeX);
                }
            }
        }
    }

    // Update moving platforms
    for (auto& plat : m_movingPlatforms) {
        plat.phase += deltaTime * plat.speed;
        float t = 0.5f + 0.5f * std::sin(plat.phase);
        if (plat.vertical) {
            plat.bounds.y = plat.startY + (plat.endY - plat.startY) * t;
        } else {
            plat.bounds.x = plat.startX + (plat.endX - plat.startX) * t;
        }
    }

    // Update zombie AI
    updateZombies(deltaTime, playerPos);
    updateSlimes(deltaTime, playerPos);

    // Cleanup behind camera every N frames to amortize cost and reduce hitches
    // Castle stage: cleanup more often to keep segment count lower and reduce lag
    static int s_cleanupFrameCount = 0;
    int cleanupInterval = m_isCastleStage ? 5 : 30;
    if (++s_cleanupFrameCount >= cleanupInterval) {
        s_cleanupFrameCount = 0;
        cleanupBehindCamera(cameraX);
    }
}

void ObjectSpawner::render(Renderer& renderer, float cameraX, float screenWidth) {
    // View bounds: only draw what's on screen (camera is center of view)
    const float margin = m_tileSize * 2.0f;
    const float viewLeft = cameraX - screenWidth * 0.5f - margin;
    const float viewRight = cameraX + screenWidth * 0.5f + margin;

    // Fallback colors if textures aren't loaded
    glm::vec3 grassColor(0.3f, 0.6f, 0.2f);
    glm::vec3 dirtColor(0.5f, 0.35f, 0.2f);
    glm::vec3 darkDirtColor(0.35f, 0.25f, 0.15f);
    glm::vec3 castleColor(0.4f, 0.35f, 0.4f);  // Gray stone color for castle

    // Render terrain tiles (binary search for visible range since segments are sorted by x)
    auto firstVisible = std::lower_bound(m_groundSegments.begin(), m_groundSegments.end(), viewLeft,
        [](const GroundSegment& s, float val) { return s.x + s.width < val; });
    for (auto it = firstVisible; it != m_groundSegments.end(); ++it) {
        const auto& segment = *it;
        if (segment.x > viewRight) break;
        if (!segment.active) continue;

        // Skip rendering holes (they're empty space)
        if (segment.isHole) continue;

        float x = segment.x;
        float surfaceY = segment.surfaceY;
        
        // Calculate how many tiles we need below the surface
        int groundTiles = static_cast<int>(surfaceY / m_tileSize);
        
        if (m_isCastleStage) {
            // Castle stage - walking surface on top, bricks below (reverted to 40px heights)
            float castleSurfaceHeight = 40.0f;
            float surfaceY_top = surfaceY - castleSurfaceHeight;
            float brickTileHeight = 40.0f;
            float currentY = 0.0f;
            while (currentY < surfaceY_top) {
                float drawHeight = std::min(brickTileHeight, surfaceY_top - currentY);
                if (m_castleBrickTexture) {
                    renderer.drawSprite(x, currentY, m_tileSize, drawHeight, m_castleBrickTexture);
                } else {
                    glm::vec3 brickFallback(0.3f, 0.25f, 0.3f);
                    renderer.drawRect(x, currentY, m_tileSize, drawHeight, brickFallback);
                }
                currentY += brickTileHeight;
            }
            if (m_castleGroundTexture) {
                renderer.drawSprite(x, surfaceY_top, m_tileSize, castleSurfaceHeight, m_castleGroundTexture);
            } else {
                renderer.drawRect(x, surfaceY_top, m_tileSize, castleSurfaceHeight, castleColor);
            }
        } else {
            // Forest stage - use grass and dirt textures
            // Draw dirt tiles from bottom to top
            for (int i = 0; i < groundTiles; i++) {
                float tileY = i * m_tileSize;
                
                if (m_texturesLoaded && m_dirtTexture) {
                    renderer.drawSprite(x, tileY, m_tileSize, m_tileSize, m_dirtTexture);
                } else {
                    // Fallback: alternate dirt colors for visual variety
                    glm::vec3 color = (i % 2 == 0) ? dirtColor : darkDirtColor;
                    renderer.drawRect(x, tileY, m_tileSize, m_tileSize, color);
                }
            }
            
            // Draw grass tile on top
            float grassY = surfaceY - m_tileSize;
            if (m_texturesLoaded && m_grassTexture) {
                renderer.drawSprite(x, grassY, m_tileSize, m_tileSize, m_grassTexture);
            } else {
                renderer.drawRect(x, grassY, m_tileSize, m_tileSize, grassColor);
            }
        }
    }

    for (const auto& plat : m_movingPlatforms) {
        if (plat.bounds.x + plat.bounds.width < viewLeft || plat.bounds.x > viewRight) continue;
        renderer.drawRect(plat.bounds.x, plat.bounds.y, plat.bounds.width, plat.bounds.height, glm::vec3(0.4f, 0.35f, 0.5f));
    }
    for (const auto& sw : m_switches) {
        if (sw.bounds.x + sw.bounds.width < viewLeft || sw.bounds.x > viewRight) continue;
        glm::vec3 c = sw.pressed ? glm::vec3(0.3f, 0.8f, 0.3f) : glm::vec3(0.6f, 0.5f, 0.2f);
        renderer.drawRect(sw.bounds.x, sw.bounds.y, sw.bounds.width, sw.bounds.height, c);
    }
    for (const auto& d : m_doors) {
        if (d.bounds.x + d.bounds.width < viewLeft || d.bounds.x > viewRight) continue;
        if (!d.open) {
            renderer.drawRect(d.bounds.x, d.bounds.y, d.bounds.width, d.bounds.height, glm::vec3(0.4f, 0.2f, 0.2f));
        }
    }
    glm::vec3 wallColor(0.35f, 0.32f, 0.35f);
    for (const auto& wall : m_wallSegments) {
        if (wall.bounds.x + wall.bounds.width < viewLeft || wall.bounds.x > viewRight) continue;
        if (m_castleBrickTexture) {
            renderer.drawSprite(wall.bounds.x, wall.bounds.y, wall.bounds.width, wall.bounds.height, m_castleBrickTexture);
        } else {
            renderer.drawRect(wall.bounds.x, wall.bounds.y, wall.bounds.width, wall.bounds.height, wallColor);
        }
    }

    // Render objects on top of terrain (only in view)
    for (const auto& obj : m_objects) {
        if (!obj.active) continue;
        if (obj.bounds.x + obj.bounds.width < viewLeft || obj.bounds.x > viewRight) continue;
        {
            // Use texture for sword if available
            if (obj.type == ObjectType::SWORD && m_swordTexture) {
                renderer.drawSprite(obj.bounds.x, obj.bounds.y,
                                   obj.bounds.width, obj.bounds.height,
                                   m_swordTexture);
            } else if (obj.type == ObjectType::SHIELD && m_shieldTexture) {
                renderer.drawSprite(obj.bounds.x, obj.bounds.y,
                                   obj.bounds.width, obj.bounds.height,
                                   m_shieldTexture);
            } else if ((obj.type == ObjectType::POTION || obj.type == ObjectType::POTION_GREEN || obj.type == ObjectType::POTION_RED || obj.type == ObjectType::POTION_BLUE) && m_potionTexture) {
                renderer.drawSprite(obj.bounds.x, obj.bounds.y,
                                   obj.bounds.width, obj.bounds.height,
                                   m_potionTexture, obj.color);
            } else if (obj.type == ObjectType::SHARD) {
                renderer.drawRect(obj.bounds.x, obj.bounds.y, obj.bounds.width, obj.bounds.height, obj.color);
            } else if (obj.type == ObjectType::COIN && m_coinTexture) {
                renderer.drawSprite(obj.bounds.x, obj.bounds.y,
                                   obj.bounds.width, obj.bounds.height,
                                   m_coinTexture);
            } else {
                // Fallback to colored rectangle if texture not available
                renderer.drawRect(obj.bounds.x, obj.bounds.y,
                                obj.bounds.width, obj.bounds.height,
                                obj.color);
            }
        }
    }
    
    // Render slimes (only in view)
    for (const auto& slime : m_slimes) {
        if (!slime.active) continue;
        if (slime.bounds.x + slime.bounds.width < viewLeft || slime.bounds.x > viewRight) continue;
        renderer.drawRect(slime.bounds.x, slime.bounds.y,
                         slime.bounds.width, slime.bounds.height,
                         slime.color);
    }

    // Render zombies (only in view)
    for (const auto& zombie : m_zombies) {
        if (!zombie.active) continue;
        if (zombie.bounds.x + zombie.bounds.width < viewLeft || zombie.bounds.x > viewRight) continue;

        // Draw zombie body with texture or fallback
        if (m_zombieTexture && m_zombieTexture->isValid()) {
            renderer.drawSprite(zombie.bounds.x, zombie.bounds.y,
                               zombie.bounds.width, zombie.bounds.height,
                               m_zombieTexture);
        } else {
            renderer.drawRect(zombie.bounds.x, zombie.bounds.y,
                             zombie.bounds.width, zombie.bounds.height,
                             zombie.color);
        }
    }
}

void ObjectSpawner::spawnGroundSegment(float startX) {
    GroundSegment segment;
    
    // Calculate height at this position
    float surfaceHeight = calculateTerrainHeight(startX);
    
    segment.x = startX;
    segment.surfaceY = surfaceHeight;
    segment.width = m_tileSize;
    segment.active = true;
    segment.isHole = false;
    
    // Castle stage: potentially spawn holes and one-way platforms
    if (m_isCastleStage && startX > 20500.0f) {
        if (m_currentHoleWidth > 0) {
            segment.isHole = true;
            m_currentHoleWidth--;
        } else if (startX - m_lastHoleX > 200.0f) {
            std::uniform_real_distribution<float> chanceDist(0.0f, 1.0f);
            if (chanceDist(m_rng) < m_holeSpawnChance) {
                std::uniform_int_distribution<int> widthDist(2, 4);
                m_currentHoleWidth = widthDist(m_rng) - 1;
                segment.isHole = true;
                m_lastHoleX = startX;
            } else if (static_cast<int>(startX / m_tileSize) % 12 == 0) {
                segment.oneWay = true;
            }
        }
    }

    m_groundSegments.push_back(segment);
}

void ObjectSpawner::spawnObject(float x) {
    GameObject obj;
    
    // Snap to tile grid and get ground height
    float snappedX = std::floor(x / m_tileSize) * m_tileSize;
    float groundHeight = getGroundHeightAt(snappedX);
    
    // Random object type - weighted towards useful items
    int typeRoll = m_typeDist(m_rng);
    switch (typeRoll) {
        case 0:
            obj.type = ObjectType::SWORD;
            obj.color = glm::vec3(0.9f, 0.2f, 0.2f);  // Bright red
            obj.bounds = AABB(snappedX, groundHeight, 25.0f, 45.0f);
            break;
        case 1:
            obj.type = ObjectType::SHIELD;
            obj.color = glm::vec3(0.2f, 0.4f, 0.9f);  // Bright blue
            obj.bounds = AABB(snappedX, groundHeight, 35.0f, 40.0f);
            break;
        case 2: {
            int potionRoll = std::uniform_int_distribution<int>(0, 2)(m_rng);
            if (potionRoll == 0) {
                obj.type = ObjectType::POTION_GREEN;
                obj.color = glm::vec3(0.2f, 0.9f, 0.3f);
            } else if (potionRoll == 1) {
                obj.type = ObjectType::POTION_RED;
                obj.color = glm::vec3(0.9f, 0.2f, 0.2f);
            } else {
                obj.type = ObjectType::POTION_BLUE;
                obj.color = glm::vec3(0.2f, 0.5f, 0.9f);
            }
            obj.bounds = AABB(snappedX, groundHeight, 22.0f, 32.0f);
            break;
        }
        default:
            obj.type = ObjectType::COIN;
            obj.color = glm::vec3(1.0f, 0.85f, 0.0f);  // Gold
            obj.bounds = AABB(snappedX, groundHeight, 20.0f, 20.0f);
            break;
    }

    obj.active = true;
    m_objects.push_back(obj);
}

void ObjectSpawner::spawnZombie(float x) {
    ZombieEnemy zombie;
    
    float snappedX = std::floor(x / m_tileSize) * m_tileSize;
    float groundHeight = getGroundHeightAt(snappedX);
    
    zombie.bounds.x = snappedX;
    zombie.bounds.y = groundHeight;
    zombie.active = true;
    
    // Apply health multiplier for difficulty
    zombie.maxHealth = 75.0f * m_zombieHealthMult;  // Takes 3+ sword hits to kill
    zombie.health = zombie.maxHealth;
    zombie.attackCooldown = 0.0f;
    
    // Vary zombie appearance slightly (redder in castle stage when health mult > 1)
    std::uniform_real_distribution<float> colorVar(0.9f, 1.1f);
    if (m_zombieHealthMult > 1.0f) {
        // Castle zombies are more red/demonic
        zombie.color = glm::vec3(0.6f * colorVar(m_rng), 0.3f * colorVar(m_rng), 0.3f * colorVar(m_rng));
    } else {
        zombie.color = glm::vec3(0.4f * colorVar(m_rng), 0.55f * colorVar(m_rng), 0.3f * colorVar(m_rng));
    }
    
    // Vary speed slightly and apply speed multiplier
    std::uniform_real_distribution<float> speedVar(0.8f, 1.2f);
    zombie.speed = 80.0f * speedVar(m_rng) * m_zombieSpeedMult;
    
    m_zombies.push_back(zombie);
}

void ObjectSpawner::spawnShard(float x) {
    GameObject obj;
    float snappedX = std::floor(x / m_tileSize) * m_tileSize;
    float groundHeight = getGroundHeightAt(snappedX);
    obj.type = ObjectType::SHARD;
    obj.color = glm::vec3(0.6f, 0.4f, 1.0f);
    obj.bounds = AABB(snappedX, groundHeight, 24.0f, 24.0f);
    obj.active = true;
    m_objects.push_back(obj);
}

void ObjectSpawner::spawnSlime(float x) {
    SlimeEnemy slime;
    float snappedX = std::floor(x / m_tileSize) * m_tileSize;
    float groundHeight = getGroundHeightAt(snappedX);
    slime.bounds.x = snappedX;
    slime.bounds.y = groundHeight;
    slime.bounds.width = 32.0f;
    slime.bounds.height = 28.0f;
    slime.patrolLeft = snappedX - 80.0f;
    slime.patrolRight = snappedX + 80.0f;
    slime.health = slime.maxHealth = 20.0f;
    slime.speed = 45.0f;
    slime.active = true;
    slime.bumpCooldown = 0.0f;
    slime.hitCooldown = 0.0f;
    m_slimes.push_back(slime);
}

void ObjectSpawner::updateSlimes(float deltaTime, const glm::vec2& playerPos) {
    for (auto& slime : m_slimes) {
        if (!slime.active) continue;
        if (slime.bumpCooldown > 0.0f) slime.bumpCooldown -= deltaTime;
        if (slime.hitCooldown > 0.0f) slime.hitCooldown -= deltaTime;

        float groundHeight = getGroundHeightAt(slime.bounds.x + slime.bounds.width / 2.0f);
        slime.bounds.y = groundHeight;

        float dir = (slime.bounds.x < slime.patrolLeft) ? 1.0f : (slime.bounds.x > slime.patrolRight) ? -1.0f : 0.0f;
        if (dir == 0.0f) {
            float distToPlayer = playerPos.x - (slime.bounds.x + slime.bounds.width / 2.0f);
            if (std::abs(distToPlayer) < 150.0f) dir = (distToPlayer > 0) ? 1.0f : -1.0f;
        }
        if (dir != 0.0f) {
            slime.bounds.x += dir * slime.speed * deltaTime;
            slime.bounds.x = std::max(slime.patrolLeft, std::min(slime.patrolRight, slime.bounds.x));
        }
    }
}

void ObjectSpawner::damageSlime(size_t index, float damage) {
    if (index < m_slimes.size() && m_slimes[index].active) {
        m_slimes[index].health -= damage;
        m_slimes[index].hitCooldown = 0.3f;
        if (m_slimes[index].health <= 0.0f) {
            m_slimes[index].active = false;
        }
    }
}

void ObjectSpawner::updateZombies(float deltaTime, const glm::vec2& playerPos) {
    for (auto& zombie : m_zombies) {
        if (!zombie.active) continue;
        
        // Check if zombie is over a hole - if so, they fall and die!
        if (m_isCastleStage && isOverHole(zombie.bounds.x + zombie.bounds.width / 2.0f)) {
            zombie.active = false;
            continue;
        }
        
        // Move towards player if within range
        float distToPlayer = playerPos.x - zombie.bounds.x;
        float absDistance = std::abs(distToPlayer);
        
        // Only chase if within 400 pixels
        if (absDistance < 400.0f && absDistance > 5.0f) {
            float direction = (distToPlayer > 0) ? 1.0f : -1.0f;
            
            // Check if moving would put zombie over a hole - don't move if so
            float nextX = zombie.bounds.x + direction * zombie.speed * deltaTime;
            float checkX = nextX + (direction > 0 ? zombie.bounds.width : 0);
            
            if (m_isCastleStage && isOverHole(checkX)) {
                // Hole ahead - zombie stops at the edge
                // Don't move
            } else {
                zombie.bounds.x = nextX;
                zombie.facingRight = (direction > 0);
            }
        }
        
        // Keep zombie on ground
        float groundHeight = getGroundHeightAt(zombie.bounds.x + zombie.bounds.width / 2.0f);
        if (groundHeight > -500.0f) {  // Valid ground (not a hole)
            zombie.bounds.y = groundHeight;
        }
        
        // Update attack cooldown
        if (zombie.attackCooldown > 0.0f) {
            zombie.attackCooldown -= deltaTime;
        }
    }
}

void ObjectSpawner::damageZombie(size_t index, float damage) {
    if (index < m_zombies.size() && m_zombies[index].active) {
        m_zombies[index].health -= damage;
        if (m_zombies[index].health <= 0.0f) {
            m_zombies[index].active = false;
        }
    }
}

void ObjectSpawner::removeZombie(size_t index) {
    if (index < m_zombies.size()) {
        m_zombies[index].active = false;
    }
}

void ObjectSpawner::cleanupBehindCamera(float cameraX) {
    // Wider margin so terrain disappears well left of visible area; castle uses larger margin to reduce lag
    const float cleanupMargin = m_isCastleStage ? 3500.0f : 2200.0f;
    float cleanupX = std::floor((cameraX - cleanupMargin) / m_tileSize) * m_tileSize;

    // Cleanup ground segments (deque: pop from front for O(1) per element)
    while (!m_groundSegments.empty() && (m_groundSegments.front().x + m_groundSegments.front().width) < cleanupX) {
        m_groundSegments.pop_front();
    }

    // Cleanup objects (keep them longer too)
    m_objects.erase(
        std::remove_if(m_objects.begin(), m_objects.end(),
            [cleanupX](const GameObject& o) {
                return !o.active || o.bounds.right() < cleanupX;
            }),
        m_objects.end()
    );
    
    // Cleanup zombies (keep them longer too)
    m_zombies.erase(
        std::remove_if(m_zombies.begin(), m_zombies.end(),
            [cleanupX](const ZombieEnemy& z) {
                return !z.active || z.bounds.right() < cleanupX;
            }),
        m_zombies.end()
    );

    // Cleanup wall segments
    m_wallSegments.erase(
        std::remove_if(m_wallSegments.begin(), m_wallSegments.end(),
            [cleanupX](const WallSegment& w) {
                return w.bounds.right() < cleanupX;
            }),
        m_wallSegments.end()
    );

    // Cleanup slimes
    m_slimes.erase(
        std::remove_if(m_slimes.begin(), m_slimes.end(),
            [cleanupX](const SlimeEnemy& s) {
                return !s.active || s.bounds.right() < cleanupX;
            }),
        m_slimes.end()
    );
}

void ObjectSpawner::removeObject(size_t index) {
    if (index < m_objects.size()) {
        m_objects[index].active = false;
    }
}

ObjectType ObjectSpawner::getObjectType(size_t index) const {
    if (index < m_objects.size()) {
        return m_objects[index].type;
    }
    return ObjectType::COIN;
}

float ObjectSpawner::getGroundHeightAt(float x) const {
    GroundInfo info = getGroundInfoAt(x);
    return info.surfaceY;
}

ObjectSpawner::GroundInfo ObjectSpawner::getGroundInfoAt(float x) const {
    GroundInfo info;
    info.surfaceY = calculateTerrainHeight(x);
    info.isHole = false;
    info.oneWay = false;
    // Segments are ordered by x; binary search for segment containing x
    auto it = std::lower_bound(m_groundSegments.begin(), m_groundSegments.end(), x,
        [](const GroundSegment& s, float pos) { return s.x + s.width <= pos; });
    if (it != m_groundSegments.end() && x >= it->x && x < it->x + it->width) {
        if (it->isHole) {
            info.surfaceY = -1000.0f;
            info.isHole = true;
        } else {
            info.surfaceY = it->surfaceY;
            info.oneWay = it->oneWay;
        }
    }
    return info;
}

bool ObjectSpawner::isOverHole(float x) const {
    auto it = std::lower_bound(m_groundSegments.begin(), m_groundSegments.end(), x,
        [](const GroundSegment& s, float pos) { return s.x + s.width <= pos; });
    if (it != m_groundSegments.end() && x >= it->x && x < it->x + it->width) {
        return it->isHole;
    }
    return false;
}

void ObjectSpawner::setCastleStage(bool isCastle) {
    m_isCastleStage = isCastle;
    
    m_lastHoleX = 0.0f;
    m_currentHoleWidth = 0;
    if (!isCastle) {
        m_wallSegments.clear();
        m_lastWallX = 0.0f;
        m_slimes.clear();
        m_lastSlimeX = 0.0f;
        m_shard1Spawned = m_shard2Spawned = m_shard3Spawned = false;
    }
    
    if (isCastle) {
        m_wallSegments.clear();
        m_lastWallX = 0.0f;
        flattenExistingTerrain();
        m_movingPlatforms.clear();
        m_switches.clear();
        m_doors.clear();
        std::cout << "Castle stage activated - watch out for holes!" << std::endl;
    } else {
        m_movingPlatforms.clear();
        m_switches.clear();
        m_doors.clear();
    }
}

void ObjectSpawner::flattenExistingTerrain() {
    // Flatten all existing ground segments to base ground level
    for (auto& segment : m_groundSegments) {
        segment.surfaceY = m_baseGroundY;
        segment.isHole = false;  // Clear any holes from transition
    }
    std::cout << "Terrain flattened for castle stage" << std::endl;
}
