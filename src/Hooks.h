#pragma once

#include <detours/detours.h>
#include <xbyak/xbyak.h>

namespace Hooks
{
	class Hooks
	{
	public:
		static void Install()
		{
			auto& trampoline = SKSE::GetTrampoline();

			//
			REL::Relocation<uintptr_t> addr{ REL::VariantID(101335, 108322, 0x13654B0) /* 0x14131F6D8, 14150BE30, 0 */ };
			trampoline.write_call<5>(addr.address() + REL::VariantOffset(0xA8, 0xA8, 0xA8).offset(), sub_140D6FFD0);
			trampoline.write_call<5>(addr.address() + REL::VariantOffset(0x111, 0x111, 0x127).offset(), sub_140D6FFD0);
		}

		//
		static void* sub_140D6FFD0(RE::BSGraphics::Renderer* const, uint32_t, void**, int);
		
		//
		static inline REL::Relocation<REX::W32::ID3D11Buffer*>         qword_143027E90 { REL::VariantID(524769, 411385, 0x3180BD0) /* 0x3027E90, 3288790, 0*/ };
		static inline REL::Relocation<REX::W32::ID3D11Resource*>       qword_143027A08 { REL::VariantID(524753, 411369, 0x3180668) /* 0x3027A08, 3288308, 0*/ };
		static inline REL::Relocation<volatile int*>                   dword_143027A00 { REL::VariantID(524752, 411367, 0x317EA5C) /* 0x3027A00, 3288300, 0*/ };
		static inline REL::Relocation<REX::W32::ID3D11Buffer**>        qword_14302AC58 { REL::VariantID(524949, 411437, 0x3184638) /* 0x302AC58, 328AFE8, 0*/ };
		static inline REL::Relocation<REX::W32::ID3D11DeviceContext**> qword_143027EA0 { REL::VariantID(524771, 411391, 0x317E7F8) /* 0x3027EA0, 32887B0, 0*/ };
		static inline REL::Relocation<REX::W32::ID3D11Device**>        qword_143025F08 { REL::VariantID(524729, 411348, 0x317E798) /* 0x3025F08, 3286A10, 0*/ };
	};

	void Install();
}
