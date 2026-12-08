#pragma once

#include <algorithm>

#include "CameraComponent.h"
#include "CameraFollowerComponent.h"
#include "CameraShakeComponent.h"
#include "CollisionComponent.h"
#include "Entity.h"
#include "EntityManager.h"
#include "LocationComponent.h"
#include "MovementComponent.h"
#include "RespawnComponent.h"
#include "SystemManager.h"
#include "WindowManager.h"

namespace ECSEngine {

namespace CameraSystemDetail {

constexpr float kHardMargin = 0.1f;
constexpr float kSoftMargin = 0.3f;
constexpr float kDefaultFollowSpeed = 0.1f;

// how far ahead in pixels
const float kLookAheadDistance = 448.0f;
// share of gap closed per frame
const float kLookAheadSpeed = 0.05f;
// slower than this counts as still
const float kLookAheadMinSpeed = 1.0f;

// edge size as screen fraction
const float kVerticalEdge = 0.2f;
// share of height gap closed per frame
const float kVerticalSpeed = 0.08f;
// player sits this far below center
const float kHighGroundOffset = 64.0f;

inline float TrackHorizontalPosition(float cameraX, float targetX, float worldUnitsPerPixel,
                                     float screenWidth, float followSpeed) {
    if (worldUnitsPerPixel <= 0.0f || screenWidth <= 0.0f) {
        return cameraX;
    }

    const float screenCenter = screenWidth / 2.0f;
    const float targetScreenX =
        screenCenter + (targetX - cameraX) / worldUnitsPerPixel;
    const float targetScreenRatio = targetScreenX / screenWidth;

    float desiredRatio = targetScreenRatio;
    bool hardCorrection = false;
    if (targetScreenRatio < kHardMargin) {
        desiredRatio = kHardMargin;
        hardCorrection = true;
    } else if (targetScreenRatio > 1.0f - kHardMargin) {
        desiredRatio = 1.0f - kHardMargin;
        hardCorrection = true;
    } else if (targetScreenRatio < kSoftMargin) {
        desiredRatio = kSoftMargin;
    } else if (targetScreenRatio > 1.0f - kSoftMargin) {
        desiredRatio = 1.0f - kSoftMargin;
    } else {
        return cameraX;
    }

    const float desiredCameraX =
        targetX - (desiredRatio * screenWidth - screenCenter) * worldUnitsPerPixel;
    if (hardCorrection) {
        return desiredCameraX;
    }

    const float followFactor =
        std::clamp(followSpeed > 0.0f ? followSpeed : kDefaultFollowSpeed, 0.0f, 1.0f);
    return cameraX + (desiredCameraX - cameraX) * followFactor;
}

// slowly lead in the moving direction
inline float UpdateLookAhead(float lookAhead, float velocityX) {
    // keep the current lead when still
    float goal = lookAhead;
    if (velocityX > kLookAheadMinSpeed) {
        goal = kLookAheadDistance;
    }
    if (velocityX < -kLookAheadMinSpeed) {
        goal = -kLookAheadDistance;
    }

    // move a small step toward goal
    float step = (goal - lookAhead) * kLookAheadSpeed;
    return lookAhead + step;
}

// keep player away from top and bottom
inline float TrackVerticalPosition(float restY, float targetY, float viewHeight) {
    // distance from edge that triggers follow
    float edgeDistance = viewHeight * kVerticalEdge;

    // move up past the top limit
    float viewTop = restY - viewHeight / 2.0f;
    float topLimit = viewTop + edgeDistance;
    if (targetY < topLimit) {
        float overshoot = topLimit - targetY;
        return restY - overshoot;
    }

    // move down past the bottom limit
    float viewBottom = restY + viewHeight / 2.0f;
    float bottomLimit = viewBottom - edgeDistance;
    if (targetY > bottomLimit) {
        float overshoot = targetY - bottomLimit;
        return restY + overshoot;
    }

    // otherwise stay at rest height
    return restY;
}

inline Point2D AdvanceShake(CameraShakeComponent& shake) {
    if (shake.frameLimit <= 0) {
        return Point2D{};
    }
    const float direction = shake.frameLimit % 2 == 0 ? 1.0f : -1.0f;
    --shake.frameLimit;
    return Point2D(direction * shake.offset.x, direction * shake.offset.y);
}

}  // namespace CameraSystemDetail

template <typename... Components>
class CameraSystem : public System<Components...> {
public:
    // Returns this system's stable name.
    const std::string& GetName() const override {
        static std::string name = "CameraSystem";
        return name;
    }

