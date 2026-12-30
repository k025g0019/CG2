#include "audio/Audio.h"

#include <Windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <xaudio2.h>
#include <wrl/client.h>

#include <cmath>
#include <cstring>
#include <memory>
#include <unordered_map>
#include <utility>
#include <vector>

#include "debug/Log.h"
#include "motion/StringUtility.h"

#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "xaudio2.lib")

namespace {
	constexpr DWORD kAudioStream = static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM);

	// 拡張形式のチャンネル情報も失わないよう、WAVEFORMATEX より大きい領域で保持する。
	struct SoundData {
		WAVEFORMATEXTENSIBLE format{};
		std::vector<uint8_t> buffer;
	};

	bool CheckAudioResult(HRESULT result, const char* operation) {
		if (SUCCEEDED(result)) {
			return true;
		}
		Log(std::string("Audio: ") + operation + " failed (HRESULT=" + std::to_string(result) + ").\n");
		return false;
	}

	bool ReadOutputFormat(IMFSourceReader* reader, WAVEFORMATEXTENSIBLE& outFormat) {
		Microsoft::WRL::ComPtr<IMFMediaType> outputType;
		if (!CheckAudioResult(reader->GetCurrentMediaType(kAudioStream, &outputType), "GetCurrentMediaType")) {
			return false;
		}

		WAVEFORMATEX* waveFormat = nullptr;
		UINT32 formatBytes = 0;
		const HRESULT result = MFCreateWaveFormatExFromMFMediaType(outputType.Get(), &waveFormat, &formatBytes);
		// API が確保した領域は、途中で失敗した場合も CoTaskMemFree で返す。
		const std::unique_ptr<WAVEFORMATEX, decltype(&CoTaskMemFree)> ownedFormat(waveFormat, &CoTaskMemFree);
		if (!CheckAudioResult(result, "MFCreateWaveFormatExFromMFMediaType")) {
			return false;
		}
		if (waveFormat == nullptr || formatBytes < sizeof(WAVEFORMATEX) || formatBytes > sizeof(outFormat)) {
			return false;
		}
		if (sizeof(WAVEFORMATEX) + waveFormat->cbSize > formatBytes
			|| waveFormat->nBlockAlign == 0 || waveFormat->nChannels == 0 || waveFormat->nSamplesPerSec == 0) {
			return false;
		}

		outFormat = {};
		std::memcpy(&outFormat, waveFormat, formatBytes);
		return true;
	}

	bool AppendSample(IMFSample* sample, std::vector<uint8_t>& outBuffer) {
		Microsoft::WRL::ComPtr<IMFMediaBuffer> mediaBuffer;
		if (!CheckAudioResult(sample->ConvertToContiguousBuffer(&mediaBuffer), "ConvertToContiguousBuffer")) {
			return false;
		}

		DWORD length = 0;
		if (!CheckAudioResult(mediaBuffer->GetCurrentLength(&length), "GetCurrentLength")) {
			return false;
		}
		// AudioBytes に渡せる上限を超えるデータは、切り詰めて再生せず失敗にする。
		if (length > XAUDIO2_MAX_BUFFER_BYTES - outBuffer.size()) {
			Log("Audio: decoded data exceeds the XAudio2 buffer limit.\n");
			return false;
		}
		if (length == 0) {
			return true;
		}

		const size_t offset = outBuffer.size();
		// メモリ確保を Lock より先に済ませ、確保失敗によるロックの解放漏れを防ぐ。
		outBuffer.resize(offset + length);
		BYTE* bytes = nullptr;
		DWORD lockedLength = 0;
		if (!CheckAudioResult(mediaBuffer->Lock(&bytes, nullptr, &lockedLength), "Lock")) {
			return false;
		}
		const bool validBuffer = bytes != nullptr && lockedLength == length;
		if (validBuffer) {
			std::memcpy(outBuffer.data() + offset, bytes, length);
		}
		const bool unlocked = CheckAudioResult(mediaBuffer->Unlock(), "Unlock");
		return validBuffer && unlocked;
	}

	bool LoadSoundFile(const std::string& filePath, SoundData& outSoundData) {
		const std::wstring widePath = StringUtility::ConvertString(filePath);
		if (widePath.empty()) {
			return false;
		}

		Microsoft::WRL::ComPtr<IMFSourceReader> reader;
		if (!CheckAudioResult(MFCreateSourceReaderFromURL(widePath.c_str(), nullptr, &reader), "MFCreateSourceReaderFromURL")) {
			return false;
		}
		// 動画を含むファイルでも音声だけを選ぶ。WAV の RIFF 解析は行わない。
		if (!CheckAudioResult(reader->SetStreamSelection(static_cast<DWORD>(MF_SOURCE_READER_ALL_STREAMS), FALSE), "Deselect streams")
			|| !CheckAudioResult(reader->SetStreamSelection(kAudioStream, TRUE), "Select audio stream")) {
			return false;
		}

		Microsoft::WRL::ComPtr<IMFMediaType> pcmType;
		if (!CheckAudioResult(MFCreateMediaType(&pcmType), "MFCreateMediaType")) {
			return false;
		}
		if (!CheckAudioResult(pcmType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio), "Set audio type")
			|| !CheckAudioResult(pcmType->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM), "Set PCM subtype")
			|| !CheckAudioResult(reader->SetCurrentMediaType(kAudioStream, nullptr, pcmType.Get()), "SetCurrentMediaType")) {
			return false;
		}

		SoundData soundData;
		if (!ReadOutputFormat(reader.Get(), soundData.format)) {
			return false;
		}

		for (;;) {
			Microsoft::WRL::ComPtr<IMFSample> sample;
			DWORD flags = 0;
			if (!CheckAudioResult(reader->ReadSample(kAudioStream, 0, nullptr, &flags, nullptr, &sample), "ReadSample")
				|| (flags & MF_SOURCE_READERF_ERROR) != 0) {
				return false;
			}
			if ((flags & MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED) != 0) {
				WAVEFORMATEXTENSIBLE currentFormat{};
				if (!ReadOutputFormat(reader.Get(), currentFormat)) {
					return false;
				}
				// 異なる PCM 形式を同じ SourceVoice のバッファへ混ぜない。
				if (!soundData.buffer.empty() && std::memcmp(&currentFormat, &soundData.format, sizeof(currentFormat)) != 0) {
					Log("Audio: output format changed during decoding.\n");
					return false;
				}
				soundData.format = currentFormat;
			}
			if (sample != nullptr && !AppendSample(sample.Get(), soundData.buffer)) {
				return false;
			}
			// 終端フラグと最後のサンプルが同時に返っても、そのサンプルまで保存する。
			if ((flags & MF_SOURCE_READERF_ENDOFSTREAM) != 0) {
				break;
			}
		}

		if (soundData.buffer.empty() || soundData.buffer.size() % soundData.format.Format.nBlockAlign != 0) {
			return false;
		}
		outSoundData = std::move(soundData);
		return true;
	}
} // namespace

