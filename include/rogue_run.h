#ifndef ROGUE_RUN_H
#define ROGUE_RUN_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum
{
	ROGUE_REWARD_COUNT = 3,
	ROGUE_OPPONENT_COUNT = 7,
	ROGUE_MAX_DIFFICULTY_TIER = 3,
	ROGUE_LATE_RACE_WINS = 10,
	ROGUE_SHORTCUT_UNLOCK_RACES = 10,
	ROGUE_FINISH_WUMPA_MAX = 10,
	ROGUE_GOLDEN_CRATE_COUNT = 3,
	ROGUE_SCORE_COUNT = 10,
	ROGUE_INITIALS_LENGTH = 3,
};

enum RoguePhase
{
	ROGUE_INACTIVE,
	ROGUE_READY,
	ROGUE_RACE,
	ROGUE_REWARD,
	ROGUE_DEFEAT,
};

enum RogueRaceEvent
{
	ROGUE_EVENT_NONE,
	ROGUE_EVENT_MIRROR_MATCH,
	ROGUE_EVENT_PENGUIN_YAY,
	ROGUE_EVENT_DISCO_NIGHT,
	ROGUE_EVENT_MIRRORED_TRACK,
	ROGUE_EVENT_INCREDIBLY_GASSY,
	ROGUE_EVENT_GOLDEN_CRATES,
	ROGUE_EVENT_NITRO_VISION,
	ROGUE_EVENT_TNT_DELIVERY,
	ROGUE_EVENT_DOUBLE_TROUBLE,
	ROGUE_EVENT_MASK_UP,
	ROGUE_EVENT_LIGHTS_OUT,
	ROGUE_EVENT_CTR_CHALLENGE,
	ROGUE_EVENT_PREY_VS_PREDATOR,
	ROGUE_EVENT_COUNT
};

enum RogueUpgradeId
{
	ROGUE_UPGRADE_WUMPA,
	ROGUE_UPGRADE_TURBO,
	ROGUE_UPGRADE_RESCUE,
	ROGUE_UPGRADE_POCKET_WUMPA,
	ROGUE_UPGRADE_EXTENDED_RESERVES,
	ROGUE_UPGRADE_TECHNIQUE_BOOST,
	ROGUE_UPGRADE_RIVAL_BOUNTY,
	ROGUE_UPGRADE_FRUIT_ON_HIT,
	ROGUE_UPGRADE_OVERSIZED_ITEMS,
	ROGUE_UPGRADE_PAD_SPECIALIST,
	ROGUE_UPGRADE_DRIFT_BANK,
	ROGUE_UPGRADE_LAUNCH_BANK,
	ROGUE_UPGRADE_BOUNTY_BOOST,
	ROGUE_UPGRADE_BIG_HAUL,
	ROGUE_UPGRADE_SPARE_SHIELD,
	ROGUE_UPGRADE_CLEAN_LAP,
	ROGUE_UPGRADE_COMEBACK_TURBO,
	ROGUE_UPGRADE_JUICED_START,
	ROGUE_UPGRADE_RECOVERY_TURBO,
	ROGUE_UPGRADE_TIGHT_POCKETS,
	ROGUE_UPGRADE_ACCELERATION,
	ROGUE_UPGRADE_HANDLING,
	ROGUE_UPGRADE_TOP_SPEED,
	ROGUE_UPGRADE_EXTRA_LIFE,
	ROGUE_UPGRADE_CHANGE_CHARACTER,
	ROGUE_UPGRADE_CRATE_DIVIDEND,
	ROGUE_UPGRADE_WALL_INSURANCE,
	ROGUE_UPGRADE_START_BOMB,
	ROGUE_UPGRADE_START_MISSILE,
	ROGUE_UPGRADE_START_TRIPLE_MISSILE,
	ROGUE_UPGRADE_START_MASK,
	ROGUE_UPGRADE_POWER_SLIDE,
	ROGUE_UPGRADE_COUNT,
};

enum RogueEngine
{
	ROGUE_ENGINE_STOCK,
	ROGUE_ENGINE_SPEED,
	ROGUE_ENGINE_BALANCED,
	ROGUE_ENGINE_TURNING,
	ROGUE_ENGINE_COUNT,
};

