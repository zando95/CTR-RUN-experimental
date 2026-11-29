#include <rogue_run.h>
#include <namespace_Characters.h>
#include <string.h>

const struct RogueUpgrade RogueUpgrades[ROGUE_UPGRADE_COUNT] = {
    [ROGUE_UPGRADE_WUMPA] = {"START WITH 5 EXTRA WUMPA", 1, {.startingWumpa = 5}, .rarity = ROGUE_UNCOMMON},
    [ROGUE_UPGRADE_TURBO] = {"START WITH A TURBO", 1, {.startingTurbo = true}},
    [ROGUE_UPGRADE_RESCUE] = {"LOSE NO WUMPA ON FALLS", 1, {.keepWumpaOnFalls = true}, "KEEP ALL WUMPA WHEN RESCUED", .rarity = ROGUE_RARE},
    [ROGUE_UPGRADE_POCKET_WUMPA] = {"START WITH 3 EXTRA WUMPA", 1, {.startingWumpa = 3}},
    [ROGUE_UPGRADE_EXTENDED_RESERVES] = {"EXTENDED RESERVES", 1, {.extraReservePercent = 5}, "ADD 5% TO BOOST RESERVES", .repeatable = true},
    [ROGUE_UPGRADE_TECHNIQUE_BOOST] = {"TECHNIQUE BOOST", 1, {.extraTechniqueFire = 0x40}, "STRONGER DRIFT AND LANDING BOOSTS", .rarity = ROGUE_UNCOMMON},
    [ROGUE_UPGRADE_RIVAL_BOUNTY] = {"RIVAL BOUNTY", 1, {.extraReservePercent = 15, .extraBotDifficulty = 30, .finishWumpaBonus = 4},
                                   "TOUGHER CPU, 15% MORE RESERVES AND 4 WUMPA AT THE FINISH"},
    [ROGUE_UPGRADE_FRUIT_ON_HIT] = {"WUMPA BOUNTY", 1, {.wumpaPerItemHit = 2}, "EARN 2 WUMPA FOR EACH ITEM HIT", .rarity = ROGUE_UNCOMMON},
    [ROGUE_UPGRADE_OVERSIZED_ITEMS] = {"OVERSIZED ITEMS", 1, {.extraItemSizePercent = 50}, "BOMBS AND TRAPS ARE 50% LARGER", .rarity = ROGUE_RARE},
    [ROGUE_UPGRADE_PAD_SPECIALIST] = {"PAD SPECIALIST", 1, {.padReservePercent = 15}, "ADD 15% TO BOOST PAD RESERVES", .repeatable = true},
    [ROGUE_UPGRADE_DRIFT_BANK] = {"DRIFT BANK", 1, {.driftReservePercent = 10}, "ADD 10% TO DRIFT AND LANDING RESERVES", .repeatable = true},
    [ROGUE_UPGRADE_LAUNCH_BANK] = {"LAUNCH BANK", 1, {.launchReservePercent = 15}, "ADD 15% TO STARTING LINE BOOST", .repeatable = true},
    [ROGUE_UPGRADE_BOUNTY_BOOST] = {"BOUNTY BOOST", 1, {.reservesPerItemHit = 120}, "GAIN BOOST RESERVES ON ITEM HITS", .repeatable = true, .rarity = ROGUE_UNCOMMON},
    [ROGUE_UPGRADE_BIG_HAUL] = {"BIG HAUL", 1, {.extraPickupWumpa = 1}, "EARN 1 MORE WUMPA PER LOOSE FRUIT", .rarity = ROGUE_UNCOMMON},
    [ROGUE_UPGRADE_SPARE_SHIELD] = {"SPARE SHIELD", 2, {.spareShield = true}, "BLOCK THE FIRST ITEM HIT EACH RACE", .rarity = ROGUE_LEGENDARY},
    [ROGUE_UPGRADE_CLEAN_LAP] = {"CLEAN LAP", 1, {.cleanLapReserves = 360}, "BOOST AT HALFWAY IF YOU AVOID HITS AND FALLS", .rarity = ROGUE_RARE},
    [ROGUE_UPGRADE_COMEBACK_TURBO] = {"COMEBACK TURBO", 1, {.comebackTurbo = true}, "TURBO AT HALFWAY IN BOTTOM HALF WITH EMPTY SLOT", .rarity = ROGUE_UNCOMMON},
    [ROGUE_UPGRADE_JUICED_START] = {"JUICED START", 2, {.startingWumpa = 10}, "START EVERY RACE WITH 10 WUMPA", .rarity = ROGUE_LEGENDARY},
    [ROGUE_UPGRADE_RECOVERY_TURBO] = {"RECOVERY TURBO", 1, {.recoveryTurbo = true}, "FIRST RESCUE FILLS EMPTY SLOT WITH TURBO", .rarity = ROGUE_RARE},
    [ROGUE_UPGRADE_TIGHT_POCKETS] = {"TIGHT POCKETS", 1, {.keepWumpaOnSpin = true}, "KEEP WUMPA WHEN SPUN OUT", .rarity = ROGUE_UNCOMMON},
    [ROGUE_UPGRADE_ACCELERATION] = {"QUICK PICKUP", 1, {.accelerationPercent = 10}, "ADD 10% TO ENGINE ACCELERATION", .rarity = ROGUE_UNCOMMON},
    [ROGUE_UPGRADE_HANDLING] = {"SHARP STEERING", 1, {.handlingPercent = 10}, "ADD 10% TO FORWARD TURN RATE", .rarity = ROGUE_UNCOMMON},
    [ROGUE_UPGRADE_TOP_SPEED] = {"HIGH GEAR", 1, {.topSpeedPercent = 5}, "ADD 5% TO TOP SPEED AND BOOST SPEED CAPS", .rarity = ROGUE_RARE},
    [ROGUE_UPGRADE_EXTRA_LIFE] = {"EXTRA LIFE", 1, {0}, "SURVIVE ONE LOSS AND ADVANCE TO THE NEXT RACE", .rarity = ROGUE_RARE, .priceOverride = 30},
    [ROGUE_UPGRADE_CHANGE_CHARACTER] = {"CHANGE CHARACTER", 1, {0}, "CHOOSE A RACER AND ENGINE FOR THIS RUN", .repeatable = true, .rarity = ROGUE_RARE, .priceOverride = 30},
    [ROGUE_UPGRADE_CRATE_DIVIDEND] = {"A LITTLE BIT EXTRA", 1, {0}, "GAIN 1 WUMPA WHEN YOU BREAK AN ITEM BOX", .rarity = ROGUE_UNCOMMON, .priceOverride = 25},
    [ROGUE_UPGRADE_WALL_INSURANCE] = {"RESERVE INSURANCE", 1, {0}, "FIRST BOOSTED WALL HIT EACH RACE KEEPS FIRE AND 25% RESERVES", .rarity = ROGUE_LEGENDARY, .priceOverride = 100},
};