struct Audio::Impl {
	struct Voice {
		IXAudio2SourceVoice* sourceVoice = nullptr;
		uint32_t soundHandle = kInvalidSoundHandle;
	};

	bool comInitialized = false;
	bool mediaFoundationStarted = false;
	Microsoft::WRL::ComPtr<IXAudio2> xAudio2;
	IXAudio2MasteringVoice* masteringVoice = nullptr;
	std::vector<SoundData> sounds;
	std::unordered_map<std::string, uint32_t> pathToSoundHandle;
	std::vector<Voice> voices;
};

Audio* Audio::GetInstance() {
	static Audio instance;
	return &instance;
}

Audio::~Audio() {
	Finalize();
}

bool Audio::Initialize() {
	if (impl_ != nullptr) {
		return true;
	}
	impl_ = new Impl();

	// WinApp が COM を初期化済みの場合も、成功した呼出し 1 回分だけ終了時に戻す。
	if (!CheckAudioResult(CoInitializeEx(nullptr, COINIT_MULTITHREADED), "CoInitializeEx")) {
		Finalize();
		return false;
	}
	impl_->comInitialized = true;
	if (!CheckAudioResult(MFStartup(MF_VERSION, MFSTARTUP_FULL), "MFStartup")) {
		Finalize();
		return false;
	}
	impl_->mediaFoundationStarted = true;

	if (!CheckAudioResult(XAudio2Create(impl_->xAudio2.GetAddressOf(), 0u, XAUDIO2_DEFAULT_PROCESSOR), "XAudio2Create")
		|| !CheckAudioResult(impl_->xAudio2->CreateMasteringVoice(&impl_->masteringVoice), "CreateMasteringVoice")) {
		Finalize();
		return false;
	}
	Log("Audio initialized.\n");
	return true;
}

