#include "debug/Imgui.h"

#include "base/DirectXCommon.h"
#include "base/SrvManager.h"
#include "base/WinApp.h"
#include <stdexcept>
#include <string>

void ImGuiManager::Initialize([[maybe_unused]] WinApp* winApp,
	[[maybe_unused]] DirectXCommon* dxCommon, [[maybe_unused]] SrvManager* srvManager) {
#ifdef USE_IMGUI
	if (winApp == nullptr || dxCommon == nullptr || srvManager == nullptr ||
		srvManager->GetDescriptorHeap() == nullptr || dxCommon_ != nullptr) {
		throw std::logic_error("ImGuiManager::Initialize: invalid initialization");
	}
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGui::StyleColorsDark();
	ImGuiStyle& style = ImGui::GetStyle();
	// 編集画面の文字と操作領域を、1280x720 のプレビューでも読める大きさにする。
	style.FontSizeBase = 18.0f;
	style.WindowPadding = {12.0f, 10.0f};
	style.FramePadding = {10.0f, 6.0f};
	style.ItemSpacing = {9.0f, 8.0f};
	style.Colors[ImGuiCol_Text] = {0.97f, 0.98f, 1.0f, 1.0f};
	style.Colors[ImGuiCol_TextDisabled] = {0.76f, 0.81f, 0.89f, 1.0f};
	// 通常の編集画面だけ背景のエフェクトを透かし、プルダウンは透かさない。
	style.Colors[ImGuiCol_WindowBg] = {0.055f, 0.075f, 0.11f, 0.85f};
	style.Colors[ImGuiCol_PopupBg] = {0.08f, 0.10f, 0.15f, 1.0f};
	style.Colors[ImGuiCol_FrameBg] = {0.16f, 0.20f, 0.27f, 1.0f};

	if (!ImGui_ImplWin32_Init(winApp->GetHwnd())) {
		ImGui::DestroyContext();
		throw std::runtime_error("ImGui: Win32 initialization failed");
	}
	ImGui_ImplDX12_InitInfo info{};
	info.Device = dxCommon->GetDevice();
	info.CommandQueue = dxCommon->GetCommandQueue();
	info.NumFramesInFlight = static_cast<int>(DirectXCommon::kSwapChainBufferCount);
	info.RTVFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
	info.DSVFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;
	info.SrvDescriptorHeap = srvManager->GetDescriptorHeap();
	info.UserData = srvManager;
	// 新しいフォントアトラスが複数のSRVを要求しても、他の画像と重ならない。
	info.SrvDescriptorAllocFn = [](ImGui_ImplDX12_InitInfo* initInfo,
		D3D12_CPU_DESCRIPTOR_HANDLE* cpu, D3D12_GPU_DESCRIPTOR_HANDLE* gpu) {
		auto* manager = static_cast<SrvManager*>(initInfo->UserData);
		const uint32_t index = manager->Allocate();
		*cpu = manager->GetCPUDescriptorHandle(index);
		*gpu = manager->GetGPUDescriptorHandle(index);
	};
	info.SrvDescriptorFreeFn = [](ImGui_ImplDX12_InitInfo* initInfo,
		D3D12_CPU_DESCRIPTOR_HANDLE cpu, D3D12_GPU_DESCRIPTOR_HANDLE) {
		static_cast<SrvManager*>(initInfo->UserData)->Free(cpu);
	};
	if (!ImGui_ImplDX12_Init(&info)) {
		ImGui_ImplWin32_Shutdown();
		ImGui::DestroyContext();
		throw std::runtime_error("ImGui: DX12 initialization failed");
	}
	ImGuiIO& io = ImGui::GetIO();
	// 日本語を表示できる Windows 標準フォントを使う。見つからない環境では英数字の標準フォントに戻す。
	ImFontConfig fontConfig{};
	fontConfig.SizePixels = style.FontSizeBase;
	ImFont* editorFont = nullptr;
	char windowsDirectory[MAX_PATH]{};
	const UINT directoryLength = GetWindowsDirectoryA(windowsDirectory, MAX_PATH);
	if (directoryLength > 0 && directoryLength < MAX_PATH) {
		const char* fontNames[] = {"meiryo.ttc", "YuGothM.ttc", "msgothic.ttc"};
		for (const char* fontName : fontNames) {
			const std::string fontPath = std::string(windowsDirectory) + "\\Fonts\\" + fontName;
			if (GetFileAttributesA(fontPath.c_str()) != INVALID_FILE_ATTRIBUTES) {
				editorFont = io.Fonts->AddFontFromFileTTF(fontPath.c_str(),
				                                          style.FontSizeBase, &fontConfig,
				                                          io.Fonts->GetGlyphRangesJapanese());
				if (editorFont != nullptr) {
					break;
				}
			}
		}
	}
	if (editorFont == nullptr) {
		io.Fonts->AddFontDefaultVector(&fontConfig);
	}
	io.Fonts->Build();

	dxCommon_ = dxCommon;
#endif
}

void ImGuiManager::Finalize() {
#ifdef USE_IMGUI
	if (dxCommon_ != nullptr) {
		ImGui_ImplDX12_Shutdown();
		ImGui_ImplWin32_Shutdown();
		ImGui::DestroyContext();
		dxCommon_ = nullptr;
	}
#endif
}

void ImGuiManager::Begin() {
#ifdef USE_IMGUI
	ImGui_ImplDX12_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();
#endif
}

void ImGuiManager::End() {
#ifdef USE_IMGUI
	ImGui::Render();
#endif
}

void ImGuiManager::Draw() {
#ifdef USE_IMGUI
	ImDrawData* drawData = ImGui::GetDrawData();
	if (drawData != nullptr && drawData->DisplaySize.x > 0.0f && drawData->DisplaySize.y > 0.0f) {
		// 固定解像度のバックバッファと、拡縮したウィンドウのUI座標を合わせる。
		drawData->FramebufferScale = {
			WinApp::kClientWidth / drawData->DisplaySize.x,
			WinApp::kClientHeight / drawData->DisplaySize.y
		};
		ImGui_ImplDX12_RenderDrawData(drawData, dxCommon_->GetCommandList());
	}
#endif
}

bool ImGuiManager::WantsKeyboard() const {
#ifdef USE_IMGUI
	return ImGui::GetIO().WantCaptureKeyboard;
#else
	return false;
#endif
}
