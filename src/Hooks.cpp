#include "Hooks.h"

namespace Hooks
{
#if defined(_DEBUG)
	using D3D11CreateDeviceAndSwapChain_t = HRESULT(
		IDXGIAdapter* a_adapter,
		D3D_DRIVER_TYPE a_driverType,
		HMODULE a_software,
		UINT a_flags,
		const D3D_FEATURE_LEVEL* a_pFeatureLevels,
		UINT a_featureLevels,
		UINT a_sdkVersion,
		const DXGI_SWAP_CHAIN_DESC* a_swapChainDesc,
		IDXGISwapChain** a_swapChain,
		ID3D11Device** a_device,
		D3D_FEATURE_LEVEL* a_pFeatureLevel,
		ID3D11DeviceContext** a_immediateContext);

	REL::Relocation<D3D11CreateDeviceAndSwapChain_t> _D3D11CreateDeviceAndSwapChain;

	// --- D3D11 device/context hooks ---

	using CreateBuffer_t = HRESULT(STDMETHODCALLTYPE*)(
		ID3D11Device* device,
		const D3D11_BUFFER_DESC* desc,
		const D3D11_SUBRESOURCE_DATA* initialData,
		ID3D11Buffer** buffer);

	using VSSetConstantBuffers_t = void(STDMETHODCALLTYPE*)(
		ID3D11DeviceContext* ctx,
		UINT StartSlot,
		UINT NumBuffers,
		ID3D11Buffer* const* ppConstantBuffers);

	using UpdateSubresource_t = void(STDMETHODCALLTYPE*)(
		ID3D11DeviceContext* ctx,
		ID3D11Resource* dst,
		UINT dstSubresource,
		const D3D11_BOX* box,
		const void* srcData,
		UINT srcRowPitch,
		UINT srcDepthPitch);

	CreateBuffer_t _CreateBuffer{};
	VSSetConstantBuffers_t _VSSetConstantBuffers{};
	UpdateSubresource_t _UpdateSubresource{};

	static ID3D11Buffer* gBoneBuffer = nullptr;  // buffer bound to VS slot 10

	// --- Hooks ---

	HRESULT STDMETHODCALLTYPE CreateBuffer_Hooked(
		ID3D11Device* device,
		const D3D11_BUFFER_DESC* desc,
		const D3D11_SUBRESOURCE_DATA* initialData,
		ID3D11Buffer** buffer)
	{
		// 3840 bytes, constant buffer → likely cb9/cb10
		if (desc &&
			(desc->BindFlags & D3D11_BIND_CONSTANT_BUFFER) &&
			desc->ByteWidth == 3840) {
			// DebugBreak();  // allocation backtrace
			const_cast<D3D11_BUFFER_DESC*>(desc)->ByteWidth = 65536;
		}

		auto res = _CreateBuffer(device, desc, initialData, buffer);
		if (!SUCCEEDED(res))
			DebugBreak();
		return res;
	}

	void STDMETHODCALLTYPE VSSetConstantBuffers_Hooked(
		ID3D11DeviceContext* ctx,
		UINT StartSlot,
		UINT NumBuffers,
		ID3D11Buffer* const* ppConstantBuffers)
	{
		// Bones are bound to VS slot 10
		if (StartSlot <= 10 && (StartSlot + NumBuffers) > 10) {
			auto buf = ppConstantBuffers[10 - StartSlot];
			if (buf && buf != gBoneBuffer) {
				gBoneBuffer = buf;
				DebugBreak();  // first bind backtrace
			}
		}

		_VSSetConstantBuffers(ctx, StartSlot, NumBuffers, ppConstantBuffers);
	}

	void STDMETHODCALLTYPE UpdateSubresource_Hooked(
		ID3D11DeviceContext* ctx,
		ID3D11Resource* dst,
		UINT dstSubresource,
		const D3D11_BOX* box,
		const void* srcData,
		UINT srcRowPitch,
		UINT srcDepthPitch)
	{
		if (dst == gBoneBuffer && srcData) {
			DebugBreak();  // bone upload backtrace
		}

		_UpdateSubresource(ctx, dst, dstSubresource, box, srcData, srcRowPitch, srcDepthPitch);
	}

