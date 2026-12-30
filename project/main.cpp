#include <Windows.h>
#include <memory>

#include "Application/Game.h"

int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	// 基底クラス経由でゲームを実行し、終了時は仮想デストラクタで解放する。
	std::unique_ptr<Framework> game = std::make_unique<Game>();
	return game->Run();
}
