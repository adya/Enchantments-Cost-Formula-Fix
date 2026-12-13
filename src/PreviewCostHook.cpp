#include "PreviewCostHook.h"
#include "EnchantmentValueFix.h"
#include "Hooking.h"
#include "LinkedEnchantmentsFix.h"
#include "Patching.h"

namespace ECFF::PreviewCostHook
{
	namespace
	{
		using EnchantConstructMenu = RE::CraftingSubMenus::EnchantConstructMenu;

		/// Gives the previewed enchantment its costs: the one for current skill and the baseline at skill 0.
		/// An enchantment already in use with different costs is replaced, so that older items keep theirs.
		///
		/// Hooks where the preview saves the cost to preserve compatibility with  Skyrim Uncapper.
		struct PreviewCostPatch
		{
			static inline constexpr REL::VariantID     relocation{ 50557, 51449, 0x89EB30 };
			static inline constexpr REL::VariantOffset offset{ 0x368, 0x338, 0x368 };

			static inline constexpr Signature signature{
				"F3 0F 11 86 14 02 00 00 48 8B BE E0 01 00 00 "
				"48 8B 07 48 8B CF FF 90 68 03 00 00 83 48 04 01 F3 48 0F 2C 9E 14 02 00 00"
			};

			static float calculate(float cost, float effectStrength, EnchantConstructMenu* menu)
			{
				const bool isWeapon = menu->createEffectFunctor.formType == RE::FormType::Weapon;

				const EnchantmentCost costs{ cost, EnchantmentValueFix::CalculateCost(effectStrength, 0.0f) };

				const auto enchantment = LinkedEnchantmentsFix::UseMatchingEnchantment(*menu, isWeapon, costs);
				if (enchantment) {
					costs.Store(*enchantment);
				}

				return costs.cost;
			}

			struct Code : Xbyak::CodeGenerator
			{
				explicit Code(std::uintptr_t address)
				{
					Xbyak::Label function;
					Xbyak::Label resume;

					// The cost is already in xmm0, the strength of effects is in xmm7 and the menu is in rsi.
					movaps(xmm1, xmm7);
					mov(r8, rsi);
					sub(rsp, 0x20);
					call(ptr[rip + function]);
					add(rsp, 0x20);

					// The replaced instruction.
					movss(dword[rsi + 0x214], xmm0);

					jmp(ptr[rip + resume]);

					L(function);
					dq(reinterpret_cast<std::uintptr_t>(&calculate));

					L(resume);
					dq(address + 8);
				}
			};

			static void pre_patch() { logger::debug("Installing PreviewCostPatch..."); }

			static void post_patch()
			{
				// The jump is shorter than the 8 bytes of the instruction it replaced.
				const REL::Relocation<std::uintptr_t> target{ relocation, offset };
				REL::safe_fill(target.address() + 5, REL::NOP, 3);

				logger::info("\t\t🪝Installed PreviewCostPatch.");
			}
		};
	}

	void Install()
	{
		stl::install_patch<PreviewCostPatch>();
	}
}