	static HRESULT D3D11CreateDeviceAndSwapChain_Hooked(
		IDXGIAdapter* a_adapter,
		D3D_DRIVER_TYPE a_driverType,
		HMODULE a_software,
		UINT a_flags,
		const D3D_FEATURE_LEVEL* a_pFeatureLevels,
		UINT a_featureLevels,
		UINT a_sdkVersion,
		const DXGI_SWAP_CHAIN_DESC* a_swapChainDesc,
		IDXGISwapChain** a_swapChain,
		ID3D11Device** a_device,
		D3D_FEATURE_LEVEL* a_pFeatureLevel,
		ID3D11DeviceContext** a_immediateContext)
	{
		auto res = _D3D11CreateDeviceAndSwapChain(
			a_adapter,
			a_driverType,
			a_software,
			a_flags,
			a_pFeatureLevels,
			a_featureLevels,
			a_sdkVersion,
			a_swapChainDesc,
			a_swapChain,
			a_device,
			a_pFeatureLevel,
			a_immediateContext);

		if (SUCCEEDED(res)) 
		{
			// Device vtable
			auto dev = *a_device;
			auto dvtbl = *(uintptr_t**)dev;

			// Context vtable
			auto ctx = *a_immediateContext;
			auto cvtbl = *(uintptr_t**)ctx;

			DWORD oldProtect;

			// ID3D11Device::CreateBuffer is vtbl[3]
			{
				constexpr auto idx = 24 / 8; // from DEBUG_OFFSET and looking in the binary
				_CreateBuffer = reinterpret_cast<CreateBuffer_t>(dvtbl[idx]);
				VirtualProtect(&dvtbl[idx], sizeof(uintptr_t), PAGE_EXECUTE_READWRITE, &oldProtect);
				dvtbl[idx] = reinterpret_cast<uintptr_t>(&CreateBuffer_Hooked);
				VirtualProtect(&dvtbl[idx], sizeof(uintptr_t), oldProtect, &oldProtect);
			}

			// VSSetConstantBuffers is vtbl[7] on ID3D11DeviceContext
			{
				constexpr auto idx = 576 / 8; // from DEBUG_OFFSET and looking in the binary
				_VSSetConstantBuffers = reinterpret_cast<VSSetConstantBuffers_t>(cvtbl[idx]);
				VirtualProtect(&cvtbl[idx], sizeof(uintptr_t), PAGE_EXECUTE_READWRITE, &oldProtect);
				cvtbl[idx] = reinterpret_cast<uintptr_t>(&VSSetConstantBuffers_Hooked);
				VirtualProtect(&cvtbl[idx], sizeof(uintptr_t), oldProtect, &oldProtect);
			}

			// UpdateSubresource is vtbl[48] on ID3D11DeviceContext
			{
				constexpr auto idx = 384 / 8; // from DEBUG_OFFSET and looking in the binary
				_UpdateSubresource = reinterpret_cast<UpdateSubresource_t>(cvtbl[idx]);
				VirtualProtect(&cvtbl[idx], sizeof(uintptr_t), PAGE_EXECUTE_READWRITE, &oldProtect);
				cvtbl[idx] = reinterpret_cast<uintptr_t>(&UpdateSubresource_Hooked);
				VirtualProtect(&cvtbl[idx], sizeof(uintptr_t), oldProtect, &oldProtect);
			}

#if defined(DEBUG_OFFSET)
			logger::info("CreateBuffer"sv);
			ID3D11Buffer* ptr = nullptr;
			(*a_device)->CreateBuffer(nullptr, nullptr, &ptr);

			logger::info("VSGetConstantBuffers"sv);
			ctx->VSGetConstantBuffers(0, 0, &ptr);

			logger::info("UpdateSubresource"sv);
			ctx->UpdateSubresource(nullptr, 0, nullptr, nullptr, 0, 0);
#endif
		}

		return res;
	}
#endif

	void Install()
	{
#if defined(_DEBUG)
		_D3D11CreateDeviceAndSwapChain = SKSE::PatchIAT(D3D11CreateDeviceAndSwapChain_Hooked, "d3d11.dll", "D3D11CreateDeviceAndSwapChain");
#endif

		logger::trace("Hooking...");
		DirectXPatches::Install();
		logger::trace("...success");
	}
}
