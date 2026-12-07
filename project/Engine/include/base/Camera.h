#pragma once
#include "math/MathUtil.h"
#include "math/Matrix.h"
#include "math/Vector&Matrix.h"
#include "math/Vector.h"
//カメラ

struct Transforms {
	Vector3 scale;
	Vector3 rotate;
	Vector3 translate;
};

class Camera {
public:
	//================================
	// 基礎関数
	//============================---

	// 初期化
	Camera();
	// 終了処理
	~Camera();

	// 初期化
	void Initialize();

	// 更新
	void Update();

	// 描画
	void Draw();


	//================================
	// セッター
	//================================

	// 回転
	void SetRotate(const Vector3& rotate) {
		transform.rotate = rotate;
	};

	// 平行移動
	void SetTranslate(const Vector3& translate) {
		transform.translate = translate;
	};
	// 視野角
	void SetFovY(float fovY) {
		horizontalviewingAngle = fovY;
	};

	// アスペクト比
	void SetAspectRatio(float aspectRatio) {
		this->aspectRatio = aspectRatio;
	};

	// 近クリップ距離
	void SetNearClip(float nearClip) {
		nearClipDistance = nearClip;
	};

	// 遠クリップ距離
	void SetFarClip(float farClip) {
		farClipDistance = farClip;
	};

	//================================
	// ゲッター
	//================================

	// ワールド行列
	const Matrix4x4& GetWorldMatrix() const { return worldMatrix; }

	// ビュー行列
	const Matrix4x4& GetViewMatrix() const { return viewMatrix; }

	// 射影行列
	const Matrix4x4& GetProjectionMatrix() const { return projectionMatrix; }
	// ビュー射影行列
	const Matrix4x4& GetViewProjectionMatrix() const { return viewProjectionMatrix; }
	// 回転
	const Vector3& GetRotate() const { return transform.rotate; }
	// 平行移動
	const Vector3& GetTranslate() const { return transform.translate; }

private:
	//================================
	// メンバ変数
	//================================
	// カメラの変形情報
	Transforms transform;
	// ワールド行列
	Matrix4x4 worldMatrix;
	// ビュー行列
	Matrix4x4 viewMatrix;
	// 射影行列
	Matrix4x4 projectionMatrix;
	// ビュー射影行列
	Matrix4x4 viewProjectionMatrix;
	// 視野角
	float horizontalviewingAngle;
	// アスペクト比
	float aspectRatio;
	// 近クリップ距離
	float nearClipDistance;
	// 遠クリップ距離
	float farClipDistance;
};
