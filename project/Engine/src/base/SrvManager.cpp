#include "base/SrvManager.h"

#include "base/DirectXCommon.h"
#include <cassert>
#include <stdexcept>

void SrvManager::Initialize(DirectXCommon* dxCommon) {
	if (dxCommon == nullptr || dxCommon_ != nullptr) {
		throw std::logic_error("SrvManager::Initialize: invalid initialization");
	}
	D3D12_DESCRIPTOR_HEAP_DESC description{};
	description.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
	description.NumDescriptors = kMaxSRVCount;
	description.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
	if (FAILED(dxCommon->GetDevice()->CreateDescriptorHeap(&description,
		IID_PPV_ARGS(descriptorHeap_.GetAddressOf())))) {
		throw std::runtime_error("SrvManager: create descriptor heap failed");
	}
	descriptorSize_ = dxCommon->GetDevice()->GetDescriptorHandleIncrementSize(description.Type);
	// スタックの末尾から取り出すことで、初回は0番から順に割り当てる。
	for (uint32_t index = 0; index < kMaxSRVCount; ++index) {
		freeIndices_[index] = kMaxSRVCount - index - 1;
	}
	allocated_.fill(false);
	freeCount_ = kMaxSRVCount;
	dxCommon_ = dxCommon;
}

void SrvManager::Finalize() {
	assert(GetAllocatedCount() == 0);
	descriptorHeap_.Reset();
	dxCommon_ = nullptr;
	descriptorSize_ = 0;
}

uint32_t SrvManager::Allocate() {
	assert(CanAllocate());
	if (!CanAllocate()) {
		throw std::runtime_error("SrvManager: no free SRV descriptors");
	}
	const uint32_t index = freeIndices_[--freeCount_];
	allocated_[index] = true;
	return index;
}

void SrvManager::ValidateIndex(uint32_t index) const {
	if (dxCommon_ == nullptr || index >= kMaxSRVCount || !allocated_[index]) {
		throw std::out_of_range("SrvManager: descriptor is not allocated");
	}
}

void SrvManager::Free(uint32_t index) {
	ValidateIndex(index);
	allocated_[index] = false;
	freeIndices_[freeCount_++] = index;
}

void SrvManager::Free(D3D12_CPU_DESCRIPTOR_HANDLE handle) {
	if (descriptorHeap_ == nullptr) {
		throw std::logic_error("SrvManager is not initialized");
	}
	const SIZE_T start = descriptorHeap_->GetCPUDescriptorHandleForHeapStart().ptr;
	const SIZE_T size = static_cast<SIZE_T>(descriptorSize_) * kMaxSRVCount;
	if (handle.ptr < start || handle.ptr - start >= size ||
		(handle.ptr - start) % descriptorSize_ != 0) {
		throw std::invalid_argument("SrvManager: descriptor belongs to another heap");
	}
	Free(static_cast<uint32_t>((handle.ptr - start) / descriptorSize_));
}

D3D12_CPU_DESCRIPTOR_HANDLE SrvManager::GetCPUDescriptorHandle(uint32_t index) const {
	ValidateIndex(index);
	auto handle = descriptorHeap_->GetCPUDescriptorHandleForHeapStart();
	handle.ptr += static_cast<SIZE_T>(descriptorSize_) * index;
	return handle;
}

D3D12_GPU_DESCRIPTOR_HANDLE SrvManager::GetGPUDescriptorHandle(uint32_t index) const {
	ValidateIndex(index);
	auto handle = descriptorHeap_->GetGPUDescriptorHandleForHeapStart();
	handle.ptr += static_cast<UINT64>(descriptorSize_) * index;
	return handle;
}

void SrvManager::CreateSRVforTexture2D(uint32_t index, ID3D12Resource* resource,
	DXGI_FORMAT format, UINT mipLevels) {
	D3D12_SHADER_RESOURCE_VIEW_DESC description{};
	description.Format = format;
	description.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	description.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
	description.Texture2D.MipLevels = mipLevels;
	const auto handle = GetCPUDescriptorHandle(index);
	dxCommon_->GetDevice()->CreateShaderResourceView(resource, &description, handle);
}

void SrvManager::CreateSRVforStructuredBuffer(uint32_t index, ID3D12Resource* resource,
	UINT numElements, UINT structureByteStride) {
	D3D12_SHADER_RESOURCE_VIEW_DESC description{};
	description.Format = DXGI_FORMAT_UNKNOWN;
	description.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	description.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
	description.Buffer.NumElements = numElements;
	description.Buffer.StructureByteStride = structureByteStride;
	const auto handle = GetCPUDescriptorHandle(index);
	dxCommon_->GetDevice()->CreateShaderResourceView(resource, &description, handle);
}

void SrvManager::PreDraw() {
	if (dxCommon_ == nullptr) {
		throw std::logic_error("SrvManager is not initialized");
	}
	ID3D12DescriptorHeap* heaps[] = {descriptorHeap_.Get()};
	dxCommon_->GetCommandList()->SetDescriptorHeaps(1, heaps);
}

void SrvManager::SetGraphicsRootDescriptorTable(UINT rootParameterIndex, uint32_t index) {
	const auto handle = GetGPUDescriptorHandle(index);
	dxCommon_->GetCommandList()->SetGraphicsRootDescriptorTable(rootParameterIndex, handle);
}
