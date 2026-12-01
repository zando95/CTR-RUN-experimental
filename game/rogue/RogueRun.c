#include <rogue_run.h>
#include <namespace_Characters.h>
#include <string.h>

// Held-item IDs (HELD_ITEM_* in namespace_Vehicle.h), plus one so zero means no start item.
enum
{
	ROGUE_START_BOMB = 1 + 1,
	ROGUE_START_MISSILE = 2 + 1,
	ROGUE_START_MASK = 7 + 1,
	ROGUE_START_TRIPLE_MISSILE = 0xb + 1,
};

const struct RogueUpgrade RogueUpgrades[ROGUE_UPGRADE_COUNT] = {
    [ROGUE_UPGRADE_WUMPA] = {"START WITH 5 EXTRA WUMPA", 1, {.startingWumpa = 5}, .rarity = ROGUE_UNCOMMON},
    [ROGUE_UPGRADE_TURBO] = {"START WITH A TURBO", 1, {.startingTurbo = true}, "REPLACES OTHER START ITEMS", .startItem = true},
    [ROGUE_UPGRADE_RESCUE] = {"LOSE NO WUMPA ON FALLS", 1, {.keepWumpaOnFalls = true}, "KEEP ALL WUMPA WHEN RESCUED", .rarity = ROGUE_RARE},
    [ROGUE_UPGRADE_POCKET_WUMPA] = {"START WITH 3 EXTRA WUMPA", 1, {.startingWumpa = 3}},
    [ROGUE_UPGRADE_EXTENDED_RESERVES] = {"EXTENDED RESERVES", 1, {.extraReservePercent = 5}, "ADD 5% TO BOOST RESERVES", .repeatable = true},
    [ROGUE_UPGRADE_TECHNIQUE_BOOST] = {"TECHNIQUE BOOST", 1, {.extraTechniqueFire = 0x40}, "STRONGER DRIFT AND LANDING BOOSTS", .repeatable = true,
                                       .rarity = ROGUE_UNCOMMON, .maxRank = 3},
    [ROGUE_UPGRADE_RIVAL_BOUNTY] = {"RIVAL BOUNTY", 1, {.extraReservePercent = 15, .extraBotDifficulty = 30, .finishWumpaBonus = 4},
                                   "TOUGHER CPU, 15% MORE RESERVES AND 4 WUMPA AT THE FINISH"},
    [ROGUE_UPGRADE_FRUIT_ON_HIT] = {"WUMPA BOUNTY", 1, {.wumpaPerItemHit = 2}, "EARN 2 WUMPA FOR EACH ITEM HIT", .rarity = ROGUE_UNCOMMON},
    [ROGUE_UPGRADE_OVERSIZED_ITEMS] = {"OVERSIZED ITEMS", 1, {.extraItemSizePercent = 50}, "BOMBS AND TRAPS ARE 50% LARGER", .repeatable = true,
                                       .rarity = ROGUE_RARE, .maxRank = 4},
    [ROGUE_UPGRADE_PAD_SPECIALIST] = {"PAD SPECIALIST", 1, {.padReservePercent = 15}, "ADD 15% TO BOOST PAD RESERVES", .repeatable = true},
    [ROGUE_UPGRADE_DRIFT_BANK] = {"DRIFT BANK", 1, {.driftReservePercent = 10}, "ADD 10% TO DRIFT AND LANDING RESERVES", .repeatable = true},
    [ROGUE_UPGRADE_LAUNCH_BANK] = {"LAUNCH BANK", 1, {.launchReservePercent = 15}, "ADD 15% TO STARTING LINE BOOST", .repeatable = true},
    [ROGUE_UPGRADE_BOUNTY_BOOST] = {"BOUNTY BOOST", 1, {.reservesPerItemHit = 120}, "GAIN BOOST RESERVES ON ITEM HITS", .repeatable = true, .rarity = ROGUE_UNCOMMON},
    [ROGUE_UPGRADE_BIG_HAUL] = {"BIG HAUL", 1, {.extraPickupWumpa = 1}, "EARN 1 MORE WUMPA PER LOOSE FRUIT", .rarity = ROGUE_UNCOMMON},
    [ROGUE_UPGRADE_SPARE_SHIELD] = {"SPARE SHIELD", 2, {.spareShield = true}, "BLOCK THE FIRST ITEM HIT EACH RACE", .rarity = ROGUE_LEGENDARY},
    [ROGUE_UPGRADE_CLEAN_LAP] = {"CLEAN LAP", 1, {.cleanLapReserves = 360}, "BOOST AT HALFWAY IF YOU AVOID HITS AND FALLS", .rarity = ROGUE_RARE},
    [ROGUE_UPGRADE_COMEBACK_TURBO] = {"COMEBACK TURBO", 1, {.comebackTurbo = true}, "TURBO AT HALFWAY IN BOTTOM HALF WITH EMPTY SLOT", .rarity = ROGUE_UNCOMMON},
    [ROGUE_UPGRADE_JUICED_START] = {"JUICED START", 2, {.startingWumpa = 10}, "START EVERY RACE WITH 10 WUMPA BUT BANK NONE AT THE FINISH",
                                    .rarity = ROGUE_RARE},
    [ROGUE_UPGRADE_RECOVERY_TURBO] = {"RECOVERY TURBO", 1, {.recoveryTurbo = true}, "FIRST RESCUE FILLS EMPTY SLOT WITH TURBO", .rarity = ROGUE_RARE},
    [ROGUE_UPGRADE_TIGHT_POCKETS] = {"TIGHT POCKETS", 1, {.keepWumpaOnSpin = true}, "KEEP WUMPA WHEN SPUN OUT", .rarity = ROGUE_UNCOMMON},
    [ROGUE_UPGRADE_ACCELERATION] = {"QUICK PICKUP", 1, {.accelerationPercent = 10}, "ADD 10% TO ENGINE ACCELERATION", .repeatable = true,
                                    .rarity = ROGUE_UNCOMMON, .maxRank = 3},
    [ROGUE_UPGRADE_HANDLING] = {"SHARP STEERING", 1, {.handlingPercent = 10}, "ADD 10% TO FORWARD TURN RATE", .repeatable = true,
                                .rarity = ROGUE_UNCOMMON, .maxRank = 3},
    [ROGUE_UPGRADE_TOP_SPEED] = {"HIGH GEAR", 1, {.topSpeedPercent = 5}, "ADD 5% TO TOP SPEED AND BOOST SPEED CAPS", .repeatable = true,
                                 .rarity = ROGUE_RARE, .maxRank = 3},
    [ROGUE_UPGRADE_EXTRA_LIFE] = {"EXTRA LIFE", 1, {0}, "SURVIVE ONE LOSS AND ADVANCE TO THE NEXT RACE", .rarity = ROGUE_RARE, .priceOverride = 30},
    [ROGUE_UPGRADE_CHANGE_CHARACTER] = {"CHANGE CHARACTER", 1, {0}, "CHOOSE A RACER AND ENGINE FOR THIS RUN", .repeatable = true, .rarity = ROGUE_RARE, .priceOverride = 30},
    [ROGUE_UPGRADE_CRATE_DIVIDEND] = {"A LITTLE BIT EXTRA", 1, {0}, "GAIN 1 WUMPA WHEN YOU BREAK AN ITEM BOX", .rarity = ROGUE_UNCOMMON, .priceOverride = 25},
    [ROGUE_UPGRADE_WALL_INSURANCE] = {"RESERVE INSURANCE", 1, {0}, "FIRST BOOSTED WALL HIT EACH RACE KEEPS FIRE AND 25% RESERVES", .rarity = ROGUE_LEGENDARY, .priceOverride = 100},
    [ROGUE_UPGRADE_START_BOMB] = {"START WITH A BOMB", 1, {.startingItem = ROGUE_START_BOMB, .startingItemCount = 1}, "REPLACES OTHER START ITEMS",
                                  .startItem = true},
    [ROGUE_UPGRADE_START_MISSILE] = {"START WITH A MISSILE", 1, {.startingItem = ROGUE_START_MISSILE, .startingItemCount = 1},
                                     "REPLACES OTHER START ITEMS", .rarity = ROGUE_UNCOMMON, .startItem = true},
    [ROGUE_UPGRADE_START_TRIPLE_MISSILE] = {"START WITH 3 MISSILES", 3, {.startingItem = ROGUE_START_TRIPLE_MISSILE, .startingItemCount = 3},
                                            "REPLACES OTHER START ITEMS", .rarity = ROGUE_RARE, .startItem = true},
    [ROGUE_UPGRADE_START_MASK] = {"START WITH A MASK", 5, {.startingItem = ROGUE_START_MASK, .startingItemCount = 1}, "REPLACES OTHER START ITEMS",
                                  .rarity = ROGUE_LEGENDARY, .startItem = true},
    [ROGUE_UPGRADE_POWER_SLIDE] = {"POWER SLIDE", 1, {0}, "UNLOCK POWER SLIDING", .priceOverride = 5},
};

