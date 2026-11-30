#pragma once

#include <d3d12.h>
#include <cstdint>
#include <memory>
#include <wrl.h>
#include "math/Matrix.h"
#include "math/Vector.h"

class Model;
class LightGroup;

// モデルは共有し、座標と GPU 用のワールド行列はオブジェクトごとに持つ。
class Object3d {
public:
	bool Initialize(ID3D12Device* device, std::shared_ptr<const Model> model);
	void SetModel(std::shared_ptr<const Model> model);
	// 描画する間、参照先の LightGroup を生存させる。nullptr なら共通の既定ライトを使う。
	void SetLightGroup(const LightGroup* lights) { lights_ = lights; }
	void SetScale(const Vector3& value) { scale_ = value; }
	void SetRotation(const Vector3& value) { rotation_ = value; }
	void SetPosition(const Vector3& value) { position_ = value; }
	void SetShininess(float value);
	void SetSpecularStrength(float value);
	const Vector3& GetPosition() const { return position_; }
	const Matrix4x4& GetWorldMatrix() const { return worldMatrix_; }
	const Model* GetModel() const { return model_.get(); }
	void Update(const Matrix4x4& viewProjection);
	void Draw(ID3D12GraphicsCommandList* commandList) const;

private:
	struct Material {
		Vector4 color;
		int32_t enableLighting;
		float shininess;
		float specularStrength;
		float padding;
		Matrix4x4 uvTransform;
	};
	struct TransformationMatrix {
		Matrix4x4 wvp;
		Matrix4x4 world;
		Matrix4x4 normalMatrix;
	};

	Vector3 scale_{1.0f, 1.0f, 1.0f};
	Vector3 rotation_{0.0f, 0.0f, 0.0f};
	Vector3 position_{1.0f, 1.0f, 1.0f};
	Matrix4x4 worldMatrix_{};
	std::shared_ptr<const Model> model_;
	const LightGroup* lights_ = nullptr;
	Microsoft::WRL::ComPtr<ID3D12Resource> transformResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
	TransformationMatrix* transformData_ = nullptr;
	Material* materialData_ = nullptr;
};
