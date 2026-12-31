#include <cxxtest/TestSuite.h>

#include "bladerunner/game_constants.h"
#include "bladerunner/game_flags.h"
#include "common/memstream.h"

class BladeRunnerGameFlagsTestSuite : public CxxTest::TestSuite {
public:
	void test_set_reset_query_all_800_flags() {
		BladeRunner::GameFlags flags;
		flags.setFlagCount(800);

		// Verify initial state is cleared across full GAMEINFO.DAT range.
		for (int i = 0; i <= 800; ++i) {
			TS_ASSERT(!flags.query(i));
		}

		// Exercise bit-31 boundaries (previously UB via signed 1 << 31) and extended tail slots.
		const int boundaryFlags[] = { 0, 1, 31, 32, 63, 64, 729, 730, 735, 767, 768, 787, 799, 800 };
		for (uint i = 0; i < ARRAYSIZE(boundaryFlags); ++i) {
			int f = boundaryFlags[i];
			flags.set(f);
			TS_ASSERT(flags.query(f));
			flags.reset(f);
			TS_ASSERT(!flags.query(f));
		}

		// Set every odd flag and verify zero cross-talk with even flags.
		for (int i = 1; i <= 800; i += 2) {
			flags.set(i);
		}
		for (int i = 0; i <= 800; ++i) {
			TS_ASSERT_EQUALS(flags.query(i), (i % 2) == 1);
		}

		// Repeated setFlagCount() must cleanly release previous buffer and reset state.
		flags.setFlagCount(800);
		for (int i = 0; i <= 800; ++i) {
			TS_ASSERT(!flags.query(i));
		}
	}

	void test_save_load_roundtrip() {
		BladeRunner::GameFlags writer;
		writer.setFlagCount(800);

		const int sampleFlags[] = {
			BladeRunner::kFlagGamePlayedInRestoredContentMode,
			BladeRunner::kFlagGuzzaIsStupid,
			BladeRunner::kFlagMcCoyAsksBarkeepForDisk,
			BladeRunner::kFlagBulletBobIsReplicant,
			BladeRunner::kFlagEarlyQIsReplicant,
			BladeRunner::kFlagZhoraNewsReport,
			31,
			735,
			767,
			787
		};
		for (uint i = 0; i < ARRAYSIZE(sampleFlags); ++i) {
			writer.set(sampleFlags[i]);
		}

		Common::MemoryWriteStreamDynamic memOut(DisposeAfterUse::YES);
		writer.save(memOut);

		Common::MemoryReadStream memIn(memOut.getData(), memOut.size());

		BladeRunner::GameFlags reader;
		reader.setFlagCount(800);
		reader.load(memIn);

		for (int i = 0; i <= 800; ++i) {
			TS_ASSERT_EQUALS(reader.query(i), writer.query(i));
		}
	}
};