const struct RogueScaling RogueScaling = {
    .cpuDifficultyHardStep = 12,
    .cpuDifficultyPastHardStep = 6,
    // The AI blend stores 16-bit parameters; stay far below where they would wrap.
    .cpuDifficultyMax = 2000,
    .penguinYayExtraDifficulty = 40,
    .pentaRival = {6, 5, 5, 35, 2, 90},
    .oxideRival = {8, 3, 3, 15, 1, 40},
    .headStartFirstRace = 9,
    .headStartStepMs = 250,
    // The full traffic-light countdown.
    .headStartMaxMs = 0xf00,
    .startBoostBasePercent = 25,
    .startBoostBaseSlots = 3,
    .startBoost = {11, 30, 5, 90, 0, 90},
    .startBoostSlotRaces = 2,
    .trackNitros = {6, 1, 1, 25, 0, 25},
    .botSpecialItems = {15, 2, 2, 30, 0, 30},
    .shortcutsRace = 8,
    .advancedBotsRace = 11,
    .winWumpaBonus = 5,
    .events =
        {
            [ROGUE_EVENT_MIRROR_MATCH] = {1, 1, 0, 1},
            [ROGUE_EVENT_PENGUIN_YAY] = {1, 1, 0, 1},
            [ROGUE_EVENT_DISCO_NIGHT] = {1, 5, 0, 5},
            [ROGUE_EVENT_MIRRORED_TRACK] = {1, 3, 2, 50},
            [ROGUE_EVENT_INCREDIBLY_GASSY] = {1, 5, 0, 5},
            // Not announced as an event: golden crates are part of the track's random setup.
            [ROGUE_EVENT_GOLDEN_CRATES] = {2, 20, 0, 20},
            [ROGUE_EVENT_NITRO_VISION] = {1, 2, 0, 2},
            [ROGUE_EVENT_TNT_DELIVERY] = {1, 3, 1, 24},
            [ROGUE_EVENT_DOUBLE_TROUBLE] = {1, 0, 0, 0},
            [ROGUE_EVENT_MASK_UP] = {1, 1, 0, 1},
            [ROGUE_EVENT_LIGHTS_OUT] = {1, 4, 0, 4},
            [ROGUE_EVENT_CTR_CHALLENGE] = {3, 4, 0, 4},
            [ROGUE_EVENT_PREY_VS_PREDATOR] = {4, 3, 0, 3},
        },
};

static const unsigned rogueExtraLifePrices[] = {30, 50, 75, 100};
enum
{
	ROGUE_EXTRA_LIFE_PRICE_STEP = 25,
	ROGUE_STACK_PRICE_STEP = 15,
};

void RogueRun_Reset(struct RogueRun *run)
{
	*run = (struct RogueRun){.currentTrack = -1};
}

uint32_t RogueRun_NextRandom(struct RogueRun *run)
{
	run->rng = run->rng * UINT32_C(1664525) + UINT32_C(1013904223);
	uint32_t value = run->rng;
	value = (value ^ (value >> 16)) * UINT32_C(0x21f0aaad);
	value = (value ^ (value >> 15)) * UINT32_C(0x735a2d97);
	return value ^ (value >> 15);
}

static unsigned RogueRun_RandomBelow(struct RogueRun *run, unsigned count)
{
	uint32_t threshold = (UINT32_C(0) - count) % count;
	uint32_t value;
	do
	{
		value = RogueRun_NextRandom(run);
	} while (value < threshold);
	return value % count;
}

void RogueRun_Start(struct RogueRun *run, uint32_t seed, int character, const int *tracks, unsigned trackCount)
{
	RogueRun_Reset(run);
	run->phase = ROGUE_READY;
	run->seed = seed;
	run->rng = seed;
	run->character = character;
	for (unsigned i = 0; i < trackCount; i++)
	{
		if ((unsigned)tracks[i] < 32)
		{
			run->trackPool |= UINT32_C(1) << tracks[i];
		}
	}
	run->tracksRemaining = run->trackPool;
}

