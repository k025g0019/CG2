#pragma once

#include <array>
#include <memory>

#include "3d/Object3d.h"
#include "Application/SpriteScene.h"
#include "base/Camera.h"

class DirectXCommon;
class Input;
class Model;
class Object3dCommon;
class TextureManager;

// モデル・ライト・カメラ・スプライトの確認用シーン。
// ゲーム全体の進行やウィンドウの生成は担当しない。
class ModelScene {
public:
	struct Settings {
		float cameraRotateSpeed = 0.02f;
		float cameraMoveSpeed = 0.1f;
	};

	bool Initialize(DirectXCommon* dxCommon, TextureManager* textures,
		Object3dCommon* objectCommon, const Settings& settings);
	void Update(Input& input, bool keyboardCaptured);
	void Draw(ID3D12GraphicsCommandList* commandList);
	void Finalize();

private:
	bool InitializeObjects(ID3D12Device* device);
	void InitializeLights();
	void UpdateCamera(Input& input);
	void DrawLightSettings();

	Object3dCommon* objectCommon_ = nullptr; // Framework が所有する共通描画設定。
	std::shared_ptr<const Model> planeModel_;
	std::shared_ptr<const Model> fenceModel_;
	std::array<Object3d, 3> objects_;
	SpriteScene spriteScene_;
	Camera camera_;
	Settings settings_;
	bool useFenceForFirstObject_ = false;
	bool initialized_ = false;
};
