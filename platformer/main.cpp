#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "CameraComponent.h"
#include "CameraFollowerComponent.h"
#include "CameraShakeComponent.h"
#include "CameraSystem.h"
#include "CollisionComponent.h"
#include "CollisionLateSystem.h"
#include "CollisionSystem.h"
#include "CollectibleComponent.h"
#include "DebugDrawSystem.h"
#include "DoorComponent.h"
#include "DoorSystem.h"
#include "ECSEngine.h"
#include "EnemyCollisionSystem.h"
#include "EnemySystem.h"
#include "EventSystem.h"
#include "GravityComponent.h"
#include "GravitySystem.h"
#include "InputComponent.h"
#include "InputSystem.h"
#include "LocationComponent.h"
#include "MedalDisplaySystem.h"
#include "MenuSystem.h"
#include "MovementComponent.h"
#include "MovementSystem.h"
#include "ParticleSystem.h"
#include "PlayerAnimationComponent.h"
#include "PlayerAnimationSystem.h"
#include "RespawnComponent.h"
#include "Scene.h"
#include "ScoreComponent.h"
#include "Scenes.h"
#include "ScoreSystem.h"
#include "SpawnComponent.h"
#include "SpawnSystem.h"
#include "SpriteComponent.h"
#include "SpriteSystem.h"
#include "TextSystem.h"
#include "TotalDisplaySystem.h"

std::string gResourcePath = "../assets/";

// every sound the game plays
void LoadSounds(Engine& engine) {
    engine.GetSoundManager().RegisterSound(gResourcePath + "footstep_grass_003.ogg", "land");
    engine.GetSoundManager().RegisterSound(gResourcePath + "sfx_gem.ogg", "star");
    engine.GetSoundManager().RegisterSound(gResourcePath + "sfx_jump.ogg", "jump");
    engine.GetSoundManager().RegisterSound(gResourcePath + "footstep_snow_001.ogg", "wallSlide");
    engine.GetSoundManager().RegisterSound(gResourcePath + "error_008.ogg", "spike");
    engine.GetSoundManager().RegisterSound(gResourcePath + "sfx_jump-high.ogg", "stomp");
}

// place an entity with a sprite
void AddWorldLocationAndSprite(Scene& scene, ECSEngine::EntityID entity, float x, float y,
                               ECSEngine::SpriteID spriteID, float width, float height,
                               int layer) {
    ECSEngine::EntityManager<COMPONENTS>& entities = scene.GetEntityManager();

    // top-left corner in the world
    ECSEngine::LocationComponent location;
    location.loc.x = x;
    location.loc.y = y;
    entities.AddComponent(entity, location);

    // sprite drawn in world space
    ECSEngine::SpriteComponent sprite;
    sprite.textureID = spriteID;
    sprite.bounds.width = width;
    sprite.bounds.height = height;
    sprite.worldSpace = true;
    sprite.layer = layer;
    entities.AddComponent(entity, sprite);
}

// make an entity solid
void AddSolidObstacleCollision(Scene& scene, ECSEngine::EntityID entity,
                               const ECSEngine::Rect& box) {
    ECSEngine::CollisionComponent collision;
    collision.staticEntity = 1;
    collision.collisionBox = box;
    scene.GetEntityManager().AddComponent(entity, collision);
}

// AI-assisted gameplay particle and scene wiring for issues #10/#14/#17/#18; see ABOUT.TXT.
ECSEngine::ParticleSprites MakeParticleSprites(EngineView& engine) {
    ECSEngine::ParticleSprites sprites;
    ECSEngine::SpriteManager& spriteManager = engine.GetSpriteManager();
    const std::string sheet = gResourcePath + "spritesheet-tiles-default.png";

    // white snow pile in the sheet
    const ECSEngine::SpriteID dustID = spriteManager.RegisterTexture(
        sheet, ECSEngine::Rect{ECSEngine::Point2D(1105, 434), 64, 20});
    sprites.dust.textureID = dustID;
    sprites.dust.bounds = ECSEngine::Rect{ECSEngine::Point2D(-12.0f, -8.0f), 24.0f, 8.0f};
    sprites.dust.worldSpace = true;
    sprites.dust.layer = 2;

    // smaller snow puffs for dash and stomp
    sprites.spark.textureID = dustID;
    sprites.spark.bounds = ECSEngine::Rect{ECSEngine::Point2D(-9.0f, -3.0f), 18.0f, 6.0f};
    sprites.spark.worldSpace = true;
    sprites.spark.layer = 2;

    sprites.starBurst = sprites.spark;
    sprites.starBurst.textureID = spriteManager.RegisterTexture(
        sheet, ECSEngine::Rect{ECSEngine::Point2D(195, 455), 64, 64});
    sprites.starBurst.bounds =
        ECSEngine::Rect{ECSEngine::Point2D(-10.0f, -10.0f), 20.0f, 20.0f};
    sprites.configured = true;
    return sprites;
}

