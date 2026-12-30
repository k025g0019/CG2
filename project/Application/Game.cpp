#include "Application/Game.h"

#include <stdexcept>

#include "audio/Audio.h"
#include "base/DirectXCommon.h"
#include "debug/Imgui.h"
#include "input/Input.h"

Game::Game() = default;

Game::~Game() {
	Game::Finalize();
}

void Game::Initialize() {
	Framework::Initialize();
	if (IsEndRequest() || scene_) {
		return;
	}
	scene_ = std::make_unique<ModelScene>();
	if (!scene_->Initialize(&GetDirectXCommon(), &GetTextureManager(), &GetObject3dCommon(), sceneSettings_)) {
		throw std::runtime_error("Failed to initialize ModelScene.");
	}

	// アセット選択はゲーム側の責務。読み込んだデータは Audio が保持する。
	const uint32_t bgmSoundHandle = GetAudio().LoadSound("resources/sound/maou_19_12345.wav");
	if (bgmSoundHandle != Audio::kInvalidSoundHandle) {
		bgmVoiceHandle_ = GetAudio().PlaySounds(bgmSoundHandle, false, 1.0f);
	}
}

void Game::Update() {
	Framework::Update();
	if (IsEndRequest()) {
		return;
	}
	const bool keyboardCaptured = GetImGuiManager().WantsKeyboard();
	if (!keyboardCaptured && GetInput().TriggerKey(DIK_ESCAPE)) {
		RequestEnd();
	} else {
		scene_->Update(GetInput(), keyboardCaptured);
	}
	EndUpdate();
}

void Game::Draw() {
	if (IsEndRequest() || !scene_) {
		return;
	}
	BeginDraw();
	scene_->Draw(GetDirectXCommon().GetCommandList());
	EndDraw();
}

void Game::Finalize() {
	// GPU が参照するシーンのバッファは、処理完了を待ってから解放する。
	if (scene_) {
		WaitForGPU();
		scene_->Finalize();
		scene_.reset();
	}
	// 初期化途中の失敗時には Audio 自体がまだ存在しない場合もある。
	if (bgmVoiceHandle_ != Audio::kInvalidVoiceHandle) {
		GetAudio().StopSound(bgmVoiceHandle_);
		bgmVoiceHandle_ = Audio::kInvalidVoiceHandle;
	}
	Framework::Finalize();
}
