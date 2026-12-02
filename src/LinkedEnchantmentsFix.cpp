#include "LinkedEnchantmentsFix.h"
#include "Hooking.h"

namespace ECFF::LinkedEnchantmentsFix
{
	namespace
	{
		using EnchantConstructMenu = RE::CraftingSubMenus::EnchantConstructMenu;
		using CreateEffectFunctor = EnchantConstructMenu::CreateEffectFunctor;

		bool HasSameEffects(const RE::EnchantmentItem* item, const RE::BSTArray<RE::Effect>& effects)
		{
			return std::ranges::equal(item->effects, effects, [](const RE::Effect* lhs, const RE::Effect& rhs) {
				return lhs &&
				       lhs->baseEffect == rhs.baseEffect &&
				       lhs->GetMagnitude() == rhs.GetMagnitude() &&
				       lhs->GetArea() == rhs.GetArea() &&
				       lhs->GetDuration() == rhs.GetDuration();
			});
		}

		/// When we finally create the enchantment, we hook the standard function that would find and reuse one of existing enchantments,
		/// and make sure that instead we use whatever the preview ended up with.
		template <typename Call, bool isWeapon>
		struct CraftEnchantment_Base
		{
			static RE::EnchantmentItem* thunk(RE::BGSCreatedObjectManager* manager, RE::BSTArray<RE::Effect>& effects)
			{
				const auto& functor = stl::container_of(effects, &CreateEffectFunctor::createdEffects);

				if (functor.createdEnchantment && manager->IncrementEnchantmentRef(functor.createdEnchantment, isWeapon)) {
					return functor.createdEnchantment;
				}

				return Call::func(manager, effects);
			}
		};

		struct CraftWeaponEnchantmentHook
		{
			static inline constexpr REL::VariantID     relocation{ 50450, 51355, 0x897BD0 };
			static inline constexpr REL::VariantOffset offset{ 0xB3, 0xAE, 0xB3 };
			static inline constexpr Signature          signature{ "E8 ?? ?? ?? ?? EB 18 83 F8 04 75 16 48 8D 96 B8 01 00 00" };

			using Proxy = CraftEnchantment_Base<CraftWeaponEnchantmentHook, true>;

			static inline REL::Relocation<decltype(Proxy::thunk)> func;

			static void pre_hook() { logger::debug("Installing CraftWeaponEnchantmentHook hook..."); }

			static void post_hook() { logger::info("\t\t🪝Installed CraftWeaponEnchantmentHook hook."); }
		};

		struct CraftArmorEnchantmentHook
		{
			static inline constexpr REL::VariantID     relocation{ 50450, 51355, 0x897BD0 };
			static inline constexpr REL::VariantOffset offset{ 0xCD, 0xC8, 0xCD };

			static inline constexpr VariantSignature<"E8 ?? ?? ?? ?? 4C 8B E0 F3 48 0F 2C 86 18 02 00 00",
			                                         "E8 ?? ?? ?? ?? 4C 8B E0 F3 0F 2C 86 18 02 00 00",
			                                         "E8 ?? ?? ?? ?? 4C 8B E0 F3 48 0F 2C 86 18 02 00 00">
				signature;

			using Proxy = CraftEnchantment_Base<CraftArmorEnchantmentHook, false>;

			static inline REL::Relocation<decltype(Proxy::thunk)> func;

			static void pre_hook() { logger::debug("Installing CraftArmorEnchantmentHook hook..."); }

			static void post_hook() { logger::info("\t\t🪝Installed CraftArmorEnchantmentHook hook."); }
		};
	}

	RE::EnchantmentItem* UseMatchingEnchantment(EnchantConstructMenu& menu, bool isWeapon, const EnchantmentCost& cost)
	{
		auto&      functor = menu.createEffectFunctor;
		const auto current = functor.createdEnchantment;
		const auto manager = RE::BGSCreatedObjectManager::GetSingleton();
		if (!current || !manager) {
			return current;
		}

		const RE::BSSpinLockGuard guard(manager->lock);

		const auto& entries = isWeapon ? manager->weaponEnchantments : manager->armorEnchantments;
		const auto  entry = std::ranges::find_if(entries, [&](const auto& data) { return data.magicItem == current; });

		// A single reference is the menu's own, so no item can be affected.
		if (entry != entries.end() && entry->refCount != 1 && !cost.Matches(*current)) {
			RE::EnchantmentItem* replacement = nullptr;

			for (const auto& data : entries) {
				const auto item = static_cast<RE::EnchantmentItem*>(data.magicItem);
				if (item && cost.Matches(*item) && HasSameEffects(item, functor.createdEffects) && manager->IncrementEnchantmentRef(item, isWeapon)) {
					replacement = item;
					break;
				}
			}

			if (!replacement) {
				replacement = isWeapon ? manager->AddNewWeaponEnchantment(functor.createdEffects) : manager->AddNewArmorEnchantment(functor.createdEffects);
			}

			if (replacement) {
				logger::debug("Enchantment {:08X} is in use with different costs, using {:08X}.", current->GetFormID(), replacement->GetFormID());

				manager->DestroyEnchantment(current, isWeapon);  // releases the menu's reference to replaced enchantment
				functor.createdEnchantment = replacement;
			}
		}

		return functor.createdEnchantment;
	}

	void Install()
	{
		stl::install_hook<CraftWeaponEnchantmentHook>();
		stl::install_hook<CraftArmorEnchantmentHook>();
	}
}
