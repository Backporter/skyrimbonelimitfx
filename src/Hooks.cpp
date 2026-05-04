#include "Hooks.h"

namespace Hooks
{
	void* Hooks::sub_140D6FFD0(RE::BSGraphics::Renderer* const a_renderer, uint32_t a2, void** a3, int a4)
	{
#if _DEBUG
		logger::info("{} : {}"sv, a2, 16u * a2);
#endif

		// Select buffer slot
		REX::W32::ID3D11Buffer** slot = nullptr;
		if (a4 == 7) 
		{
			slot = reinterpret_cast<REX::W32::ID3D11Buffer**>(qword_143027E90.get());
		} 
		else 
		{
			auto* pool = reinterpret_cast<REX::W32::ID3D11Buffer**>(qword_143027A08.get());
			slot = &pool[*dword_143027A00];
			*dword_143027A00 = (*dword_143027A00 + 1) & 3;
		}

		// 
		REX::W32::D3D11_BUFFER_DESC oldDesc;
		ZeroMemory(&oldDesc, sizeof(oldDesc));
		if (slot && *slot) 
		{
			(*slot)->GetDesc(&oldDesc);
		}

		// Reallocate if too small
		uint32_t size = std::clamp(16u * a2, 3840u, 64u * 1024u);
		if (oldDesc.byteWidth < size) {
#if _DEBUG
			logger::info("resize: {} -> {}"sv, oldDesc.byteWidth, size);
#endif
			if (slot && *slot) {
				auto oldref = (*slot)->Release();
#if _DEBUG
				logger::info("released {} : ref {}"sv, fmt::ptr(*slot), oldref);
#endif
				*slot = nullptr;
			}

			REX::W32::D3D11_BUFFER_DESC newDesc;
			ZeroMemory(&newDesc, sizeof(newDesc));
			newDesc.usage = REX::W32::D3D11_USAGE::D3D11_USAGE_DYNAMIC;
			newDesc.bindFlags = REX::W32::D3D11_BIND_CONSTANT_BUFFER;
			newDesc.cpuAccessFlags = REX::W32::D3D11_CPU_ACCESS_WRITE;
			newDesc.miscFlags = 0;
			newDesc.structureByteStride = 0;
			newDesc.byteWidth = size;

#if _DEBUG
			logger::info("CreateBuffer byteWidth={}"sv, newDesc.byteWidth);
#endif

			auto hr = (*qword_143025F08)->CreateBuffer(&newDesc, nullptr, slot);
			if (FAILED(hr)) {
				logger::error("Failed to re-allocate dx11 buffer, hr={:#X}"sv, static_cast<uint32_t>(hr));
			}
		}

		// Mirror OG: store current buffer pointer in global and map it
		*qword_14302AC58 = *slot;

		//
		REX::W32::D3D11_MAPPED_SUBRESOURCE mapped;
		ZeroMemory(&mapped, sizeof(mapped));
		(*qword_143027EA0)->Map(*slot, 0, REX::W32::D3D11_MAP::D3D11_MAP_WRITE_DISCARD, 0, &mapped);
		*a3 = mapped.data;

		// OG: return &qword_14302AC58 (pointer to global buffer pointer)
		return qword_14302AC58.get();
	}

	void Install()
	{
		logger::trace("Hooking...");
		Hooks::Install();
		logger::trace("...success");
	}
}
