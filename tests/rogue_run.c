#include <rogue_run.h>
#include <namespace_Characters.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition) do { if (!(condition)) { fprintf(stderr, "line %d: %s\n", __LINE__, #condition); exit(1); } } while (0)
#define COUNT(values) (sizeof(values) / sizeof((values)[0]))

static const int tracks[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17};

static void test_rng(void)
{
	struct RogueRun run;
	RogueRun_Reset(&run);
	CHECK(RogueRun_NextRandom(&run) == UINT32_C(0xf12bfe00));
	CHECK(RogueRun_NextRandom(&run) == UINT32_C(0x20108b62));
	CHECK(RogueRun_NextRandom(&run) == UINT32_C(0x83e5dbf4));
}

static void check_offers(struct RogueRun *run)
{
	CHECK(run->rewardCount == ROGUE_REWARD_COUNT);
	for (unsigned i = 0; i < run->rewardCount; i++)
	{
		enum RogueUpgradeId reward = run->rewards[i];
		CHECK(run->upgradeRanks[reward] == 0 || RogueUpgrades[reward].repeatable);
		for (unsigned j = 0; j < i; j++)
		{
			CHECK(reward != run->rewards[j]);
		}
	}
}

static void test_endless_and_resume(void)
{
	struct RogueRun run, restored;
	RogueRun_Start(&run, 12345, FAKE_CRASH, tracks, COUNT(tracks));
	int previous = -1;
	unsigned used = 0;
	for (unsigned race = 0; race < 1024; race++)
	{
		CHECK(RogueRun_BeginRace(&run));
		CHECK(!RogueRun_BeginRace(&run));
		CHECK(run.currentTrack != previous);
		CHECK((used & (1u << run.currentTrack)) == 0);
		used |= 1u << run.currentTrack;
		if ((race + 1) % COUNT(tracks) == 0)
		{
			CHECK(used == (1u << COUNT(tracks)) - 1u);
			used = 0;
		}
		previous = run.currentTrack;
		uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
		CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
		CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
		CHECK(restored.wins == race && restored.rng == run.rng && restored.raceTimeMs == (uint64_t)race * 1234);
		CHECK(restored.character == FAKE_CRASH && restored.currentTrack == run.currentTrack && restored.tracksRemaining == run.tracksRemaining);
		CHECK(restored.events == run.events && restored.wumpaBank == run.wumpaBank);
		CHECK(memcmp(restored.upgradeRanks, run.upgradeRanks, sizeof(run.upgradeRanks)) == 0);
		CHECK(RogueRun_FinishRace(&run, true, 1234, 8));
		CHECK(RogueRun_FinishRace(&restored, true, 1234, 8));
		CHECK(!RogueRun_FinishRace(&run, false, 0, 8));
		CHECK(!RogueRun_EncodeCheckpoint(&run, bytes));
		check_offers(&run);
		CHECK(memcmp(restored.rewards, run.rewards, sizeof(run.rewards)) == 0);
		if (run.rewards[0] != ROGUE_UPGRADE_EXTRA_LIFE && run.wumpaBank >= RogueRun_OfferPrice(&run, run.rewards[0]))
		{
			CHECK(RogueRun_BuyUpgrade(&run, 0));
		}
		CHECK(RogueRun_LeaveShop(&run));
		CHECK(!RogueRun_BuyUpgrade(&run, 0));
	}
	CHECK(RogueRun_BeginRace(&run));
	CHECK(RogueRun_FinishRace(&run, false, 777, 8));
	CHECK(run.phase == ROGUE_DEFEAT && run.wins == 1024 && run.raceTimeMs == UINT64_C(1024) * 1234 + 777);
	CHECK(!RogueRun_BeginRace(&run) && !RogueRun_FinishRace(&run, true, 0, 8));

	RogueRun_Start(&run, 1, 0, tracks, COUNT(tracks));
	CHECK(RogueRun_BeginRace(&run));
	CHECK(RogueRun_FinishRace(&run, false, 1, 8));
	CHECK(run.phase == ROGUE_DEFEAT && run.wins == 0 && run.wumpaBank == 8);
}

