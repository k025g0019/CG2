# Audio の使い方

`Audio` は音声ファイルの読み込みと再生を分けて管理します。

- `LoadSound`：Media Foundation でファイルを PCM に展開し、音源ハンドルを返します。同一パスは保存済みデータを再利用します。
- `PlaySounds`：音源ハンドルのデータを XAudio2 で再生し、再生 1 回分のハンドルを返します。ファイルは読み込みません。
- `Update`：再生が終了した SourceVoice を解放します。毎フレーム呼びます。
- `Finalize`：再生を停止し、音源・XAudio2・Media Foundation・COM を解放します。

WAV のほか、MP3・WMA・AAC など Media Foundation がデコードできる音声を扱います。実際の対応は Windows に導入されたコーデックとファイル形式に依存します。読み込み時に全体を展開してメモリに保持するため、長い音声ほどメモリを使用します。XAudio2 の単一バッファ上限を超える音声は読み込みに失敗します。

## 呼び出し例

```cpp
#include "audio/Audio.h"

// 初期化時：Audio は利用するシーンより長く保持する。
Audio audio;
uint32_t soundHandle = Audio::kInvalidSoundHandle;
if (audio.Initialize()) {
    soundHandle = audio.LoadSound("resources/sound/bgm.mp3");
}

// 再生時：同じ音源ハンドルで繰り返し再生できる。
uint32_t voiceHandle = Audio::kInvalidVoiceHandle;
if (soundHandle != Audio::kInvalidSoundHandle) {
    voiceHandle = audio.PlaySounds(soundHandle, true, 1.0f);
}

// 毎フレームの更新時。
audio.Update();

// 停止時：以後、この再生ハンドルを使わない。
audio.StopSound(voiceHandle);
voiceHandle = Audio::kInvalidVoiceHandle;

// シーンの音声利用がすべて終了してから解放する。
audio.Finalize();
```

`LoadSound` が失敗した場合は `kInvalidSoundHandle`、`PlaySounds` が失敗した場合は `kInvalidVoiceHandle` が返ります。未初期化時や無効なハンドルの要求は処理しません。

同じ音源を重ねて再生すると、再生ごとに別のハンドルが返ります。再生が終了・停止したハンドルは再利用しないでください。音源ハンドルは `Finalize` まで有効です。

`Initialize`、読み込み、更新、再生、`Finalize` は同じスレッドから呼びます。デストラクタも `Finalize` を呼びます。`GetInstance()` を使う場合も、アプリ終了前に同じスレッドで `Finalize` を明示してください。

`Game::Initialize` は既存の WAV を初期化時に読み込み、保存した音源ハンドルで再生します。`Framework` が `Audio` の初期化・毎フレーム更新・終了を担当します。MP3 などを使う場合は、読み込むファイルのパスを変更します。

## リンク設定

`CG2.vcxproj` の Debug / Development / Release に `mfplat.lib`、`mfreadwrite.lib`、`mfuuid.lib` を指定しています。`ole32.lib` と `xaudio2.lib` は `Audio.cpp` の `#pragma comment` で指定します。

Media Foundation の処理は Microsoft の [音声デコードの解説](https://learn.microsoft.com/en-us/windows/win32/medfound/tutorial--decoding-audio)にある Source Reader → PCM の構成に沿っています。

今回の変更ではビルド・プログラム実行・テスト実行を行っていません。WAV と圧縮音声の実際の再生は未確認です。