bool RogueRun_BeginRace(struct RogueRun *run)
{
	if (run->phase != ROGUE_READY || run->trackPool == 0)
	{
		return false;
	}
	uint32_t candidates = run->tracksRemaining;
	if (candidates == 0)
	{
		run->tracksRemaining = run->trackPool;
		candidates = run->trackPool;
		if ((candidates & (candidates - 1)) != 0 && run->currentTrack >= 0)
		{
			candidates &= ~(UINT32_C(1) << run->currentTrack);
		}
	}
	int tracks[32];
	unsigned count = 0;
	for (int track = 0; track < 32; track++)
	{
		if ((candidates & (UINT32_C(1) << track)) != 0)
		{
			tracks[count++] = track;
		}
	}
	run->currentTrack = tracks[RogueRun_RandomBelow(run, count)];
	run->tracksRemaining &= ~(UINT32_C(1) << run->currentTrack);
	// Keep the event rolls on a separate stream so ordinary race and reward draws retain their seeds.
	uint64_t raceNumber = RogueRun_RaceNumber(run);
	struct RogueRun eventRandom = {.rng = run->seed ^ (UINT32_C(0xa511e9b3) * (uint32_t)raceNumber)};
	uint32_t events = 0;
	for (unsigned event = ROGUE_EVENT_NONE + 1; event < ROGUE_EVENT_COUNT; event++)
	{
		if (RogueRun_RandomBelow(&eventRandom, 100) < RogueRun_EventChance((enum RogueRaceEvent)event, raceNumber))
		{
			events |= ROGUE_EVENT_BIT(event);
		}
	}
	// Each of these replaces the whole grid.
	const uint32_t gridEvents = ROGUE_EVENT_BIT(ROGUE_EVENT_MIRROR_MATCH) | ROGUE_EVENT_BIT(ROGUE_EVENT_PENGUIN_YAY) |
	                            ROGUE_EVENT_BIT(ROGUE_EVENT_DOUBLE_TROUBLE) | ROGUE_EVENT_BIT(ROGUE_EVENT_PREY_VS_PREDATOR);
	for (uint32_t grid = events & gridEvents; (grid & (grid - 1)) != 0; grid = events & gridEvents)
	{
		unsigned drop = RogueRun_RandomBelow(&eventRandom, 2);
		uint32_t lowest = grid & (~grid + 1);
		events &= ~(drop == 0 ? lowest : grid & ~lowest);
	}
	// Nitro Vision has already turned every crate into a Nitro.
	if ((events & ROGUE_EVENT_BIT(ROGUE_EVENT_NITRO_VISION)) != 0)
	{
		events &= ~(ROGUE_EVENT_BIT(ROGUE_EVENT_GOLDEN_CRATES) | ROGUE_EVENT_BIT(ROGUE_EVENT_MASK_UP));
	}
	run->events = events;
	run->lastRaceProtected = false;
	run->goldenCrates = 0;
	run->phase = ROGUE_RACE;
	return true;
}

uint64_t RogueRun_RaceNumber(const struct RogueRun *run)
{
	return (uint64_t)run->wins + run->protectedLosses + 1;
}

unsigned RogueRun_EventChance(enum RogueRaceEvent event, uint64_t raceNumber)
{
	const struct RogueEventChance *chance = &RogueScaling.events[event];
	if (raceNumber < chance->firstRace)
	{
		return 0;
	}
	uint64_t percent = chance->basePercent + (raceNumber - chance->firstRace) * chance->stepPercent;
	return percent > chance->maxPercent ? chance->maxPercent : (unsigned)percent;
}

unsigned RogueRun_RampPercent(const struct RogueRamp *ramp, uint64_t raceNumber)
{
	if (raceNumber < ramp->firstRace)
	{
		return 0;
	}
	uint64_t steps = raceNumber - ramp->firstRace;
	if (ramp->startPercent >= ramp->kneePercent || ramp->fastStep == 0)
	{
		uint64_t percent = ramp->startPercent + steps * ramp->slowStep;
		return percent > ramp->maxPercent ? ramp->maxPercent : (unsigned)percent;
	}
	uint64_t fastSteps = (ramp->kneePercent - ramp->startPercent + ramp->fastStep - 1) / ramp->fastStep;
	uint64_t percent = steps <= fastSteps ? ramp->startPercent + steps * ramp->fastStep : ramp->kneePercent + (steps - fastSteps) * ramp->slowStep;
	if (steps <= fastSteps && percent > ramp->kneePercent)
	{
		percent = ramp->kneePercent;
	}
	return percent > ramp->maxPercent ? ramp->maxPercent : (unsigned)percent;
}

unsigned RogueRun_DifficultyTier(const struct RogueRun *run)
{
	if (RogueRun_HasEvent(run, ROGUE_EVENT_PENGUIN_YAY) || run->wins >= ROGUE_MAX_DIFFICULTY_TIER)
	{
		return ROGUE_MAX_DIFFICULTY_TIER;
	}
	return run->wins + (run->upgradeRanks[ROGUE_UPGRADE_RIVAL_BOUNTY] > 0);
}

int RogueRun_CpuDifficulty(const struct RogueRun *run, int difficulty, int maxDifficulty)
{
	if (run->phase != ROGUE_RACE)
	{
		return difficulty;
	}
	const struct RogueScaling *scaling = &RogueScaling;
	uint64_t steps = RogueRun_RaceNumber(run) - 1;
	uint64_t scaled;
	if (difficulty >= maxDifficulty)
	{
		scaled = (uint64_t)difficulty + steps * scaling->cpuDifficultyPastHardStep;
	}
	else
	{
		uint64_t hardSteps = (uint64_t)(maxDifficulty - difficulty + scaling->cpuDifficultyHardStep - 1) / scaling->cpuDifficultyHardStep;
		scaled = steps < hardSteps ? (uint64_t)difficulty + steps * scaling->cpuDifficultyHardStep :
		                             (uint64_t)maxDifficulty + (steps - hardSteps) * scaling->cpuDifficultyPastHardStep;
	}
	if (RogueRun_HasEvent(run, ROGUE_EVENT_PENGUIN_YAY))
	{
		if (scaled < (uint64_t)maxDifficulty)
		{
			scaled = (uint64_t)maxDifficulty;
		}
		scaled += scaling->penguinYayExtraDifficulty;
	}
	// Rival Bounty's toughness sits on top of the curve, so it keeps costing something past Hard.
	scaled += RogueRun_UpgradeEffects(run).extraBotDifficulty;
	return scaled > (uint64_t)scaling->cpuDifficultyMax ? scaling->cpuDifficultyMax : (int)scaled;
}

bool RogueRun_CanTakeShortcuts(const struct RogueRun *run)
{
	return run->phase == ROGUE_RACE && RogueRun_RaceNumber(run) >= RogueScaling.shortcutsRace;
}

bool RogueRun_HasAdvancedBots(const struct RogueRun *run)
{
	return run->phase == ROGUE_RACE && RogueRun_RaceNumber(run) >= RogueScaling.advancedBotsRace;
}

unsigned RogueRun_HeadStartMs(const struct RogueRun *run)
{
	uint64_t race = RogueRun_RaceNumber(run);
	if (run->phase != ROGUE_RACE || race < RogueScaling.headStartFirstRace)
	{
		return 0;
	}
	uint64_t ms = (race - RogueScaling.headStartFirstRace + 1) * RogueScaling.headStartStepMs;
	return ms > RogueScaling.headStartMaxMs ? RogueScaling.headStartMaxMs : (unsigned)ms;
}

unsigned RogueRun_NitroPercent(const struct RogueRun *run)
{
	if (run->phase != ROGUE_RACE)
	{
		return 0;
	}
	if (RogueRun_HasEvent(run, ROGUE_EVENT_NITRO_VISION))
	{
		return 100;
	}
	return RogueRun_RampPercent(&RogueScaling.trackNitros, RogueRun_RaceNumber(run));
}

unsigned RogueRun_StartBoostPercent(const struct RogueRun *run, unsigned spawnSlot)
{
	const struct RogueScaling *scaling = &RogueScaling;
	uint64_t race = RogueRun_RaceNumber(run);
	unsigned late = run->phase == ROGUE_RACE ? RogueRun_RampPercent(&scaling->startBoost, race) : 0;
	if (late == 0)
	{
		return spawnSlot < scaling->startBoostBaseSlots ? scaling->startBoostBasePercent : 0;
	}
	// The eligible rows widen by one every few races until the whole grid can launch.
	uint64_t slots = scaling->startBoostBaseSlots + (race - scaling->startBoost.firstRace) / scaling->startBoostSlotRaces;
	return spawnSlot < slots ? late : 0;
}

