#include <cmath>
#include <iostream>
#include <string>

#include "CameraComponent.h"
#include "CameraFollowerComponent.h"
#include "CameraShakeComponent.h"
#include "CameraSystem.h"
#include "CollisionComponent.h"
#include "CollisionSystem.h"
#include "Entity.h"
#include "EntityManager.h"
#include "GravityComponent.h"
#include "InputComponent.h"
#include "InputSystem.h"
#include "LocationComponent.h"
#include "MovementComponent.h"
#include "RespawnComponent.h"
#include "ScoreComponent.h"
#include "SpawnComponent.h"
#include "SpawnSystem.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include "SpriteSystem.h"
#include <SFML/Graphics/Image.hpp>

using namespace ECSEngine;

// same components as the platformer
using TestManager =
    EntityManager<LocationComponent, MovementComponent, CollisionComponent, SpriteComponent,
                  SpawnComponent, CameraComponent, CameraFollowerComponent, InputComponent,
                  GravityComponent, CameraShakeComponent, ScoreComponent, RespawnComponent>;

int gFailures = 0;

void Check(bool condition, const std::string& description) {
    if (!condition) {
        std::cout << "FAILED: " << description << "\n";
        gFailures++;
    }
}

int CountValidEntities(TestManager& manager) {
    int count = 0;
    for (const Entity& entity : manager) {
        if (entity.IsValid()) {
            count++;
        }
    }
    return count;
}

void TestCreateAndRemove() {
    TestManager manager;
    EntityID first = manager.CreateEntity("first");
    EntityID second = manager.CreateEntity("second");
    Check(first == 0 && second == 1, "IDs start at 0");

    manager.RemoveEntity(first);
    Check(!manager.IsEntityIDValid(first), "removed entity is invalid");
    Check(manager.IsEntityIDValid(second), "other entity still valid");

    // removed IDs get reused
    EntityID third = manager.CreateEntity("third");
    Check(third == first, "removed ID is reused");
    Check(!manager.IsEntityIDValid(999), "out-of-range ID is invalid");
}

void TestIteration() {
    TestManager manager;
    Check(CountValidEntities(manager) == 0, "empty manager has no entities");

    EntityID a = manager.CreateEntity("a");
    EntityID b = manager.CreateEntity("b");
    EntityID c = manager.CreateEntity("c");
    EntityID d = manager.CreateEntity("d");

    // gaps at start, middle and end
    manager.RemoveEntity(a);
    manager.RemoveEntity(c);
    manager.RemoveEntity(d);
    Check(CountValidEntities(manager) == 1, "iteration skips removed entities");
    Check(manager.IsEntityIDValid(b), "remaining entity is valid");
}

void TestComponents() {
    TestManager manager;
    EntityID player = manager.CreateEntity("player");
    EntityID star = manager.CreateEntity("star");

    manager.AddComponent(player, LocationComponent{Point2D(1.0f, 2.0f)});
    manager.AddComponent(player, InputComponent(player));
    manager.AddComponent(star, LocationComponent{Point2D(5.0f, 6.0f)});
    Check(manager.HasComponent<InputComponent>(player), "player has input");
    Check(!manager.HasComponent<InputComponent>(star), "star has no input");

    // changes go through the reference
    manager.GetComponent<LocationComponent>(star).loc.x = 9.0f;
    Check(manager.GetComponent<LocationComponent>(star).loc.x == 9.0f, "edit through reference");

    // adding twice replaces the old one
    manager.AddComponent(player, LocationComponent{Point2D(3.0f, 3.0f)});
    Check(manager.GetComponent<LocationComponent>(player).loc.x == 3.0f, "second add replaces");
    Check(manager.GetComponentStorage<LocationComponent>().Size() == 2, "replace uses no new slot");

    manager.RemoveComponent<InputComponent>(player);
    Check(!manager.HasComponent<InputComponent>(player), "component removed");

    // removing player leaves star alone
    manager.RemoveEntity(player);
    Check(!manager.HasComponent<LocationComponent>(player), "removed entity loses components");
    Check(manager.GetComponent<LocationComponent>(star).loc.x == 9.0f, "other entity untouched");

    // freed slot gets reused
    EntityID newPlayer = manager.CreateEntity("new player");
    manager.AddComponent(newPlayer, LocationComponent{Point2D(0.0f, 0.0f)});
    Check(manager.GetComponentStorage<LocationComponent>().Size() == 2, "freed slot is reused");
}