// Test-build values: every scaling starts at race 1 so a single run shows all of it.
const struct RogueScaling RogueScaling = {
    .cpuDifficultyStart = 240,
    .cpuDifficultyFastStep = 20,
    .cpuDifficultyFastLimit = 320,
    .cpuDifficultySlowStep = 5,
    // The AI blend stores 16-bit parameters; stay far below where they would wrap.
    .cpuDifficultyMax = 2000,
    .rivalsPerRace = 1,
    .oxideRivalWeight = 1,
    .otherRivalWeight = 5,
    .oxideCoinStepPercent = 10,
    .oxideCoinMaxPercent = 50,
    .headStartStepMs = 500,
    // The full traffic-light countdown.
    .headStartMaxMs = 0xf00,
    .nitroStepPercent = 5,
    .advancedBotsRace = 1,
    .extraLifePriceStep = 10,
    .events =
        {
            [ROGUE_EVENT_MIRROR_MATCH] = {1, 0, 1},
            [ROGUE_EVENT_PENGUIN_YAY] = {1, 0, 1},
            [ROGUE_EVENT_DISCO_NIGHT] = {5, 0, 5},
            [ROGUE_EVENT_MIRRORED_TRACK] = {5, 5, 50},
            [ROGUE_EVENT_INCREDIBLY_GASSY] = {5, 0, 5},
            [ROGUE_EVENT_GOLDEN_CRATES] = {5, 0, 5},
            [ROGUE_EVENT_NITRO_VISION] = {2, 0, 2},
            [ROGUE_EVENT_TNT_DELIVERY] = {3, 3, 24},
            [ROGUE_EVENT_DOUBLE_TROUBLE] = {0, 0, 0},
            [ROGUE_EVENT_MASK_UP] = {1, 0, 1},
            [ROGUE_EVENT_LIGHTS_OUT] = {5, 0, 5},
        },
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
	                            ROGUE_EVENT_BIT(ROGUE_EVENT_DOUBLE_TROUBLE);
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

static unsigned RogueRun_ScaledPercent(uint64_t raceNumber, unsigned base, unsigned step, unsigned max)
{
	uint64_t percent = base + (raceNumber - 1) * step;
	return percent > max ? max : (unsigned)percent;
}

unsigned RogueRun_EventChance(enum RogueRaceEvent event, uint64_t raceNumber)
{
	const struct RogueEventChance *chance = &RogueScaling.events[event];
	return RogueRun_ScaledPercent(raceNumber, chance->basePercent, chance->stepPercent, chance->maxPercent);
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
	(void)maxDifficulty;
	if (run->phase != ROGUE_RACE)
	{
		return difficulty;
	}
	const struct RogueScaling *scaling = &RogueScaling;
	uint64_t steps = RogueRun_RaceNumber(run) - 1;
	uint64_t fastSteps = (uint64_t)(scaling->cpuDifficultyFastLimit - scaling->cpuDifficultyStart) / scaling->cpuDifficultyFastStep;
	uint64_t scaled = steps <= fastSteps ? scaling->cpuDifficultyStart + steps * scaling->cpuDifficultyFastStep :
	                                       scaling->cpuDifficultyFastLimit + (steps - fastSteps) * scaling->cpuDifficultySlowStep;
	scaled += RogueRun_UpgradeEffects(run).extraBotDifficulty;
	return scaled > (uint64_t)scaling->cpuDifficultyMax ? scaling->cpuDifficultyMax : (int)scaled;
}

bool RogueRun_CanTakeShortcuts(const struct RogueRun *run)
{
	return run->phase == ROGUE_RACE && RogueRun_RaceNumber(run) >= RogueScaling.advancedBotsRace;
}

bool RogueRun_HasAdvancedBots(const struct RogueRun *run)
{
	return RogueRun_CanTakeShortcuts(run);
}

unsigned RogueRun_RivalCount(uint64_t raceNumber)
{
	uint64_t rivals = raceNumber * RogueScaling.rivalsPerRace;
	return rivals > ROGUE_OPPONENT_COUNT ? ROGUE_OPPONENT_COUNT : (unsigned)rivals;
}

unsigned RogueRun_OxideCoinPercent(uint64_t raceNumber)
{
	uint64_t perRace = RogueScaling.rivalsPerRace;
	uint64_t fullFieldRace = perRace == 0 ? UINT64_MAX : (ROGUE_OPPONENT_COUNT + perRace - 1) / perRace;
	if (raceNumber <= fullFieldRace)
	{
		return 0;
	}
	return RogueRun_ScaledPercent(raceNumber - fullFieldRace, RogueScaling.oxideCoinStepPercent, RogueScaling.oxideCoinStepPercent,
	                              RogueScaling.oxideCoinMaxPercent);
}

unsigned RogueRun_HeadStartMs(const struct RogueRun *run)
{
	if (run->phase != ROGUE_RACE)
	{
		return 0;
	}
	uint64_t ms = (RogueRun_RaceNumber(run) - 1) * RogueScaling.headStartStepMs;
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
	return RogueRun_ScaledPercent(RogueRun_RaceNumber(run), 0, RogueScaling.nitroStepPercent, 100);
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

	static const int rivals[] = {RIPPER_ROO, PAPU_PAPU, KOMODO_JOE, PINSTRIPE, FAKE_CRASH, PENTA_PENGUIN, NITROS_OXIDE};
	int candidates[ROGUE_OPPONENT_COUNT];
	unsigned weights[ROGUE_OPPONENT_COUNT];
	unsigned candidateCount = 0;
	bool playerIsRival = false;
	for (unsigned i = 0; i < sizeof(rivals) / sizeof(rivals[0]); i++)
	{
		if (rivals[i] == run->character)
		{
			playerIsRival = true;
			continue;
		}
		candidates[candidateCount] = rivals[i];
		weights[candidateCount] = rivals[i] == NITROS_OXIDE ? RogueScaling.oxideRivalWeight : RogueScaling.otherRivalWeight;
		candidateCount++;
	}

	unsigned wanted = RogueRun_RivalCount(raceNumber);
	int picks[ROGUE_OPPONENT_COUNT];
	unsigned pickCount = 0;
	while (pickCount < wanted && candidateCount > 0)
	{
		unsigned totalWeight = 0;
		for (unsigned i = 0; i < candidateCount; i++)
		{
			totalWeight += weights[i];
		}
		unsigned roll = RogueRun_RandomBelow(&grid, totalWeight);
		unsigned choice = 0;
		while (roll >= weights[choice])
		{
			roll -= weights[choice++];
		}
		picks[pickCount++] = candidates[choice];
		candidateCount--;
		candidates[choice] = candidates[candidateCount];
		weights[choice] = weights[candidateCount];
	}
	// A rival the player is driving joins as a clone once every other rival is in.
	if (pickCount < wanted && playerIsRival)
	{
		picks[pickCount++] = run->character;
	}

	unsigned slots[ROGUE_OPPONENT_COUNT];
	for (unsigned i = 0; i < ROGUE_OPPONENT_COUNT; i++)
	{
		slots[i] = i;
	}
	unsigned mask = 0;
	for (unsigned i = 0; i < pickCount; i++)
	{
		unsigned j = i + RogueRun_RandomBelow(&grid, ROGUE_OPPONENT_COUNT - i);
		unsigned slot = slots[j];
		slots[j] = slots[i];
		slots[i] = slot;
		opponents[slot] = picks[i];
		mask |= 1u << slot;
	}

	// Once the field is all rivals, each heads swaps another rival for Oxide, until tails or seven Oxides.
	unsigned coin = RogueRun_OxideCoinPercent(raceNumber);
	if (coin > 0)
	{
		for (;;)
		{
			unsigned others = 0;
			for (unsigned i = 0; i < pickCount; i++)
			{
				others += opponents[slots[i]] != NITROS_OXIDE;
			}
			if (others == 0 || RogueRun_RandomBelow(&grid, 100) >= coin)
			{
				break;
			}
			unsigned target = RogueRun_RandomBelow(&grid, others);
			for (unsigned i = 0; i < pickCount; i++)
			{
				if (opponents[slots[i]] != NITROS_OXIDE && target-- == 0)
				{
					opponents[slots[i]] = NITROS_OXIDE;
					break;
				}
			}
		}
	}
	return mask;
}

static unsigned RogueRun_RewardWeight(enum RogueUpgradeId id)
{
	return 8u >> RogueUpgrades[id].rarity;
}

static void RogueRun_RollRewards(struct RogueRun *run, uint32_t previousOffers)
{
	enum RogueUpgradeId eligible[ROGUE_UPGRADE_COUNT];
	unsigned count = 0;
	run->rewardCount = 0;
	for (unsigned i = 0; i < ROGUE_UPGRADE_COUNT; i++)
	{
		if (run->wins >= RogueUpgrades[i].minWins && (run->upgradeRanks[i] == 0 || RogueUpgrades[i].repeatable))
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
			weights[i] = previousOffers & (1u << eligible[i]) ? 0 : RogueRun_RewardWeight(eligible[i]);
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
	return raceNumber > ROGUE_LATE_RACE_WINS ? 10 : 5;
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
	static const unsigned prices[] = {10, 20, 35, 50};
	const struct RogueUpgrade *upgrade = &RogueUpgrades[id];
	return upgrade->priceOverride != 0 ? upgrade->priceOverride : prices[upgrade->rarity];
}

unsigned RogueRun_OfferPrice(const struct RogueRun *run, enum RogueUpgradeId id)
{
	unsigned price = RogueRun_UpgradePrice(id);
	if (id != ROGUE_UPGRADE_EXTRA_LIFE)
	{
		return price;
	}
	// Lives already bought: the ones spent on losses plus the one being carried.
	uint64_t bought = (uint64_t)run->protectedLosses + run->upgradeRanks[ROGUE_UPGRADE_EXTRA_LIFE];
	uint64_t scaled = price + bought * RogueScaling.extraLifePriceStep;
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
		effects.keepWumpaOnFalls |= upgrade->keepWumpaOnFalls;
		effects.extraReservePercent += upgrade->extraReservePercent * effectiveRank;
		effects.extraTechniqueFire += upgrade->extraTechniqueFire;
		effects.extraBotDifficulty += upgrade->extraBotDifficulty;
		effects.wumpaPerItemHit += upgrade->wumpaPerItemHit;
		effects.extraItemSizePercent += upgrade->extraItemSizePercent;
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
		effects.accelerationPercent += upgrade->accelerationPercent;
		effects.handlingPercent += upgrade->handlingPercent;
		effects.topSpeedPercent += upgrade->topSpeedPercent;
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
	bytes[4] = 10;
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
	for (unsigned i = ROGUE_UPGRADE_CHANGE_CHARACTER; i < ROGUE_UPGRADE_COUNT; i++)
	{
		RogueRun_WriteWord(bytes + ROGUE_CHECKPOINT_V8_SIZE + (i - ROGUE_UPGRADE_CHANGE_CHARACTER) * 4, run->upgradeRanks[i]);
	}
	RogueRun_WriteWord(bytes + ROGUE_CHECKPOINT_V9_SIZE, run->events);
	return true;
}

bool RogueRun_DecodeCheckpoint(struct RogueRun *run, const uint8_t *bytes, size_t size, const int *tracks, unsigned trackCount)
{
	enum { LEGACY_RACES = 4, LEGACY_UPGRADES = 9, LEGACY_SIZE = 16 + LEGACY_RACES + LEGACY_UPGRADES };
	bool legacy = size == LEGACY_SIZE && bytes[4] == 1;
	bool version2 = size == ROGUE_CHECKPOINT_V2_SIZE && bytes[4] == 2;
	bool version3 = size == ROGUE_CHECKPOINT_V3_SIZE && bytes[4] == 3;
	bool version4 = size == ROGUE_CHECKPOINT_V4_SIZE && bytes[4] == 4;
	bool version10 = size == ROGUE_CHECKPOINT_SIZE && bytes[4] == 10;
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
		else if (version9 && i >= ROGUE_UPGRADE_CHANGE_CHARACTER)
		{
			rank = RogueRun_ReadWord(bytes + ROGUE_CHECKPOINT_V8_SIZE + (i - ROGUE_UPGRADE_CHANGE_CHARACTER) * 4);
		}
		// Rerolls can sell the same repeatable upgrade twice after one win.
		uint64_t maxRank = version8 && RogueUpgrades[i].repeatable ? maxWumpa / RogueRun_UpgradePrice(i) : restored.wins;
		if (rank > maxRank || (rank > 1 && !RogueUpgrades[i].repeatable) ||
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
	*run = restored;
	return true;
}