ECSEngine::EnemySpriteSet RegisterEnemySprites(EngineView& engine) {
    const std::string sheet = gResourcePath + "spritesheet-enemies-default.png";
    ECSEngine::SpriteManager& sprites = engine.GetSpriteManager();
    ECSEngine::EnemySpriteSet enemySprites;
    enemySprites.walkFrames = {
        sprites.RegisterTexture(sheet, ECSEngine::Rect{ECSEngine::Point2D(195, 325), 64, 64}),
        sprites.RegisterTexture(sheet, ECSEngine::Rect{ECSEngine::Point2D(260, 325), 64, 64})};
    enemySprites.squashedFrame =
        sprites.RegisterTexture(sheet, ECSEngine::Rect{ECSEngine::Point2D(130, 325), 64, 64});
    return enemySprites;
}

// make an entity spawn stars
void AddStarSpawn(EngineView& engine, Scene& scene, ECSEngine::EntityID entity,
                  const std::string& resourcePath) {
    // star sprite in the sheet
    ECSEngine::Rect starSource{ECSEngine::Point2D(195, 455), 64, 64};

    ECSEngine::SpawnComponent spawn;
    spawn.entityID = entity;
    spawn.spawnType = "star";
    spawn.spawnShader = scene.GetShaderManager().GetShader("pulsingStars");
    spawn.spawnLayer = 2;
    spawn.spawnTextureID = engine.GetSpriteManager().RegisterTexture(
        resourcePath + "spritesheet-tiles-default.png", starSource);

    // spawn timing in frames
    spawn.timeToNextSpawn = 60;
    spawn.timeBetweenSpawns = 60;
    spawn.totalSpawns = 20;
    scene.GetEntityManager().AddComponent(entity, spawn);
}

void AddCollectableStar(EngineView& engine, Scene& scene, float x, float y,
                        const std::string& resourcePath);
void AddDoor(EngineView& engine, Scene& scene, float x, float y,
             const std::string& resourcePath);

void AddEnemy(Scene& scene, float x, float y, float width, float height,
              ECSEngine::Rect collisionBox, const ECSEngine::EnemySpriteSet& enemySprites) {
    ECSEngine::EntityManager<COMPONENTS>& entities = scene.GetEntityManager();
    const ECSEngine::EntityID enemy = entities.CreateEntity("enemy");
    AddWorldLocationAndSprite(scene, enemy, x, y, enemySprites.walkFrames.front(),
                              width, height, 2);

    ECSEngine::SpriteComponent& sprite =
        entities.GetComponent<ECSEngine::SpriteComponent>(enemy);
    sprite.animationFrames = enemySprites.walkFrames;
    sprite.ticksPerFrame = 10;

    ECSEngine::CollisionComponent collision;
    collision.collisionBox = collisionBox;
    collision.previousCollisionBox = collisionBox;
    collision.previousCollisionBox.topLeft.x += x;
    collision.previousCollisionBox.topLeft.y += y;
    entities.AddComponent(enemy, collision);

    entities.AddComponent(enemy, ECSEngine::MovementComponent{});
    entities.AddComponent(enemy, ECSEngine::GravityComponent(ECSEngine::Point2D(0.0f, 0.7f)));
    entities.AddComponent(enemy, ECSEngine::EnemyComponent{});
}

