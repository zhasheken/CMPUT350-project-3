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
#include "DebugDrawSystem.h"
#include "DoorComponent.h"
#include "DoorSystem.h"
#include "ECSEngine.h"
#include "EventSystem.h"
#include "GravityComponent.h"
#include "GravitySystem.h"
#include "InputComponent.h"
#include "InputSystem.h"
#include "LocationComponent.h"
#include "MenuSystem.h"
#include "MovementComponent.h"
#include "MovementSystem.h"
#include "ParticleSystem.h"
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
#include "TextComponent.h"
#include "TextSystem.h"
#include "TotalDisplaySystem.h"

std::string gResourcePath = "../assets/";

// every sound the game plays
void LoadSounds(EngineView& engine) {
    engine.GetSoundManager().RegisterSound(gResourcePath + "footstep_grass_003.ogg", "land");
    engine.GetSoundManager().RegisterSound(gResourcePath + "sfx_gem.ogg", "star");
    engine.GetSoundManager().RegisterSound(gResourcePath + "sfx_jump.ogg", "jump");
    engine.GetSoundManager().RegisterSound(gResourcePath + "footstep_snow_001.ogg", "wallSlide");
    engine.GetSoundManager().RegisterSound(gResourcePath + "error_008.ogg", "spike");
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

// make an entity spawn stars
void AddStarSpawn(EngineView& engine, Scene& scene, ECSEngine::EntityID entity,
                  const std::string& resourcePath) {
    // star sprite in the sheet
    ECSEngine::Rect starSource{ECSEngine::Point2D(195, 455), 64, 64};

    ECSEngine::SpawnComponent spawn;
    spawn.entityID = entity;
    spawn.spawnType = "star";
    spawn.spawnShader = scene.GetShaderManager().GetShader("pulsingStars");
    // same layer as the world
    spawn.spawnLayer = 1;
    spawn.spawnTextureID = engine.GetSpriteManager().RegisterTexture(
        resourcePath + "spritesheet-tiles-default.png", starSource);

    // spawn timing in frames
    spawn.timeToNextSpawn = 60;
    spawn.timeBetweenSpawns = 60;
    spawn.totalSpawns = 20;
    scene.GetEntityManager().AddComponent(entity, spawn);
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
    AddWorldLocationAndSprite(scene, star, x, y, starSprite, 64, 64, 1);
    entities.GetComponent<ECSEngine::SpriteComponent>(star).shader =
        scene.GetShaderManager().GetShader("pulsingStars");

    // collectable but not moving
    ECSEngine::CollisionComponent starCollision;
    starCollision.collisionBox = ECSEngine::Rect{ECSEngine::Point2D(0, 0), 64, 64};
    entities.AddComponent(star, starCollision);

    ECSEngine::MovementComponent starMovement;
    entities.AddComponent(star, starMovement);
}

// sprite for the landing dust
ECSEngine::SpriteComponent MakeDustSprite(EngineView& engine) {
    // white snow pile in the sheet
    ECSEngine::Rect dustSource{ECSEngine::Point2D(1105, 434), 64, 20};
    ECSEngine::SpriteID dustID = engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "spritesheet-tiles-default.png", dustSource);

    ECSEngine::SpriteComponent dustSprite;
    dustSprite.textureID = dustID;
    // centered on the player's feet
    dustSprite.bounds.topLeft.x = -12.0f;
    dustSprite.bounds.topLeft.y = -8.0f;
    dustSprite.bounds.width = 24;
    dustSprite.bounds.height = 8;
    dustSprite.worldSpace = true;
    dustSprite.layer = 1;
    return dustSprite;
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

// door top and bottom tiles
void AddDoor(EngineView& engine, Scene& scene, float x, float y,
             const std::string& resourcePath) {
    ECSEngine::EntityManager<COMPONENTS>& entities = scene.GetEntityManager();
    ECSEngine::SpriteManager& spriteManager = engine.GetSpriteManager();

    // open door sprites in the sheet
    ECSEngine::Rect topSource{ECSEngine::Point2D(520, 130), 64, 64};
    ECSEngine::Rect bottomSource{ECSEngine::Point2D(455, 130), 64, 64};
    ECSEngine::SpriteID topSprite =
        spriteManager.RegisterTexture(resourcePath + "spritesheet-tiles-default.png", topSource);
    ECSEngine::SpriteID bottomSprite =
        spriteManager.RegisterTexture(resourcePath + "spritesheet-tiles-default.png", bottomSource);

    // top half is only decoration
    ECSEngine::EntityID doorTop = entities.CreateEntity("doorTop");
    AddWorldLocationAndSprite(scene, doorTop, x, y - 64.0f, topSprite, 64, 64, 1);

    // bottom half is the doorway
    ECSEngine::EntityID door = entities.CreateEntity("door");
    AddWorldLocationAndSprite(scene, door, x, y, bottomSprite, 64, 64, 1);

    // yellow lock box above the door
    ECSEngine::Rect lockSource{ECSEngine::Point2D(325, 390), 64, 64};
    ECSEngine::SpriteID lockSprite =
        spriteManager.RegisterTexture(resourcePath + "spritesheet-tiles-default.png", lockSource);
    ECSEngine::EntityID lock = entities.CreateEntity("doorLock");
    AddWorldLocationAndSprite(scene, lock, x, y - 128.0f, lockSprite, 64, 64, 1);

    // two digits of stars left, above the lock box
    ECSEngine::DoorComponent doorComponent;
    RegisterDigitSprites(engine, doorComponent.digitSprites);
    ECSEngine::EntityID tens = entities.CreateEntity("doorTens");
    AddWorldLocationAndSprite(scene, tens, x - 7.0f, y - 184.0f, doorComponent.digitSprites[0],
                              48, 48, 1);
    ECSEngine::EntityID ones = entities.CreateEntity("doorOnes");
    AddWorldLocationAndSprite(scene, ones, x + 23.0f, y - 184.0f, doorComponent.digitSprites[0],
                              48, 48, 1);

    // starts locked until enough stars
    doorComponent.isOpen = false;
    doorComponent.lockEntity = lock;
    doorComponent.tensEntity = tens;
    doorComponent.onesEntity = ones;
    entities.AddComponent(door, doorComponent);
}

// build entities from a map file
float LoadMap(EngineView& engine, Scene& scene, const std::string& resourcePath,
              const std::string& mapFile, int layer) {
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
            if (spriteIDs.count(symbol) == 0) {
                continue;
            }

            // tile position in the world
            float x = originX + column * tileWidth;
            float y = originY + row * tileHeight;

            // stars are pickups not tiles
            if (symbol == '*') {
                AddCollectableStar(engine, scene, x, y, resourcePath);
                continue;
            }

            // doors lead to the next level
            if (symbol == 'D') {
                AddDoor(engine, scene, x, y, resourcePath);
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

    // map width in pixels
    return static_cast<float>(gridWidth) * tileWidth;
}

// player with all its components
ECSEngine::EntityID SetupPlayer(EngineView& engine, Scene& scene) {
    ECSEngine::EntityManager<COMPONENTS>& entities = scene.GetEntityManager();
    ECSEngine::EntityID player = entities.CreateEntity("player");

    // yellow character in the sheet
    ECSEngine::Rect playerSource{ECSEngine::Point2D(774, 645), 128, 128};
    ECSEngine::SpriteID playerSprite = engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "spritesheet-characters-default.png", playerSource);
    AddWorldLocationAndSprite(scene, player, 13 * 64, 10 * 64, playerSprite, 64, 64, 1);

    // box around the body only
    ECSEngine::CollisionComponent playerCollision;
    playerCollision.collisionBox = ECSEngine::Rect{ECSEngine::Point2D(14, 15), 36, 48};
    entities.AddComponent(player, playerCollision);

    ECSEngine::MovementComponent playerMovement;
    entities.AddComponent(player, playerMovement);

    ECSEngine::InputComponent playerInput(player);
    entities.AddComponent(player, playerInput);

    ECSEngine::GravityComponent playerGravity(ECSEngine::Point2D(0.0f, 0.7f));
    entities.AddComponent(player, playerGravity);

    // respawn where the player starts
    ECSEngine::RespawnComponent playerRespawn;
    playerRespawn.loc = entities.GetComponent<ECSEngine::LocationComponent>(player).loc;
    entities.AddComponent(player, playerRespawn);

    return player;
}

// one character frame in the sheet
ECSEngine::SpriteID RegisterCharacterFrame(EngineView& engine, float x, float y) {
    ECSEngine::Rect source{ECSEngine::Point2D(x, y), 128, 128};
    return engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "spritesheet-characters-default.png", source);
}

