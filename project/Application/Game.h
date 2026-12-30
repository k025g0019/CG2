#pragma once

#include <cstdint>
#include <memory>

#include "Application/ModelScene.h"
#include "audio/Audio.h"
#include "base/Framework.h"

// ゲーム固有のシーンと BGM を管理する。共通基盤は Framework に任せる。
class Game : public Framework {
public:
	Game();
	~Game() override;
	void Initialize() override;
	void Finalize() override;
	void Update() override;
	void Draw() override;

private:
	std::unique_ptr<ModelScene> scene_;
	ModelScene::Settings sceneSettings_;
	uint32_t bgmVoiceHandle_ = Audio::kInvalidVoiceHandle;
};
