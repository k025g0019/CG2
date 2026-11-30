#pragma once

#include "2d/Sprite.h"
#include "2d/SpriteCommon.h"

class DirectXCommon;
class TextureManager;

// 第07章の確認用シーン。表示物と開発用UIをmainから分離する。
class SpriteScene {
public:
	void Initialize(DirectXCommon* dxCommon, TextureManager* textureManager);
	void Update();
	void Draw();
	void Finalize();
	void ToggleVisible() { visible_ = !visible_; }

private:
	SpriteCommon spriteCommon_;
	Sprite sprite_;
	bool visible_ = true;
#ifdef USE_IMGUI
	bool showDemoWindow_ = false;
#endif
};