void Audio::Update() {
	if (impl_ != nullptr) {
		CollectFinishedVoices();
	}
}

uint32_t Audio::LoadSound(const std::string& filePath) {
	if (impl_ == nullptr || filePath.empty()) {
		return kInvalidSoundHandle;
	}
	const auto found = impl_->pathToSoundHandle.find(filePath);
	if (found != impl_->pathToSoundHandle.end()) {
		return found->second;
	}

	SoundData soundData;
	if (!LoadSoundFile(filePath, soundData)) {
		Log("Audio: failed to load " + filePath + "\n");
		return kInvalidSoundHandle;
	}
	if (impl_->sounds.size() >= kInvalidSoundHandle) {
		return kInvalidSoundHandle;
	}
	const uint32_t soundHandle = static_cast<uint32_t>(impl_->sounds.size());
	impl_->sounds.push_back(std::move(soundData));
	impl_->pathToSoundHandle.emplace(filePath, soundHandle);
	Log("Sound loaded: " + filePath + "\n");
	return soundHandle;
}

uint32_t Audio::PlaySounds(uint32_t soundHandle, bool isLoop, float volume) {
	if (impl_ == nullptr || soundHandle >= impl_->sounds.size() || !std::isfinite(volume)
		|| volume < 0.0f || volume > XAUDIO2_MAX_VOLUME_LEVEL) {
		return kInvalidVoiceHandle;
	}

	//------------------------------
	// 終わった Voice の片付け
	//------------------------------

	// 鳴らすたびに、終わった Voice を片付ける。放っておくと XAudio2 の
	// SourceVoice が溜まり続け、いずれ生成に失敗する。
	CollectFinishedVoices();

	const SoundData& soundData = impl_->sounds[soundHandle];

	//------------------------------
	// SourceVoice の生成
	//------------------------------

	IXAudio2SourceVoice* sourceVoice = nullptr;
	if (!CheckAudioResult(impl_->xAudio2->CreateSourceVoice(&sourceVoice, &soundData.format.Format), "CreateSourceVoice")) {
		return kInvalidVoiceHandle;
	}

	//------------------------------
	// 再生 Buffer の設定
	//------------------------------

	XAUDIO2_BUFFER buffer{};
	buffer.pAudioData = soundData.buffer.data();
	buffer.AudioBytes = static_cast<UINT32>(soundData.buffer.size());
	buffer.Flags = XAUDIO2_END_OF_STREAM;
	// LOOP_INFINITE は「止めるまで繰り返す」。ループ範囲を指定しないので全体が回る。
	buffer.LoopCount = isLoop ? XAUDIO2_LOOP_INFINITE : 0u;

	if (!CheckAudioResult(sourceVoice->SubmitSourceBuffer(&buffer), "SubmitSourceBuffer")) {
		sourceVoice->DestroyVoice();
		return kInvalidVoiceHandle;
	}

	if (!CheckAudioResult(sourceVoice->SetVolume(volume), "SetVolume")) {
		sourceVoice->DestroyVoice();
		return kInvalidVoiceHandle;
	}

	if (!CheckAudioResult(sourceVoice->Start(), "Start")) {
		sourceVoice->DestroyVoice();
		return kInvalidVoiceHandle;
	}

	//------------------------------
	// voiceHandle の割り当て
	//------------------------------

	// 空きがあれば使い回す。無ければ後ろへ足す。
	for (size_t voiceIndex = 0u; voiceIndex < impl_->voices.size(); ++voiceIndex) {
		if (impl_->voices[voiceIndex].sourceVoice == nullptr) {
			impl_->voices[voiceIndex] = Impl::Voice{sourceVoice, soundHandle};
			return static_cast<uint32_t>(voiceIndex);
		}
	}

	impl_->voices.push_back(Impl::Voice{sourceVoice, soundHandle});
	return static_cast<uint32_t>(impl_->voices.size() - 1u);
}