// player idle, walk and jump frames
std::unique_ptr<PlayerAnimationSystem> MakePlayerAnimationSystem(EngineView& engine) {
    std::vector<ECSEngine::SpriteID> idleFrames;
    idleFrames.push_back(RegisterCharacterFrame(engine, 774, 645));

    std::vector<ECSEngine::SpriteID> walkFrames;
    walkFrames.push_back(RegisterCharacterFrame(engine, 129, 774));
    walkFrames.push_back(RegisterCharacterFrame(engine, 258, 774));

    std::vector<ECSEngine::SpriteID> jumpFrames;
    jumpFrames.push_back(RegisterCharacterFrame(engine, 0, 774));

    return std::make_unique<PlayerAnimationSystem>(idleFrames, walkFrames, jumpFrames);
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
    digitDisplaySprite.bounds.width = 48;
    digitDisplaySprite.bounds.height = 48;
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
        float digitX = 16 + digitIndex * 30;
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
    // fixed height shows more sky
    cameraComponent.position = ECSEngine::Point2D(512, 808);
    cameraComponent.worldUnitsPerPixel = 1.0f;
    cameraComponent.speed = 0.15f;
    // respawn returns camera here
    cameraComponent.startPosition = cameraComponent.position;
    entities.AddComponent(camera, cameraComponent);

    // follow the player
    ECSEngine::CameraFollowerComponent follower;
    follower.entityID = player;
    entities.AddComponent(camera, follower);
}

