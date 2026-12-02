#include "BaseCostStorage.h"

#include <shared_mutex>
#include <unordered_map>

namespace ECFF::BaseCostStorage
{
	namespace
	{
		constexpr std::uint32_t kUniqueID = 'ECFF';
		constexpr std::uint32_t kRecordType = 'BCST';
		constexpr std::uint32_t kRecordVersion = 1;

		struct Record
		{
			RE::FormID formID;
			float      baseCost;
		};
		static_assert(sizeof(Record) == 0x8);

		std::shared_mutex                      lock;
		std::unordered_map<RE::FormID, float> baseCosts;

		// Only enchantments that still exist get written, so that entries of the destroyed ones don't pile up.
		void Save(SKSE::SerializationInterface* serialization)
		{
			const auto manager = RE::BGSCreatedObjectManager::GetSingleton();
			if (!manager) {
				return;
			}

			const RE::BSSpinLockGuard managerGuard(manager->lock);
			const std::shared_lock    guard(lock);

			std::size_t saved = 0;

			for (const auto* enchantments : { &manager->weaponEnchantments, &manager->armorEnchantments }) {
				for (const auto& data : *enchantments) {
					if (!data.magicItem) {
						continue;
					}

					const auto it = baseCosts.find(data.magicItem->GetFormID());
					if (it == baseCosts.end()) {
						continue;
					}

					const Record record{ it->first, it->second };
					if (serialization->OpenRecord(kRecordType, kRecordVersion) && serialization->WriteRecordData(record)) {
						++saved;
					} else {
						logger::error("Failed to save the base cost of enchantment {:08X}.", record.formID);
					}
				}
			}

			logger::info("Saved the base cost of {} enchantments.", saved);
		}

		void Load(SKSE::SerializationInterface* serialization)
		{
			const std::unique_lock guard(lock);

			std::uint32_t type, version, length;

			while (serialization->GetNextRecordInfo(type, version, length)) {
				if (type != kRecordType || version != kRecordVersion || length != sizeof(Record)) {
					logger::info("Skipping a record of an unknown kind {:08X}, version {}, size {}.", type, version, length);
					continue;
				}

				Record record{};
				if (serialization->ReadRecordData(record) != sizeof(Record) || !serialization->ResolveFormID(record.formID, record.formID)) {
					logger::error("Failed to load the base cost of an enchantment.");
					continue;
				}

				baseCosts[record.formID] = record.baseCost;
			}

			logger::info("Loaded the base cost of {} enchantments.", baseCosts.size());
		}

		void Revert(SKSE::SerializationInterface*)
		{
			const std::unique_lock guard(lock);
			baseCosts.clear();
		}
	}

	void Install()
	{
		const auto serialization = SKSE::GetSerializationInterface();
		serialization->SetUniqueID(kUniqueID);
		serialization->SetSaveCallback(Save);
		serialization->SetLoadCallback(Load);
		serialization->SetRevertCallback(Revert);

		logger::info("Registered the base cost storage.");
	}

	void Set(const RE::EnchantmentItem& enchantment, float baseCost)
	{
		const std::unique_lock guard(lock);
		baseCosts[enchantment.GetFormID()] = baseCost;
	}

	std::optional<float> Get(const RE::EnchantmentItem& enchantment)
	{
		const std::shared_lock guard(lock);

		const auto it = baseCosts.find(enchantment.GetFormID());
		if (it == baseCosts.end()) {
			return std::nullopt;
		}

		return it->second;
	}
}