unsigned RogueRun_BotSpecialItemPercent(const struct RogueRun *run)
{
	return run->phase == ROGUE_RACE ? RogueRun_RampPercent(&RogueScaling.botSpecialItems, RogueRun_RaceNumber(run)) : 0;
}

bool RogueRun_CanPowerSlide(const struct RogueRun *run)
{
	return run->upgradeRanks[ROGUE_UPGRADE_POWER_SLIDE] != 0;
}

unsigned RogueRun_OpponentCount(const struct RogueRun *run)
{
	return RogueRun_HasEvent(run, ROGUE_EVENT_PENGUIN_YAY) ? 1 : ROGUE_OPPONENT_COUNT;
}

unsigned RogueRun_RollOpponents(const struct RogueRun *run, int opponents[ROGUE_OPPONENT_COUNT])
{
	if (RogueRun_HasEvent(run, ROGUE_EVENT_MIRROR_MATCH))
	{
		for (unsigned i = 0; i < ROGUE_OPPONENT_COUNT; i++)
		{
			opponents[i] = run->character;
		}
		return 0;
	}
	if (RogueRun_HasEvent(run, ROGUE_EVENT_PREY_VS_PREDATOR))
	{
		for (unsigned i = 0; i < ROGUE_OPPONENT_COUNT; i++)
		{
			opponents[i] = DINGODILE;
		}
		return 0;
	}
	if (RogueRun_HasEvent(run, ROGUE_EVENT_PENGUIN_YAY))
	{
		opponents[0] = PENTA_PENGUIN;
		return 1;
	}
	uint64_t raceNumber = RogueRun_RaceNumber(run);
	// Derive a separate stream so grid draws leave track and reward draws alone.
	struct RogueRun grid = {.rng = run->seed ^ (UINT32_C(0x9e3779b9) * (uint32_t)raceNumber)};
	int pool[8 + 1];
	unsigned count = 0;
	for (int racer = CRASH_BANDICOOT; racer <= PURA; racer++)
	{
		if (racer != run->character)
		{
			pool[count++] = racer;
		}
	}
	if (run->character != N_TROPY)
	{
		pool[count++] = N_TROPY;
	}
	for (unsigned i = 0; i < ROGUE_OPPONENT_COUNT; i++)
	{
		unsigned pick = RogueRun_RandomBelow(&grid, count);
		opponents[i] = pool[pick];
		pool[pick] = pool[--count];
	}
	if (RogueRun_HasEvent(run, ROGUE_EVENT_DOUBLE_TROUBLE))
	{
		opponents[0] = PENTA_PENGUIN;
		opponents[1] = NITROS_OXIDE;
		return (1u << 0) | (1u << 1);
	}

	unsigned tier = RogueRun_DifficultyTier(run);
	if (tier == 0 || RogueRun_RandomBelow(&grid, ROGUE_MAX_DIFFICULTY_TIER) >= tier)
	{
		return 0;
	}
	// Penta and Oxide each get their own rising roll, so both can share the grid.
	unsigned pentaChance = RogueRun_RampPercent(&RogueScaling.pentaRival, raceNumber);
	unsigned oxideChance = RogueRun_RampPercent(&RogueScaling.oxideRival, raceNumber);
	unsigned mask = 0;
	if (pentaChance > 0 && run->character != PENTA_PENGUIN && RogueRun_RandomBelow(&grid, 100) < pentaChance)
	{
		unsigned slot = RogueRun_RandomBelow(&grid, ROGUE_OPPONENT_COUNT);
		opponents[slot] = PENTA_PENGUIN;
		mask |= 1u << slot;
	}
	if (oxideChance > 0 && run->character != NITROS_OXIDE && RogueRun_RandomBelow(&grid, 100) < oxideChance)
	{
		unsigned slot;
		do
		{
			slot = RogueRun_RandomBelow(&grid, ROGUE_OPPONENT_COUNT);
		} while ((mask & (1u << slot)) != 0);
		opponents[slot] = NITROS_OXIDE;
		mask |= 1u << slot;
	}
	if (mask != 0)
	{
		return mask;
	}

	static const int bosses[] = {RIPPER_ROO, PAPU_PAPU, KOMODO_JOE, PINSTRIPE, FAKE_CRASH, PENTA_PENGUIN};
	int rival;
	if (oxideChance == 0 && tier == ROGUE_MAX_DIFFICULTY_TIER && run->character != NITROS_OXIDE && RogueRun_RandomBelow(&grid, 32) == 0)
	{
		rival = NITROS_OXIDE;
	}
	else
	{
		do
		{
			rival = bosses[RogueRun_RandomBelow(&grid, sizeof(bosses) / sizeof(bosses[0]))];
		} while (rival == run->character || (pentaChance > 0 && rival == PENTA_PENGUIN));
	}
	unsigned slot = RogueRun_RandomBelow(&grid, ROGUE_OPPONENT_COUNT);
	opponents[slot] = rival;
	return 1u << slot;
}

// Each rank already owned moves a stackable upgrade one rarity tier up.
static unsigned RogueRun_RankTier(enum RogueUpgradeId id, uint32_t ownedRank)
{
	uint64_t tier = (uint64_t)RogueUpgrades[id].rarity + (RogueUpgrades[id].repeatable ? ownedRank : 0);
	return tier > 100 ? 100 : (unsigned)tier;
}

static unsigned RogueRun_RewardWeight(const struct RogueRun *run, enum RogueUpgradeId id)
{
	unsigned tier = RogueRun_RankTier(id, run->upgradeRanks[id]);
	return tier > ROGUE_LEGENDARY ? 1 : 8u >> tier;
}

static bool RogueRun_CanOffer(const struct RogueRun *run, enum RogueUpgradeId id)
{
	const struct RogueUpgrade *upgrade = &RogueUpgrades[id];
	uint32_t rank = run->upgradeRanks[id];
	return run->wins >= upgrade->minWins &&
	       (rank == 0 || (upgrade->repeatable && (upgrade->maxRank == 0 || rank < upgrade->maxRank)));
}

