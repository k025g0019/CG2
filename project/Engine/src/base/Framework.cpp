#include "base/Framework.h"

#include <ctime>
#include <exception>
#include <filesystem>
#include <format>
#include <stdexcept>

#include "3d/Object3dCommon.h"
#include "audio/Audio.h"
#include "base/CrashHandler.h"
#include "base/DirectXCommon.h"
#include "base/SrvManager.h"
#include "base/TextureManager.h"
#include "base/WinApp.h"
#include "debug/Imgui.h"
#include "debug/Log.h"
#include "input/Input.h"

Framework::Framework() = default;

Framework::~Framework() {
	// Run を使わず、初期化の途中で所有者が破棄された場合も共通資源を解放する。
	Framework::Finalize();
}

int Framework::Run() {
	endRequested_ = false;
	exitCode_ = 0;
	try {
		Initialize();
		while (!IsEndRequest()) {
			Update();
			// ウィンドウ終了や初期化失敗の後には描画しない。
			if (IsEndRequest()) {
				break;
			}
			Draw();
		}
	} catch (const std::exception& error) {
		WriteLog(std::string("Game stopped: ") + error.what());
		RequestEnd(1);
	} catch (...) {
		WriteLog("Game stopped: unknown error.");
		RequestEnd(1);
	}

	// 例外や初期化失敗でも派生クラスの終了処理を経由する。
	Finalize();
	return exitCode_;
}

void Framework::Initialize() {
	if (winApp_) {
		return;
	}
	InstallCrashHandler();
	std::filesystem::create_directory("logs");
	const std::time_t now = std::time(nullptr);
	std::tm localTime{};
	localtime_s(&localTime, &now);
	const std::string logPath = std::format("logs/{:04}{:02}{:02}_{:02}{:02}{:02}.Log",
		localTime.tm_year + 1900, localTime.tm_mon + 1, localTime.tm_mday,
		localTime.tm_hour, localTime.tm_min, localTime.tm_sec);
	logStream_.open(logPath);
	if (!logStream_) {
		throw std::runtime_error("Failed to open the log file.");
	}

	winApp_ = std::make_unique<WinApp>();
	winApp_->Initialize();
	if (winApp_->GetHwnd() == nullptr) {
		throw std::runtime_error("Failed to create the window.");
	}
	directXCommon_ = std::make_unique<DirectXCommon>();
	directXCommon_->Initialize(winApp_.get());
	graphicsInitialized_ = true;
	srvManager_ = std::make_unique<SrvManager>();
	srvManager_->Initialize(directXCommon_.get());
	imguiManager_ = std::make_unique<ImGuiManager>();
	imguiManager_->Initialize(winApp_.get(), directXCommon_.get(), srvManager_.get());
	input_ = std::make_unique<Input>();
	input_->Initialize(winApp_.get());
	audio_ = std::make_unique<Audio>();
	if (!audio_->Initialize()) {
		WriteLog("Audio initialization failed. Sound is disabled.");
	}
	textureManager_ = std::make_unique<TextureManager>();
	textureManager_->Initialize(directXCommon_.get(), srvManager_.get());
	objectCommon_ = std::make_unique<Object3dCommon>();
	if (!objectCommon_->Initialize(directXCommon_->GetDevice(), textureManager_.get(),
		directXCommon_->GetDXCUtils(), directXCommon_->GetDXCCompiler(), directXCommon_->GetIncludeHandler())) {
		throw std::runtime_error("Failed to initialize Object3dCommon.");
	}
	WriteLog("Framework initialized.");
}

void Framework::Update() {
	if (IsEndRequest()) {
		return;
	}
	if (winApp_->ProcessMessage()) {
		RequestEnd();
		return;
	}
	input_->Update();
	audio_->Update();
	imguiManager_->Begin();
	imguiFrameStarted_ = true;
}

void Framework::EndUpdate() {
	if (imguiFrameStarted_) {
		imguiManager_->End();
		imguiFrameStarted_ = false;
	}
}

void Framework::BeginDraw() {
	directXCommon_->PreDraw();
	srvManager_->PreDraw();
}

void Framework::EndDraw() {
	imguiManager_->Draw();
	directXCommon_->PostDraw();
}

void Framework::WaitForGPU() {
	if (graphicsInitialized_) {
		directXCommon_->WaitForGPU();
	}
}

void Framework::Finalize() {
	EndUpdate();
	WaitForGPU();
	// シーンは派生クラスで先に破棄する。共有データは利用者より後に解放する。
	if (objectCommon_) {
		objectCommon_->Finalize();
		objectCommon_.reset();
	}
	if (textureManager_) {
		textureManager_->Finalize();
		textureManager_.reset();
	}
	if (imguiManager_) {
		imguiManager_->Finalize();
		imguiManager_.reset();
	}
	if (srvManager_) {
		srvManager_->Finalize();
		srvManager_.reset();
	}
	if (audio_) {
		audio_->Finalize();
		audio_.reset();
	}
	input_.reset();
	if (directXCommon_) {
		directXCommon_->Finalize();
		directXCommon_.reset();
	}
	graphicsInitialized_ = false;
	if (winApp_) {
		winApp_->Finalize();
		winApp_.reset();
	}
	if (logStream_.is_open()) {
		logStream_.close();
	}
}

void Framework::RequestEnd(int exitCode) {
	endRequested_ = true;
	if (exitCode != 0) {
		exitCode_ = exitCode;
	}
}

void Framework::WriteLog(const std::string& message) {
	if (logStream_.is_open()) {
		Log(logStream_, message);
	} else {
		Log(message + "\n");
	}
}