// build entities from a map file
float LoadMap(EngineView& engine, Scene& scene, const std::string& resourcePath,
              const std::string& mapFile, int layer,
              const ECSEngine::EnemySpriteSet* enemySprites) {
    ECSEngine::SpriteManager& spriteManager = engine.GetSpriteManager();
    ECSEngine::EntityManager<COMPONENTS>& entities = scene.GetEntityManager();

    // open the map file
    std::ifstream file(resourcePath + mapFile);
    if (!file) {
        std::cerr << "Could not open map: " << resourcePath + mapFile << "\n";
        return 0.0f;
    }

    // read the dictionary type
    std::string word;
    int dictionaryType = 0;
    file >> word >> dictionaryType;

    // read sprites until "map"
    std::unordered_map<char, ECSEngine::SpriteID> spriteIDs;
    std::unordered_map<char, ECSEngine::Rect> boundingBoxes;
    while (file >> word && word != "map") {
        char symbol = word[0];

        // sheet name and sprite rectangle
        std::string texturePath;
        ECSEngine::Rect source{};
        file >> texturePath;
        file >> source.topLeft.x;
        file >> source.topLeft.y;
        file >> source.width;
        file >> source.height;

        // remember the sprite for this character
        spriteIDs[symbol] = spriteManager.RegisterTexture(resourcePath + texturePath, source);

        // type 2 adds a bounding box
        if (dictionaryType == 2) {
            ECSEngine::Rect box{};
            file >> box.topLeft.x;
            file >> box.topLeft.y;
            file >> box.width;
            file >> box.height;
            boundingBoxes[symbol] = box;
        }
    }

    // read origin, tile and size
    float originX = 0;
    float originY = 0;
    float tileWidth = 0;
    float tileHeight = 0;
    int gridWidth = 0;
    int gridHeight = 0;
    file >> word >> originX >> originY;
    file >> word >> tileWidth >> tileHeight;
    file >> word >> gridWidth >> gridHeight;

    // stop if the header failed
    if (!file) {
        std::cerr << "Could not read map header: " << resourcePath + mapFile << "\n";
        return 0.0f;
    }

    // one entity per tile
    for (int row = 0; row < gridHeight; row++) {
        // one row of characters
        std::string line;
        file >> line;

        for (int column = 0; column < gridWidth; column++) {
            char symbol = line[column];

            // skip characters without sprites
            if (spriteIDs.count(symbol) == 0 && symbol != 'E') {
                continue;
            }

            const float x = originX + column * tileWidth;
            const float y = originY + row * tileHeight;
            if (symbol == '*') {
                AddCollectableStar(engine, scene, x, y, resourcePath);
                continue;
            }
            if (symbol == 'D') {
                AddDoor(engine, scene, x, y, resourcePath);
                continue;
            }
            if (symbol == 'E') {
                if (enemySprites == nullptr || enemySprites->walkFrames.empty()) {
                    std::cerr << "Cannot place enemy from map without enemy sprites: "
                              << resourcePath + mapFile << "\n";
                    continue;
                }
                ECSEngine::Rect collisionBox{ECSEngine::Point2D(8.0f, 16.0f),
                                             tileWidth - 16.0f, tileHeight - 16.0f};
                if (boundingBoxes.count(symbol) != 0) {
                    collisionBox = boundingBoxes[symbol];
                }
                AddEnemy(scene, x, y, tileWidth, tileHeight, collisionBox, *enemySprites);
                continue;
            }

            // place the tile in the world
            ECSEngine::EntityID tile = entities.CreateEntity("tile");
            AddWorldLocationAndSprite(scene, tile, x, y, spriteIDs[symbol], tileWidth,
                                      tileHeight, layer);

            // dictionary 2 tiles are solid
            if (dictionaryType == 2) {
                AddSolidObstacleCollision(scene, tile, boundingBoxes[symbol]);
            }

            // spikes hurt the player
            if (dictionaryType == 2 && symbol == 'x') {
                entities.GetComponent<ECSEngine::CollisionComponent>(tile).doesDamage = 1;
            }

            // spawners create stars
            if (symbol == 'S') {
                AddStarSpawn(engine, scene, tile, resourcePath);
            }
        }
    }

    return static_cast<float>(gridWidth) * tileWidth;
}

