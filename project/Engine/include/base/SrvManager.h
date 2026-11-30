#pragma once

#include <array>
#include <cstdint>
#include <d3d12.h>
#include <wrl.h>

class DirectXCommon;

// ImGui・テクスチャ・StructuredBufferが使うSRVを、1つのヒープで管理する。
// 利用者はこのクラスより先に終了させる。操作はメインスレッドで行う。
class SrvManager {
public:
	static constexpr uint32_t kMaxSRVCount = 512;
	SrvManager() = default;
	SrvManager(const SrvManager&) = delete;
	SrvManager& operator=(const SrvManager&) = delete;
	void Initialize(DirectXCommon* dxCommon);
	void Finalize();
	uint32_t Allocate();
	// このSRVを参照するGPU処理が完了してから返却する。
	void Free(uint32_t index);
	void Free(D3D12_CPU_DESCRIPTOR_HANDLE handle);
	bool CanAllocate() const { return dxCommon_ != nullptr && freeCount_ > 0; }
	uint32_t GetAllocatedCount() const { return kMaxSRVCount - freeCount_; }
	ID3D12DescriptorHeap* GetDescriptorHeap() const { return descriptorHeap_.Get(); }
	D3D12_CPU_DESCRIPTOR_HANDLE GetCPUDescriptorHandle(uint32_t index) const;
	D3D12_GPU_DESCRIPTOR_HANDLE GetGPUDescriptorHandle(uint32_t index) const;
	void CreateSRVforTexture2D(uint32_t index, ID3D12Resource* resource,
	                          DXGI_FORMAT format, UINT mipLevels);
	void CreateSRVforStructuredBuffer(uint32_t index, ID3D12Resource* resource,
	                                 UINT numElements, UINT structureByteStride);
	// DirectXCommon::PreDrawの後、全オブジェクトの描画より前に1回呼ぶ。
	void PreDraw();
	void SetGraphicsRootDescriptorTable(UINT rootParameterIndex, uint32_t index);

private:
	void ValidateIndex(uint32_t index) const;
	DirectXCommon* dxCommon_ = nullptr;
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> descriptorHeap_;
	uint32_t descriptorSize_ = 0;
	std::array<uint32_t, kMaxSRVCount> freeIndices_{};
	std::array<bool, kMaxSRVCount> allocated_{};
	uint32_t freeCount_ = kMaxSRVCount;
};