void TestEveryComponentType() {
    TestManager manager;
    EntityID entity = manager.CreateEntity("everything");

    manager.AddComponent(entity, LocationComponent{});
    manager.AddComponent(entity, MovementComponent{});
    manager.AddComponent(entity, CollisionComponent{});
    manager.AddComponent(entity, SpriteComponent{});
    manager.AddComponent(entity, SpawnComponent{});
    manager.AddComponent(entity, CameraComponent{});
    manager.AddComponent(entity, CameraFollowerComponent{});
    manager.AddComponent(entity, InputComponent(entity));
    manager.AddComponent(entity, GravityComponent(Point2D(0.0f, 1.0f)));
    manager.AddComponent(entity, CameraShakeComponent{});
    manager.AddComponent(entity, ScoreComponent{});
    manager.AddComponent(entity, RespawnComponent{});
    Check(manager.HasComponent<InputComponent>(entity), "input added");
    Check(manager.HasComponent<GravityComponent>(entity), "gravity added");

    // check the storage slots were freed
    manager.RemoveEntity(entity);
    Check(!manager.GetComponentStorage<InputComponent>().IsValid(0), "input freed with entity");
    Check(!manager.GetComponentStorage<GravityComponent>().IsValid(0), "gravity freed with entity");
}

// AI-assisted regression coverage for collision and star behavior; see ABOUT.TXT.
void TestCollisionGeometry() {
    CollisionComponent collision{};
    collision.collisionBox = {{2.0f, 3.0f}, 4.0f, 5.0f};
    LocationComponent location{Point2D(10.0f, 20.0f)};
    Rect worldBox = CollisionSystemDetail::WorldBox(collision, location);
    Check(worldBox.topLeft.x == 12.0f && worldBox.topLeft.y == 23.0f,
          "collision box is translated into world space");
    Check(CollisionSystemDetail::Overlaps(worldBox, Rect{{15.0f, 27.0f}, 2.0f, 2.0f}),
          "overlapping rectangles are detected");
    Check(!CollisionSystemDetail::Overlaps(worldBox, Rect{{16.0f, 23.0f}, 2.0f, 2.0f}),
          "touching rectangle edges are not overlap");

    const Rect floor{{0.0f, 10.0f}, 20.0f, 10.0f};
    const Rect playerAbove{{2.0f, 8.0f}, 4.0f, 4.0f};
    const Rect previousAbove{{2.0f, 5.0f}, 4.0f, 4.0f};
    auto landing =
        CollisionSystemDetail::ResolveOverlap(previousAbove, playerAbove, floor);
    Check(landing.side == CollisionSystemDetail::Side::top &&
              landing.correction.y == -2.0f,
          "landing resolves upward from the obstacle top");

    const Rect wall{{10.0f, 0.0f}, 10.0f, 20.0f};
    const Rect playerAtWall{{8.0f, 2.0f}, 4.0f, 4.0f};
    const Rect previousAtWall{{5.0f, 2.0f}, 4.0f, 4.0f};
    auto wallHit =
        CollisionSystemDetail::ResolveOverlap(previousAtWall, playerAtWall, wall);
    Check(wallHit.side == CollisionSystemDetail::Side::left &&
              wallHit.correction.x == -2.0f,
          "wall collision resolves toward the previous side");

    const Rect playerBelow{{2.0f, 18.0f}, 4.0f, 4.0f};
    const Rect previousBelow{{2.0f, 21.0f}, 4.0f, 4.0f};
    auto ceiling =
        CollisionSystemDetail::ResolveOverlap(previousBelow, playerBelow, floor);
    Check(ceiling.side == CollisionSystemDetail::Side::bottom &&
              ceiling.correction.y == 2.0f,
          "ceiling collision resolves downward");

    const Rect playerRight{{8.0f, 2.0f}, 4.0f, 4.0f};
    const Rect previousRight{{21.0f, 2.0f}, 4.0f, 4.0f};
    auto oppositeWall =
        CollisionSystemDetail::ResolveOverlap(previousRight, playerRight, wall);
    Check(oppositeWall.side == CollisionSystemDetail::Side::right &&
              oppositeWall.correction.x == 12.0f,
          "opposite wall collision resolves away from the obstacle");

    auto initialOverlap = CollisionSystemDetail::ResolveOverlap(
        Rect{{5.0f, 5.0f}, 1.0f, 1.0f}, Rect{{8.0f, 3.0f}, 4.0f, 4.0f},
        Rect{{0.0f, 0.0f}, 10.0f, 10.0f});
    Check(initialOverlap.side == CollisionSystemDetail::Side::right &&
              initialOverlap.correction.x == 2.0f,
          "initial overlap is resolved along the shallowest axis");

    const Rect firstStar{{0.0f, 0.0f}, 4.0f, 4.0f};
    const Rect secondStar{{3.0f, 1.0f}, 4.0f, 4.0f};
    const auto starHit =
        CollisionSystemDetail::ResolveStarOverlap(firstStar, secondStar, 1, 2);
    Rect separatedFirst = firstStar;
    Rect separatedSecond = secondStar;
    separatedFirst.topLeft.x += starHit.correction.x;
    separatedFirst.topLeft.y += starHit.correction.y;
    separatedSecond.topLeft.x -= starHit.correction.x;
    separatedSecond.topLeft.y -= starHit.correction.y;
    Check(starHit.axis == CollisionSystemDetail::Axis::horizontal &&
              !CollisionSystemDetail::Overlaps(separatedFirst, separatedSecond),
          "star collision separates along the shallowest axis");
    Check(CollisionSystemDetail::BounceVelocity(10.0f) == -7.0f,
          "star bounce reflects and reduces speed");
    Check(CollisionSystemDetail::BounceVelocity(1.0f) == 0.0f,
          "small star bounce velocity settles to zero");
}