enum
{
	ROGUE_CHECKPOINT_V2_SIZE = 39 + 4 * ROGUE_UPGRADE_ACCELERATION,
	ROGUE_CHECKPOINT_V3_SIZE = ROGUE_CHECKPOINT_V2_SIZE + 1,
	ROGUE_CHECKPOINT_V4_SIZE = ROGUE_CHECKPOINT_V3_SIZE + 4,
	ROGUE_CHECKPOINT_V7_SIZE = ROGUE_CHECKPOINT_V4_SIZE + 4 * (ROGUE_UPGRADE_CHANGE_CHARACTER - ROGUE_UPGRADE_ACCELERATION) + 12,
	ROGUE_CHECKPOINT_V8_SIZE = ROGUE_CHECKPOINT_V7_SIZE + 1,
	ROGUE_CHECKPOINT_V9_SIZE = ROGUE_CHECKPOINT_V8_SIZE + 4 * (ROGUE_UPGRADE_START_BOMB - ROGUE_UPGRADE_CHANGE_CHARACTER),
	ROGUE_CHECKPOINT_V10_SIZE = ROGUE_CHECKPOINT_V9_SIZE + 4,
	ROGUE_CHECKPOINT_SIZE = ROGUE_CHECKPOINT_V10_SIZE + 4 * (ROGUE_UPGRADE_COUNT - ROGUE_UPGRADE_START_BOMB),
};

#define ROGUE_EVENT_BIT(event) (UINT32_C(1) << (event))
#define ROGUE_EVENT_ALL_BITS (ROGUE_EVENT_BIT(ROGUE_EVENT_COUNT) - ROGUE_EVENT_BIT(ROGUE_EVENT_NONE + 1))

struct RogueEventChance
{
	unsigned firstRace;
	unsigned basePercent;
	unsigned stepPercent;
	unsigned maxPercent;
};

// A chance that starts at firstRace, climbs by fastStep until kneePercent, then by slowStep until maxPercent.
struct RogueRamp
{
	unsigned firstRace;
	unsigned startPercent;
	unsigned fastStep;
	unsigned kneePercent;
	unsigned slowStep;
	unsigned maxPercent;
};

// Race-number scaling. Race 1 is the first race of a run.
struct RogueScaling
{
	// Retail's easy-to-hard blend climbs by hardStep per race until Hard, then by pastHardStep per race.
	int cpuDifficultyHardStep;
	int cpuDifficultyPastHardStep;
	int cpuDifficultyMax;
	int penguinYayExtraDifficulty;
	struct RogueRamp pentaRival;
	struct RogueRamp oxideRival;
	unsigned headStartFirstRace;
	unsigned headStartStepMs;
	unsigned headStartMaxMs;
	// Out of 100 per eligible CPU; retail gives the front three a 25% start boost.
	unsigned startBoostBasePercent;
	unsigned startBoostBaseSlots;
	struct RogueRamp startBoost;
	unsigned startBoostSlotRaces;
	struct RogueRamp trackNitros;
	struct RogueRamp botSpecialItems;
	unsigned shortcutsRace;
	unsigned advancedBotsRace;
	unsigned winWumpaBonus;
	struct RogueEventChance events[ROGUE_EVENT_COUNT];
};

extern const struct RogueScaling RogueScaling;

enum RogueRarity { ROGUE_COMMON, ROGUE_UNCOMMON, ROGUE_RARE, ROGUE_LEGENDARY };

struct RogueEffects
{
	int startingWumpa;
	bool startingTurbo;
	// A held-item ID plus one, so zero means none.
	int startingItem;
	int startingItemCount;
	bool keepWumpaOnFalls;
	int extraReservePercent;
	int extraTechniqueFire;
	int extraBotDifficulty;
	int wumpaPerItemHit;
	int extraItemSizePercent;
	int padReservePercent;
	int driftReservePercent;
	int launchReservePercent;
	int reservesPerItemHit;
	int extraPickupWumpa;
	int cleanLapReserves;
	bool spareShield;
	bool comebackTurbo;
	bool recoveryTurbo;
	bool keepWumpaOnSpin;
	int finishWumpaBonus;
	int accelerationPercent;
	int handlingPercent;
	int topSpeedPercent;
};

struct RogueUpgrade
{
	char *name;
	unsigned minWins;
	struct RogueEffects effects;
	char *description;
	bool repeatable;
	enum RogueRarity rarity;
	unsigned priceOverride;
	// Highest rank a repeatable upgrade can reach; zero is unlimited.
	unsigned maxRank;
	// Buying a start-item upgrade replaces any other.
	bool startItem;
};

struct RogueRun
{
	uint32_t seed;
	uint32_t rng;
	enum RoguePhase phase;
	int character;
	enum RogueEngine engine;
	uint32_t trackPool;
	uint32_t tracksRemaining;
	int currentTrack;
	uint32_t events;
	uint32_t wins;
	uint64_t raceTimeMs;
	uint64_t protectedLossTimeMs;
	uint32_t protectedLosses;
	bool lastRaceProtected;
	uint32_t itemHits;
	uint32_t rescues;
	uint32_t wumpaBank;
	unsigned finishWumpa;
	unsigned goldenCrates;
	enum RogueUpgradeId rewards[ROGUE_REWARD_COUNT];
	unsigned rewardCount;
	unsigned shopRerolls;
	uint32_t upgradeRanks[ROGUE_UPGRADE_COUNT];
};

