#pragma once

#include <array>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <utility>
#include <vector>

#include <SFML/Graphics/RenderStates.hpp>
#include <SFML/Graphics/Shader.hpp>
#include <SFML/Graphics/Vertex.hpp>
#include <SFML/Graphics/VertexArray.hpp>
#include <SFML/System/Clock.hpp>

#include "EntityManager.h"
#include "LocationComponent.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include "SystemManager.h"
#include "WindowManager.h"

namespace ECSEngine {

namespace SpriteSystemDetail {

// AI-assisted fallback for shader-disabled sprite batches.
inline sf::Shader* ShaderForBatch(sf::Shader* shader, bool shadersAvailable) {
    return shadersAvailable ? shader : nullptr;
}

inline Point2D ParallaxOffset(const Point2D& cameraCenter, const Point2D& cameraStart,
                              float factor) {
    const float cameraDeltaX = cameraCenter.x - cameraStart.x;
    // layers only scroll sideways
    return Point2D((1.0f - factor) * cameraDeltaX, 0.0f);
}

// moves to the next frame when due
inline void AdvanceAnimation(SpriteComponent& sprite) {
    if (sprite.animationFrames.empty()) {
        return;
    }

    sprite.animationTicks++;
    if (sprite.animationTicks < sprite.ticksPerFrame) {
        return;
    }
    sprite.animationTicks = 0;

    // after the last frame, loop back
    sprite.currentFrame++;
    if (sprite.currentFrame >= sprite.animationFrames.size()) {
        sprite.currentFrame = 0;
    }
    sprite.textureID = sprite.animationFrames[sprite.currentFrame];
}

inline std::array<sf::Vertex, 6> BuildQuad(const Rect& drawRect, const sf::IntRect& texRect,
                                           bool flipX, const sf::Color& tint) {
    const float left = drawRect.topLeft.x;
    const float top = drawRect.topLeft.y;
    const float right = left + drawRect.width;
    const float bottom = top + drawRect.height;
    const float textureLeft = static_cast<float>(texRect.position.x);
    const float textureRight =
        static_cast<float>(texRect.position.x + texRect.size.x);
    const float textureTop = static_cast<float>(texRect.position.y);
    const float textureBottom =
        static_cast<float>(texRect.position.y + texRect.size.y);
    const float leftU = flipX ? textureRight : textureLeft;
    const float rightU = flipX ? textureLeft : textureRight;

    return {{
        {{left, top}, tint, {leftU, textureTop}},
        {{left, bottom}, tint, {leftU, textureBottom}},
        {{right, bottom}, tint, {rightU, textureBottom}},
        {{left, top}, tint, {leftU, textureTop}},
        {{right, bottom}, tint, {rightU, textureBottom}},
        {{right, top}, tint, {rightU, textureTop}},
    }};
}

}  // namespace SpriteSystemDetail

template <typename... Components>
class SpriteSystem : public System<Components...> {
private:
    using ShaderBatches =
        std::map<sf::Shader*, sf::VertexArray, std::less<sf::Shader*>>;

    std::map<int, ShaderBatches> mLayerBuffers;
    std::map<int, float> mLayerParallaxFactors;
    Point2D mCameraStart;
    bool mHasCameraStart{};
    std::size_t mDrawCallCount{};
    sf::Clock mClock;
    std::vector<sf::Shader*> mTimedShaders;

    // true if shader reads the time
    bool UsesTime(sf::Shader* shader) const {
        for (size_t i = 0; i < mTimedShaders.size(); i++) {
            if (mTimedShaders[i] == shader) {
                return true;
            }
        }
        return false;
    }

public:
    explicit SpriteSystem(std::map<int, float> layerParallaxFactors = {},
                          std::vector<sf::Shader*> timedShaders = {})
        : mLayerParallaxFactors(std::move(layerParallaxFactors)), mTimedShaders(timedShaders) {}

    // Returns this system's stable name.
    const std::string& GetName() const override {
        static std::string name("SpriteSystem");
        return name;
    }