// player with all its components
ECSEngine::EntityID SetupPlayer(EngineView& engine, Scene& scene) {
    ECSEngine::EntityManager<COMPONENTS>& entities = scene.GetEntityManager();
    ECSEngine::EntityID player = entities.CreateEntity("player");

    // yellow character in the sheet
    ECSEngine::SpriteID playerSprite = engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "spritesheet-characters-default.png",
        ECSEngine::Rect{ECSEngine::Point2D(774, 645), 128, 128});
    AddWorldLocationAndSprite(scene, player, 13 * 64, 14 * 64, playerSprite, 64, 64, 2);

    // box around the body only
    ECSEngine::CollisionComponent playerCollision;
    playerCollision.collisionBox = ECSEngine::Rect{ECSEngine::Point2D(14, 15), 36, 48};
    entities.AddComponent(player, playerCollision);

    ECSEngine::MovementComponent playerMovement;
    entities.AddComponent(player, playerMovement);

    ECSEngine::InputComponent playerInput(player);
    entities.AddComponent(player, playerInput);
    entities.AddComponent(player, ECSEngine::PlayerAnimationComponent{});

    ECSEngine::GravityComponent playerGravity(ECSEngine::Point2D(0.0f, 0.7f));
    entities.AddComponent(player, playerGravity);

    // respawn where the player starts
    ECSEngine::RespawnComponent playerRespawn;
    playerRespawn.loc = entities.GetComponent<ECSEngine::LocationComponent>(player).loc;
    entities.AddComponent(player, playerRespawn);

    return player;
}

// place a star that stays still
void AddCollectableStar(EngineView& engine, Scene& scene, float x, float y,
                        const std::string& resourcePath) {
    ECSEngine::EntityManager<COMPONENTS>& entities = scene.GetEntityManager();
    ECSEngine::EntityID star = entities.CreateEntity("star");

    // star sprite in the sheet
    ECSEngine::Rect starSource{ECSEngine::Point2D(195, 455), 64, 64};
    ECSEngine::SpriteID starSprite = engine.GetSpriteManager().RegisterTexture(
        resourcePath + "spritesheet-tiles-default.png", starSource);
    AddWorldLocationAndSprite(scene, star, x, y, starSprite, 64, 64, 2);

    // collectable but not moving
    ECSEngine::CollisionComponent starCollision;
    starCollision.collisionBox = ECSEngine::Rect{ECSEngine::Point2D(0, 0), 64, 64};
    entities.AddComponent(star, starCollision);

    entities.AddComponent(star, ECSEngine::CollectibleComponent{});
    entities.GetComponent<ECSEngine::SpriteComponent>(star).shader =
        scene.GetShaderManager().GetShader("pulsingStars");
}

// load the 0 to 9 sprites
void RegisterDigitSprites(EngineView& engine, ECSEngine::SpriteID digitSprites[10]) {
    for (int digit = 0; digit < 10; digit++) {
        // digits 0 to 4 on one row
        int digitX = 845 + digit * 65;
        int digitY = 195;

        // digits 5 to 9 on next row
        if (digit >= 5) {
            digitX = (digit - 5) * 65;
            digitY = 260;
        }

        ECSEngine::Rect digitSpriteRect{ECSEngine::Point2D(digitX, digitY), 64, 64};
        digitSprites[digit] = engine.GetSpriteManager().RegisterTexture(
            gResourcePath + "spritesheet-tiles-default.png", digitSpriteRect);
    }
}

void AddDoor(EngineView& engine, Scene& scene, float x, float y,
             const std::string& resourcePath) {
    ECSEngine::EntityManager<COMPONENTS>& entities = scene.GetEntityManager();
    ECSEngine::SpriteManager& spriteManager = engine.GetSpriteManager();
    const std::string sheet = resourcePath + "spritesheet-tiles-default.png";

    const ECSEngine::SpriteID topSprite = spriteManager.RegisterTexture(
        sheet, ECSEngine::Rect{ECSEngine::Point2D(520, 130), 64, 64});
    const ECSEngine::SpriteID bottomSprite = spriteManager.RegisterTexture(
        sheet, ECSEngine::Rect{ECSEngine::Point2D(455, 130), 64, 64});
    const ECSEngine::EntityID doorTop = entities.CreateEntity("doorTop");
    AddWorldLocationAndSprite(scene, doorTop, x, y - 64.0f, topSprite, 64, 64, 2);

    const ECSEngine::EntityID door = entities.CreateEntity("door");
    AddWorldLocationAndSprite(scene, door, x, y, bottomSprite, 64, 64, 2);

    const ECSEngine::SpriteID lockSprite = spriteManager.RegisterTexture(
        sheet, ECSEngine::Rect{ECSEngine::Point2D(325, 390), 64, 64});
    const ECSEngine::EntityID lock = entities.CreateEntity("doorLock");
    AddWorldLocationAndSprite(scene, lock, x, y - 128.0f, lockSprite, 64, 64, 2);

    ECSEngine::DoorComponent doorComponent;
    RegisterDigitSprites(engine, doorComponent.digitSprites);
    const ECSEngine::EntityID tens = entities.CreateEntity("doorTens");
    AddWorldLocationAndSprite(scene, tens, x - 7.0f, y - 184.0f,
                              doorComponent.digitSprites[0], 48, 48, 2);
    const ECSEngine::EntityID ones = entities.CreateEntity("doorOnes");
    AddWorldLocationAndSprite(scene, ones, x + 23.0f, y - 184.0f,
                              doorComponent.digitSprites[0], 48, 48, 2);

    doorComponent.isOpen = false;
    doorComponent.topEntity = doorTop;
    doorComponent.lockEntity = lock;
    doorComponent.tensEntity = tens;
    doorComponent.onesEntity = ones;
    entities.AddComponent(door, doorComponent);
}

