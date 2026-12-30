# 第10章：ゲーム全体のクラス化とフレームワーク

提供された第10章の5資料に基づき、初期化・更新・描画・終了をクラスへ分け、発展課題のフレームワーク継承まで実装しました。

## 資料の達成条件と実装箇所

| 条件 | 対応 |
|---|---|
| ゲームコード全体がクラス化されている | `Framework`、`Game`、`ModelScene` と既存の描画・入力・音声クラスへ分割 |
| main.cpp が30行以内 | `project/main.cpp` は10行。ゲームの生成と `Run` の呼び出しのみ |
| ゲームクラスの初期化・更新・描画・終了 | `Game::Initialize / Update / Draw / Finalize` |
| 終了リクエストでゲームループを抜ける | `Framework::RequestEnd`、`IsEndRequest`、`Run` |
| 共通部分とゲーム固有部分の分離 | `Engine` の `Framework` と `Application` の `Game`・`ModelScene` |
| 継承・仮想関数・仮想デストラクタ | `Game : public Framework`、各関数の `override`、純粋仮想 `Draw`、仮想デストラクタ |

資料中の綴り `IsEndRequst` は、実装では `IsEndRequest` に統一しました。`Run` は終了コードを返すようにし、初期化エラーと正常終了を区別します。

## 責務と呼び出し順序

```mermaid
flowchart TD
    main[WinMain] --> run[Framework::Run]
    run --> game[Game: Initialize / Update / Draw / Finalize]
    game --> shared[Framework: ウィンドウ・入力・音声・描画基盤]
    game --> scene[ModelScene]
    scene --> objects[Object3d / Camera]
    scene --> sprites[SpriteScene → Sprite]
```

- `Framework`：ログ、ウィンドウ、DirectX、SRV、ImGui、入力、Audio、テクスチャ共有、3D共通設定とゲームループを担当します。`Application` のヘッダや固有アセットのパスは持ちません。
- `Game`：基底クラスを呼び出し、現在のシーンと BGM を作成・更新・描画・終了します。Esc の終了要求もここで扱います。
- `ModelScene`：現在の3モデル、ライト設定、カメラ操作とスプライトの表示を担当します。カメラ移動速度・回転速度は `ModelScene::Settings` から指定します。
- 既存の `GameScene` は花火用のシーンとして保持しています。現在の起動経路はモデル・ライト・スプライトの確認画面です。

毎フレームは、システムメッセージ → 入力・Audio 更新 → ImGui 開始 → シーン更新・UI → ImGui 終了 → 描画開始 → シーン描画 → ImGui 描画 → 画面表示、の順に進みます。終了要求を受けたフレームは描画しません。

終了時は、GPU の処理完了 → シーンのバッファ → 3D共有データ → テクスチャ → ImGui → SRV → 音声・入力 → DirectX → ウィンドウ、の順に解放します。初期化途中で失敗した場合も、生成済みの資源を終了処理へ渡します。

`Camera` をシーンが所有して解放できるよう、宣言のみだったデストラクタを定義しました。また、コンストラクタの行列計算を投影パラメータの初期化後へ移しました。

旧 main にあった未使用の粒子描画用リソース生成と OBJ / シェーダー読込の重複関数は除き、実際のモデル描画は既存の `Object3dCommon` と `Model` に任せています。

## 操作

| 操作 | 動作 |
|---|---|
| Esc | ゲーム終了 |
| F2 | スプライトの表示切替 |
| F3 | 左モデルの切替 |
| 矢印 | カメラ回転 |
| W / A / S / D | カメラ移動 |
| Q / E | カメラ上下移動 |
| Enter | カメラ位置・回転をゼロに戻す |

Debug / Development では、従来の Sprite Settings と Light Settings を表示します。ImGui がキーボードを使用している間は、ゲーム側のキー操作を処理しません。

## 確認状況

ソースの差分、プロジェクト登録、main の行数、エンジン層からアプリ層への依存がないこと、変更ファイルの UTF-8 BOM を静的に確認しています。

ユーザーの作業ルールに従い、ビルド・Rebuild・Clean・プログラム実行・テスト実行は行っていません。実際の起動・描画・音声・終了動作は未確認です。