    // draws without changing any state
    bool IsDrawSystem() const override { return true; }

    // Draws registered sprites in storage order, transforming world-space sprites via the camera.
    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        // AI-assisted vertex batching for issue #5.
        EntityManager<Components...>& entities = scene->GetEntityManager();
        SpriteManager& spriteManager = engine->GetSpriteManager();
        WindowManager& windowManager = scene->GetWindowManager();
        std::shared_ptr<sf::RenderWindow> window = windowManager.GetWindow();
        ComponentStorage<SpriteComponent>& sprites =
            entities.template GetComponentStorage<SpriteComponent>();
        const Point2D cameraCenter = windowManager.GetWorldCenter();
        if (!mHasCameraStart) {
            mCameraStart = cameraCenter;
            mHasCameraStart = true;
        }
        const bool shadersAvailable = sf::Shader::isAvailable();
        mDrawCallCount = 0;
        for (auto& layerBatches : mLayerBuffers) {
            for (auto& shaderBatch : layerBatches.second) {
                shaderBatch.second.clear();
            }
        }

        // Build sprite geometry before drawing, keeping shared sprite objects immutable.
        for (size_t i = 0; i < sprites.Size(); i++) {
            if (!sprites.IsValid(i)) {
                continue;
            }

            EntityID owner = sprites.GetOwner(i);
            if (!entities.template HasComponent<LocationComponent>(owner)) {
                continue;
            }

            // bounds are relative to the location
            SpriteComponent& spriteComponent = sprites.Get(i);
            SpriteSystemDetail::AdvanceAnimation(spriteComponent);
            Point2D location = entities.template GetComponent<LocationComponent>(owner).loc;
            Rect drawRect = spriteComponent.bounds;
            drawRect.topLeft.x += location.x;
            drawRect.topLeft.y += location.y;

            // world sprites follow the camera
            if (spriteComponent.worldSpace) {
                const auto factor = mLayerParallaxFactors.find(spriteComponent.layer);
                const float parallaxFactor =
                    factor == mLayerParallaxFactors.end() ? 1.0f : factor->second;
                const Point2D offset =
                    SpriteSystemDetail::ParallaxOffset(cameraCenter, mCameraStart,
                                                       parallaxFactor);
                drawRect.topLeft.x += offset.x;
                drawRect.topLeft.y += offset.y;
                drawRect = windowManager.WorldToWindow(drawRect);
            }

            const sf::IntRect source =
                spriteManager.GetSprite(spriteComponent.textureID).getTextureRect();
            const auto quad = SpriteSystemDetail::BuildQuad(
                drawRect, source, spriteComponent.flipX, spriteComponent.tint);
            sf::Shader* shader =
                SpriteSystemDetail::ShaderForBatch(spriteComponent.shader, shadersAvailable);
            sf::VertexArray& batch = mLayerBuffers[spriteComponent.layer][shader];
            // new arrays start as points
            batch.setPrimitiveType(sf::PrimitiveType::Triangles);
            for (const sf::Vertex& vertex : quad) {
                batch.append(vertex);
            }
        }

        sf::RenderStates states;
        states.texture = &spriteManager.GetTexture();
        const float elapsedTime = mClock.getElapsedTime().asSeconds();
        for (const auto& layerBatches : mLayerBuffers) {
            for (const auto& shaderBatch : layerBatches.second) {
                sf::Shader* shader = shaderBatch.first;
                const sf::VertexArray& vertices = shaderBatch.second;
                if (vertices.getVertexCount() == 0) {
                    continue;
                }
                if (shader != nullptr) {
                    shader->setUniform("texture", sf::Shader::CurrentTexture);
                }

                // only some shaders read the time
                if (shader != nullptr && UsesTime(shader)) {
                    shader->setUniform("time", elapsedTime);
                }
                states.shader = shader;
                window->draw(vertices, states);
                ++mDrawCallCount;
            }
        }
        return kContinue;
    }

    std::size_t GetDrawCallCount() const { return mDrawCallCount; }
};

}  // namespace ECSEngine
