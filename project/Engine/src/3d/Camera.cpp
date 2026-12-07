#include "base/Camera.h"

Camera::Camera()
	: transform({1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f})
	  , worldMatrix(MakeAffineMatrix(transform.scale, transform.rotate, transform.translate)),
	  viewMatrix(Inverse(worldMatrix)),
	  projectionMatrix(MakePerspectiveFovMatrix(horizontalviewingAngle, aspectRatio, nearClipDistance,
	                                            farClipDistance)),
	  viewProjectionMatrix(Multiply(viewMatrix, projectionMatrix)),
	  horizontalviewingAngle(60.0f)
	  , aspectRatio(1.0f),
	  nearClipDistance(0.1f),
	  farClipDistance(1000.0f) {
}

void Camera::Update() {
	worldMatrix = MakeAffineMatrix(
		transform.scale, transform.rotate, transform.translate);
	viewMatrix = Inverse(worldMatrix);
	projectionMatrix = MakePerspectiveFovMatrix(
		horizontalviewingAngle, aspectRatio, nearClipDistance, farClipDistance);
	viewProjectionMatrix = Multiply(viewMatrix, projectionMatrix);
}