// total from earlier levels, under score
ECSEngine::EntityID CreateTotalDisplay(Scene& scene, int grandTotal) {
    ECSEngine::EntityManager<COMPONENTS>& entities = scene.GetEntityManager();

    // centered under the three digits
    ECSEngine::EntityID total = entities.CreateEntity("grandTotal");
    ECSEngine::LocationComponent location;
    location.loc.x = 70.0f;
    location.loc.y = 78.0f;
    entities.AddComponent(total, location);

    ECSEngine::TextComponent text;
    text.text = "TOTAL " + std::to_string(grandTotal);
    text.fontName = "future";
    text.size = 16;
    text.color = sf::Color::White;
    entities.AddComponent(total, text);

    return total;
}

// stars that open each level's door
int StarsNeeded(int levelNumber) {
    if (levelNumber == 1) {
        return 4;
    }

    // blank levels have no stars yet
    return 0;
}

std::shared_ptr<Scene> MakeLevelScene(EngineView& engine, int levelNumber, int grandTotal) {
    // gameplay runs in one scene
    std::shared_ptr<Scene> gameplay = engine.MakeScene();
    Scene& scene = *gameplay;

    if (sf::Shader::isAvailable()) {
        scene.GetShaderManager().RegisterShader(gResourcePath + "shaders/pulsing-stars.frag",
                                                "pulsingStars");
        scene.GetShaderManager().RegisterShader(gResourcePath + "shaders/damage-flash.frag",
                                                "damageFlash");
    }

    // Load maps
    LoadMap(engine, scene, gResourcePath, "sky-far.map", -2);
    LoadMap(engine, scene, gResourcePath, "sky-mid.map", -1);
    LoadMap(engine, scene, gResourcePath, "sky-near.map", 0);
    const std::string levelMap = "level" + std::to_string(levelNumber) + ".map";
    const float levelWidth = LoadMap(engine, scene, gResourcePath, levelMap, 1);

    // stop climbing over the walls
    // player cannot go above row 3
    AddCeiling(scene, 3, levelWidth);

    // Place player
    ECSEngine::EntityID player = SetupPlayer(engine, scene);

    // Setup score component
    CreateScoreDisplay(engine, scene);
    ECSEngine::EntityID totalText = CreateTotalDisplay(scene, grandTotal);

    // Setup Camera
    HandleCamera(scene, player);

    // Add all systems
    ECSEngine::SystemManager<COMPONENTS>& sm = scene.GetSystemManager();
    sm.AddSystem(std::make_unique<ECSEngine::EventSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<MenuSystem>(kInGame));
    sm.AddSystem(std::make_unique<ECSEngine::CollisionLateSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::InputSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::GravitySystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::MovementSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::CollisionSystem<COMPONENTS>>(MakeDustSprite(engine)));
    sm.AddSystem(std::make_unique<ECSEngine::ParticleSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::ScoreSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<TotalDisplaySystem>(grandTotal, totalText));
    sm.AddSystem(std::make_unique<ECSEngine::CameraSystem<COMPONENTS>>());
    sm.AddSystem(MakePlayerAnimationSystem(engine));
    sm.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>(
        std::map<int, float>{{-2, 0.2f}, {-1, 0.5f}, {0, 0.8f}}));
    sm.AddSystem(std::make_unique<ECSEngine::TextSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::SpawnSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::DebugDrawSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<DoorSystem>(levelNumber, StarsNeeded(levelNumber), grandTotal));

    return gameplay;
}

int main(int argc, char* argv[]) {
    if (argc >= 3 && argv[1] == std::string("-path")) {
        gResourcePath = argv[2];
    }
    std::cout << "Usage: " << argv[0] << " [-path resource_path]\n";
    std::cout << "Using resource path: " << gResourcePath << "\n";

    // Engine test code
    Engine engine(1024, 768, "Test Engine");

    // Load sounds
    LoadSounds(engine);

    // font for all game text
    engine.GetFontManager().RegisterFont(gResourcePath + "fonts/kenney-future.ttf", "future");

    // the game opens on the menu
    engine.AddScene(MakeMenuScene(engine));
    engine.Run();
    return 0;
}