// AI-assisted regression coverage for input issue #22; see ABOUT.TXT.
void TestInputHelpers() {
    InputComponent input(0);
    MovementComponent movement{};
    input.keydown[Key::Right] = true;
    InputSystemDetail::ApplyHorizontalInput(movement, input, true);
    Check(movement.velocity.x == kGroundRunAcceleration,
          "ground movement accelerates at the ground rate");

    movement.velocity.x = 0.0f;
    InputSystemDetail::ApplyHorizontalInput(movement, input, false);
    Check(movement.velocity.x == kAirRunAcceleration,
          "air movement accelerates at the air rate");

    movement.velocity.x = kMaxRunVelocity - 1.0f;
    InputSystemDetail::ApplyHorizontalInput(movement, input, true);
    Check(movement.velocity.x == kMaxRunVelocity, "run speed is capped");

    input.keydown.reset();
    movement.velocity.x = kGroundRunAcceleration;
    InputSystemDetail::ApplyHorizontalInput(movement, input, true);
    Check(movement.velocity.x == 0.0f, "horizontal speed decelerates without input");

    input.lastKeydown[Key::Z] = false;
    input.keydown[Key::Z] = true;
    Check(InputSystemDetail::WasPressed(input, Key::Z), "jump press edge is detected");
    input.lastKeydown[Key::Z] = true;
    input.keydown[Key::Z] = false;
    Check(InputSystemDetail::WasReleased(input, Key::Z), "jump release edge is detected");

    input.keydown[Key::Left] = true;
    movement.velocity.x = 0.0f;
    Check(InputSystemDetail::DashDirection(input, movement) == -1,
          "dash follows the held horizontal direction");
    input.keydown.reset();
    movement.velocity.x = -1.0f;
    Check(InputSystemDetail::DashDirection(input, movement) == -1,
          "dash uses the current direction when no direction key is held");
    Check(kDashInterval == 60, "dash cooldown lasts one second at 60 frames per second");
}

