#include <cxxtest/TestSuite.h>

#include "bladerunner/game_constants.h"
#include "bladerunner/restored_content.h"
#include "common/config-manager.h"

class BladeRunnerRestoredContentTestSuite : public CxxTest::TestSuite {
public:
	void test_restored_content_toggle_precedence() {
		ConfMan.removeKey("restored_content", Common::ConfigManager::kTransientDomain);

		// Default behavior depends on gameId when no explicit override is set.
		TS_ASSERT(!BladeRunner::shouldEnableRestoredContent("bladerunner"));
		TS_ASSERT(BladeRunner::shouldEnableRestoredContent("bladerunner-final"));

		// Explicit CLI/transient override takes precedence in both directions.
		ConfMan.setBool("restored_content", true, Common::ConfigManager::kTransientDomain);
		TS_ASSERT(BladeRunner::shouldEnableRestoredContent("bladerunner"));
		TS_ASSERT(BladeRunner::shouldEnableRestoredContent("bladerunner-final"));

		ConfMan.setBool("restored_content", false, Common::ConfigManager::kTransientDomain);
		TS_ASSERT(!BladeRunner::shouldEnableRestoredContent("bladerunner"));
		TS_ASSERT(!BladeRunner::shouldEnableRestoredContent("bladerunner-final"));

		ConfMan.removeKey("restored_content", Common::ConfigManager::kTransientDomain);
	}

	void test_restored_constants_bounds_and_uniqueness() {
		// Extended flags must stay strictly below GAMEINFO.DAT flagCount (800).
		TS_ASSERT(BladeRunner::kFlagNotUsed0 == 0);
		TS_ASSERT(BladeRunner::kFlagRC03toRC04 == 120);
		TS_ASSERT(BladeRunner::kFlagMcCoyCommentsOnNR03Sloth == 66);
		TS_ASSERT(BladeRunner::kFlagMcCoyAskedEarlyQAboutJewelry == 67);
		TS_ASSERT(BladeRunner::kFlagMcCoyConfessedKillingHomelessInCT04 == 188);
		TS_ASSERT(BladeRunner::kFlagSteeleDead == 646);
		TS_ASSERT(BladeRunner::kFlagTB07ShadeDown == 661);
		TS_ASSERT_EQUALS((int)BladeRunner::kFlagGamePlayedInRestoredContentMode, 2);
		TS_ASSERT_EQUALS((int)BladeRunner::kFlagNR08DektoraShow, 729);

		// Extended restored flags must never collide with upstream flags and stay < 800.
		const int extendedFlags[] = {
			BladeRunner::kFlagMcCoyAsksBarkeepForDisk,
			BladeRunner::kFlagIsabellaCheeseTalk,
			BladeRunner::kFlagRunciterTalkMotives,
			BladeRunner::kFlagTransientDead,
			BladeRunner::kFlagMiaAndMurrayFinishedTalk,
			BladeRunner::kFlagGordoEscaped,
			BladeRunner::kFlagMiaMurrayAnnoyedTalk,
			BladeRunner::kFlagGrigorianDead,
			BladeRunner::kFlagObtainedFlask,
			BladeRunner::kFlagZhoraNewsReport
		};
		for (uint i = 0; i < ARRAYSIZE(extendedFlags); ++i) {
			TS_ASSERT(extendedFlags[i] >= 730);
			TS_ASSERT(extendedFlags[i] < 800);
			for (uint j = i + 1; j < ARRAYSIZE(extendedFlags); ++j) {
				TS_ASSERT_DIFFERS(extendedFlags[i], extendedFlags[j]);
			}
		}

		// Suspects must fit within GAMEINFO.DAT suspectCount (12).
		TS_ASSERT_EQUALS((int)BladeRunner::kSuspectCrazylegs, 9);
		TS_ASSERT_EQUALS((int)BladeRunner::kSuspectGrigorian, 10);
		TS_ASSERT_EQUALS((int)BladeRunner::kSuspectEarlyQ, 11);

		// Restored animation IDs must fit within INDEX.DAT animationCount (997).
		TS_ASSERT_EQUALS((int)BladeRunner::kModelAnimationAmmoType00, 994);
		TS_ASSERT_EQUALS((int)BladeRunner::kModelAnimationAmmoType01, 995);
		TS_ASSERT_EQUALS((int)BladeRunner::kModelAnimationAmmoType02, 996);
	}
};
