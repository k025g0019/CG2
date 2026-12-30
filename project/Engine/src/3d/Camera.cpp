#include "base/Camera.h"

Camera::Camera()
	: transform({1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}),
	  horizontalviewingAngle(60.0f), aspectRatio(1.0f), nearClipDistance(0.1f), farClipDistance(1000.0f) {
	// 射影に使う値を初期化し終えてから行列を計算する。
	Update();
}

Camera::~Camera() = default;


void Camera::Update() {
	worldMatrix = MakeAffineMatrix(
		transform.scale, transform.rotate, transform.translate);
	viewMatrix = Inverse(worldMatrix);
	projectionMatrix = MakePerspectiveFovMatrix(
		horizontalviewingAngle, aspectRatio, nearClipDistance, farClipDistance);
	viewProjectionMatrix = Multiply(viewMatrix, projectionMatrix);
}