static void RogueRun_RollRewards(struct RogueRun *run, uint32_t previousOffers)
{
	enum RogueUpgradeId eligible[ROGUE_UPGRADE_COUNT];
	unsigned count = 0;
	run->rewardCount = 0;
	// Until it is bought, Power Slide takes the first shop slot.
	if (RogueRun_CanOffer(run, ROGUE_UPGRADE_POWER_SLIDE))
	{
		run->rewards[run->rewardCount++] = ROGUE_UPGRADE_POWER_SLIDE;
	}
	for (unsigned i = 0; i < ROGUE_UPGRADE_COUNT; i++)
	{
		if (i != ROGUE_UPGRADE_POWER_SLIDE && RogueRun_CanOffer(run, (enum RogueUpgradeId)i))
		{
			eligible[count++] = (enum RogueUpgradeId)i;
		}
	}
	while (count > 0 && run->rewardCount < ROGUE_REWARD_COUNT)
	{
		unsigned weights[ROGUE_UPGRADE_COUNT];
		unsigned totalWeight = 0;
		for (unsigned i = 0; i < count; i++)
		{
			weights[i] = previousOffers & (1u << eligible[i]) ? 0 : RogueRun_RewardWeight(run, eligible[i]);
			totalWeight += weights[i];
		}
		if (totalWeight == 0)
		{
			previousOffers = 0;
			continue;
		}
		unsigned roll = RogueRun_RandomBelow(run, totalWeight);
		unsigned choice = 0;
		while (roll >= weights[choice])
		{
			roll -= weights[choice++];
		}
		enum RogueUpgradeId reward = eligible[choice];
		run->rewards[run->rewardCount++] = reward;
		eligible[choice] = eligible[--count];
	}
}

unsigned RogueRun_WinWumpaBonus(uint64_t raceNumber)
{
	(void)raceNumber;
	return RogueScaling.winWumpaBonus;
}

unsigned RogueRun_RaceWinWumpaBonus(const struct RogueRun *run)
{
	return RogueRun_HasEvent(run, ROGUE_EVENT_NITRO_VISION) ? 10 : RogueRun_WinWumpaBonus((uint64_t)run->wins + run->protectedLosses);
}

unsigned RogueRun_EventWumpaBonus(const struct RogueRun *run)
{
	unsigned bonus = 0;
	if (RogueRun_HasEvent(run, ROGUE_EVENT_GOLDEN_CRATES))
	{
		bonus += run->goldenCrates * 5;
	}
	if (RogueRun_HasEvent(run, ROGUE_EVENT_DOUBLE_TROUBLE))
	{
		bonus += 10;
	}
	if (RogueRun_HasEvent(run, ROGUE_EVENT_CTR_CHALLENGE))
	{
		bonus += 10;
	}
	return bonus;
}

unsigned RogueRun_BountyWumpaBonus(const struct RogueRun *run)
{
	return run->upgradeRanks[ROGUE_UPGRADE_RIVAL_BOUNTY] != 0 ? RogueUpgrades[ROGUE_UPGRADE_RIVAL_BOUNTY].effects.finishWumpaBonus : 0;
}

bool RogueRun_FinishRace(struct RogueRun *run, bool won, uint32_t raceTimeMs, unsigned finishWumpa)
{
	if (run->phase != ROGUE_RACE)
	{
		return false;
	}
	run->raceTimeMs += raceTimeMs;
	if (won && run->wins < UINT32_MAX)
	{
		run->wins++;
	}
	run->finishWumpa = finishWumpa > ROGUE_FINISH_WUMPA_MAX ? ROGUE_FINISH_WUMPA_MAX : finishWumpa;
	// Juiced Start's full fruit meter costs the finish fruit.
	if (run->upgradeRanks[ROGUE_UPGRADE_JUICED_START] != 0)
	{
		run->finishWumpa = 0;
	}
	unsigned credit = run->finishWumpa + RogueRun_BountyWumpaBonus(run) +
	                  (won ? RogueRun_RaceWinWumpaBonus(run) + RogueRun_EventWumpaBonus(run) : 0);
	uint32_t room = UINT32_MAX - run->wumpaBank;
	run->wumpaBank += credit > room ? room : credit;
	if (won)
	{
		run->phase = ROGUE_REWARD;
		run->shopRerolls = 0;
		RogueRun_RollRewards(run, 0);
	}
	else if (run->upgradeRanks[ROGUE_UPGRADE_EXTRA_LIFE] != 0)
	{
		run->upgradeRanks[ROGUE_UPGRADE_EXTRA_LIFE]--;
		run->protectedLosses++;
		run->protectedLossTimeMs += raceTimeMs;
		run->lastRaceProtected = true;
		run->rewardCount = 0;
		run->phase = ROGUE_REWARD;
	}
	else
	{
		run->phase = ROGUE_DEFEAT;
	}
	return true;
}

unsigned RogueRun_UpgradePrice(enum RogueUpgradeId id)
{
	return RogueRun_UpgradeRankPrice(id, 0);
}

unsigned RogueRun_UpgradeRankPrice(enum RogueUpgradeId id, uint32_t ownedRank)
{
	static const unsigned prices[] = {10, 20, 35, 50};
	const struct RogueUpgrade *upgrade = &RogueUpgrades[id];
	unsigned tier = RogueRun_RankTier(id, ownedRank);
	uint64_t price = tier <= ROGUE_LEGENDARY ? prices[tier] : prices[ROGUE_LEGENDARY] + (uint64_t)(tier - ROGUE_LEGENDARY) * ROGUE_STACK_PRICE_STEP;
	if (upgrade->priceOverride != 0)
	{
		price = upgrade->priceOverride + (price - prices[upgrade->rarity]);
	}
	return price > UINT32_MAX ? UINT32_MAX : (unsigned)price;
}

unsigned RogueRun_OfferPrice(const struct RogueRun *run, enum RogueUpgradeId id)
{
	if (id != ROGUE_UPGRADE_EXTRA_LIFE)
	{
		return RogueRun_UpgradeRankPrice(id, run->upgradeRanks[id]);
	}
	// Lives already bought: the ones spent on losses plus the one being carried.
	uint64_t bought = (uint64_t)run->protectedLosses + run->upgradeRanks[ROGUE_UPGRADE_EXTRA_LIFE];
	if (bought < sizeof(rogueExtraLifePrices) / sizeof(rogueExtraLifePrices[0]))
	{
		return rogueExtraLifePrices[bought];
	}
	uint64_t last = sizeof(rogueExtraLifePrices) / sizeof(rogueExtraLifePrices[0]) - 1;
	uint64_t scaled = rogueExtraLifePrices[last] + (bought - last) * ROGUE_EXTRA_LIFE_PRICE_STEP;
	return scaled > UINT32_MAX ? UINT32_MAX : (unsigned)scaled;
}

bool RogueRun_BuyUpgrade(struct RogueRun *run, unsigned choice)
{
	if (run->phase != ROGUE_REWARD || choice >= run->rewardCount)
	{
		return false;
	}
	enum RogueUpgradeId id = run->rewards[choice];
	unsigned price = RogueRun_OfferPrice(run, id);
	if (run->wumpaBank < price || run->upgradeRanks[id] == UINT32_MAX)
	{
		return false;
	}
	run->wumpaBank -= price;
	if (RogueUpgrades[id].startItem)
	{
		for (unsigned i = 0; i < ROGUE_UPGRADE_COUNT; i++)
		{
			if (RogueUpgrades[i].startItem)
			{
				run->upgradeRanks[i] = 0;
			}
		}
	}
	run->upgradeRanks[id]++;
	run->rewardCount--;
	for (unsigned i = choice; i < run->rewardCount; i++)
	{
		run->rewards[i] = run->rewards[i + 1];
	}
	return true;
}

uint64_t RogueRun_RerollPrice(const struct RogueRun *run)
{
	return UINT64_C(5) * ((uint64_t)run->shopRerolls + 1);
}

