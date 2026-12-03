#include "MCPMenu.h"
#include "LegacyBaseCosts.h"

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

		// In the order of LegacyBaseCosts::Formula, each completes "... that were created ..." in the sentence of the recalculation.
		constexpr const char* kFormulaNames[]{
			"with the vanilla formula",
			"with the \"Fixed\" formula of version 1.x",
			"with the \"Reversed\" formula of version 1.x",
			"with version 2.0 of this mod",
		};

		void RenderOldEnchantments()
		{
			static bool confirming = false;
			static int  formula = -1;  // nothing is selected until the player picks it

			SeparatorText("Old enchantments");

			TextWrapped(
				"Enchantments made before this mod was installed have no record of the skill they were made at, so they keep the game's gold value. "
				"Recalculate them to have their value grow with your skill.");
			Spacing();

			const auto player = RE::PlayerCharacter::GetSingleton();
			// Skills above 100 count as 100, the vanilla formula breaks down at high ones.
			const auto skill = player ? std::clamp(static_cast<int>(player->AsActorValueOwner()->GetBaseActorValue(RE::ActorValue::kEnchanting)), 0, 100) : 0;
			const bool hasOld = LegacyBaseCosts::HasEnchantmentsWithoutBaseCost();

			const auto selected = static_cast<LegacyBaseCosts::Formula>(formula);
			const bool isVersion1 = formula >= 0 && (selected == LegacyBaseCosts::Formula::kFixed || selected == LegacyBaseCosts::Formula::kReversed);
			const bool isVersion2 = formula >= 0 && selected == LegacyBaseCosts::Formula::kVersion2;
			const bool oldPlugin = (isVersion1 || isVersion2) && LegacyBaseCosts::IsOldPluginLoaded();
			// With 2.0 selected the old plugin only gets a warning.
			const bool ready = hasOld && formula >= 0 && !(isVersion1 && oldPlugin);

			BeginDisabled(!ready);
			AlignTextToFramePadding();
			if (Button("Recalculate old enchantments")) {
				confirming = true;
			}
			EndDisabled();

			BeginDisabled(!hasOld);
			SameLine();
			Text("that were created");
			SameLine();
			// Just wide enough for the longest name, its padding and the arrow button.
			float nameWidth = 0.0f;
			for (const auto name : kFormulaNames) {
				nameWidth = std::max(nameWidth, CalcTextSize(name).x);
			}
			SetNextItemWidth(nameWidth + GetStyle()->FramePadding.x * 2.0f + GetFrameHeight());
			Combo("##oldEnchantmentsFormula", &formula, kFormulaNames, static_cast<int>(std::size(kFormulaNames)));
			ShowTooltip(
				"Vanilla: made without this mod. The cost of a hit stays as it is.\n\n"
				"\"Fixed\" (1.x): the skill didn't affect the cost. The cost of a hit drops to what the game asks at your current skill.\n\n"
				"\"Reversed\" (1.x) and 2.0: the cost rose with the skill. It drops the same way.");
			// ImGui wraps only within the column the text starts in, so a phrase that doesn't fit moves to its own line.
			const auto ending = std::format("as if they were created with your current skill level ({})", skill);
			SameLine();
			if (CalcTextSize(ending.c_str()).x > GetContentRegionAvail().x) {
				NewLine();
			}
			TextWrapped("%s", ending.c_str());
			EndDisabled();

			Spacing();

			if (!hasOld) {
				confirming = false;
				TextDisabled("All enchantments have correct cost scaling.");
				return;
			}

			if (!ready) {
				confirming = false;
			}

			PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.75f, 0.2f, 1.0f));
			if (formula < 0) {
				TextWrapped("Select how old enchantments were calculated first.");
			} else if (isVersion1 && oldPlugin) {
				TextWrapped("Deactivate the old version of the mod first (%s).", LegacyBaseCosts::kOldPluginName);
			} else if (oldPlugin) {
				TextWrapped("Are you sure? You have %s from 1.0 active.", LegacyBaseCosts::kOldPluginName);
			}
			if (confirming) {
				TextWrapped("This recalculates old enchantments created %s as if they were created with skill level %d.", kFormulaNames[formula], skill);
				TextWrapped("This action can be performed only once in a save and cannot be undone, but you can reload a save made before the recalculation.");
			}
			PopStyleColor();

			if (confirming) {
				if (Button("Yes, recalculate them")) {
					LegacyBaseCosts::Recalculate(static_cast<float>(skill), selected);
					confirming = false;
				}
				SameLine();
				if (Button("Cancel")) {
					confirming = false;
				}
			}
		}
	}

	void Register()
	{
		if (!SKSEMenuFramework::IsInstalled()) {
			logger::warn("SKSE Menu Framework is not installed, old enchantments can't be recalculated.");
			return;
		}

		SKSEMenuFramework::SetSection("Enchanting Cost Formula Fix");
		SKSEMenuFramework::AddSectionItem("General", RenderOldEnchantments);

		logger::info("Added the section to SKSE Menu Framework.");
	}
}
