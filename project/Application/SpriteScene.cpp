#include "Application/SpriteScene.h"

#include "base/WinApp.h"
#include "debug/Imgui.h"
#include "debug/Logger.h"

void SpriteScene::Initialize(DirectXCommon* dxCommon, TextureManager* textureManager) {
	spriteCommon_.Initialize(dxCommon);
	sprite_.Initialize(&spriteCommon_, textureManager, "resources/uvChecker.png");
	sprite_.SetPosition({320.0f, 360.0f});
	sprite_.SetSize({256.0f, 256.0f});
	sprite_.SetAnchorPoint({0.5f, 0.5f});
	Logger::Log("Chapter 07: sprite scene initialized.\n");
}

void SpriteScene::Update() {
#ifdef USE_IMGUI
	ImGui::SetNextWindowPos({800.0f, 24.0f}, ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize({440.0f, 400.0f}, ImGuiCond_FirstUseEver);
	if (ImGui::Begin("Sprite Settings")) {
		ImGui::TextUnformatted("Hello, world!");
		ImGui::Text("%.1f FPS", ImGui::GetIO().Framerate);
		ImGui::Checkbox("Show sprite (F2)", &visible_);
		// getterの値を編集し、setterでSpriteへ返す。GPUバッファへの反映は最後に行う。
		Vector2 position = sprite_.GetPosition();
		// 短絡評価で片方のスライダーが描画されなくなるのを防ぐため、別々に呼ぶ。
		const bool changedX = ImGui::SliderFloat("Position X", &position.x, 0.0f,
			static_cast<float>(WinApp::kClientWidth));
		const bool changedY = ImGui::SliderFloat("Position Y", &position.y, 0.0f,
			static_cast<float>(WinApp::kClientHeight));
		if (changedX || changedY) {
			sprite_.SetPosition(position);
		}
		Vector2 size = sprite_.GetSize();
		// Ctrl+クリックで数値を直接入力した場合も、サイズを正の範囲に保つ。
		if (ImGui::SliderFloat2("Size", &size.x, 1.0f,
			static_cast<float>(WinApp::kClientHeight), "%.1f", ImGuiSliderFlags_AlwaysClamp)) {
			sprite_.SetSize(size);
		}
		float rotation = sprite_.GetRotation();
		if (ImGui::SliderAngle("Rotation", &rotation)) {
			sprite_.SetRotation(rotation);
		}
		Vector4 color = sprite_.GetColor();
		if (ImGui::ColorEdit4("Color", &color.x)) {
			sprite_.SetColor(color);
		}
		ImGui::Checkbox("Show ImGui demo", &showDemoWindow_);
	}
	ImGui::End();
	if (showDemoWindow_) {
		ImGui::ShowDemoWindow(&showDemoWindow_);
	}
#endif
	sprite_.Update();
}

void SpriteScene::Draw() {
	if (visible_) {
		spriteCommon_.CommonSetting();
		sprite_.Draw();
	}
}

void SpriteScene::Finalize() {
	sprite_.Finalize();
	spriteCommon_.Finalize();
}