bool RogueRun_RerollShop(struct RogueRun *run)
{
	uint64_t price = RogueRun_RerollPrice(run);
	if (run->phase != ROGUE_REWARD || run->lastRaceProtected || price > run->wumpaBank)
	{
		return false;
	}
	uint32_t previousOffers = 0;
	for (unsigned i = 0; i < run->rewardCount; i++)
	{
		previousOffers |= 1u << run->rewards[i];
	}
	struct RogueRun rerolled = *run;
	RogueRun_RollRewards(&rerolled, previousOffers);
	for (unsigned i = 0; i < rerolled.rewardCount; i++)
	{
		if ((previousOffers & (1u << rerolled.rewards[i])) == 0)
		{
			rerolled.wumpaBank -= (uint32_t)price;
			rerolled.shopRerolls++;
			*run = rerolled;
			return true;
		}
	}
	return false;
}

bool RogueRun_LeaveShop(struct RogueRun *run)
{
	if (run->phase != ROGUE_REWARD)
	{
		return false;
	}
	run->rewardCount = 0;
	run->phase = ROGUE_READY;
	return true;
}

struct RogueEffects RogueRun_UpgradeEffects(const struct RogueRun *run)
{
	struct RogueEffects effects = {.finishWumpaBonus = RogueRun_BountyWumpaBonus(run)};
	for (unsigned i = 0; i < ROGUE_UPGRADE_COUNT; i++)
	{
		uint32_t rank = run->upgradeRanks[i];
		if (rank == 0)
		{
			continue;
		}
		const struct RogueEffects *upgrade = &RogueUpgrades[i].effects;
		// Even a small boost fills the native reserve meter beyond this scale.
		int effectiveRank = rank > 100000 ? 100000 : (int)rank;
		effects.startingWumpa += upgrade->startingWumpa;
		effects.startingTurbo |= upgrade->startingTurbo;
		if (upgrade->startingItem != 0)
		{
			effects.startingItem = upgrade->startingItem;
			effects.startingItemCount = upgrade->startingItemCount;
		}
		effects.keepWumpaOnFalls |= upgrade->keepWumpaOnFalls;
		effects.extraReservePercent += upgrade->extraReservePercent * effectiveRank;
		effects.extraTechniqueFire += upgrade->extraTechniqueFire * effectiveRank;
		effects.extraBotDifficulty += upgrade->extraBotDifficulty;
		effects.wumpaPerItemHit += upgrade->wumpaPerItemHit;
		effects.extraItemSizePercent += upgrade->extraItemSizePercent * effectiveRank;
		effects.padReservePercent += upgrade->padReservePercent * effectiveRank;
		effects.driftReservePercent += upgrade->driftReservePercent * effectiveRank;
		effects.launchReservePercent += upgrade->launchReservePercent * effectiveRank;
		effects.reservesPerItemHit += upgrade->reservesPerItemHit * effectiveRank;
		effects.extraPickupWumpa += upgrade->extraPickupWumpa;
		effects.cleanLapReserves += upgrade->cleanLapReserves;
		effects.spareShield |= upgrade->spareShield;
		effects.comebackTurbo |= upgrade->comebackTurbo;
		effects.recoveryTurbo |= upgrade->recoveryTurbo;
		effects.keepWumpaOnSpin |= upgrade->keepWumpaOnSpin;
		effects.accelerationPercent += upgrade->accelerationPercent * effectiveRank;
		effects.handlingPercent += upgrade->handlingPercent * effectiveRank;
		effects.topSpeedPercent += upgrade->topSpeedPercent * effectiveRank;
	}
	if (effects.startingWumpa > 10)
	{
		effects.startingWumpa = 10;
	}
	return effects;
}

static uint32_t RogueRun_ReadWord(const uint8_t *bytes)
{
	return (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8) | ((uint32_t)bytes[2] << 16) | ((uint32_t)bytes[3] << 24);
}

static void RogueRun_WriteWord(uint8_t *bytes, uint32_t word)
{
	for (unsigned i = 0; i < 4; i++)
	{
		bytes[i] = (uint8_t)(word >> (i * 8));
	}
}

static bool RogueScores_Better(const struct RogueScore *entry, const struct RogueScore *other)
{
	return entry->wins > other->wins || (entry->wins == other->wins && entry->winningTimeMs < other->winningTimeMs);
}

unsigned RogueScores_Position(const struct RogueScores *scores, const struct RogueScore *entry)
{
	if (entry->wins == 0)
	{
		return ROGUE_SCORE_COUNT;
	}
	unsigned index = 0;
	while (index < scores->count && !RogueScores_Better(entry, &scores->entries[index]))
	{
		index++;
	}
	return index;
}

static bool RogueScores_ValidEntry(const struct RogueScore *entry)
{
	if (entry->wins == 0 || (unsigned)entry->character > FAKE_CRASH || entry->initials[ROGUE_INITIALS_LENGTH] != '\0')
	{
		return false;
	}
	for (unsigned i = 0; i < ROGUE_INITIALS_LENGTH; i++)
	{
		if (entry->initials[i] < 'A' || entry->initials[i] > 'Z')
		{
			return false;
		}
	}
	return true;
}

bool RogueScores_Insert(struct RogueScores *scores, const struct RogueScore *entry)
{
	if (!RogueScores_ValidEntry(entry))
	{
		return false;
	}
	unsigned index = RogueScores_Position(scores, entry);
	if (index == ROGUE_SCORE_COUNT)
	{
		return false;
	}
	if (scores->count < ROGUE_SCORE_COUNT)
	{
		scores->count++;
	}
	for (unsigned i = scores->count - 1; i > index; i--)
	{
		scores->entries[i] = scores->entries[i - 1];
	}
	scores->entries[index] = *entry;
	return true;
}

size_t RogueScores_Encode(const struct RogueScores *scores, uint8_t bytes[ROGUE_SCORES_FILE_SIZE])
{
	memcpy(bytes, "CTRS", 4);
	bytes[4] = 1;
	bytes[5] = (uint8_t)scores->count;
	for (unsigned i = 0; i < scores->count; i++)
	{
		const struct RogueScore *entry = &scores->entries[i];
		uint8_t *record = bytes + 6 + i * 16;
		memcpy(record, entry->initials, ROGUE_INITIALS_LENGTH);
		record[3] = (uint8_t)entry->character;
		RogueRun_WriteWord(record + 4, entry->wins);
		RogueRun_WriteWord(record + 8, (uint32_t)entry->winningTimeMs);
		RogueRun_WriteWord(record + 12, (uint32_t)(entry->winningTimeMs >> 32));
	}
	return 6 + scores->count * 16;
}