    // Tracks camera targets and advances any active shake for one frame.
    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        using namespace CameraSystemDetail;

        EntityManager<Components...>& entities = scene->GetEntityManager();
        WindowManager& windowManager = scene->GetWindowManager();
        const Rect windowBounds = windowManager.GetWindowBounds();
        const float screenWidth = windowBounds.width;

        for (const Entity& entity : entities) {
            const EntityID cameraID = entity.GetID();
            if (!entities.IsEntityIDValid(cameraID) ||
                !entities.template HasComponent<CameraComponent>(cameraID) ||
                !entities.template HasComponent<CameraFollowerComponent>(cameraID)) {
                continue;
            }

            CameraComponent& camera =
                entities.template GetComponent<CameraComponent>(cameraID);
            const EntityID targetID =
                entities.template GetComponent<CameraFollowerComponent>(cameraID).entityID;
            if (!entities.IsEntityIDValid(targetID) ||
                !entities.template HasComponent<LocationComponent>(targetID)) {
                continue;
            }

            if (camera.worldUnitsPerPixel > 0.0f) {
                windowManager.SetWorldScale(camera.worldUnitsPerPixel);
            } else {
                camera.worldUnitsPerPixel = windowManager.GetWorldScale();
            }

            // respawn puts the camera back
            if (entities.template HasComponent<RespawnComponent>(targetID)) {
                RespawnComponent& respawn =
                    entities.template GetComponent<RespawnComponent>(targetID);
                if (respawn.justRespawned) {
                    camera.position = camera.startPosition;
                    camera.lookAhead = kLookAheadDistance;
                    respawn.justRespawned = false;
                }
            }

            const LocationComponent& targetLocation =
                entities.template GetComponent<LocationComponent>(targetID);
            float targetX = targetLocation.loc.x;
            if (entities.template HasComponent<CollisionComponent>(targetID)) {
                const Rect& targetBounds =
                    entities.template GetComponent<CollisionComponent>(targetID).collisionBox;
                targetX += targetBounds.topLeft.x + targetBounds.width / 2.0f;
            }

            // lead in the moving direction
            if (entities.template HasComponent<MovementComponent>(targetID)) {
                float velocityX =
                    entities.template GetComponent<MovementComponent>(targetID).velocity.x;
                camera.lookAhead = UpdateLookAhead(camera.lookAhead, velocityX);
            }
            targetX += camera.lookAhead;

            camera.position.x =
                TrackHorizontalPosition(camera.position.x, targetX,
                                        camera.worldUnitsPerPixel, screenWidth, camera.speed);

            // find the player center height
            float targetY = targetLocation.loc.y;
            if (entities.template HasComponent<CollisionComponent>(targetID)) {
                Rect targetBox =
                    entities.template GetComponent<CollisionComponent>(targetID).collisionBox;
                targetY += targetBox.topLeft.y;
                targetY += targetBox.height / 2.0f;
            }

            // in the air keep the height
            float goalY = camera.position.y;
            if (entities.template HasComponent<CollisionComponent>(targetID) &&
                entities.template GetComponent<CollisionComponent>(targetID).onGround) {
                // standing up high raises the camera
                goalY = camera.startPosition.y;
                float highGoal = targetY + kHighGroundOffset;
                if (highGoal < goalY) {
                    goalY = highGoal;
                }
            }
            camera.position.y += (goalY - camera.position.y) * kVerticalSpeed;

            // follow only near top or bottom
            float viewHeight = windowBounds.height * camera.worldUnitsPerPixel;
            camera.position.y = TrackVerticalPosition(camera.position.y, targetY, viewHeight);

            Point2D shakeOffset{};
            if (entities.template HasComponent<CameraShakeComponent>(cameraID)) {
                CameraShakeComponent& shake =
                    entities.template GetComponent<CameraShakeComponent>(cameraID);
                shakeOffset = AdvanceShake(shake);
            }

            windowManager.SetWorldCenter(
                Point2D(camera.position.x + shakeOffset.x, camera.position.y + shakeOffset.y));
        }

        return kContinue;
    }
};

}  // namespace ECSEngine
