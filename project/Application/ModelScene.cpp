#include "Application/ModelScene.h"

#include "3d/LightGroup.h"
#include "3d/Object3dCommon.h"
#include "base/DirectXCommon.h"
#include "debug/Imgui.h"
#include "input/Input.h"

bool ModelScene::Initialize(DirectXCommon* dxCommon, TextureManager* textures,
	Object3dCommon* objectCommon, const Settings& settings) {
	if (dxCommon == nullptr || textures == nullptr || objectCommon == nullptr || objectCommon_ != nullptr) {
		return false;
	}
	objectCommon_ = objectCommon;
	settings_ = settings;
	InitializeLights();
	if (!InitializeObjects(dxCommon->GetDevice())) {
		return false;
	}
	spriteScene_.Initialize(dxCommon, textures);
	camera_.SetTranslate({0.0f, 0.0f, -10.0f});
	camera_.SetRotate({0.0f, 0.0f, 0.0f});
	camera_.Update();
	initialized_ = true;
	return true;
}

void ModelScene::InitializeLights() {
	LightGroup& lights = objectCommon_->GetDefaultLightGroup();
	PointLightData pointLight{};
	pointLight.position = {-5.0f, 2.0f, -2.0f};
	pointLight.color = {1.0f, 0.65f, 0.35f, 1.0f};
	pointLight.intensity = 3.0f;
	pointLight.range = 7.0f;
	lights.AddPointLight(pointLight);

	SpotLightData spotLight{};
	spotLight.position = {0.0f, 3.0f, -3.0f};
	spotLight.direction = {0.0f, -0.5f, 1.0f};
	spotLight.color = {0.35f, 0.55f, 1.0f, 1.0f};
	spotLight.intensity = 4.0f;
	spotLight.range = 10.0f;
	const int32_t spotIndex = lights.AddSpotLight(spotLight);
	if (spotIndex >= 0) {
		lights.SetSpotLightAngle(spotIndex, {});
	}
	lights.Update();
}

bool ModelScene::InitializeObjects(ID3D12Device* device) {
	planeModel_ = objectCommon_->LoadModel("resources/obj/axis.obj");
	fenceModel_ = objectCommon_->LoadModel("resources/obj/multiMesh.obj");
	if (!planeModel_ || !fenceModel_) {
		return false;
	}
	if (!objects_[0].Initialize(device, planeModel_) || !objects_[1].Initialize(device, fenceModel_)
		|| !objects_[2].Initialize(device, planeModel_)) {
		return false;
	}
	objects_[0].SetPosition({-5.0f, 0.0f, 0.0f});
	objects_[1].SetPosition({0.0f, 0.0f, 0.0f});
	objects_[2].SetPosition({5.0f, 0.0f, 0.0f});
	for (Object3d& object : objects_) {
		object.SetScale({1.0f, 1.0f, 1.0f});
		object.SetShininess(32.0f);
		object.SetSpecularStrength(0.5f);
	}
	// 右のモデルだけ Y 方向へ伸ばし、法線補正後のハイライトを確認する。
	objects_[2].SetScale({1.0f, 1.5f, 1.0f});
	return true;
}

void ModelScene::Update(Input& input, bool keyboardCaptured) {
	if (!initialized_) {
		return;
	}
	if (!keyboardCaptured) {
		if (input.TriggerKey(DIK_F2)) {
			spriteScene_.ToggleVisible();
		}
		if (input.TriggerKey(DIK_F3)) {
			useFenceForFirstObject_ = !useFenceForFirstObject_;
			objects_[0].SetModel(useFenceForFirstObject_ ? fenceModel_ : planeModel_);
		}
		UpdateCamera(input);
	}
	camera_.Update();
	for (Object3d& object : objects_) {
		object.Update(camera_.GetViewProjectionMatrix());
	}
	DrawLightSettings();
	spriteScene_.Update();
	// UI で編集したライトを、そのフレームの描画前に GPU へ反映する。
	LightGroup& lights = objectCommon_->GetDefaultLightGroup();
	lights.SetCameraPosition(camera_.GetTranslate());
	lights.Update();
}

void ModelScene::UpdateCamera(Input& input) {
	Vector3 rotation = camera_.GetRotate();
	if (input.PushKey(DIK_LEFT)) {
		rotation.y -= settings_.cameraRotateSpeed;
	}
	if (input.PushKey(DIK_RIGHT)) {
		rotation.y += settings_.cameraRotateSpeed;
	}
	if (input.PushKey(DIK_UP)) {
		rotation.x -= settings_.cameraRotateSpeed;
	}
	if (input.PushKey(DIK_DOWN)) {
		rotation.x += settings_.cameraRotateSpeed;
	}
	camera_.SetRotate(rotation);

	Vector3 position = camera_.GetTranslate();
	if (input.PushKey(DIK_A)) {
		position.x -= settings_.cameraMoveSpeed;
	}
	if (input.PushKey(DIK_D)) {
		position.x += settings_.cameraMoveSpeed;
	}
	if (input.PushKey(DIK_Q)) {
		position.y += settings_.cameraMoveSpeed;
	}
	if (input.PushKey(DIK_E)) {
		position.y -= settings_.cameraMoveSpeed;
	}
	if (input.PushKey(DIK_W)) {
		position.z += settings_.cameraMoveSpeed;
	}
	if (input.PushKey(DIK_S)) {
		position.z -= settings_.cameraMoveSpeed;
	}
	camera_.SetTranslate(position);

	if (input.TriggerKey(DIK_RETURN)) {
		camera_.SetRotate({0.0f, 0.0f, 0.0f});
		camera_.SetTranslate({0.0f, 0.0f, 0.0f});
	}
}

void ModelScene::DrawLightSettings() {
#ifdef USE_IMGUI
	if (ImGui::Begin("Light Settings")) {
		if (PointLightData* light = objectCommon_->GetDefaultLightGroup().GetPointLight(0)) {
			ImGui::DragFloat3("Point position", &light->position.x, 0.1f);
			ImGui::DragFloat("Point intensity", &light->intensity, 0.1f, 0.0f);
			ImGui::DragFloat("Point range", &light->range, 0.1f, 0.1f);
		}
	}
	ImGui::End();
#endif
}

void ModelScene::Draw(ID3D12GraphicsCommandList* commandList) {
	if (!initialized_) {
		return;
	}
	for (const Object3d& object : objects_) {
		objectCommon_->ApplyDrawSettings(commandList);
		object.Draw(commandList);
	}
	spriteScene_.Draw();
}

void ModelScene::Finalize() {
	// 初期化途中の失敗時も、作成済みのリソースだけを安全に解放できる。
	spriteScene_.Finalize();
	objects_ = {};
	planeModel_.reset();
	fenceModel_.reset();
	objectCommon_ = nullptr;
	useFenceForFirstObject_ = false;
	initialized_ = false;
}
