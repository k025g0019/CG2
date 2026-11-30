#pragma once

class DirectXCommon;
class SrvManager;
class WinApp;

#ifdef USE_IMGUI
#pragma warning(push, 0)
#include <imgui.h>
#include <imgui_impl_dx12.h>
#include <imgui_impl_win32.h>
#pragma warning(pop)
#endif

// Releaseでは全関数が何もしない。描画基盤はImGuiへ依存させない。
class ImGuiManager {
public:
	ImGuiManager() = default;
	ImGuiManager(const ImGuiManager&) = delete;
	ImGuiManager& operator=(const ImGuiManager&) = delete;
	void Initialize(WinApp* winApp, DirectXCommon* dxCommon, SrvManager* srvManager);
	// 最終フレームのGPU処理完了後、SrvManagerとDirectXCommonより先に呼ぶ。
	void Finalize();
	void Begin();
	void End();
	void Draw();
	bool WantsKeyboard() const;

private:
	DirectXCommon* dxCommon_ = nullptr;
};