// AI-assisted regression coverage for camera issue #25; see ABOUT.TXT.
void TestCameraHelpers() {
    using namespace CameraSystemDetail;

    Check(TrackHorizontalPosition(0.0f, 0.0f, 1.0f, 1000.0f, 0.1f) == 0.0f,
          "camera remains still while the target is in the center 40 percent");

    const float softFollow = TrackHorizontalPosition(0.0f, -300.0f, 1.0f, 1000.0f, 0.1f);
    Check(softFollow < 0.0f && softFollow > -200.0f,
          "camera smoothly follows in the soft margin");

    const float hardFollow = TrackHorizontalPosition(0.0f, -450.0f, 1.0f, 1000.0f, 0.1f);
    const float hardTargetScreenX = 500.0f + (-450.0f - hardFollow);
    Check(hardTargetScreenX == 100.0f,
          "hard tracking keeps the target out of the outer ten percent");

    CameraShakeComponent shake{2, Point2D(3.0f, 4.0f)};
    const Point2D firstOffset = AdvanceShake(shake);
    const Point2D secondOffset = AdvanceShake(shake);
    const Point2D stoppedOffset = AdvanceShake(shake);
    Check(firstOffset.x == 3.0f && firstOffset.y == 4.0f &&
              secondOffset.x == -3.0f && secondOffset.y == -4.0f,
          "camera shake alternates its offset");
    Check(shake.frameLimit == 0 && stoppedOffset.x == 0.0f && stoppedOffset.y == 0.0f,
          "camera shake expires after its frame limit");
}

// AI-assisted regression coverage for spawn issue #27; see ABOUT.TXT.
void TestSpawnStar() {
    sf::Shader starShader;
    TestManager entities;
    const EntityID spawnerID = entities.CreateEntity("spawner");
    entities.AddComponent(spawnerID, LocationComponent{Point2D(100.0f, 200.0f)});

    CollisionComponent spawnerCollision{};
    spawnerCollision.staticEntity = 1;
    spawnerCollision.collisionBox = Rect{Point2D(0.0f, 0.0f), 64.0f, 64.0f};
    entities.AddComponent(spawnerID, spawnerCollision);

    std::mt19937 randomGenerator(42);
    const SpawnSystemDetail::SpawnRequest request{spawnerID, 17, &starShader, 1};
    Check(SpawnSystemDetail::SpawnStar(entities, request, randomGenerator, 64.0f, 64.0f),
          "star is created for a valid spawner");

    const EntityID starID = 1;
    Check(entities.IsEntityIDValid(starID), "spawned star entity is valid");
    Check(entities.GetComponent<LocationComponent>(starID).loc.x == 100.0f &&
              entities.GetComponent<LocationComponent>(starID).loc.y == 136.0f,
          "star starts immediately above the spawner collision");
    Check(!entities.GetComponent<CollisionComponent>(starID).staticEntity,
          "spawned star is dynamic");
    Check(entities.HasComponent<GravityComponent>(starID) &&
              entities.GetComponent<GravityComponent>(starID).acceleration.y == 1.0f,
          "spawned star receives downward gravity");
    Check(entities.GetComponent<CollisionComponent>(starID).previousCollisionBox.topLeft.y ==
              136.0f,
          "spawned star starts with a world-space previous collision box");
    Check(entities.GetComponent<SpriteComponent>(starID).textureID == 17 &&
              entities.GetComponent<SpriteComponent>(starID).worldSpace &&
              entities.GetComponent<SpriteComponent>(starID).shader == &starShader,
          "spawned star uses its configured world space sprite");
    Check(entities.GetComponent<SpriteComponent>(starID).layer == 1,
          "spawned star uses its spawner's layer");
    const Point2D velocity = entities.GetComponent<MovementComponent>(starID).velocity;
    Check(std::abs(std::sqrt(velocity.x * velocity.x + velocity.y * velocity.y) -
                   SpawnSystemDetail::kStarSpeed) < 0.001f,
          "spawned star receives a fixed-speed random direction");
    Check(velocity.y <= 0.0f, "spawned star initially launches upward");
}

