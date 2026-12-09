#ifndef SCENE_H
#define SCENE_H

#include "EntityManager.h"
#include "ShaderManager.h"
#include "SystemManager.h"
#include "WindowManager.h"

namespace ECSEngine {

template <typename... Components>
class EngineView;

template <typename... T>
class ECSEngine;

enum tSceneReturn {
	kSceneContinue, kSceneDone
};

template <typename... Components>
class SceneView {
public:
	virtual ~SceneView() = default;

	// Return managers owned by this scene; references last until scene destruction.
	virtual EntityManager<Components...> &GetEntityManager() = 0;
	virtual WindowManager &GetWindowManager() = 0;
	virtual SystemManager<Components...> &GetSystemManager() = 0;
	virtual ShaderManager &GetShaderManager() = 0;
	virtual tSceneReturn DoOneFrame(EngineView<Components...> *engine) = 0;
	// true if scene below shows through
	virtual bool DrawsSceneBelow() = 0;
	// sets whether scene below shows through
	virtual void SetDrawsSceneBelow(bool drawsSceneBelow) = 0;
};

template <typename... Components>
class ECSScene : public SceneView<Components...>
{
public:
	EntityManager<Components...> &GetEntityManager() override
	{
		return mEntityManager;
	}
	WindowManager &GetWindowManager() override
	{
		return mWindowManager;
	}
	SystemManager<Components...> &GetSystemManager() override
	{
		return mSystemManager;
	}
	ShaderManager &GetShaderManager() override
	{
		return mShaderManager;
	}
	[[nodiscard]] tSceneReturn DoOneFrame(EngineView<Components...> *engine) override
	{
		if (mSystemManager.Run(engine, this) == kExit)
			return kSceneDone;
		return kSceneContinue;
	}
	bool DrawsSceneBelow() override
	{
		return mDrawsSceneBelow;
	}
	void SetDrawsSceneBelow(bool drawsSceneBelow) override
	{
		mDrawsSceneBelow = drawsSceneBelow;
	}
private:
	template <typename... T>
	friend class ECSEngine;
	ECSScene(WindowManager &windowManager)
	:mWindowManager(windowManager.GetWindow())
	{}
	EntityManager<Components...> mEntityManager;
	SystemManager<Components...> mSystemManager;
	ShaderManager mShaderManager;
	WindowManager mWindowManager;
	bool mDrawsSceneBelow = false;
};

}  // namespace ECSEngine

#endif  // SCENE_H
