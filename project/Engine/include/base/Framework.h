#pragma once

#include <fstream>
#include <memory>
#include <string>

class Audio;
class DirectXCommon;
class ImGuiManager;
class Input;
class Object3dCommon;
class SrvManager;
class TextureManager;
class WinApp;

// ウィンドウ・描画・入力・音声とゲームループを管理する共通基盤。
// ゲーム固有のクラスやアセットには依存しない。
class Framework {
public:
	Framework();
	virtual ~Framework();
	Framework(const Framework&) = delete;
	Framework& operator=(const Framework&) = delete;

	// 仮想関数を通して派生クラスの初期化・更新・描画・終了を呼ぶ。
	int Run();
	virtual void Initialize();
	virtual void Finalize();
	virtual void Update();
	virtual void Draw() = 0;
	virtual bool IsEndRequest() const { return endRequested_; }

protected:
	void RequestEnd(int exitCode = 0);
	void WriteLog(const std::string& message);
	void EndUpdate();
	void BeginDraw();
	void EndDraw();
	void WaitForGPU();

	// 所有権は Framework に置き、派生クラスには利用のための参照だけを渡す。
	DirectXCommon& GetDirectXCommon() { return *directXCommon_; }
	ImGuiManager& GetImGuiManager() { return *imguiManager_; }
	Input& GetInput() { return *input_; }
	Audio& GetAudio() { return *audio_; }
	TextureManager& GetTextureManager() { return *textureManager_; }
	Object3dCommon& GetObject3dCommon() { return *objectCommon_; }

private:
	std::ofstream logStream_;
	std::unique_ptr<WinApp> winApp_;
	std::unique_ptr<DirectXCommon> directXCommon_;
	std::unique_ptr<SrvManager> srvManager_;
	std::unique_ptr<ImGuiManager> imguiManager_;
	std::unique_ptr<Input> input_;
	std::unique_ptr<Audio> audio_;
	std::unique_ptr<TextureManager> textureManager_;
	std::unique_ptr<Object3dCommon> objectCommon_;
	bool graphicsInitialized_ = false;
	bool imguiFrameStarted_ = false;
	bool endRequested_ = false;
	int exitCode_ = 0;
};