struct RogueScore
{
	char initials[ROGUE_INITIALS_LENGTH + 1];
	int character;
	uint32_t wins;
	uint64_t winningTimeMs;
};

struct RogueScores
{
	unsigned count;
	struct RogueScore entries[ROGUE_SCORE_COUNT];
};

enum { ROGUE_SCORES_FILE_SIZE = 6 + 16 * ROGUE_SCORE_COUNT };

// Returns the insertion index, or ROGUE_SCORE_COUNT when the run does not qualify.
unsigned RogueScores_Position(const struct RogueScores *scores, const struct RogueScore *entry);
bool RogueScores_Insert(struct RogueScores *scores, const struct RogueScore *entry);
size_t RogueScores_Encode(const struct RogueScores *scores, uint8_t bytes[ROGUE_SCORES_FILE_SIZE]);
bool RogueScores_Decode(struct RogueScores *scores, const uint8_t *bytes, size_t size);

extern const struct RogueUpgrade RogueUpgrades[ROGUE_UPGRADE_COUNT];

void RogueRun_Reset(struct RogueRun *run);
// Tracks are distinct race IDs in the range 0 through 31.
void RogueRun_Start(struct RogueRun *run, uint32_t seed, int character, const int *tracks, unsigned trackCount);
bool RogueRun_EncodeCheckpoint(const struct RogueRun *run, uint8_t bytes[ROGUE_CHECKPOINT_SIZE]);
bool RogueRun_DecodeCheckpoint(struct RogueRun *run, const uint8_t *bytes, size_t size, const int *tracks, unsigned trackCount);
uint32_t RogueRun_NextRandom(struct RogueRun *run);
static inline bool RogueRun_HasEvent(const struct RogueRun *run, enum RogueRaceEvent event)
{
	return (run->events & ROGUE_EVENT_BIT(event)) != 0;
}
// The race in progress, or the next one between races.
uint64_t RogueRun_RaceNumber(const struct RogueRun *run);
unsigned RogueRun_EventChance(enum RogueRaceEvent event, uint64_t raceNumber);
unsigned RogueRun_DifficultyTier(const struct RogueRun *run);
int RogueRun_CpuDifficulty(const struct RogueRun *run, int difficulty, int maxDifficulty);
bool RogueRun_CanTakeShortcuts(const struct RogueRun *run);
bool RogueRun_HasAdvancedBots(const struct RogueRun *run);
unsigned RogueRun_RampPercent(const struct RogueRamp *ramp, uint64_t raceNumber);
unsigned RogueRun_HeadStartMs(const struct RogueRun *run);
unsigned RogueRun_NitroPercent(const struct RogueRun *run);
// Out of 100, for the CPU starting in spawnSlot (0 is the front of the grid).
unsigned RogueRun_StartBoostPercent(const struct RogueRun *run, unsigned spawnSlot);
unsigned RogueRun_BotSpecialItemPercent(const struct RogueRun *run);
unsigned RogueRun_UpgradeRankPrice(enum RogueUpgradeId id, uint32_t ownedRank);
bool RogueRun_CanPowerSlide(const struct RogueRun *run);
unsigned RogueRun_OpponentCount(const struct RogueRun *run);
// Each set bit identifies a featured rival's index in opponents.
unsigned RogueRun_RollOpponents(const struct RogueRun *run, int opponents[ROGUE_OPPONENT_COUNT]);
bool RogueRun_BeginRace(struct RogueRun *run);
bool RogueRun_FinishRace(struct RogueRun *run, bool won, uint32_t raceTimeMs, unsigned finishWumpa);
unsigned RogueRun_WinWumpaBonus(uint64_t raceNumber);
unsigned RogueRun_RaceWinWumpaBonus(const struct RogueRun *run);
unsigned RogueRun_EventWumpaBonus(const struct RogueRun *run);
unsigned RogueRun_BountyWumpaBonus(const struct RogueRun *run);
unsigned RogueRun_UpgradePrice(enum RogueUpgradeId id);
unsigned RogueRun_OfferPrice(const struct RogueRun *run, enum RogueUpgradeId id);
bool RogueRun_BuyUpgrade(struct RogueRun *run, unsigned choice);
uint64_t RogueRun_RerollPrice(const struct RogueRun *run);
bool RogueRun_RerollShop(struct RogueRun *run);
bool RogueRun_LeaveShop(struct RogueRun *run);
struct RogueEffects RogueRun_UpgradeEffects(const struct RogueRun *run);

#endif