// one digit fixed on screen
ECSEngine::EntityID CreateDigitDisplay(Scene& scene, float x, float y,
                                       ECSEngine::SpriteID startingDigitSprite) {
    ECSEngine::EntityManager<COMPONENTS>& entities = scene.GetEntityManager();
    ECSEngine::EntityID digitDisplayID = entities.CreateEntity("digit");

    ECSEngine::LocationComponent digitLocation;
    digitLocation.loc.x = x;
    digitLocation.loc.y = y;
    entities.AddComponent(digitDisplayID, digitLocation);

    // screen space ignores the camera
    ECSEngine::SpriteComponent digitDisplaySprite;
    digitDisplaySprite.textureID = startingDigitSprite;
    digitDisplaySprite.bounds.width = 72;
    digitDisplaySprite.bounds.height = 72;
    digitDisplaySprite.worldSpace = false;
    digitDisplaySprite.layer = 100;
    entities.AddComponent(digitDisplayID, digitDisplaySprite);

    return digitDisplayID;
}

// score entity and its digits
void CreateScoreDisplay(EngineView& engine, Scene& scene) {
    ECSEngine::EntityManager<COMPONENTS>& entities = scene.GetEntityManager();
    ECSEngine::ScoreComponent score;
    RegisterDigitSprites(engine, score.digitTextureID);

    // three digits in the top-left
    for (int digitIndex = 0; digitIndex < 3; digitIndex++) {
        float digitX = 16 + digitIndex * 44;
        score.digitID[digitIndex] = CreateDigitDisplay(scene, digitX, 16, score.digitTextureID[0]);
    }

    ECSEngine::EntityID scoreEntity = entities.CreateEntity("score");
    entities.AddComponent(scoreEntity, score);
}

// camera that follows the player
void HandleCamera(Scene& scene, ECSEngine::EntityID player) {
    ECSEngine::EntityManager<COMPONENTS>& entities = scene.GetEntityManager();
    ECSEngine::EntityID camera = entities.CreateEntity("camera");

    // start on the current view
    ECSEngine::CameraComponent cameraComponent;
    cameraComponent.position = ECSEngine::Point2D(512, 808);
    cameraComponent.worldUnitsPerPixel = 1.0f;
    cameraComponent.speed = 0.15f;

    // start already leading to the right
    const float playerCenterX =
        entities.GetComponent<ECSEngine::LocationComponent>(player).loc.x + 32.0f;
    const float screenWidth = scene.GetWindowManager().GetWindowBounds().width;
    cameraComponent.lookAhead = ECSEngine::CameraSystemDetail::kLookAheadDistance;

    // keep target at right soft edge
    const float rightEdge = (1.0f - ECSEngine::CameraSystemDetail::kSoftMargin) * screenWidth;
    cameraComponent.position.x =
        playerCenterX + cameraComponent.lookAhead - rightEdge + screenWidth / 2.0f;
    cameraComponent.startPosition = cameraComponent.position;
    entities.AddComponent(camera, cameraComponent);

    // follow the player
    ECSEngine::CameraFollowerComponent follower;
    follower.entityID = player;
    entities.AddComponent(camera, follower);
}