void Audio::StopSound(uint32_t voiceHandle) {
	if (impl_ == nullptr || voiceHandle >= impl_->voices.size()) {
		return;
	}

	Impl::Voice& voice = impl_->voices[voiceHandle];
	if (voice.sourceVoice == nullptr) {
		return;
	}

	voice.sourceVoice->Stop();
	voice.sourceVoice->DestroyVoice();
	voice.sourceVoice = nullptr;
}

void Audio::StopAll() {
	if (impl_ == nullptr) {
		return;
	}

	for (uint32_t voiceHandle = 0u; voiceHandle < impl_->voices.size(); ++voiceHandle) {
		StopSound(voiceHandle);
	}
}

void Audio::SetVolume(uint32_t voiceHandle, float volume) {
	if (impl_ == nullptr || voiceHandle >= impl_->voices.size() || !std::isfinite(volume)
		|| volume < 0.0f || volume > XAUDIO2_MAX_VOLUME_LEVEL) {
		return;
	}

	if (impl_->voices[voiceHandle].sourceVoice != nullptr) {
		CheckAudioResult(impl_->voices[voiceHandle].sourceVoice->SetVolume(volume), "SetVolume");
	}
}

bool Audio::IsPlaying(uint32_t voiceHandle) const {
	if (impl_ == nullptr || voiceHandle >= impl_->voices.size()) {
		return false;
	}

	IXAudio2SourceVoice* sourceVoice = impl_->voices[voiceHandle].sourceVoice;
	if (sourceVoice == nullptr) {
		return false;
	}

	// 積んだ Buffer が残っていれば、まだ鳴っている途中。
	XAUDIO2_VOICE_STATE state{};
	sourceVoice->GetState(&state);
	return state.BuffersQueued > 0u;
}

void Audio::CollectFinishedVoices() {
	for (Impl::Voice& voice : impl_->voices) {
		if (voice.sourceVoice == nullptr) {
			continue;
		}

		XAUDIO2_VOICE_STATE state{};
		voice.sourceVoice->GetState(&state);

		if (state.BuffersQueued == 0u) {
			voice.sourceVoice->DestroyVoice();
			voice.sourceVoice = nullptr;
		}
	}
}

void Audio::Finalize() {
	if (impl_ == nullptr) {
		return;
	}

	// バッファを参照する SourceVoice を先に破棄してから音源を解放する。
	StopAll();
	impl_->sounds.clear();
	impl_->pathToSoundHandle.clear();
	if (impl_->masteringVoice != nullptr) {
		impl_->masteringVoice->DestroyVoice();
		impl_->masteringVoice = nullptr;
	}
	impl_->xAudio2.Reset();

	if (impl_->mediaFoundationStarted) {
		CheckAudioResult(MFShutdown(), "MFShutdown");
	}
	if (impl_->comInitialized) {
		CoUninitialize();
	}
	delete impl_;
	impl_ = nullptr;
}
