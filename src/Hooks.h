#pragma once

#include <detours/detours.h>

namespace Hooks
{
	class DirectXPatches
	{
	public:
		static void Install()
		{
			//
			logger::debug("Applying DirectX Patches!");

			// Increase the allocated D3D11 buffer size from 3840 to 65,536 (Maximume size for D3D11 constant buffers is 65,536 bytes so we can only have ~1365 bones) 140D720D0, 140e4d000  140dc4df0
			REL::Relocation<uintptr_t> patch0 { REL::VariantID(75592, 77400, 0xdc4df0), 0x35 + 3 };
			REL::safe_write(patch0.address(), uint32_t(65536));

			//
			logger::debug("...success");
		}

	private:
	};

	void Install();
}