// invisible wall above the map
void AddCeiling(Scene& scene, int topRow, float levelWidth) {
    ECSEngine::EntityManager<COMPONENTS>& entities = scene.GetEntityManager();
    ECSEngine::EntityID ceiling = entities.CreateEntity("ceiling");

    // sits just above the top row
    float topRowY = static_cast<float>(topRow) * 64.0f;
    ECSEngine::LocationComponent location;
    location.loc.x = 0.0f;
    location.loc.y = topRowY - 64.0f;
    entities.AddComponent(ceiling, location);

    // solid but has no sprite
    ECSEngine::Rect ceilingBox{ECSEngine::Point2D(0, 0), levelWidth, 64};
    AddSolidObstacleCollision(scene, ceiling, ceilingBox);
}

ECSEngine::SpriteID RegisterCharacterFrame(EngineView& engine, float x, float y) {
    return engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "spritesheet-characters-default.png",
        ECSEngine::Rect{ECSEngine::Point2D(x, y), 128.0f, 128.0f});
}

std::unique_ptr<PlayerAnimationSystem> MakePlayerAnimationSystem(EngineView& engine,
                                                                 sf::Shader* dashCooldownShader) {
    std::vector<ECSEngine::SpriteID> idleFrames{
        RegisterCharacterFrame(engine, 774.0f, 645.0f)};
    std::vector<ECSEngine::SpriteID> walkFrames{
        RegisterCharacterFrame(engine, 129.0f, 774.0f),
        RegisterCharacterFrame(engine, 258.0f, 774.0f)};
    std::vector<ECSEngine::SpriteID> jumpFrames{
        RegisterCharacterFrame(engine, 0.0f, 774.0f)};
    std::vector<ECSEngine::SpriteID> fallFrames = jumpFrames;
    std::vector<ECSEngine::SpriteID> dashFrames{
        RegisterCharacterFrame(engine, 258.0f, 774.0f)};
    std::vector<ECSEngine::SpriteID> wallSlideFrames = jumpFrames;

    return std::make_unique<PlayerAnimationSystem>(idleFrames, walkFrames, jumpFrames, fallFrames,
                                                   dashFrames, wallSlideFrames, dashCooldownShader);
}

ECSEngine::EntityID CreateTotalDisplay(Scene& scene, int grandTotal) {
    ECSEngine::EntityManager<COMPONENTS>& entities = scene.GetEntityManager();
    const ECSEngine::EntityID total = entities.CreateEntity("grandTotal");
    ECSEngine::LocationComponent location;
    location.loc = ECSEngine::Point2D(33.0f, 130.0f);
    entities.AddComponent(total, location);

    ECSEngine::TextComponent text;
    text.text = "TOTAL: " + std::to_string(grandTotal);
    text.fontName = "pixel";
    text.size = 32;
    text.color = sf::Color::Black;
    text.leftAligned = true;
    entities.AddComponent(total, text);
    return total;
}

ECSEngine::EntityID CreateMedalDisplay(Scene& scene) {
    ECSEngine::EntityManager<COMPONENTS>& entities = scene.GetEntityManager();
    const ECSEngine::EntityID display = entities.CreateEntity("medalDisplay");
    ECSEngine::LocationComponent location;
    location.loc = ECSEngine::Point2D(33.0f, 98.0f);
    entities.AddComponent(display, location);

    ECSEngine::TextComponent text;
    text.text = "MEDAL: NONE";
    text.fontName = "pixel";
    text.size = 28;
    text.color = sf::Color::Black;
    text.leftAligned = true;
    entities.AddComponent(display, text);
    return display;
}

// text placed in the level
void AddWorldText(Scene& scene, const std::string& words, float column, float row) {
    ECSEngine::EntityManager<COMPONENTS>& entities = scene.GetEntityManager();
    const ECSEngine::EntityID label = entities.CreateEntity("worldText");

    // center the text on the tile
    ECSEngine::LocationComponent location;
    location.loc = ECSEngine::Point2D(column * 64.0f + 32.0f, row * 64.0f + 32.0f);
    entities.AddComponent(label, location);

    ECSEngine::TextComponent text;
    text.text = words;
    text.fontName = "pixel";
    text.size = 48;
    text.color = sf::Color::Black;
    text.inWorld = true;
    entities.AddComponent(label, text);
}

// stars that open each level's door
int StarsNeeded(int levelNumber) {
    if (levelNumber == 1) {
        return 4;
    }
    if (levelNumber == 2) {
        return 6;
    }
    if (levelNumber == 3) {
        return 15;
    }

    // blank levels have no stars yet
    return 0;
}

