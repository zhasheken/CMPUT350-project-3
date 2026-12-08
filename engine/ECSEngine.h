#pragma once

#include <memory>
#include <optional>
#include <vector>

#include "CollisionComponent.h"
#include "Entity.h"
#include "EntityManager.h"
#include "FontManager.h"
#include "InputComponent.h"
#include "Keyboard.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "Scene.h"
#include "SoundManager.h"
#include "SpriteManager.h"
#include "SystemManager.h"
#include "WindowManager.h"
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>

namespace ECSEngine {

template <typename... Components>
class EngineView {
public:
    // Returns an engine-owned manager; references remain valid while the engine is alive.
    virtual SoundManager& GetSoundManager() = 0;

    // Returns an engine-owned manager; references remain valid while the engine is alive.
    virtual SpriteManager& GetSpriteManager() = 0;

    // returns the engine font manager
    virtual FontManager& GetFontManager() = 0;

    // returns the top scene
    virtual std::shared_ptr<SceneView<Components...>> GetScene() = 0;

    // creates an empty scene
    virtual std::shared_ptr<SceneView<Components...>> MakeScene() = 0;

    // queues a scene to be added
    virtual void AddScene(std::shared_ptr<SceneView<Components...>> scene) = 0;

    // removes the top scene
    virtual void PopScene() = 0;
};

template <typename... Components>
class ECSEngine : public EngineView<Components...> {
public:
    // creates the window and engine managers
    ECSEngine(unsigned int width, unsigned int height, const std::string& name);

    // Releases engine-owned managers and their resources.
    ~ECSEngine();

    // runs the top scene each frame
    void Run();

    // Returns the engine-owned sound manager; valid while this engine exists.
    SoundManager& GetSoundManager() override { return mSoundManager; }

    // Returns the engine-owned sprite manager; valid while this engine exists.
    SpriteManager& GetSpriteManager() override { return mSpriteManager; }

    // returns the engine font manager
    FontManager& GetFontManager() override { return mFontManager; }

	std::shared_ptr<SceneView<Components...>> GetScene() override
	{
		return mScenes.back();
	}
	std::shared_ptr<SceneView<Components...>> MakeScene() override
	{
		auto ptr = new ECSScene<Components...>(mWindowManager);
		return std::shared_ptr<ECSScene<Components...>>(ptr);
	}
	void AddScene(std::shared_ptr<SceneView<Components...>> scene) override
	{
		mNewScenes.push_back(scene);
	}
	void PopScene() override
	{
		mScenes.pop_back();
	}

private:
    SpriteManager mSpriteManager;
    SoundManager mSoundManager;
    FontManager mFontManager;
    WindowManager mWindowManager;

    // top scene is at the back
    std::vector<std::shared_ptr<SceneView<Components...>>> mScenes;
    // scenes waiting to be added
    std::vector<std::shared_ptr<SceneView<Components...>>> mNewScenes;
};

template <typename... Components>
ECSEngine<Components...>::ECSEngine(unsigned int width, unsigned int height,
                                    const std::string& name)
    : mWindowManager(width, height, name) {}

template <typename... Components>
ECSEngine<Components...>::~ECSEngine() {}

template <typename... Components>
void ECSEngine<Components...>::Run() {
    std::shared_ptr<sf::RenderWindow> window = mWindowManager.GetWindow();

    while (window->isOpen()) {
        // add new scenes to the stack
        for (size_t i = 0; i < mNewScenes.size(); i++) {
            mScenes.push_back(mNewScenes[i]);
        }
        mNewScenes.clear();

        if (mScenes.empty()) {
            break;
        }

        window->clear();

        std::shared_ptr<SceneView<Components...>> scene = GetScene();

        // draw the frozen scene below
        if (scene->DrawsSceneBelow() && mScenes.size() > 1) {
            std::shared_ptr<SceneView<Components...>> below = mScenes[mScenes.size() - 2];
            below->GetSystemManager().RunDrawSystems(this, below.get());
        }

        if (scene->DoOneFrame(this) == kSceneDone) {
            PopScene(); 
        }

        window->display();

    }
}

}  // namespace ECSEngine