bool RogueScores_Decode(struct RogueScores *scores, const uint8_t *bytes, size_t size)
{
	if (size < 6 || memcmp(bytes, "CTRS", 4) != 0 || bytes[4] != 1 || bytes[5] > ROGUE_SCORE_COUNT ||
	    size != 6 + (size_t)bytes[5] * 16)
	{
		return false;
	}
	struct RogueScores decoded = {.count = bytes[5]};
	for (unsigned i = 0; i < decoded.count; i++)
	{
		const uint8_t *record = bytes + 6 + i * 16;
		struct RogueScore *entry = &decoded.entries[i];
		memcpy(entry->initials, record, ROGUE_INITIALS_LENGTH);
		entry->character = record[3];
		entry->wins = RogueRun_ReadWord(record + 4);
		entry->winningTimeMs = RogueRun_ReadWord(record + 8) | ((uint64_t)RogueRun_ReadWord(record + 12) << 32);
		if (!RogueScores_ValidEntry(entry) || (i > 0 && RogueScores_Better(entry, &decoded.entries[i - 1])))
		{
			return false;
		}
	}
	*scores = decoded;
	return true;
}

bool RogueRun_EncodeCheckpoint(const struct RogueRun *run, uint8_t bytes[ROGUE_CHECKPOINT_SIZE])
{
	if (run->phase != ROGUE_RACE)
	{
		return false;
	}
	memcpy(bytes, "CTRR", 4);
	bytes[4] = 11;
	RogueRun_WriteWord(bytes + 5, run->seed);
	RogueRun_WriteWord(bytes + 9, run->rng);
	bytes[13] = (uint8_t)run->character;
	bytes[14] = (uint8_t)run->currentTrack;
	RogueRun_WriteWord(bytes + 15, run->wins);
	RogueRun_WriteWord(bytes + 19, run->tracksRemaining);
	RogueRun_WriteWord(bytes + 23, (uint32_t)run->raceTimeMs);
	RogueRun_WriteWord(bytes + 27, (uint32_t)(run->raceTimeMs >> 32));
	RogueRun_WriteWord(bytes + 31, run->itemHits);
	RogueRun_WriteWord(bytes + 35, run->rescues);
	for (unsigned i = 0; i < ROGUE_UPGRADE_ACCELERATION; i++)
	{
		RogueRun_WriteWord(bytes + 39 + i * 4, run->upgradeRanks[i]);
	}
	// Older versions held a single event here; version 10 keeps the stacked set at the end.
	bytes[ROGUE_CHECKPOINT_V2_SIZE] = 0;
	RogueRun_WriteWord(bytes + ROGUE_CHECKPOINT_V3_SIZE, run->wumpaBank);
	for (unsigned i = ROGUE_UPGRADE_ACCELERATION; i < ROGUE_UPGRADE_CHANGE_CHARACTER; i++)
	{
		RogueRun_WriteWord(bytes + ROGUE_CHECKPOINT_V4_SIZE + (i - ROGUE_UPGRADE_ACCELERATION) * 4, run->upgradeRanks[i]);
	}
	RogueRun_WriteWord(bytes + ROGUE_CHECKPOINT_V7_SIZE - 12, run->protectedLosses);
	RogueRun_WriteWord(bytes + ROGUE_CHECKPOINT_V7_SIZE - 8, (uint32_t)run->protectedLossTimeMs);
	RogueRun_WriteWord(bytes + ROGUE_CHECKPOINT_V7_SIZE - 4, (uint32_t)(run->protectedLossTimeMs >> 32));
	bytes[ROGUE_CHECKPOINT_V7_SIZE] = (uint8_t)run->engine;
	for (unsigned i = ROGUE_UPGRADE_CHANGE_CHARACTER; i < ROGUE_UPGRADE_START_BOMB; i++)
	{
		RogueRun_WriteWord(bytes + ROGUE_CHECKPOINT_V8_SIZE + (i - ROGUE_UPGRADE_CHANGE_CHARACTER) * 4, run->upgradeRanks[i]);
	}
	RogueRun_WriteWord(bytes + ROGUE_CHECKPOINT_V9_SIZE, run->events);
	for (unsigned i = ROGUE_UPGRADE_START_BOMB; i < ROGUE_UPGRADE_COUNT; i++)
	{
		RogueRun_WriteWord(bytes + ROGUE_CHECKPOINT_V10_SIZE + (i - ROGUE_UPGRADE_START_BOMB) * 4, run->upgradeRanks[i]);
	}
	return true;
}