template <typename Component>
int CountValidComponents(ECSEngine::ComponentStorage<Component>& components) {
    int count = 0;
    for (size_t i = 0; i < components.Size(); ++i) {
        if (components.IsValid(i)) {
            ++count;
        }
    }
    return count;
}

// level name and stars to pass
void AddLevelBanner(EngineView& engine, Scene& scene, int levelNumber) {
    // title above the spawn
    AddWorldText(scene, "LEVEL " + std::to_string(levelNumber), 13.0f, 11.0f);

    // stars needed then a star icon
    AddWorldText(scene, std::to_string(StarsNeeded(levelNumber)), 11.75f, 11.5f);
    ECSEngine::Rect starSource{ECSEngine::Point2D(195, 455), 64, 64};
    ECSEngine::SpriteID starSprite = engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "spritesheet-tiles-default.png", starSource);
    ECSEngine::EntityID icon = scene.GetEntityManager().CreateEntity("bannerStar");
    AddWorldLocationAndSprite(scene, icon, 800.0f, 752.0f, starSprite, 32.0f, 32.0f, 2);
    AddWorldText(scene, "TO PASS", 13.5f, 11.5f);
}

std::shared_ptr<Scene> MakeLevelScene(
    EngineView& engine, int levelNumber, int grandTotal,
    std::shared_ptr<Platformer::CampaignProgress> progress) {
    if (!progress) {
        progress = std::make_shared<Platformer::CampaignProgress>();
    }
    std::shared_ptr<Scene> gameplay = engine.MakeScene();
    Scene& scene = *gameplay;
    if (sf::Shader::isAvailable()) {
        scene.GetShaderManager().RegisterShader(gResourcePath + "shaders/pulsing-stars.frag",
                                                "pulsingStars");
        scene.GetShaderManager().RegisterShader(gResourcePath + "shaders/door-glow.frag",
                                                "doorGlow");
        scene.GetShaderManager().RegisterShader(gResourcePath + "shaders/dash-cooldown.frag",
                                                "dashCooldown");
    }

    const ECSEngine::ParticleSprites particleSprites = MakeParticleSprites(engine);
    const ECSEngine::EnemySpriteSet enemySprites = RegisterEnemySprites(engine);
    LoadMap(engine, scene, gResourcePath, "sky-far.map", -2);
    LoadMap(engine, scene, gResourcePath, "sky-mid.map", -1);
    LoadMap(engine, scene, gResourcePath, "sky-near.map", 0);
    const std::string levelMap = "level" + std::to_string(levelNumber) + ".map";
    const float levelWidth =
        LoadMap(engine, scene, gResourcePath, levelMap, 1, &enemySprites);
    const int mapStarCount =
        CountValidComponents(scene.GetEntityManager().GetComponentStorage<
                             ECSEngine::CollectibleComponent>());
    const int enemyCount =
        CountValidComponents(scene.GetEntityManager().GetComponentStorage<
                             ECSEngine::EnemyComponent>());
    const Platformer::MedalThresholds medalThresholds{
        StarsNeeded(levelNumber), mapStarCount, mapStarCount + enemyCount};

    // stop climbing over the walls
    // player cannot go above row 3
    // level 3 reaches higher up
    int ceilingRow = 3;
    if (levelNumber == 3) {
        ceilingRow = -6;
    }
    AddCeiling(scene, ceilingRow, levelWidth);

    const ECSEngine::EntityID player = SetupPlayer(engine, scene);
    CreateScoreDisplay(engine, scene);
    const ECSEngine::EntityID totalText = CreateTotalDisplay(scene, grandTotal);
    const ECSEngine::EntityID medalText = CreateMedalDisplay(scene);
    HandleCamera(scene, player);

    AddLevelBanner(engine, scene, levelNumber);

    // tutorial text in level 1
    if (levelNumber == 1) {
        AddWorldText(scene, "Z TO JUMP", 19.0f, 11.0f);
        AddWorldText(scene, "HOLD Z TO JUMP HIGHER", 19.0f, 11.5f);
        AddWorldText(scene, "C TO DASH", 46.0f, 13.0f);
    }

    // stomp tip in level 2
    if (levelNumber == 2) {
        AddWorldText(scene, "STOMPING AN ENEMY", 20.0f, 10.5f);
        AddWorldText(scene, "GIVES YOU 1", 19.7f, 11.0f);
        ECSEngine::Rect starSource{ECSEngine::Point2D(195, 455), 64, 64};
        ECSEngine::SpriteID starSprite = engine.GetSpriteManager().RegisterTexture(
            gResourcePath + "spritesheet-tiles-default.png", starSource);
        ECSEngine::EntityID icon = scene.GetEntityManager().CreateEntity("stompStar");
        AddWorldLocationAndSprite(scene, icon, 1387.0f, 720.0f, starSprite, 32.0f, 32.0f, 2);
    }

    ECSEngine::SystemManager<COMPONENTS>& systems = scene.GetSystemManager();
    systems.AddSystem(std::make_unique<ECSEngine::EventSystem<COMPONENTS>>());
    systems.AddSystem(std::make_unique<MenuSystem>(kInGame));
    systems.AddSystem(std::make_unique<ECSEngine::CollisionLateSystem<COMPONENTS>>());
    systems.AddSystem(std::make_unique<ECSEngine::InputSystem<COMPONENTS>>(particleSprites));
    systems.AddSystem(std::make_unique<ECSEngine::GravitySystem<COMPONENTS>>());
    systems.AddSystem(std::make_unique<ECSEngine::EnemySystem<COMPONENTS>>());
    systems.AddSystem(std::make_unique<ECSEngine::MovementSystem<COMPONENTS>>());
    systems.AddSystem(std::make_unique<ECSEngine::CollisionSystem<COMPONENTS>>(particleSprites));
    const ECSEngine::SpriteID starDropTexture = engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "spritesheet-tiles-default.png",
        ECSEngine::Rect{ECSEngine::Point2D(195, 455), 64, 64});
    systems.AddSystem(std::make_unique<ECSEngine::EnemyCollisionSystem<COMPONENTS>>(
        particleSprites, starDropTexture, scene.GetShaderManager().GetShader("pulsingStars"),
        enemySprites));
    systems.AddSystem(std::make_unique<ECSEngine::ParticleSystem<COMPONENTS>>());
    systems.AddSystem(std::make_unique<ECSEngine::ScoreSystem<COMPONENTS>>());
    systems.AddSystem(std::make_unique<TotalDisplaySystem>(grandTotal, totalText));
    systems.AddSystem(
        std::make_unique<MedalDisplaySystem>(medalText, medalThresholds));
    systems.AddSystem(std::make_unique<ECSEngine::CameraSystem<COMPONENTS>>());
    systems.AddSystem(MakePlayerAnimationSystem(
        engine, scene.GetShaderManager().GetShader("dashCooldown")));
    systems.AddSystem(std::make_unique<ECSEngine::SpawnSystem<COMPONENTS>>());
    systems.AddSystem(std::make_unique<DoorSystem>(
        levelNumber, StarsNeeded(levelNumber), grandTotal, particleSprites,
        scene.GetShaderManager().GetShader("doorGlow"), medalThresholds, progress));

    // shaders that animate with time
    std::vector<sf::Shader*> timedShaders;
    timedShaders.push_back(scene.GetShaderManager().GetShader("pulsingStars"));
    timedShaders.push_back(scene.GetShaderManager().GetShader("doorGlow"));
    systems.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>(
        std::map<int, float>{{-2, 0.2f}, {-1, 0.5f}, {0, 0.8f}}, timedShaders));
    systems.AddSystem(std::make_unique<ECSEngine::TextSystem<COMPONENTS>>());
    systems.AddSystem(std::make_unique<ECSEngine::DebugDrawSystem<COMPONENTS>>());
    return gameplay;
}

int main(int argc, char* argv[]) {
    if (argc >= 3 && argv[1] == std::string("-path")) {
        gResourcePath = argv[2];
    }
    std::cout << "Usage: " << argv[0] << " [-path resource_path]\n";
    std::cout << "Using resource path: " << gResourcePath << "\n";

    // Engine test code
    Engine engine(1024, 768, "Star Dash");

    // Load sounds
    LoadSounds(engine);

    // font for all game text
    engine.GetFontManager().RegisterFont(gResourcePath + "fonts/kenney-pixel.ttf", "pixel");

    engine.AddScene(MakeMenuScene(engine));
    engine.Run();
    return 0;
}
