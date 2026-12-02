#include "MCPMenu.h"
#include "EnchantmentValueFix.h"
#include "Options.h"

#include <SKSEMCP/SKSEMenuFramework.hpp>

using namespace ImGuiMCP;

namespace ECFF::Menu
{
	namespace
	{
		void ShowTooltip(const char* text)
		{
			if (IsItemHovered()) {
				BeginTooltip();
				PushTextWrapPos(GetFontSize() * 35.0f);
				TextUnformatted(text);
				PopTextWrapPos();
				EndTooltip();
			}
		}

		void RenderGeneralSection()
		{
			TextWrapped("The gold value of an enchantment grows with the Enchanting skill it was made at, and never drops as the skill grows. The soul gem's charge is worth the same whatever the skill.");
			Spacing();

			const auto ceiling = EnchantmentValueFix::CalculateEfficiencyCeiling();
			if (ceiling <= 1.05f) {
				TextWrapped("The cost formula in use doesn't make hits cheaper as the skill grows, so the skill doesn't affect gold value.");
				return;
			}

			const auto maxMultiplier = std::min(Options::kMaxValueMultiplier, ceiling - 0.05f);

			float multiplier = std::min(Options::ValueMultiplier(), maxMultiplier);
			if (SliderFloat("Value multiplier at skill 100", &multiplier, Options::kMinValueMultiplier, maxMultiplier, "x%.2f")) {
				Options::SetValueMultiplier(multiplier);
			}
			if (IsItemDeactivatedAfterEdit()) {
				Options::Save();
				logger::info("Value multiplier set to {:.2f}.", Options::ValueMultiplier());
			}
			ShowTooltip(std::format("How many times more gold the effects of an enchantment made at skill 100 are worth than the same enchantment made at skill 0. "
									"The soul gem's charge is not multiplied.\n\n"
									"1 makes the skill irrelevant for gold value. The highest possible value is x{:.2f}, how many times more uses skill 100 gives.",
									ceiling)
							.c_str());

			if (Button("Reset to default")) {
				Options::SetValueMultiplier(Options::kDefaultValueMultiplier);
				Options::Save();
			}

			Spacing();
			Separator();
			Spacing();

			TextDisabled("A new multiplier applies at once to everything enchanted with this version.");
			TextDisabled("Items enchanted before it keep the value they had.");
		}
	}

	void Register()
	{
		if (!SKSEMenuFramework::IsInstalled()) {
			logger::warn("SKSE Menu Framework is not installed, settings are only available in the ini file.");
			return;
		}

		SKSEMenuFramework::SetSection("Enchanting Cost Formula Fix");
		SKSEMenuFramework::AddSectionItem("General", RenderGeneralSection);

		logger::info("Added the section to SKSE Menu Framework.");
	}
}