static void test_legacy_and_corrupt_save(void)
{
	uint8_t legacy[29] = {'C', 'T', 'R', 'R', 1, 42, 0, 0, 0, 12, 0, 0, 0, COCO_BANDICOOT, 2, 2, 4, 5, 6, 7};
	legacy[20 + ROGUE_UPGRADE_EXTENDED_RESERVES] = 2;
	struct RogueRun run;
	CHECK(RogueRun_DecodeCheckpoint(&run, legacy, sizeof(legacy), tracks, COUNT(tracks)));
	CHECK(run.phase == ROGUE_RACE && run.currentTrack == 6 && run.wins == 2 && run.character == COCO_BANDICOOT);
	CHECK(RogueRun_UpgradeEffects(&run).extraReservePercent == 10);
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(!RogueRun_DecodeCheckpoint(&run, bytes, sizeof(bytes) - 1, tracks, COUNT(tracks)));
	bytes[14] = 99;
	CHECK(!RogueRun_DecodeCheckpoint(&run, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	bytes[4] = 2;
	CHECK(RogueRun_DecodeCheckpoint(&run, bytes, ROGUE_CHECKPOINT_V2_SIZE, tracks, COUNT(tracks)));
	CHECK(run.events == 0);
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	bytes[4] = 3;
	bytes[ROGUE_CHECKPOINT_V2_SIZE] = ROGUE_EVENT_DISCO_NIGHT;
	CHECK(RogueRun_DecodeCheckpoint(&run, bytes, ROGUE_CHECKPOINT_V3_SIZE, tracks, COUNT(tracks)));
	CHECK(run.wumpaBank == 0 && run.events == ROGUE_EVENT_BIT(ROGUE_EVENT_DISCO_NIGHT));
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	bytes[4] = 4;
	bytes[ROGUE_CHECKPOINT_V2_SIZE] = ROGUE_EVENT_MIRRORED_TRACK;
	CHECK(RogueRun_DecodeCheckpoint(&run, bytes, ROGUE_CHECKPOINT_V4_SIZE, tracks, COUNT(tracks)));
	CHECK(run.events == ROGUE_EVENT_BIT(ROGUE_EVENT_MIRRORED_TRACK) && run.protectedLosses == 0);
	CHECK(run.upgradeRanks[ROGUE_UPGRADE_EXTRA_LIFE] == 0);
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	bytes[ROGUE_CHECKPOINT_V2_SIZE] = ROGUE_EVENT_COUNT;
	CHECK(!RogueRun_DecodeCheckpoint(&run, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	run.events = ROGUE_EVENT_BIT(ROGUE_EVENT_TNT_DELIVERY) | ROGUE_EVENT_BIT(ROGUE_EVENT_INCREDIBLY_GASSY);
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&run, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(run.events == (ROGUE_EVENT_BIT(ROGUE_EVENT_TNT_DELIVERY) | ROGUE_EVENT_BIT(ROGUE_EVENT_INCREDIBLY_GASSY)));
	bytes[ROGUE_CHECKPOINT_V9_SIZE] |= 1;
	CHECK(!RogueRun_DecodeCheckpoint(&run, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	legacy[15] = 4;
	legacy[20 + ROGUE_UPGRADE_EXTENDED_RESERVES] = 4;
	CHECK(RogueRun_DecodeCheckpoint(&run, legacy, sizeof(legacy), tracks, COUNT(tracks)));
	CHECK(run.wins == 4 && run.currentTrack != 4 && run.currentTrack != 5 && run.currentTrack != 6 && run.currentTrack != 7);
}

static void test_rewards(void)
{
	enum { SAMPLES = 4096 };
	unsigned offers[ROGUE_UPGRADE_COUNT] = {0};
	for (unsigned seed = 0; seed < SAMPLES; seed++)
	{
		struct RogueRun run;
		RogueRun_Start(&run, seed, 0, tracks, COUNT(tracks));
		run.wins = 1;
		CHECK(RogueRun_BeginRace(&run) && RogueRun_FinishRace(&run, true, 0, 8));
		check_offers(&run);
		for (unsigned i = 0; i < run.rewardCount; i++)
		{
			offers[run.rewards[i]]++;
		}
	}
	CHECK(ROGUE_UPGRADE_COUNT == 32);
	for (unsigned i = 0; i < ROGUE_UPGRADE_COUNT; i++)
	{
		CHECK(offers[i] > 0 || RogueUpgrades[i].minWins > 2);
	}
	// Power slide holds the first slot until it is bought.
	CHECK(offers[ROGUE_UPGRADE_POWER_SLIDE] == SAMPLES);
	CHECK(offers[ROGUE_UPGRADE_EXTENDED_RESERVES] > offers[ROGUE_UPGRADE_WUMPA]);
	CHECK(RogueUpgrades[ROGUE_UPGRADE_RIVAL_BOUNTY].rarity == ROGUE_COMMON);
	CHECK(offers[ROGUE_UPGRADE_RIVAL_BOUNTY] > offers[ROGUE_UPGRADE_WUMPA]);
	CHECK(offers[ROGUE_UPGRADE_WUMPA] > offers[ROGUE_UPGRADE_RESCUE]);
	CHECK(offers[ROGUE_UPGRADE_RESCUE] > offers[ROGUE_UPGRADE_SPARE_SHIELD]);
	struct RogueRun run;
	RogueRun_Reset(&run);
	for (unsigned i = 0; i < ROGUE_UPGRADE_COUNT; i++)
	{
		run.upgradeRanks[i] = RogueUpgrades[i].repeatable ? 2 : 1;
	}
	struct RogueEffects e = RogueRun_UpgradeEffects(&run);
	CHECK(e.startingWumpa == 10 && e.startingTurbo && e.keepWumpaOnFalls && e.keepWumpaOnSpin);
	CHECK(e.extraReservePercent == 25 && e.padReservePercent == 30 && e.driftReservePercent == 20 && e.launchReservePercent == 30);
	CHECK(e.spareShield && e.cleanLapReserves == 360 && e.comebackTurbo && e.recoveryTurbo);
	CHECK(e.reservesPerItemHit == 240 && e.extraPickupWumpa == 1 && e.extraItemSizePercent == 100 && e.wumpaPerItemHit == 2);
	CHECK(e.accelerationPercent == 20 && e.handlingPercent == 20 && e.topSpeedPercent == 10 && e.extraTechniqueFire == 0x80);
	RogueRun_Start(&run, 0, 0, tracks, COUNT(tracks));
	e = RogueRun_UpgradeEffects(&run);
	CHECK(!e.spareShield && !e.recoveryTurbo && e.extraReservePercent == 0);
}

static void test_wumpa_shop(void)
{
	struct RogueRun run, restored;
	RogueRun_Start(&run, 1, COCO_BANDICOOT, tracks, COUNT(tracks));
	CHECK(RogueRun_BeginRace(&run) && RogueRun_FinishRace(&run, true, 100, 3));
	CHECK(!RogueRun_FinishRace(&run, true, 100, 10));
	CHECK(run.finishWumpa == 3 && run.wumpaBank == 8);
	CHECK(run.rewards[0] == ROGUE_UPGRADE_POWER_SLIDE);
	run.rewards[0] = ROGUE_UPGRADE_WUMPA;
	CHECK(!RogueRun_BuyUpgrade(&run, 0));
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	run.events = ROGUE_EVENT_BIT(ROGUE_EVENT_MIRRORED_TRACK);
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(restored.wumpaBank == 8 && restored.events == ROGUE_EVENT_BIT(ROGUE_EVENT_MIRRORED_TRACK));
	CHECK(RogueRun_FinishRace(&restored, true, 100, 2));
	restored.rewards[0] = ROGUE_UPGRADE_TURBO;
	restored.rewards[1] = ROGUE_UPGRADE_SPARE_SHIELD;
	restored.rewardCount = 2;
	CHECK(RogueRun_UpgradePrice(ROGUE_UPGRADE_TURBO) == 10);
	CHECK(RogueRun_UpgradePrice(ROGUE_UPGRADE_WUMPA) == 20);
	CHECK(RogueRun_UpgradePrice(ROGUE_UPGRADE_RESCUE) == 35);
	CHECK(RogueRun_UpgradePrice(ROGUE_UPGRADE_SPARE_SHIELD) == 50);
	CHECK(RogueRun_BuyUpgrade(&restored, 0) && restored.wumpaBank == 5 && restored.rewardCount == 1);
	CHECK(restored.upgradeRanks[ROGUE_UPGRADE_TURBO] == 1 && restored.rewards[0] == ROGUE_UPGRADE_SPARE_SHIELD);
	CHECK(!RogueRun_BuyUpgrade(&restored, 0));
	for (unsigned i = 0; i < 3; i++)
	{
		CHECK(RogueRun_LeaveShop(&restored) && RogueRun_BeginRace(&restored));
		restored.events = 0;
		CHECK(RogueRun_FinishRace(&restored, true, 100, 10));
	}
	restored.rewards[0] = ROGUE_UPGRADE_SPARE_SHIELD;
	CHECK(restored.wumpaBank == 50 && RogueRun_BuyUpgrade(&restored, 0));
	CHECK(restored.wumpaBank == 0 && restored.upgradeRanks[ROGUE_UPGRADE_SPARE_SHIELD] == 1);

	RogueRun_Start(&run, 2, COCO_BANDICOOT, tracks, COUNT(tracks));
	CHECK(RogueRun_BeginRace(&run) && RogueRun_FinishRace(&run, true, 100, 0));
	CHECK(run.wumpaBank == 5 && run.finishWumpa == 0);
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	CHECK(RogueRun_FinishRace(&run, true, 100, 12));
	CHECK(run.wumpaBank == 20 && run.finishWumpa == 10);
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(restored.wumpaBank == 20);

	RogueRun_Start(&run, 2, COCO_BANDICOOT, tracks, COUNT(tracks));
	CHECK(RogueRun_BeginRace(&run) && RogueRun_FinishRace(&run, true, 100, 10));
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	CHECK(RogueRun_FinishRace(&run, true, 100, 10) && run.wumpaBank == 30);
	run.rewards[0] = ROGUE_UPGRADE_TURBO;
	run.rewards[1] = ROGUE_UPGRADE_EXTENDED_RESERVES;
	run.rewards[2] = ROGUE_UPGRADE_PAD_SPECIALIST;
	CHECK(RogueRun_BuyUpgrade(&run, 0) && RogueRun_BuyUpgrade(&run, 0) && RogueRun_BuyUpgrade(&run, 0));
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(restored.wins == 2 && restored.wumpaBank == 0 && restored.upgradeRanks[ROGUE_UPGRADE_PAD_SPECIALIST] == 1);
}

static void test_win_bonus(void)
{
	struct RogueRun run, restored;
	RogueRun_Start(&run, 20, COCO_BANDICOOT, tracks, COUNT(tracks));
	for (unsigned race = 1; race <= 10; race++)
	{
		CHECK(RogueRun_BeginRace(&run));
		run.events = 0;
		CHECK(RogueRun_FinishRace(&run, true, 100, 10));
		CHECK(run.wins == race && run.wumpaBank == race * 15);
		CHECK(RogueRun_LeaveShop(&run));
	}
	// The win bonus stays flat; income does not grow while the difficulty does.
	CHECK(RogueRun_BeginRace(&run));
	run.events = 0;
	CHECK(RogueRun_FinishRace(&run, true, 100, 8));
	CHECK(run.wins == 11 && run.finishWumpa == 8 && run.wumpaBank == 163);
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	run.events = 0;
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(restored.wins == 11 && restored.wumpaBank == 163);
	restored.wumpaBank = 178;
	CHECK(RogueRun_EncodeCheckpoint(&restored, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(restored.wumpaBank == 178);
	CHECK(RogueRun_FinishRace(&run, false, 100, 8));
	CHECK(run.wins == 11 && run.wumpaBank == 171 && run.phase == ROGUE_DEFEAT);

	// Juiced Start banks no finish fruit.
	RogueRun_Start(&run, 21, COCO_BANDICOOT, tracks, COUNT(tracks));
	run.upgradeRanks[ROGUE_UPGRADE_JUICED_START] = 1;
	CHECK(RogueRun_BeginRace(&run));
	run.events = 0;
	CHECK(RogueRun_FinishRace(&run, true, 100, 10) && run.finishWumpa == 0 && run.wumpaBank == 5);
}

static void test_cpu_difficulty(void)
{
	enum { MEDIUM = 80, HARD = 240 };
	struct RogueRun run;
	RogueRun_Start(&run, 1, 0, tracks, COUNT(tracks));
	CHECK(RogueRun_CpuDifficulty(&run, MEDIUM, HARD) == MEDIUM);
	CHECK(RogueRun_BeginRace(&run));
	run.events = 0;
	// Retail's 12 per race up to Hard on race 15, then 6 per race past it.
	static const struct
	{
		uint32_t wins;
		int difficulty;
	} expected[] = {{0, 80}, {1, 92}, {13, 236}, {14, 240}, {15, 246}, {24, 300}, {54, 480}};
	for (unsigned i = 0; i < COUNT(expected); i++)
	{
		run.wins = expected[i].wins;
		CHECK(RogueRun_CpuDifficulty(&run, MEDIUM, HARD) == expected[i].difficulty);
	}
	run.wins = 6;
	CHECK(!RogueRun_CanTakeShortcuts(&run) && !RogueRun_HasAdvancedBots(&run));
	run.wins = 7;
	CHECK(RogueRun_CanTakeShortcuts(&run) && !RogueRun_HasAdvancedBots(&run));
	run.wins = 10;
	CHECK(RogueRun_CanTakeShortcuts(&run) && RogueRun_HasAdvancedBots(&run));
	run.wins = 12;
	run.protectedLosses = 2;
	CHECK(RogueRun_CpuDifficulty(&run, MEDIUM, HARD) == 240);
	run.protectedLosses = 0;
	// Rival Bounty's toughness still counts past Hard.
	run.upgradeRanks[ROGUE_UPGRADE_RIVAL_BOUNTY] = 1;
	run.wins = 0;
	CHECK(RogueRun_CpuDifficulty(&run, MEDIUM, HARD) == 110);
	run.wins = 24;
	CHECK(RogueRun_CpuDifficulty(&run, MEDIUM, HARD) == 330);
	run.upgradeRanks[ROGUE_UPGRADE_RIVAL_BOUNTY] = 0;
	run.wins = UINT32_MAX;
	CHECK(RogueRun_CpuDifficulty(&run, MEDIUM, HARD) == RogueScaling.cpuDifficultyMax);
	run.wins = 0;
	run.events = ROGUE_EVENT_BIT(ROGUE_EVENT_PENGUIN_YAY);
	CHECK(RogueRun_CpuDifficulty(&run, MEDIUM, HARD) == 280);
	run.wins = 24;
	CHECK(RogueRun_CpuDifficulty(&run, MEDIUM, HARD) == 340);
	RogueRun_Reset(&run);
	CHECK(RogueRun_CpuDifficulty(&run, MEDIUM, HARD) == MEDIUM);
	CHECK(!RogueRun_CanTakeShortcuts(&run) && RogueRun_HeadStartMs(&run) == 0 && RogueRun_NitroPercent(&run) == 0);
}

static void test_scaling(void)
{
	struct RogueRun run;
	RogueRun_Start(&run, 7, CRASH_BANDICOOT, tracks, COUNT(tracks));
	CHECK(RogueRun_BeginRace(&run));
	run.events = 0;
	static const struct
	{
		uint32_t wins;
		unsigned headStartMs;
		unsigned nitroPercent;
		unsigned specialPercent;
	} expected[] = {{0, 0, 0, 0}, {4, 0, 0, 0}, {5, 0, 1, 0}, {8, 250, 4, 0}, {13, 1500, 9, 0}, {14, 1750, 10, 2}, {23, 3840, 19, 20}, {60, 3840, 25, 30}};
	for (unsigned i = 0; i < COUNT(expected); i++)
	{
		run.wins = expected[i].wins;
		CHECK(RogueRun_HeadStartMs(&run) == expected[i].headStartMs);
		CHECK(RogueRun_NitroPercent(&run) == expected[i].nitroPercent);
		CHECK(RogueRun_BotSpecialItemPercent(&run) == expected[i].specialPercent);
	}
	run.wins = 0;
	run.events = ROGUE_EVENT_BIT(ROGUE_EVENT_NITRO_VISION);
	CHECK(RogueRun_NitroPercent(&run) == 100);
	run.events = 0;

	CHECK(RogueRun_RampPercent(&RogueScaling.pentaRival, 5) == 0 && RogueRun_RampPercent(&RogueScaling.pentaRival, 6) == 5);
	CHECK(RogueRun_RampPercent(&RogueScaling.pentaRival, 12) == 35 && RogueRun_RampPercent(&RogueScaling.pentaRival, 13) == 37);
	CHECK(RogueRun_RampPercent(&RogueScaling.pentaRival, 1000) == 90);
	CHECK(RogueRun_RampPercent(&RogueScaling.oxideRival, 7) == 0 && RogueRun_RampPercent(&RogueScaling.oxideRival, 8) == 3);
	CHECK(RogueRun_RampPercent(&RogueScaling.oxideRival, 12) == 15 && RogueRun_RampPercent(&RogueScaling.oxideRival, 13) == 16);
	CHECK(RogueRun_RampPercent(&RogueScaling.oxideRival, 1000) == 40);

	// Retail's front-row 25% until race 11, then rising odds over a widening grid.
	run.wins = 0;
	CHECK(RogueRun_StartBoostPercent(&run, 0) == 25 && RogueRun_StartBoostPercent(&run, 2) == 25 && RogueRun_StartBoostPercent(&run, 3) == 0);
	run.wins = 10;
	CHECK(RogueRun_StartBoostPercent(&run, 2) == 30 && RogueRun_StartBoostPercent(&run, 3) == 0);
	run.wins = 12;
	CHECK(RogueRun_StartBoostPercent(&run, 3) == 40 && RogueRun_StartBoostPercent(&run, 4) == 0);
	run.wins = 29;
	CHECK(RogueRun_StartBoostPercent(&run, 6) == 90);

	CHECK(RogueRun_EventChance(ROGUE_EVENT_TNT_DELIVERY, 1) == 3 && RogueRun_EventChance(ROGUE_EVENT_TNT_DELIVERY, 22) == 24);
	CHECK(RogueRun_EventChance(ROGUE_EVENT_TNT_DELIVERY, 100) == 24);
	CHECK(RogueRun_EventChance(ROGUE_EVENT_MIRRORED_TRACK, 1) == 3 && RogueRun_EventChance(ROGUE_EVENT_MIRRORED_TRACK, 25) == 50);
	CHECK(RogueRun_EventChance(ROGUE_EVENT_MIRRORED_TRACK, 100) == 50 && RogueRun_EventChance(ROGUE_EVENT_DOUBLE_TROUBLE, 40) == 0);
	CHECK(RogueRun_EventChance(ROGUE_EVENT_GOLDEN_CRATES, 1) == 0 && RogueRun_EventChance(ROGUE_EVENT_GOLDEN_CRATES, 2) == 20);
	CHECK(RogueRun_EventChance(ROGUE_EVENT_CTR_CHALLENGE, 2) == 0 && RogueRun_EventChance(ROGUE_EVENT_CTR_CHALLENGE, 3) == 4);
	CHECK(RogueRun_EventChance(ROGUE_EVENT_PREY_VS_PREDATOR, 3) == 0 && RogueRun_EventChance(ROGUE_EVENT_PREY_VS_PREDATOR, 4) == 3);
	CHECK(RogueRun_EventChance(ROGUE_EVENT_DISCO_NIGHT, 30) == 5);
	CHECK(RogueRun_WinWumpaBonus(1) == 5 && RogueRun_WinWumpaBonus(100) == 5);
}

static void test_stacking_and_start_items(void)
{
	struct RogueRun run;
	RogueRun_Start(&run, 3, CRASH_BANDICOOT, tracks, COUNT(tracks));
	CHECK(!RogueRun_CanPowerSlide(&run));
	// Each rank owned moves a stack one rarity tier up, then 15 more per tier past Legendary.
	CHECK(RogueRun_UpgradeRankPrice(ROGUE_UPGRADE_HANDLING, 0) == 20 && RogueRun_UpgradeRankPrice(ROGUE_UPGRADE_HANDLING, 1) == 35);
	CHECK(RogueRun_UpgradeRankPrice(ROGUE_UPGRADE_HANDLING, 2) == 50);
	CHECK(RogueRun_UpgradeRankPrice(ROGUE_UPGRADE_EXTENDED_RESERVES, 4) == 65);
	CHECK(RogueRun_UpgradeRankPrice(ROGUE_UPGRADE_SPARE_SHIELD, 3) == 50);
	CHECK(RogueRun_UpgradePrice(ROGUE_UPGRADE_POWER_SLIDE) == 5);

	CHECK(RogueRun_BeginRace(&run));
	run.events = 0;
	CHECK(RogueRun_FinishRace(&run, true, 100, 10));
	CHECK(run.rewards[0] == ROGUE_UPGRADE_POWER_SLIDE);
	CHECK(RogueRun_BuyUpgrade(&run, 0) && RogueRun_CanPowerSlide(&run));
	run.wumpaBank = 1000;
	run.rewardCount = 1;
	run.rewards[0] = ROGUE_UPGRADE_START_BOMB;
	CHECK(RogueRun_BuyUpgrade(&run, 0));
	run.rewardCount = 1;
	run.rewards[0] = ROGUE_UPGRADE_TURBO;
	CHECK(RogueRun_BuyUpgrade(&run, 0));
	CHECK(run.upgradeRanks[ROGUE_UPGRADE_START_BOMB] == 0 && run.upgradeRanks[ROGUE_UPGRADE_TURBO] == 1);
	struct RogueEffects effects = RogueRun_UpgradeEffects(&run);
	CHECK(effects.startingTurbo && effects.startingItem == 0);
	run.rewardCount = 1;
	run.rewards[0] = ROGUE_UPGRADE_START_MISSILE;
	CHECK(RogueRun_BuyUpgrade(&run, 0));
	effects = RogueRun_UpgradeEffects(&run);
	CHECK(!effects.startingTurbo && effects.startingItem == 2 + 1 && effects.startingItemCount == 1);

	// Stat upgrades stop being offered at their cap.
	run.upgradeRanks[ROGUE_UPGRADE_TOP_SPEED] = 3;
	for (unsigned seed = 0; seed < 256; seed++)
	{
		run.rng = seed;
		CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
		run.events = 0;
		CHECK(RogueRun_FinishRace(&run, true, 100, 10));
		for (unsigned i = 0; i < run.rewardCount; i++)
		{
			CHECK(run.rewards[i] != ROGUE_UPGRADE_TOP_SPEED && run.rewards[i] != ROGUE_UPGRADE_POWER_SLIDE);
		}
	}
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
	struct RogueRun restored;
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(restored.upgradeRanks[ROGUE_UPGRADE_START_MISSILE] == 1 && restored.upgradeRanks[ROGUE_UPGRADE_TOP_SPEED] == 3);
	CHECK(RogueRun_CanPowerSlide(&restored));
	run.upgradeRanks[ROGUE_UPGRADE_TOP_SPEED] = 4;
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(!RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	// Saves from before the power slide upgrade keep power sliding.
	run.upgradeRanks[ROGUE_UPGRADE_TOP_SPEED] = 3;
	run.upgradeRanks[ROGUE_UPGRADE_POWER_SLIDE] = 0;
	run.upgradeRanks[ROGUE_UPGRADE_START_MISSILE] = 0;
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	bytes[4] = 10;
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, ROGUE_CHECKPOINT_V10_SIZE, tracks, COUNT(tracks)));
	CHECK(RogueRun_CanPowerSlide(&restored));
}

static bool is_rival(int racer)
{
	return racer == RIPPER_ROO || racer == PAPU_PAPU || racer == KOMODO_JOE || racer == PINSTRIPE || racer == FAKE_CRASH ||
	       racer == PENTA_PENGUIN || racer == NITROS_OXIDE;
}

static unsigned bit_count(unsigned value)
{
	unsigned count = 0;
	for (; value != 0; value &= value - 1)
	{
		count++;
	}
	return count;
}

static void test_opponents(void)
{
	enum { SEEDS = 2048 };
	unsigned earlyOxide = 0, earlyRaces = 0, latePenta = 0, lateOxide = 0, lateRaces = 0, pairs = 0;
	for (unsigned seed = 0; seed < SEEDS; seed++)
	{
		struct RogueRun run;
		RogueRun_Start(&run, seed, seed % (FAKE_CRASH + 1), tracks, COUNT(tracks));
		CHECK(RogueRun_BeginRace(&run));
		run.events = 0;
		uint32_t rng = run.rng;
		for (unsigned wins = 0; wins < 24; wins++)
		{
			run.wins = wins;
			uint64_t race = RogueRun_RaceNumber(&run);
			int opponents[ROGUE_OPPONENT_COUNT], replay[ROGUE_OPPONENT_COUNT];
			unsigned rivals = RogueRun_RollOpponents(&run, opponents);
			CHECK(rivals == RogueRun_RollOpponents(&run, replay));
			CHECK(memcmp(opponents, replay, sizeof(opponents)) == 0 && run.rng == rng);
			unsigned rivalCount = bit_count(rivals);
			CHECK(race > 1 || rivalCount == 0);
			CHECK(race < 4 || rivalCount >= 1);
			CHECK(rivalCount <= 2);
			unsigned penta = 0, oxide = 0;
			for (unsigned i = 0; i < ROGUE_OPPONENT_COUNT; i++)
			{
				int racer = opponents[i];
				if ((rivals & (1u << i)) == 0)
				{
					CHECK((racer <= PURA || racer == N_TROPY) && racer != run.character);
					continue;
				}
				CHECK(is_rival(racer) && racer != run.character);
				penta += racer == PENTA_PENGUIN;
				oxide += racer == NITROS_OXIDE;
			}
			// Only Penta and Oxide's own rolls can put two rivals on the grid.
			CHECK(rivalCount < 2 || (penta == 1 && oxide == 1));
			pairs += rivalCount == 2;
			if (race == 5 && run.character != NITROS_OXIDE)
			{
				earlyRaces++;
				earlyOxide += oxide;
			}
			if (race == 20 && run.character != PENTA_PENGUIN && run.character != NITROS_OXIDE)
			{
				lateRaces++;
				latePenta += penta;
				lateOxide += oxide;
			}
		}
	}
	// Before Oxide's own roll he is a 1 in 32 stand-in for the featured rival.
	CHECK(earlyRaces > 1500 && earlyOxide * 32 > earlyRaces / 2 && earlyOxide * 32 < earlyRaces * 2);
	// Race 20: Penta 51%, Oxide 23%.
	CHECK(latePenta * 100 > lateRaces * 45 && latePenta * 100 < lateRaces * 57);
	CHECK(lateOxide * 100 > lateRaces * 18 && lateOxide * 100 < lateRaces * 28);
	CHECK(pairs > 0);

	struct RogueRun run;
	RogueRun_Start(&run, 5, CRASH_BANDICOOT, tracks, COUNT(tracks));
	CHECK(RogueRun_BeginRace(&run));
	run.events = ROGUE_EVENT_BIT(ROGUE_EVENT_PREY_VS_PREDATOR);
	int opponents[ROGUE_OPPONENT_COUNT];
	CHECK(RogueRun_RollOpponents(&run, opponents) == 0);
	for (unsigned i = 0; i < ROGUE_OPPONENT_COUNT; i++)
	{
		CHECK(opponents[i] == DINGODILE);
	}
}

static void test_race_events(void)
{
	enum { SAMPLE_COUNT = 65536 };
	unsigned counts[ROGUE_EVENT_COUNT] = {0};
	unsigned lateCounts[ROGUE_EVENT_COUNT] = {0};
	unsigned stacked = 0;
	for (unsigned seed = 0; seed < SAMPLE_COUNT; seed++)
	{
		struct RogueRun run, replay;
		RogueRun_Start(&run, seed, PENTA_PENGUIN, tracks, COUNT(tracks));
		RogueRun_Start(&replay, seed, PENTA_PENGUIN, tracks, COUNT(tracks));
		CHECK(RogueRun_BeginRace(&run) && RogueRun_BeginRace(&replay));
		CHECK(run.events == replay.events && (run.events & ~ROGUE_EVENT_ALL_BITS) == 0);
		CHECK(!RogueRun_HasEvent(&run, ROGUE_EVENT_DOUBLE_TROUBLE));
		CHECK(!(RogueRun_HasEvent(&run, ROGUE_EVENT_MIRROR_MATCH) && RogueRun_HasEvent(&run, ROGUE_EVENT_PENGUIN_YAY)));
		CHECK(!(RogueRun_HasEvent(&run, ROGUE_EVENT_PREY_VS_PREDATOR) &&
		        (RogueRun_HasEvent(&run, ROGUE_EVENT_MIRROR_MATCH) || RogueRun_HasEvent(&run, ROGUE_EVENT_PENGUIN_YAY))));
		CHECK(!(RogueRun_HasEvent(&run, ROGUE_EVENT_NITRO_VISION) &&
		        (RogueRun_HasEvent(&run, ROGUE_EVENT_GOLDEN_CRATES) || RogueRun_HasEvent(&run, ROGUE_EVENT_MASK_UP))));
		for (unsigned event = 0; event < ROGUE_EVENT_COUNT; event++)
		{
			counts[event] += RogueRun_HasEvent(&run, (enum RogueRaceEvent)event);
		}
		stacked += bit_count(run.events) > 1;
		if (seed < SAMPLE_COUNT / 16)
		{
			RogueRun_Start(&replay, seed, FAKE_CRASH, tracks, COUNT(tracks));
			replay.wins = 7;
			CHECK(RogueRun_BeginRace(&replay));
			for (unsigned event = 0; event < ROGUE_EVENT_COUNT; event++)
			{
				lateCounts[event] += RogueRun_HasEvent(&replay, (enum RogueRaceEvent)event);
			}
		}
		int opponents[ROGUE_OPPONENT_COUNT];
		unsigned rival = RogueRun_RollOpponents(&run, opponents);
		if (RogueRun_HasEvent(&run, ROGUE_EVENT_MIRROR_MATCH))
		{
			CHECK(rival == 0 && RogueRun_OpponentCount(&run) == ROGUE_OPPONENT_COUNT);
			for (unsigned i = 0; i < ROGUE_OPPONENT_COUNT; i++)
			{
				CHECK(opponents[i] == run.character);
			}
		}
		else if (RogueRun_HasEvent(&run, ROGUE_EVENT_PENGUIN_YAY))
		{
			CHECK(RogueRun_OpponentCount(&run) == 1 && rival == 1 && opponents[0] == PENTA_PENGUIN);
			CHECK(RogueRun_DifficultyTier(&run) == ROGUE_MAX_DIFFICULTY_TIER);
		}
		else
		{
			// Race 1 has no featured rival.
			CHECK(RogueRun_OpponentCount(&run) == ROGUE_OPPONENT_COUNT && rival == 0);
		}
	}
	CHECK(counts[ROGUE_EVENT_NONE] == 0 && stacked > 300);
	CHECK(counts[ROGUE_EVENT_MIRROR_MATCH] > 550 && counts[ROGUE_EVENT_MIRROR_MATCH] < 760);
	CHECK(counts[ROGUE_EVENT_PENGUIN_YAY] > 550 && counts[ROGUE_EVENT_PENGUIN_YAY] < 760);
	CHECK(counts[ROGUE_EVENT_DISCO_NIGHT] > 3000 && counts[ROGUE_EVENT_DISCO_NIGHT] < 3550);
	CHECK(counts[ROGUE_EVENT_MIRRORED_TRACK] > 1750 && counts[ROGUE_EVENT_MIRRORED_TRACK] < 2200);
	CHECK(counts[ROGUE_EVENT_INCREDIBLY_GASSY] > 3000 && counts[ROGUE_EVENT_INCREDIBLY_GASSY] < 3550);
	CHECK(counts[ROGUE_EVENT_GOLDEN_CRATES] == 0);
	CHECK(counts[ROGUE_EVENT_NITRO_VISION] > 1150 && counts[ROGUE_EVENT_NITRO_VISION] < 1470);
	CHECK(counts[ROGUE_EVENT_TNT_DELIVERY] > 1750 && counts[ROGUE_EVENT_TNT_DELIVERY] < 2200);
	CHECK(counts[ROGUE_EVENT_DOUBLE_TROUBLE] == 0);
	CHECK(counts[ROGUE_EVENT_MASK_UP] > 550 && counts[ROGUE_EVENT_MASK_UP] < 760);
	CHECK(counts[ROGUE_EVENT_LIGHTS_OUT] > 2400 && counts[ROGUE_EVENT_LIGHTS_OUT] < 2850);
	CHECK(counts[ROGUE_EVENT_CTR_CHALLENGE] == 0 && counts[ROGUE_EVENT_PREY_VS_PREDATOR] == 0);
	// Race 8: TNT Delivery 10%, Mirrored Track 17%, Golden Crates 20%, CTR Challenge 4%, Prey vs Predator 3%.
	CHECK(lateCounts[ROGUE_EVENT_TNT_DELIVERY] > 340 && lateCounts[ROGUE_EVENT_TNT_DELIVERY] < 480);
	CHECK(lateCounts[ROGUE_EVENT_MIRRORED_TRACK] > 600 && lateCounts[ROGUE_EVENT_MIRRORED_TRACK] < 800);
	CHECK(lateCounts[ROGUE_EVENT_DISCO_NIGHT] > 150 && lateCounts[ROGUE_EVENT_DISCO_NIGHT] < 260);
	CHECK(lateCounts[ROGUE_EVENT_GOLDEN_CRATES] > 700 && lateCounts[ROGUE_EVENT_GOLDEN_CRATES] < 940);
	CHECK(lateCounts[ROGUE_EVENT_CTR_CHALLENGE] > 110 && lateCounts[ROGUE_EVENT_CTR_CHALLENGE] < 220);
	CHECK(lateCounts[ROGUE_EVENT_PREY_VS_PREDATOR] > 70 && lateCounts[ROGUE_EVENT_PREY_VS_PREDATOR] < 180);
}

static void test_event_payouts_and_checkpoint(void)
{
	struct RogueRun run, restored;
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
	RogueRun_Start(&run, 12345, PENTA_PENGUIN, tracks, COUNT(tracks));
	CHECK(RogueRun_BeginRace(&run));
	run.events = ROGUE_EVENT_BIT(ROGUE_EVENT_GOLDEN_CRATES);
	run.goldenCrates = 3;
	CHECK(RogueRun_FinishRace(&run, true, 100, 10) && run.wumpaBank == 30);
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run) && run.goldenCrates == 0);
	run.events = ROGUE_EVENT_BIT(ROGUE_EVENT_NITRO_VISION);
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(restored.events == ROGUE_EVENT_BIT(ROGUE_EVENT_NITRO_VISION) && restored.wumpaBank == 30);
	// Version 5 saves predate Nitro Vision.
	bytes[4] = 5;
	bytes[ROGUE_CHECKPOINT_V2_SIZE] = ROGUE_EVENT_NITRO_VISION;
	CHECK(!RogueRun_DecodeCheckpoint(&restored, bytes, ROGUE_CHECKPOINT_V7_SIZE, tracks, COUNT(tracks)));
	bytes[ROGUE_CHECKPOINT_V2_SIZE] = ROGUE_EVENT_INCREDIBLY_GASSY;
	bytes[ROGUE_CHECKPOINT_V3_SIZE] = 15;
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, ROGUE_CHECKPOINT_V7_SIZE, tracks, COUNT(tracks)));
	CHECK(restored.events == ROGUE_EVENT_BIT(ROGUE_EVENT_INCREDIBLY_GASSY) && restored.wumpaBank == 15);
	restored.events = ROGUE_EVENT_BIT(ROGUE_EVENT_MASK_UP);
	CHECK(RogueRun_EncodeCheckpoint(&restored, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(restored.events == ROGUE_EVENT_BIT(ROGUE_EVENT_MASK_UP));
	// Version 6 saves predate Mask Up.
	bytes[4] = 6;
	bytes[ROGUE_CHECKPOINT_V2_SIZE] = ROGUE_EVENT_MASK_UP;
	CHECK(!RogueRun_DecodeCheckpoint(&restored, bytes, ROGUE_CHECKPOINT_V7_SIZE, tracks, COUNT(tracks)));
	CHECK(RogueRun_FinishRace(&run, true, 100, 2) && run.wumpaBank == 42);
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	run.events = ROGUE_EVENT_BIT(ROGUE_EVENT_DOUBLE_TROUBLE);
	int opponents[ROGUE_OPPONENT_COUNT];
	CHECK(RogueRun_RollOpponents(&run, opponents) == 3 && opponents[0] == PENTA_PENGUIN);
	CHECK(RogueRun_FinishRace(&run, true, 100, 0) && run.wumpaBank == 57);
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	run.events = ROGUE_EVENT_BIT(ROGUE_EVENT_GOLDEN_CRATES) | ROGUE_EVENT_BIT(ROGUE_EVENT_TNT_DELIVERY);
	run.goldenCrates = 1;
	CHECK(RogueRun_FinishRace(&run, false, 100, 2) && run.wumpaBank == 59);
}

static void test_bounty_stats_and_extra_life(void)
{
	struct RogueRun run, restored;
	RogueRun_Start(&run, 12345, COCO_BANDICOOT, tracks, COUNT(tracks));
	for (unsigned i = 0; i < 8; i++)
	{
		CHECK(RogueRun_BeginRace(&run) && RogueRun_FinishRace(&run, true, 1000, 10));
		CHECK(RogueRun_LeaveShop(&run));
	}
	CHECK(RogueRun_BeginRace(&run) && RogueRun_FinishRace(&run, true, 1000, 10));
	for (enum RogueUpgradeId id = ROGUE_UPGRADE_ACCELERATION; id <= ROGUE_UPGRADE_EXTRA_LIFE; id++)
	{
		run.rewardCount = 1;
		run.rewards[0] = id;
		CHECK(RogueRun_BuyUpgrade(&run, 0));
	}
	run.rewardCount = 1;
	run.rewards[0] = ROGUE_UPGRADE_RIVAL_BOUNTY;
	CHECK(RogueRun_BuyUpgrade(&run, 0));
	CHECK(RogueRun_UpgradePrice(ROGUE_UPGRADE_EXTRA_LIFE) == 30);
	CHECK(RogueRun_OfferPrice(&run, ROGUE_UPGRADE_EXTRA_LIFE) == 50);
	CHECK(RogueRun_BountyWumpaBonus(&run) == 4);
	struct RogueEffects effects = RogueRun_UpgradeEffects(&run);
	CHECK(effects.accelerationPercent == 10 && effects.handlingPercent == 10 && effects.topSpeedPercent == 5);
	CHECK(effects.finishWumpaBonus == 4);
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
	run.events = ROGUE_EVENT_BIT(ROGUE_EVENT_INCREDIBLY_GASSY);
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(restored.events == ROGUE_EVENT_BIT(ROGUE_EVENT_INCREDIBLY_GASSY) && restored.upgradeRanks[ROGUE_UPGRADE_EXTRA_LIFE] == 1);
	CHECK(RogueRun_CanTakeShortcuts(&restored));
	uint32_t bank = restored.wumpaBank;
	CHECK(RogueRun_FinishRace(&restored, false, 1500, 8));
	CHECK(restored.phase == ROGUE_REWARD && restored.lastRaceProtected && restored.rewardCount == 0);
	CHECK(restored.wumpaBank == bank + 12 && restored.wins == 9 && restored.protectedLosses == 1);
	CHECK(!RogueRun_CanTakeShortcuts(&restored));
	CHECK(restored.upgradeRanks[ROGUE_UPGRADE_EXTRA_LIFE] == 0 && restored.protectedLossTimeMs == 1500);
	CHECK(RogueRun_OfferPrice(&restored, ROGUE_UPGRADE_EXTRA_LIFE) == 50);
	restored.upgradeRanks[ROGUE_UPGRADE_EXTRA_LIFE] = 1;
	CHECK(RogueRun_OfferPrice(&restored, ROGUE_UPGRADE_EXTRA_LIFE) == 75);
	restored.protectedLosses = 3;
	CHECK(RogueRun_OfferPrice(&restored, ROGUE_UPGRADE_EXTRA_LIFE) == 125);
	restored.protectedLosses = 1;
	restored.upgradeRanks[ROGUE_UPGRADE_EXTRA_LIFE] = 0;
	CHECK(!RogueRun_FinishRace(&restored, false, 1500, 8));
	CHECK(RogueRun_LeaveShop(&restored) && RogueRun_BeginRace(&restored));
	CHECK(RogueRun_CanTakeShortcuts(&restored));
	CHECK(RogueRun_EncodeCheckpoint(&restored, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&run, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(run.protectedLosses == 1 && run.protectedLossTimeMs == 1500 && !run.lastRaceProtected);
	CHECK(RogueRun_CanTakeShortcuts(&run));
	CHECK(run.upgradeRanks[ROGUE_UPGRADE_TOP_SPEED] == 1);
	run.events = 0;
	CHECK(RogueRun_FinishRace(&run, true, 1000, 8));
	CHECK(run.wumpaBank == bank + 12 + 8 + 5 + 4);
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	CHECK(RogueRun_FinishRace(&run, false, 500, 0) && run.phase == ROGUE_DEFEAT);
}

static void test_shop_rerolls_and_engine(void)
{
	struct RogueRun run, restored;
	RogueRun_Start(&run, 12345, TINY_TIGER, tracks, COUNT(tracks));
	run.engine = ROGUE_ENGINE_TURNING;
	CHECK(!RogueRun_RerollShop(&run));
	CHECK(RogueRun_BeginRace(&run));
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(restored.engine == ROGUE_ENGINE_TURNING && restored.character == TINY_TIGER);
	bytes[ROGUE_CHECKPOINT_V7_SIZE] = ROGUE_ENGINE_COUNT;
	CHECK(!RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	bytes[4] = 7;
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, ROGUE_CHECKPOINT_V7_SIZE, tracks, COUNT(tracks)));
	CHECK(restored.engine == ROGUE_ENGINE_STOCK);

	CHECK(RogueRun_FinishRace(&run, true, 100, 10));
	run.wumpaBank = 35;
	struct RogueRun replay = run;
	for (unsigned price = 5; price <= 15; price += 5)
	{
		uint32_t before = 0;
		for (unsigned i = 0; i < run.rewardCount; i++)
			before |= 1u << run.rewards[i];
		uint32_t bank = run.wumpaBank;
		CHECK(RogueRun_RerollPrice(&run) == price && RogueRun_RerollShop(&run) && RogueRun_RerollShop(&replay));
		CHECK(run.wumpaBank == bank - price && run.rng == replay.rng);
		CHECK(memcmp(run.rewards, replay.rewards, sizeof(run.rewards)) == 0);
		check_offers(&run);
		// Power slide stays in the shop through rerolls until it is bought.
		for (unsigned i = 0; i < run.rewardCount; i++)
			CHECK((before & (1u << run.rewards[i])) == 0 || run.rewards[i] == ROGUE_UPGRADE_POWER_SLIDE);
	}
	uint32_t rng = run.rng;
	CHECK(!RogueRun_RerollShop(&run) && run.rng == rng && run.wumpaBank == 5 && RogueRun_RerollPrice(&run) == 20);
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run) && RogueRun_FinishRace(&run, true, 100, 10));
	CHECK(RogueRun_RerollPrice(&run) == 5);
}

static void test_new_shop_prices_and_saves(void)
{
	struct RogueRun run, restored;
	RogueRun_Start(&run, 42, COCO_BANDICOOT, tracks, COUNT(tracks));
	CHECK(RogueRun_BeginRace(&run));
	run.wins = 12;
	CHECK(RogueRun_FinishRace(&run, true, 2500, 8));
	run.rewardCount = 3;
	run.rewards[0] = ROGUE_UPGRADE_CHANGE_CHARACTER;
	run.rewards[1] = ROGUE_UPGRADE_CRATE_DIVIDEND;
	run.rewards[2] = ROGUE_UPGRADE_WALL_INSURANCE;
	CHECK(RogueUpgrades[ROGUE_UPGRADE_CHANGE_CHARACTER].rarity == ROGUE_RARE);
	run.wumpaBank = 29;
	CHECK(!RogueRun_BuyUpgrade(&run, 0) && run.wumpaBank == 29 && run.rewardCount == 3);
	run.wumpaBank = 155;
	CHECK(RogueRun_BuyUpgrade(&run, 0) && run.wumpaBank == 125);
	CHECK(RogueRun_BuyUpgrade(&run, 0) && run.wumpaBank == 100);
	CHECK(RogueRun_BuyUpgrade(&run, 0) && run.wumpaBank == 0);
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	run.engine = ROGUE_ENGINE_SPEED;
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(memcmp(run.upgradeRanks, restored.upgradeRanks, sizeof(run.upgradeRanks)) == 0);
	bytes[4] = 8;
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, ROGUE_CHECKPOINT_V8_SIZE, tracks, COUNT(tracks)));
	CHECK(restored.engine == ROGUE_ENGINE_SPEED && restored.character == COCO_BANDICOOT && restored.wins == 13);
	for (unsigned i = ROGUE_UPGRADE_CHANGE_CHARACTER; i < ROGUE_UPGRADE_POWER_SLIDE; i++)
	{
		CHECK(restored.upgradeRanks[i] == 0);
	}
	CHECK(restored.upgradeRanks[ROGUE_UPGRADE_POWER_SLIDE] == 1);
}

static void test_high_scores(void)
{
	struct RogueScores scores = {0}, restored;
	struct RogueScore entry = {.initials = "ABC", .character = COCO_BANDICOOT, .winningTimeMs = 60000};
	CHECK(!RogueScores_Insert(&scores, &entry));
	for (unsigned wins = 1; wins <= 12; wins++)
	{
		entry.wins = wins;
		CHECK(RogueScores_Insert(&scores, &entry));
	}
	CHECK(scores.count == 10 && scores.entries[0].wins == 12 && scores.entries[9].wins == 3);
	entry.wins = 3;
	CHECK(!RogueScores_Insert(&scores, &entry));
	entry.wins = 12;
	entry.winningTimeMs = 59500;
	memcpy(entry.initials, "XYZ", sizeof(entry.initials));
	CHECK(RogueScores_Position(&scores, &entry) == 0 && RogueScores_Insert(&scores, &entry));
	CHECK(strcmp(scores.entries[0].initials, "XYZ") == 0 && scores.entries[1].winningTimeMs == 60000);
	CHECK(RogueScores_Position(&scores, &entry) == 1);
	entry.initials[0] = '?';
	CHECK(!RogueScores_Insert(&scores, &entry));

	uint8_t bytes[ROGUE_SCORES_FILE_SIZE], replay[ROGUE_SCORES_FILE_SIZE];
	size_t size = RogueScores_Encode(&scores, bytes);
	CHECK(size == sizeof(bytes) && RogueScores_Decode(&restored, bytes, size));
	CHECK(RogueScores_Encode(&restored, replay) == size && memcmp(bytes, replay, size) == 0);
	CHECK(!RogueScores_Decode(&restored, bytes, size - 1));
	bytes[6] = '?';
	CHECK(!RogueScores_Decode(&restored, bytes, size));
	CHECK(strcmp(restored.entries[0].initials, "XYZ") == 0);
}

int main(void)
{
	test_rng();
	test_endless_and_resume();
	test_legacy_and_corrupt_save();
	test_cpu_difficulty();
	test_rewards();
	test_wumpa_shop();
	test_win_bonus();
	test_scaling();
	test_stacking_and_start_items();
	test_opponents();
	test_race_events();
	test_event_payouts_and_checkpoint();
	test_shop_rerolls_and_engine();
	test_new_shop_prices_and_saves();
	test_bounty_stats_and_extra_life();
	test_high_scores();
	puts("CTR Run tests passed");
	return 0;
}