bool RogueRun_DecodeCheckpoint(struct RogueRun *run, const uint8_t *bytes, size_t size, const int *tracks, unsigned trackCount)
{
	enum { LEGACY_RACES = 4, LEGACY_UPGRADES = 9, LEGACY_SIZE = 16 + LEGACY_RACES + LEGACY_UPGRADES };
	bool legacy = size == LEGACY_SIZE && bytes[4] == 1;
	bool version2 = size == ROGUE_CHECKPOINT_V2_SIZE && bytes[4] == 2;
	bool version3 = size == ROGUE_CHECKPOINT_V3_SIZE && bytes[4] == 3;
	bool version4 = size == ROGUE_CHECKPOINT_V4_SIZE && bytes[4] == 4;
	bool version11 = size == ROGUE_CHECKPOINT_SIZE && bytes[4] == 11;
	bool version10 = version11 || (size == ROGUE_CHECKPOINT_V10_SIZE && bytes[4] == 10);
	bool version9 = version10 || (size == ROGUE_CHECKPOINT_V9_SIZE && bytes[4] == 9);
	bool version8 = version9 || (size == ROGUE_CHECKPOINT_V8_SIZE && bytes[4] == 8);
	bool version7 = version8 || (size == ROGUE_CHECKPOINT_V7_SIZE && bytes[4] == 7);
	bool version6 = version7 || (size == ROGUE_CHECKPOINT_V7_SIZE && bytes[4] == 6);
	bool version5 = version6 || (size == ROGUE_CHECKPOINT_V7_SIZE && bytes[4] == 5);
	if ((!legacy && !version2 && !version3 && !version4 && !version5) ||
	    memcmp(bytes, "CTRR", 4) != 0 || bytes[13] > FAKE_CRASH)
	{
		return false;
	}
	struct RogueRun restored;
	RogueRun_Start(&restored, RogueRun_ReadWord(bytes + 5), bytes[13], tracks, trackCount);
	if (version8)
	{
		if (bytes[ROGUE_CHECKPOINT_V7_SIZE] >= ROGUE_ENGINE_COUNT)
		{
			return false;
		}
		restored.engine = (enum RogueEngine)bytes[ROGUE_CHECKPOINT_V7_SIZE];
	}
	restored.rng = RogueRun_ReadWord(bytes + 9);
	restored.phase = ROGUE_RACE;
	if (version3 || version4 || version5)
	{
		unsigned eventCount = version7 ? ROGUE_EVENT_COUNT : version6 ? ROGUE_EVENT_MASK_UP : version5 ? ROGUE_EVENT_GOLDEN_CRATES :
		                      version4 ? ROGUE_EVENT_INCREDIBLY_GASSY : ROGUE_EVENT_MIRRORED_TRACK;
		if (bytes[ROGUE_CHECKPOINT_V2_SIZE] >= eventCount)
		{
			return false;
		}
		unsigned event = bytes[ROGUE_CHECKPOINT_V2_SIZE];
		restored.events = event != ROGUE_EVENT_NONE ? ROGUE_EVENT_BIT(event) : 0;
	}
	if (version10)
	{
		restored.events = RogueRun_ReadWord(bytes + ROGUE_CHECKPOINT_V9_SIZE);
		if ((restored.events & ~ROGUE_EVENT_ALL_BITS) != 0)
		{
			return false;
		}
	}
	if (version4 || version5)
	{
		restored.wumpaBank = RogueRun_ReadWord(bytes + ROGUE_CHECKPOINT_V3_SIZE);
	}
	if (version5)
	{
		restored.protectedLosses = RogueRun_ReadWord(bytes + ROGUE_CHECKPOINT_V7_SIZE - 12);
		restored.protectedLossTimeMs = RogueRun_ReadWord(bytes + ROGUE_CHECKPOINT_V7_SIZE - 8) |
		                               ((uint64_t)RogueRun_ReadWord(bytes + ROGUE_CHECKPOINT_V7_SIZE - 4) << 32);
	}
	if (legacy)
	{
		restored.wins = bytes[15];
		if (restored.wins > LEGACY_RACES || bytes[14] >= 3)
		{
			return false;
		}
		// Preserve the current course and previously played courses in the first cycle.
		uint32_t seen = 0;
		for (unsigned i = 0; i < LEGACY_RACES; i++)
		{
			unsigned track = bytes[16 + i];
			if (track >= 32 || (restored.trackPool & (UINT32_C(1) << track)) == 0)
			{
				return false;
			}
			uint32_t trackBit = UINT32_C(1) << track;
			if ((seen & trackBit) != 0)
			{
				return false;
			}
			seen |= trackBit;
			if (i <= restored.wins)
			{
				restored.tracksRemaining &= ~trackBit;
			}
		}
		if (restored.wins == LEGACY_RACES)
		{
			restored.phase = ROGUE_READY;
			if (!RogueRun_BeginRace(&restored))
			{
				return false;
			}
			restored.events = 0;
		}
		else
		{
			restored.currentTrack = bytes[16 + restored.wins];
		}
	}
	else
	{
		restored.currentTrack = bytes[14];
		restored.wins = RogueRun_ReadWord(bytes + 15);
		restored.tracksRemaining = RogueRun_ReadWord(bytes + 19);
		restored.raceTimeMs = RogueRun_ReadWord(bytes + 23) | ((uint64_t)RogueRun_ReadWord(bytes + 27) << 32);
		restored.itemHits = RogueRun_ReadWord(bytes + 31);
		restored.rescues = RogueRun_ReadWord(bytes + 35);
	}
	if ((unsigned)restored.currentTrack >= 32 ||
	    (restored.trackPool & (UINT32_C(1) << restored.currentTrack)) == 0 ||
	    (restored.tracksRemaining & ((UINT32_C(1) << restored.currentTrack) | ~restored.trackPool)) != 0 ||
	    restored.protectedLosses > restored.wins || restored.protectedLossTimeMs > restored.raceTimeMs ||
	    (restored.protectedLosses == 0 && restored.protectedLossTimeMs != 0))
	{
		return false;
	}
	uint32_t earlyWins = restored.wins < ROGUE_LATE_RACE_WINS ? restored.wins : ROGUE_LATE_RACE_WINS;
	uint32_t lateWins = restored.wins - earlyWins;
	// Checkpoints from the earlier build may include a 20-Wumpa late win bonus.
	enum { LEGACY_LATE_WIN_BONUS = 20 };
	uint64_t maxWumpa = (uint64_t)earlyWins * (ROGUE_FINISH_WUMPA_MAX + RogueRun_WinWumpaBonus(ROGUE_LATE_RACE_WINS)) +
	                    (uint64_t)lateWins * (ROGUE_FINISH_WUMPA_MAX + LEGACY_LATE_WIN_BONUS);
	if (version5)
	{
		unsigned bounty = RogueUpgrades[ROGUE_UPGRADE_RIVAL_BOUNTY].effects.finishWumpaBonus;
		maxWumpa += (uint64_t)restored.wins * bounty + (uint64_t)restored.protectedLosses * (ROGUE_FINISH_WUMPA_MAX + bounty);
		maxWumpa += (uint64_t)restored.protectedLosses *
		            (RogueRun_WinWumpaBonus(ROGUE_LATE_RACE_WINS + 1) - RogueRun_WinWumpaBonus(ROGUE_LATE_RACE_WINS));
	}
	if (version6)
	{
		maxWumpa += (uint64_t)restored.wins * (5 * ROGUE_GOLDEN_CRATE_COUNT);
	}
	if (restored.wumpaBank > maxWumpa)
	{
		return false;
	}
	uint64_t totalRanks = 0;
	for (unsigned i = 0; i < ROGUE_UPGRADE_COUNT; i++)
	{
		uint32_t rank = 0;
		if (legacy)
		{
			rank = i < LEGACY_UPGRADES ? bytes[20 + i] : 0;
		}
		else if (i < ROGUE_UPGRADE_ACCELERATION)
		{
			rank = RogueRun_ReadWord(bytes + 39 + i * 4);
		}
		else if (i < ROGUE_UPGRADE_CHANGE_CHARACTER && version5)
		{
			rank = RogueRun_ReadWord(bytes + ROGUE_CHECKPOINT_V4_SIZE + (i - ROGUE_UPGRADE_ACCELERATION) * 4);
		}
		else if (version9 && i >= ROGUE_UPGRADE_CHANGE_CHARACTER && i < ROGUE_UPGRADE_START_BOMB)
		{
			rank = RogueRun_ReadWord(bytes + ROGUE_CHECKPOINT_V8_SIZE + (i - ROGUE_UPGRADE_CHANGE_CHARACTER) * 4);
		}
		else if (version11 && i >= ROGUE_UPGRADE_START_BOMB)
		{
			rank = RogueRun_ReadWord(bytes + ROGUE_CHECKPOINT_V10_SIZE + (i - ROGUE_UPGRADE_START_BOMB) * 4);
		}
		// Rerolls can sell the same repeatable upgrade twice after one win.
		uint64_t maxRank = version8 && RogueUpgrades[i].repeatable ? maxWumpa / RogueRun_UpgradePrice(i) : restored.wins;
		if (rank > maxRank || (rank > 1 && !RogueUpgrades[i].repeatable) ||
		    (RogueUpgrades[i].maxRank != 0 && rank > RogueUpgrades[i].maxRank) ||
		    (rank != 0 && RogueUpgrades[i].minWins > restored.wins))
		{
			return false;
		}
		restored.upgradeRanks[i] = rank;
		totalRanks += rank;
	}
	// With the win bonus, banked fruit can fund more than one Common upgrade per win.
	uint64_t maxRanks = maxWumpa / RogueRun_UpgradePrice(ROGUE_UPGRADE_TURBO);
	if ((version4 || version5 ? totalRanks > maxRanks : totalRanks != restored.wins) ||
	    restored.upgradeRanks[ROGUE_UPGRADE_EXTRA_LIFE] > restored.wins - restored.protectedLosses)
	{
		return false;
	}
	// Runs saved before power sliding became an upgrade already had it.
	if (!version11)
	{
		restored.upgradeRanks[ROGUE_UPGRADE_POWER_SLIDE] = 1;
	}
	*run = restored;
	return true;
}

