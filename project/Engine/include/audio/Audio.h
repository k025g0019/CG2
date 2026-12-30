#pragma once

#include <cstdint>
#include <string>

// 読み込み時に音声を PCM へ展開し、再生時は保持したデータを XAudio2 へ渡す。
// WAV / MP3 / WMA / AAC など、Media Foundation がデコードできる形式を扱う。
// 対応するコーデックは Windows 環境によって異なる。
// Initialize から Finalize まで、同じスレッドから使用する。
class Audio {
public:
	static constexpr uint32_t kInvalidSoundHandle = 0xFFFFFFFFu;
	static constexpr uint32_t kInvalidVoiceHandle = 0xFFFFFFFFu;

	static Audio* GetInstance();

	Audio() = default;
	~Audio();
	Audio(const Audio&) = delete;
	Audio& operator=(const Audio&) = delete;

	// COM / Media Foundation / XAudio2 を初期化する。失敗時は false を返す。
	bool Initialize();
	void Finalize();

	// 再生終了した SourceVoice を解放する。毎フレーム呼ぶ。
	void Update();

	// UTF-8 のファイルパスを指定する。同じパスは再読込せず同じハンドルを返す。
	// 失敗時は kInvalidSoundHandle を返す。データは Finalize まで保持する。
	uint32_t LoadSound(const std::string& filePath);

	// 読込済みハンドルを再生する。この関数ではファイルを読み込まない。
	// soundHandle は音源、返り値の voiceHandle は再生 1 回分を指す。
	// 終了・停止した voiceHandle は無効になるため、以降は使用しない。
	// volume は 0.0 で無音、1.0 で原音。isLoop が true なら停止まで繰り返す。
	uint32_t PlaySounds(uint32_t soundHandle, bool isLoop = false, float volume = 1.0f);
	void StopSound(uint32_t voiceHandle);
	void StopAll();
	void SetVolume(uint32_t voiceHandle, float volume);
	bool IsPlaying(uint32_t voiceHandle) const;

private:
	void CollectFinishedVoices();

	struct Impl;
	Impl* impl_ = nullptr; // Windows の音声関連型を公開ヘッダへ出さない。
};