void TestSpriteSheet() {
    // two red squares side by side
    sf::Image image(sf::Vector2u(128, 64), sf::Color::Red);
    Check(image.saveToFile("spritetest.png"), "test image is saved");

    SpriteManager spriteManager;
    Rect leftRect{Point2D(0, 0), 64, 64};
    Rect rightRect{Point2D(64, 0), 64, 64};
    SpriteID first = spriteManager.RegisterTexture("spritetest.png", leftRect);
    SpriteID second = spriteManager.RegisterTexture("spritetest.png", rightRect);
    SpriteID again = spriteManager.RegisterTexture("spritetest.png", leftRect);
    Check(first == again, "same sprite reuses its id");
    Check(first != second, "different sprites get new ids");

    // sprites must not overlap on sheet
    sf::IntRect firstRect = spriteManager.GetSprite(first).getTextureRect();
    sf::IntRect secondRect = spriteManager.GetSprite(second).getTextureRect();
    Check(!firstRect.findIntersection(secondRect).has_value(), "sprites do not overlap");
}

void TestSpriteQuad() {
    const Rect drawRect{Point2D(10, 20), 30.0f, 40.0f};
    const sf::IntRect textureRect{sf::Vector2i(4, 8), sf::Vector2i(6, 10)};
    const sf::Color tint(12, 34, 56, 78);
    const auto quad = SpriteSystemDetail::BuildQuad(drawRect, textureRect, false, tint);

    Check(quad[0].position.x == 10.0f && quad[0].position.y == 20.0f &&
              quad[2].position.x == 40.0f && quad[2].position.y == 60.0f,
          "sprite quad covers the requested draw rectangle");
    Check(quad[0].texCoords.x == 4.0f && quad[0].texCoords.y == 8.0f &&
              quad[2].texCoords.x == 10.0f && quad[2].texCoords.y == 18.0f,
          "sprite quad uses atlas pixel coordinates");
    Check(quad[0].color == tint && quad[5].color == tint,
          "sprite quad applies tint to its vertices");

    const auto flippedQuad = SpriteSystemDetail::BuildQuad(drawRect, textureRect, true, tint);
    Check(flippedQuad[0].texCoords.x == 10.0f && flippedQuad[5].texCoords.x == 4.0f,
          "horizontal flip swaps the quad's left and right texture coordinates");
}

void TestParallaxOffset() {
    const Point2D cameraStart(100.0f, 200.0f);
    const Point2D cameraCenter(160.0f, 220.0f);

    const Point2D fixedOffset =
        SpriteSystemDetail::ParallaxOffset(cameraCenter, cameraStart, 0.0f);
    Check(fixedOffset.x == 60.0f && fixedOffset.y == 20.0f,
          "zero parallax factor keeps a world sprite fixed on screen");

    const Point2D worldOffset =
        SpriteSystemDetail::ParallaxOffset(cameraCenter, cameraStart, 1.0f);
    Check(worldOffset.x == 0.0f && worldOffset.y == 0.0f,
          "full parallax factor follows the camera without an extra offset");

    const Point2D midOffset =
        SpriteSystemDetail::ParallaxOffset(cameraCenter, cameraStart, 0.5f);
    Check(midOffset.x == 30.0f && midOffset.y == 10.0f,
          "intermediate parallax factors scale camera movement");
}

int main() {
    TestCreateAndRemove();
    TestIteration();
    TestComponents();
    TestEveryComponentType();
    TestCollisionGeometry();
    TestInputHelpers();
    TestCameraHelpers();
    TestSpawnStar();
    TestSpriteSheet();
    TestSpriteQuad();
    TestParallaxOffset();

    if (gFailures > 0) {
        std::cout << gFailures << " EntityManager test(s) failed\n";
        return 1;
    }
    std::cout << "all EntityManager tests passed\n";
    return 0;
}
