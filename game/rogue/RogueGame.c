#include <common.h>
#include <rogue_game.h>

#include <SDL3/SDL.h>
#include <errno.h>
#include <stdio.h>
#ifdef _WIN32
#include <windows.h>
#endif

static struct RogueRun rogueRun;
static bool rogueLaunchPending;
static unsigned rogueRewardChoice;
static enum RogueEngine rogueSelectedEngine;
static uint32_t rogueLaunchSeed;
static int rogueLaunchCharacter;
static unsigned rogueLaunchStartRace = 1;
static unsigned rogueStartRace = 1;
static uint32_t rogueForcedEvents;
// Lights Out belongs to the loaded track, so it lasts through the finish and results.
static bool rogueLightsOutTrack;
static uint64_t rogueLoadedRace;
static bool rogueSaveFailed;
static bool roguePersistentRun;
static unsigned rogueHitVictims;
static int rogueCrateFruitPending;
static u32 rogueHitTime;
static uint32_t rogueRaceItemHits;
static uint32_t rogueRaceRescues;
static unsigned rogueRivalDrivers;
static bool rogueCleanLap;
static bool rogueMidraceRewardsChecked;
static struct Instance *rogueGoldenCrates[ROGUE_GOLDEN_CRATE_COUNT];
static unsigned rogueDeliveryInterval;
static unsigned rogueDeliveryMask;
static unsigned rogueBotCrateItems;
static bool rogueSpareShieldUsed;
static bool rogueWallInsuranceUsed;
static u32 rogueLastProtectedContact;
static bool rogueRecovered;
static unsigned rogueResultsPage;
static unsigned rogueLastPlacement;
static enum { ROGUE_SCORE_NONE, ROGUE_SCORE_ENTRY, ROGUE_SCORE_BOARD } rogueScorePage;
static struct RogueScores rogueScores;
static struct RogueScore roguePendingScore;
static unsigned rogueInitialCursor;
static unsigned rogueScoreHighlight;
static bool rogueScoresReadable;
static bool rogueScoreSaveFailed;
static s16 rogueOriginalCharacters[len(GAME_CHARACTER_IDS)];
static char rogueOriginalSpawnOrder[len(AH_KART_SPAWN_ORDER)];
static int rogueOriginalArcadeDifficulty;
static int rogueOriginalLapCount;
static int rogueOriginalPlayerCount;

static const char rogueSavePath[] = "ctr-run.dat";
static const char rogueScoresPath[] = "ctr-run-scores.dat";
static const int rogueTracks[] = {
    DINGO_CANYON, DRAGON_MINES, BLIZZARD_BLUFF, CRASH_COVE, TIGER_TEMPLE, PAPU_PYRAMID,
    ROO_TUBES, HOT_AIR_SKYWAY, SEWER_SPEEDWAY, MYSTERY_CAVES, CORTEX_CASTLE, N_GIN_LABS,
    POLAR_PASS, OXIDE_STATION, COCO_PARK, TINY_ARENA, SLIDE_COLISEUM, TURBO_TRACK,
};

static bool RogueGame_WriteFile(const char *path, const uint8_t *bytes, size_t size)
{
#ifdef _WIN32
	char temporary[MAX_PATH];
	if (GetTempFileNameA(".", "ctr", 0, temporary) == 0)
	{
		return false;
	}
#else
	char temporary[64];
	snprintf(temporary, sizeof(temporary), "%s.tmp", path);
#endif
	FILE *file = fopen(temporary, "wb");
	bool written = file != NULL;
	if (written)
	{
		written = fwrite(bytes, 1, size, file) == size;
		written = fclose(file) == 0 && written;
	}
#ifdef _WIN32
	if (written && MoveFileExA(temporary, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
#else
	if (written && rename(temporary, path) == 0)
#endif
	{
		return true;
	}
	remove(temporary);
	return false;
}

static bool RogueGame_Save(const struct RogueRun *run)
{
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
	if (!RogueRun_EncodeCheckpoint(run, bytes) || !RogueGame_WriteFile(rogueSavePath, bytes, sizeof(bytes)))
	{
		return false;
	}
	roguePersistentRun = true;
	return true;
}

static bool RogueGame_LoadSave(struct RogueRun *run)
{
	FILE *file = fopen(rogueSavePath, "rb");
	if (file == NULL)
	{
		return false;
	}
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE + 1];
	size_t size = fread(bytes, 1, sizeof(bytes), file);
	bool read = !ferror(file);
	fclose(file);
	return read && RogueRun_DecodeCheckpoint(run, bytes, size, rogueTracks, len(rogueTracks));
}

static bool RogueGame_LoadScores(void)
{
	rogueScores.count = 0;
	FILE *file = fopen(rogueScoresPath, "rb");
	if (file == NULL)
	{
		return errno == ENOENT;
	}
	uint8_t bytes[ROGUE_SCORES_FILE_SIZE + 1];
	size_t size = fread(bytes, 1, sizeof(bytes), file);
	bool read = !ferror(file);
	fclose(file);
	return read && RogueScores_Decode(&rogueScores, bytes, size);
}

static void RogueGame_PrepareScore(uint32_t finalRaceTime)
{
	rogueScorePage = ROGUE_SCORE_NONE;
	// Runs that skipped ahead are tests, not scores.
	if (rogueRun.wins == 0 || rogueStartRace > 1)
	{
		return;
	}
	roguePendingScore = (struct RogueScore){
	    .initials = "AAA",
	    .character = rogueRun.character,
	    .wins = rogueRun.wins,
	    .winningTimeMs = rogueRun.raceTimeMs - rogueRun.protectedLossTimeMs - finalRaceTime,
	};
	rogueScoresReadable = RogueGame_LoadScores();
	rogueScoreHighlight = RogueScores_Position(&rogueScores, &roguePendingScore);
	if (rogueScoreHighlight < ROGUE_SCORE_COUNT)
	{
		rogueInitialCursor = 0;
		rogueScoreSaveFailed = false;
		rogueScorePage = ROGUE_SCORE_ENTRY;
	}
}

static void RogueGame_SubmitScore(void)
{
	rogueScoresReadable = RogueGame_LoadScores();
	if (!rogueScoresReadable)
	{
		rogueScoreSaveFailed = true;
		return;
	}
	rogueScoreHighlight = RogueScores_Position(&rogueScores, &roguePendingScore);
	if (RogueScores_Insert(&rogueScores, &roguePendingScore))
	{
		uint8_t bytes[ROGUE_SCORES_FILE_SIZE];
		size_t size = RogueScores_Encode(&rogueScores, bytes);
		if (!RogueGame_WriteFile(rogueScoresPath, bytes, size))
		{
			rogueScoreSaveFailed = true;
			return;
		}
	}
	rogueScorePage = ROGUE_SCORE_BOARD;
}

static void RogueGame_CaptureRaceSettings(void)
{
	memcpy(rogueOriginalCharacters, GAME_CHARACTER_IDS, sizeof(rogueOriginalCharacters));
	memcpy(rogueOriginalSpawnOrder, AH_KART_SPAWN_ORDER, sizeof(rogueOriginalSpawnOrder));
	rogueOriginalArcadeDifficulty = GAME_TRACKER->arcadeDifficulty;
	rogueOriginalLapCount = GAME_TRACKER->numLaps;
	rogueOriginalPlayerCount = GAME_TRACKER->numPlyrNextGame;
}

static void RogueGame_LoadRace(bool checkpoint)
{
	int track = rogueRun.currentTrack;
	rogueLightsOutTrack = RogueRun_HasEvent(&rogueRun, ROGUE_EVENT_LIGHTS_OUT);
	rogueLoadedRace = RogueRun_RaceNumber(&rogueRun);
	rogueDeliveryInterval = 0;
	rogueDeliveryMask = 0;
	rogueBotCrateItems = 0;
	if (checkpoint && roguePersistentRun)
	{
		rogueSaveFailed = !RogueGame_Save(&rogueRun);
	}
	GAME_CHARACTER_IDS[0] = RogueRun_HasEvent(&rogueRun, ROGUE_EVENT_PREY_VS_PREDATOR) ? POLAR : rogueRun.character;
	GAME_TRACKER->podiumRewardID = NOFUNC;
	GAME_TRACKER->numPlyrNextGame = 1;
	GAME_TRACKER->numLaps = 1;
	GAME_TRACKER->arcadeDifficulty = 80;
	GAME_TRACKER->gameMode1 &= ~PAUSE_1;
	GAME_ADD_CONFIG_0 |= ARCADE_MODE;
	GAME_REMOVE_CONFIG_0 |= MAIN_MENU | ADVENTURE_MODE | ADVENTURE_ARENA | BATTLE_MODE | TIME_TRIAL |
	                       ADVENTURE_CUP | RELIC_RACE | CRYSTAL_CHALLENGE | POINT_LIMIT | LIFE_LIMIT | TIME_LIMIT | ADVENTURE_BOSS;
	GAME_REMOVE_CONFIG_8 |= CUP_ANY_KIND | TOKEN_RACE | SPAWN_AT_BOSS | CHEAT_WUMPA | CHEAT_TURBO |
	                       CHEAT_MASK | CHEAT_ENGINE | CHEAT_BOMBS | CHEAT_SUPERHARD;
	MainRaceTrack_RequestLoad(track);
	printf("[CTR Run] Race %llu, track %d, seed %lu\n", (unsigned long long)rogueRun.wins + rogueRun.protectedLosses + 1,
	       track, (unsigned long)rogueRun.seed);
	char *event = RogueGame_RaceEventName();
	if (event != NULL)
	{
		printf("[CTR Run] Event: %s\n", event);
	}
	fflush(stdout);
}

static void RogueGame_NextRace(void)
{
	if (RogueRun_BeginRace(&rogueRun))
	{
		rogueRun.events |= rogueForcedEvents;
		RogueGame_LoadRace(true);
	}
}

static void RogueGame_Start(uint32_t seed, int character, enum RogueEngine engine, bool checkpoint, unsigned startRace)
{
	RogueRun_Start(&rogueRun, seed, character, rogueTracks, len(rogueTracks));
	rogueRun.engine = engine;
	rogueStartRace = startRace;
	rogueRun.wins = startRace - 1;
	// A run that skips ahead has missed the shop that would have sold drift boosts.
	if (startRace > 1)
	{
		rogueRun.upgradeRanks[ROGUE_UPGRADE_POWER_SLIDE] = 1;
	}
	rogueScorePage = ROGUE_SCORE_NONE;
	rogueRewardChoice = 0;
	rogueSaveFailed = false;
	roguePersistentRun = checkpoint;
	RogueGame_NextRace();
}

void RogueGame_QueueLaunch(uint32_t seed, int character)
{
	rogueLaunchSeed = seed;
	rogueLaunchCharacter = character;
	rogueLaunchPending = true;
}

void RogueGame_SetLaunchRace(unsigned race)
{
	rogueLaunchStartRace = race;
}

bool RogueGame_IsActive(void)
{
	return rogueRun.phase != ROGUE_INACTIVE;
}

bool RogueGame_TryLaunch(void)
{
	if (!rogueLaunchPending || GAME_LOADING_STAGE != LOAD_IDLE || GAME_TRACKER->levelID != MAIN_MENU_LEVEL)
	{
		return false;
	}
	rogueLaunchPending = false;
	sdata->ptrActiveMenu = NULL;
	sdata->ptrDesiredMenu = NULL;
	RogueGame_CaptureRaceSettings();
	RogueGame_Start(rogueLaunchSeed, rogueLaunchCharacter, ROGUE_ENGINE_STOCK, false, rogueLaunchStartRace);
	return true;
}

void RogueGame_RecordResult(bool won)
{
	uint32_t raceTime = GAME_TRACKER->elapsedEventTime;
	if (won && RogueGame_IsCtrChallenge() && GAME_TRACKER->drivers[0]->PickupLetterHUD.numCollected < 3)
	{
		printf("[CTR Run] Finished first without all three CTR letters\n");
		won = false;
	}
	if (!RogueRun_FinishRace(&rogueRun, won, raceTime, GAME_TRACKER->drivers[0]->numWumpas))
	{
		return;
	}
	rogueRun.itemHits += rogueRaceItemHits;
	rogueRun.rescues += rogueRaceRescues;
	if (rogueRun.phase == ROGUE_DEFEAT)
	{
		if (roguePersistentRun)
		{
			remove(rogueSavePath);
		}
		RogueGame_PrepareScore(raceTime);
	}
	rogueRewardChoice = 0;
	rogueResultsPage = 0;
	rogueSaveFailed = false;
	rogueLastPlacement = (unsigned)GAME_TRACKER->drivers[0]->driverRank + 1;
	printf("[CTR Run] %s, %lu wins, %u finish Wumpa, %u win bonus, %u rival bounty, %lu available\n",
	       won ? "Won" : rogueRun.lastRaceProtected ? "Extra Life used" : "Lost", (unsigned long)rogueRun.wins,
	       rogueRun.finishWumpa, won ? RogueRun_RaceWinWumpaBonus(&rogueRun) : 0,
	       RogueRun_BountyWumpaBonus(&rogueRun),
	       (unsigned long)rogueRun.wumpaBank);
	fflush(stdout);
}

static bool RogueGame_IsPlayerRacing(const struct Driver *driver)
{
	return rogueRun.phase == ROGUE_RACE && driver->driverID == 0 && (GAME_TRACKER->gameMode1 & ADVENTURE_ARENA) == 0;
}

int RogueGame_EngineClass(const struct Driver *driver, int stockEngine)
{
	static const int classes[ROGUE_ENGINE_COUNT] = {
	    [ROGUE_ENGINE_SPEED] = SPEED,
	    [ROGUE_ENGINE_BALANCED] = BALANCED,
	    [ROGUE_ENGINE_TURNING] = TURN,
	};
	// Prey vs Predator puts you in Polar's own kart.
	bool chosenEngine = rogueRun.engine != ROGUE_ENGINE_STOCK && !RogueRun_HasEvent(&rogueRun, ROGUE_EVENT_PREY_VS_PREDATOR);
	return RogueGame_IsPlayerRacing(driver) && chosenEngine ? classes[rogueRun.engine] : stockEngine;
}

bool RogueGame_IsCtrChallenge(void)
{
	return rogueRun.phase == ROGUE_RACE && RogueRun_HasEvent(&rogueRun, ROGUE_EVENT_CTR_CHALLENGE);
}

bool RogueGame_CanDriftBoost(const struct Driver *driver)
{
	return !RogueGame_IsPlayerRacing(driver) || RogueRun_CanDriftBoost(&rogueRun);
}

bool RogueGame_BotStartBoost(unsigned spawnSlot)
{
	unsigned percent = RogueRun_StartBoostPercent(&rogueRun, spawnSlot);
	return percent > 0 && (RngDeadCoed(&sdata->advRng) & 0xFF) < (percent * 256 + 50) / 100;
}

unsigned RogueGame_BotSpecialItemPercent(void)
{
	return RogueRun_BotSpecialItemPercent(&rogueRun);
}

bool RogueGame_IsNitroVision(void)
{
	return rogueRun.phase == ROGUE_RACE && RogueRun_HasEvent(&rogueRun, ROGUE_EVENT_NITRO_VISION);
}

bool RogueGame_HasTrackNitros(void)
{
	return RogueRun_NitroPercent(&rogueRun) > 0;
}

bool RogueGame_IsMaskUp(void)
{
	return rogueRun.phase == ROGUE_RACE && RogueRun_HasEvent(&rogueRun, ROGUE_EVENT_MASK_UP);
}

void RogueGame_QueueBotCrateItem(const struct Driver *bot)
{
	rogueBotCrateItems |= 1u << bot->driverID;
}

bool RogueGame_BotMaskProtects(const struct Driver *bot)
{
	if (!RogueGame_IsMaskUp())
	{
		return false;
	}
	for (const struct Thread *thread = bot->instSelf->thread->childThread; thread != NULL; thread = thread->siblingThread)
	{
		if (thread->funcThTick == RB_MaskWeapon_ThTick && (thread->flags & THREAD_FLAG_DEAD) == 0 &&
		    ((const struct MaskHeadWeapon *)thread->object)->duration > 0)
		{
			return true;
		}
	}
	return false;
}

void RogueGame_ApplyTrackCrates(struct InstDef *definitions, int count)
{
	// Tracks without all three letters cannot host a CTR Challenge.
	unsigned letters = 0;
	for (int i = 0; i < count; i++)
	{
		if (definitions[i].ptrInstance != NULL && (u32)((u16)definitions[i].model->id - STATIC_C) < 3)
		{
			letters++;
		}
	}
	if (letters < 3)
	{
		rogueRun.events &= ~ROGUE_EVENT_BIT(ROGUE_EVENT_CTR_CHALLENGE);
	}
	unsigned nitroPercent = RogueRun_NitroPercent(&rogueRun);
	struct Model *nitro = GAME_TRACKER->modelPtr[PU_EXPLOSIVE_CRATE];
	if (nitroPercent > 0 && nitro != NULL)
	{
		uint32_t rng = rogueRun.seed ^ (UINT32_C(0x7f4a7c15) * (uint32_t)RogueRun_RaceNumber(&rogueRun));
		for (int i = 0; i < count; i++)
		{
			struct Instance *crate = definitions[i].ptrInstance;
			int model = definitions[i].model->id;
			if (crate == NULL || (model != PU_FRUIT_CRATE && model != PU_RANDOM_CRATE))
			{
				continue;
			}
			rng = rng * UINT32_C(1664525) + UINT32_C(1013904223);
			if ((rng >> 16) % 100 < nitroPercent)
			{
				crate->model = nitro;
			}
		}
	}
	memset(rogueGoldenCrates, 0, sizeof(rogueGoldenCrates));
	if (rogueRun.phase != ROGUE_RACE || !RogueRun_HasEvent(&rogueRun, ROGUE_EVENT_GOLDEN_CRATES))
	{
		return;
	}
	unsigned fruitCrates = 0;
	for (int i = 0; i < count; i++)
	{
		struct Instance *crate = definitions[i].ptrInstance;
		if (crate != NULL && crate->model != NULL && crate->model->id == PU_FRUIT_CRATE)
		{
			fruitCrates++;
		}
	}
	if (fruitCrates == 0)
	{
		return;
	}
	unsigned picks = fruitCrates < ROGUE_GOLDEN_CRATE_COUNT ? fruitCrates : ROGUE_GOLDEN_CRATE_COUNT;
	unsigned offset = (rogueRun.seed ^ rogueRun.rng) % fruitCrates;
	unsigned index = 0;
	for (int i = 0; i < count; i++)
	{
		struct Instance *crate = definitions[i].ptrInstance;
		if (crate != NULL && crate->model != NULL && crate->model->id == PU_FRUIT_CRATE)
		{
			for (unsigned pick = 0; pick < picks; pick++)
			{
				if (index == (offset + pick * fruitCrates / picks) % fruitCrates)
				{
					rogueGoldenCrates[pick] = crate;
					crate->flags |= USE_SPECULAR_LIGHT;
					crate->colorRGBA = INST_COLOR_KEY;
					break;
				}
			}
			index++;
		}
	}
}

void RogueGame_ClaimGoldenCrate(struct Instance *crate, const struct Driver *driver)
{
	if (driver == NULL || !RogueGame_IsPlayerRacing(driver) || !RogueRun_HasEvent(&rogueRun, ROGUE_EVENT_GOLDEN_CRATES))
	{
		return;
	}
	for (unsigned i = 0; i < len(rogueGoldenCrates); i++)
	{
		if (rogueGoldenCrates[i] == crate)
		{
			rogueGoldenCrates[i] = NULL;
			rogueRun.goldenCrates++;
			crate->flags = (crate->flags & ~USE_SPECULAR_LIGHT) | (crate->instDef->flags & USE_SPECULAR_LIGHT);
			crate->colorRGBA = crate->instDef->colorRGBA;
			return;
		}
	}
}

static void RogueGame_ExplodeNitroCrate(struct Thread *thread)
{
	struct Instance *crate = thread->inst;
	struct MineWeapon *mine = thread->object;
	if (mine->driverTarget != NULL)
	{
		RB_Hazard_HurtDriver(mine->driverTarget, 2, NULL, 2);
		mine->driverTarget->damageColorTimer = -0x1e;
	}
	PlaySound3D(0x3f, crate);
	RB_Blowup_Init(crate);
	crate->thread = NULL;
	thread->flags |= THREAD_FLAG_DEAD;
}

void RogueGame_TriggerNitroCrate(struct Instance *crate, const struct Thread *collider)
{
	if ((crate->flags & DRAW_COLLISION_MASK) == 0)
	{
		return;
	}
	// Explode on the next bucket tick so the blast can reuse the collision scratchpad.
	struct Thread *thread = PROC_BirthWithObject(SIZE_RELATIVE_POOL_BUCKET(sizeof(struct MineWeapon), NONE, SMALL, STATIC),
	                                            RogueGame_ExplodeNitroCrate, "track_nitro", NULL);
	if (thread == NULL)
	{
		return;
	}
	struct MineWeapon *mine = thread->object;
	*mine = (struct MineWeapon){0};
	if (collider != NULL && (collider->modelIndex == DYNAMIC_PLAYER || collider->modelIndex == DYNAMIC_ROBOT_CAR))
	{
		mine->driverTarget = collider->object;
	}
	thread->inst = crate;
	thread->modelIndex = PU_EXPLOSIVE_CRATE;
	crate->thread = thread;
	crate->flags = (crate->flags & ~DRAW_COLLISION_MASK) | HIDE_MODEL;
}

void RogueGame_UpdateRaceEvent(void)
{
	if (RogueGame_IsMaskUp() && rogueBotCrateItems != 0)
	{
		unsigned pickedUp = rogueBotCrateItems;
		rogueBotCrateItems = 0;
		for (unsigned i = 1; i <= RogueGame_OpponentCount(); i++)
		{
			struct Driver *bot = GAME_TRACKER->drivers[i];
			if ((pickedUp & (1u << i)) != 0 && bot != NULL && (bot->actionsFlagSet & ACTION_RACE_FINISHED) == 0)
			{
				u8 heldItem = bot->heldItemID;
				u8 heldCount = bot->numHeldItems;
				VehPhysGeneral_SetHeldItem(bot);
				bot->actionsFlagSet |= ACTION_WEAPON_FIRE_REQUEST;
				VehPickupItem_ShootOnCirclePress(bot);
				bot->heldItemID = heldItem;
				bot->numHeldItems = heldCount;
			}
		}
	}
	enum { DELIVERY_INTERVAL_MS = 8000 };
	if (rogueRun.phase != ROGUE_RACE || !RogueRun_HasEvent(&rogueRun, ROGUE_EVENT_TNT_DELIVERY) ||
	    (GAME_TRACKER->gameMode1 & (START_OF_RACE | END_OF_RACE | PAUSE_ALL)) != 0 ||
	    GAME_TRACKER->elapsedEventTime < DELIVERY_INTERVAL_MS)
	{
		return;
	}
	unsigned interval = GAME_TRACKER->elapsedEventTime / DELIVERY_INTERVAL_MS;
	if (interval != rogueDeliveryInterval)
	{
		rogueDeliveryInterval = interval;
		rogueDeliveryMask = 0;
	}
	for (unsigned i = 0; i <= RogueGame_OpponentCount(); i++)
	{
		struct Driver *driver = GAME_TRACKER->drivers[i];
		unsigned bit = 1u << i;
		if ((rogueDeliveryMask & bit) == 0 && driver != NULL && driver->instTntRecv == NULL &&
		    (driver->actionsFlagSet & ACTION_RACE_FINISHED) == 0 &&
		    (driver->kartState == KS_NORMAL || driver->kartState == KS_DRIFTING) && RB_TNT_AttachForDelivery(driver))
		{
			rogueDeliveryMask |= bit;
		}
	}
}

void RogueGame_ApplyDriverStats(struct Driver *driver)
{
	if (!RogueGame_IsPlayerRacing(driver))
	{
		return;
	}
	struct RogueEffects effects = RogueRun_UpgradeEffects(&rogueRun);
	driver->const_Accel_ClassStat += driver->const_Accel_ClassStat * effects.accelerationPercent / 100;
	driver->const_TurnRate += (driver->const_TurnRate * effects.handlingPercent + 50) / 100;
	int speedGain = driver->const_Speed_ClassStat * effects.topSpeedPercent / 100;
	driver->const_Speed_ClassStat += speedGain;
	driver->const_AccelSpeed_ClassStat += speedGain;
	driver->const_SingleTurboSpeed += driver->const_SingleTurboSpeed * effects.topSpeedPercent / 100;
	driver->const_SacredFireSpeed += driver->const_SacredFireSpeed * effects.topSpeedPercent / 100;
}

bool RogueGame_HasUnlimitedBoost(void)
{
	return rogueRun.phase == ROGUE_RACE && RogueRun_HasEvent(&rogueRun, ROGUE_EVENT_INCREDIBLY_GASSY);
}

void RogueGame_SustainBoost(struct Driver *driver)
{
	enum { RESERVE_FLOOR = 3000, SACRED_FIRE_LEVEL = 0x100 };
	if (!RogueGame_HasUnlimitedBoost() || (GAME_TRACKER->gameMode1 & (START_OF_RACE | END_OF_RACE)) != 0 ||
	    (driver->actionsFlagSet & (ACTION_RACE_FINISHED | ACTION_ACCEL_PREVENTION)) != 0 ||
	    driver->kartState == KS_SPINNING || driver->kartState == KS_BLASTED || driver->kartState == KS_MASK_GRABBED)
	{
		return;
	}
	if (driver->reserves <= GAME_TRACKER->elapsedTimeMS || driver->fireSpeedCap < driver->const_SacredFireSpeed)
	{
		VehFire_Increment(driver, RESERVE_FLOOR, SUPER_ENGINE, SACRED_FIRE_LEVEL);
	}
	else if (driver->reserves < RESERVE_FLOOR)
	{
		driver->reserves = RESERVE_FLOOR;
	}
}

void RogueGame_AwardItemHit(struct Driver *attacker, const struct Driver *victim)
{
	if (attacker == NULL || attacker == victim || !RogueGame_IsPlayerRacing(attacker) ||
	    attacker != GAME_TRACKER->drivers[0] || (victim->actionsFlagSet & ACTION_RACE_FINISHED) != 0)
	{
		return;
	}
	// Attached TNT can hit the same kart directly and through its blast in one tick.
	u32 time = GAME_TRACKER->elapsedEventTime;
	if (rogueHitTime != time)
	{
		rogueHitTime = time;
		rogueHitVictims = 0;
	}
	unsigned victimBit = 1u << victim->driverID;
	if ((rogueHitVictims & victimBit) == 0)
	{
		rogueHitVictims |= victimBit;
		rogueRaceItemHits++;
		struct RogueEffects effects = RogueRun_UpgradeEffects(&rogueRun);
		if (effects.wumpaPerItemHit > 0)
		{
			RB_Player_ModifyWumpa(attacker, effects.wumpaPerItemHit);
		}
		if (effects.reservesPerItemHit > 0)
		{
			int headroom = INT16_MAX - attacker->reserves;
			int reserves = effects.reservesPerItemHit < headroom ? effects.reservesPerItemHit : headroom;
			if (reserves > 0)
			{
				VehFire_Increment(attacker, reserves, 0, 0x180);
			}
		}
	}
}

int RogueGame_ItemSizePercent(const struct Instance *inst)
{
	if (rogueRun.phase != ROGUE_RACE ||
	    (GAME_TRACKER->gameMode1 & ADVENTURE_ARENA) != 0 || inst->instDef != NULL ||
	    inst->thread == NULL || inst->thread->inst != inst || inst->thread->object == NULL)
	{
		return 100;
	}
	const struct Instance *owner;
	switch (inst->thread->modelIndex)
	{
	case STATIC_CRATE_TNT:
	case PU_EXPLOSIVE_CRATE:
	case STATIC_BEAKER_RED:
	case STATIC_BEAKER_GREEN:
		owner = ((const struct MineWeapon *)inst->thread->object)->instParent;
		break;
	case DYNAMIC_BOMB:
		owner = ((const struct TrackerWeapon *)inst->thread->object)->instParent;
		break;
	default:
		return 100;
	}
	const struct Driver *player = GAME_TRACKER->drivers[0];
	return player != NULL && owner == player->instSelf ? 100 + RogueRun_UpgradeEffects(&rogueRun).extraItemSizePercent : 100;
}

int RogueGame_ItemContactRadiusSquared(const struct Instance *inst, int radiusSquared)
{
	int percent = RogueGame_ItemSizePercent(inst);
	// Only the supported items use this bonus, and their squared contact radii fit in an int.
	return percent == 100 ? radiusSquared : (int)((int64_t)radiusSquared * percent * percent / 10000);
}

void RogueGame_AdjustItemBlast(const struct Instance *inst, struct ScratchpadStruct *collision)
{
	int percent = RogueGame_ItemSizePercent(inst);
	if (percent != 100)
	{
		int radius = collision->Input1.hitRadius * percent / 100;
		collision->Input1.hitRadius = radius;
		collision->Input1.hitRadiusSquared = radius * radius;
	}
}

void RogueGame_AdjustBoost(const struct Driver *driver, unsigned type, int *reserves, int *fireLevel, int sacredFireLevel)
{
	if (!RogueGame_IsPlayerRacing(driver) || driver != GAME_TRACKER->drivers[0])
	{
		return;
	}

	struct RogueEffects effects = RogueRun_UpgradeEffects(&rogueRun);
	if (effects.extraTechniqueFire > 0 && (type & POWER_SLIDE_HANG_TIME) != 0 && *fireLevel < sacredFireLevel)
	{
		int strongerFire = *fireLevel + effects.extraTechniqueFire;
		*fireLevel = strongerFire < sacredFireLevel ? strongerFire : sacredFireLevel;
	}
	int reservePercent = effects.extraReservePercent;
	if ((type & TURBO_PAD) != 0)
	{
		reservePercent += effects.padReservePercent;
	}
	if ((type & POWER_SLIDE_HANG_TIME) != 0)
	{
		reservePercent += effects.driftReservePercent;
	}
	if (reservePercent > 0 && *reserves > 0 && (type & SUPER_ENGINE) == 0)
	{
		int headroom = INT16_MAX - driver->reserves;
		// Pads replenish only the difference from the existing outside boost timer.
		if ((type & FREEZE_RESERVES_ON_TURBO_PAD) != 0)
		{
			headroom += (u16)driver->turbo_outsideTimer;
			if (headroom > INT16_MAX)
			{
				headroom = INT16_MAX;
			}
		}
		int64_t increasedReserves = *reserves + (int64_t)*reserves * reservePercent / 100;
		*reserves = increasedReserves < headroom ? (int)increasedReserves : headroom;
	}
}

int RogueGame_AdjustBotDifficulty(int difficulty, int maxDifficulty)
{
	return RogueRun_CpuDifficulty(&rogueRun, difficulty, maxDifficulty);
}

bool RogueGame_LoadOpponents(void)
{
	if (rogueRun.phase != ROGUE_RACE)
	{
		return false;
	}
	int opponents[ROGUE_OPPONENT_COUNT];
	rogueRivalDrivers = RogueRun_RollOpponents(&rogueRun, opponents) << 1;
	for (unsigned i = 0; i < RogueGame_OpponentCount(); i++)
	{
		GAME_CHARACTER_IDS[i + 1] = opponents[i];
		if (RogueGame_IsRivalDriver(i + 1))
		{
			printf("[CTR Run] Featured rival: %s\n", GAME_CHARACTER_METADATA[opponents[i]].name_Debug);
		}
	}
	fflush(stdout);
	return true;
}

unsigned RogueGame_OpponentCount(void)
{
	return RogueGame_IsPenguinDuel() ? 1 : ROGUE_OPPONENT_COUNT;
}

bool RogueGame_IsPenguinDuel(void)
{
	return rogueRun.phase == ROGUE_RACE && RogueRun_HasEvent(&rogueRun, ROGUE_EVENT_PENGUIN_YAY);
}

bool RogueGame_IsMirroredTrack(void)
{
	return RogueGame_IsActive() && GAME_TRACKER->levelID != MAIN_MENU_LEVEL && RogueRun_HasEvent(&rogueRun, ROGUE_EVENT_MIRRORED_TRACK);
}

bool RogueGame_HasAdvancedBots(void)
{
	return RogueRun_HasAdvancedBots(&rogueRun);
}

unsigned RogueGame_BotHeadStartMs(void)
{
	return RogueRun_HeadStartMs(&rogueRun);
}

bool RogueGame_CanTakeShortcuts(void)
{
	return RogueRun_CanTakeShortcuts(&rogueRun);
}

static char *const rogueEventNames[ROGUE_EVENT_COUNT] = {
    [ROGUE_EVENT_MIRROR_MATCH] = "MIRROR MATCH",
    [ROGUE_EVENT_PENGUIN_YAY] = "PENGUIN YAY ONE",
    [ROGUE_EVENT_DISCO_NIGHT] = "DISCO NIGHT",
    [ROGUE_EVENT_MIRRORED_TRACK] = "MIRRORED TRACK",
    [ROGUE_EVENT_INCREDIBLY_GASSY] = "INCREDIBLY GASSY",
    [ROGUE_EVENT_GOLDEN_CRATES] = "GOLDEN CRATES",
    [ROGUE_EVENT_NITRO_VISION] = "NITRO VISION",
    [ROGUE_EVENT_TNT_DELIVERY] = "TNT DELIVERY",
    [ROGUE_EVENT_DOUBLE_TROUBLE] = "DOUBLE TROUBLE",
    [ROGUE_EVENT_MASK_UP] = "MASK UP",
    [ROGUE_EVENT_LIGHTS_OUT] = "LIGHTS OUT",
    [ROGUE_EVENT_CTR_CHALLENGE] = "CTR CHALLENGE",
    [ROGUE_EVENT_PREY_VS_PREDATOR] = "PREY VS PREDATOR",
};

bool RogueGame_ForceEvent(const char *name)
{
	for (unsigned event = ROGUE_EVENT_NONE + 1; event < ROGUE_EVENT_COUNT; event++)
	{
		const char *expected = rogueEventNames[event];
		size_t i = 0;
		for (; expected[i] != '\0' && name[i] != '\0'; i++)
		{
			char c = name[i];
			c = (c == '-' || c == '_') ? ' ' : (c >= 'a' && c <= 'z') ? (char)(c - 'a' + 'A') : c;
			if (c != expected[i])
			{
				break;
			}
		}
		if (expected[i] == '\0' && name[i] == '\0')
		{
			rogueForcedEvents |= ROGUE_EVENT_BIT(event);
			return true;
		}
	}
	return false;
}

bool RogueGame_IsLightsOut(void)
{
	// The track stays dark through the finish and results, until a menu or the next race replaces it.
	return RogueGame_IsActive() && rogueLightsOutTrack && GAME_TRACKER->levelID != MAIN_MENU_LEVEL && (GAME_TRACKER->gameMode1 & MAIN_MENU) == 0;
}

// Turbo pads are trigger quadblocks whose terrain byte carries a boost; Lights Out finds their packets by palette.
static struct
{
	const struct mesh_info *mesh;
	unsigned count;
	u16 cluts[16];
} rogueTurboCluts;

static void RogueGame_AddTurboClut(u16 clut)
{
	for (unsigned i = 0; i < rogueTurboCluts.count; i++)
	{
		if (rogueTurboCluts.cluts[i] == clut)
		{
			return;
		}
	}
	if (rogueTurboCluts.count < len(rogueTurboCluts.cluts))
	{
		rogueTurboCluts.cluts[rogueTurboCluts.count++] = clut;
	}
}

static void RogueGame_AddTurboIconGroup(const struct IconGroup4 *group)
{
	if (group == NULL)
	{
		return;
	}
	RogueGame_AddTurboClut(group->far.clut);
	RogueGame_AddTurboClut(group->middle.clut);
	RogueGame_AddTurboClut(group->near.clut);
	RogueGame_AddTurboClut(group->mosaic.clut);
}

static void RogueGame_AddTurboTexture(const void *texture)
{
	uintptr_t ptr = (uintptr_t)texture;
	if (ptr == 0)
	{
		return;
	}
	if ((ptr & 1) == 0)
	{
		RogueGame_AddTurboIconGroup(texture);
		return;
	}
	const struct AnimTex *anim = (const struct AnimTex *)(ptr - 1);
	struct IconGroup4 **frames = ANIMTEX_GETARRAY(anim);
	for (int frame = 0; frame < anim->numFrames && frame < 64; frame++)
	{
		RogueGame_AddTurboIconGroup(frames[frame]);
	}
}

static void RogueGame_ScanTurboPads(void)
{
	const struct Level *level = GAME_TRACKER->level1;
	const struct mesh_info *mesh = level != NULL ? level->ptr_mesh_info : NULL;
	if (mesh == rogueTurboCluts.mesh)
	{
		return;
	}
	rogueTurboCluts.mesh = mesh;
	rogueTurboCluts.count = 0;
	if (mesh == NULL || mesh->ptrQuadBlockArray == NULL)
	{
		return;
	}
	for (int i = 0; i < mesh->numQuadBlock; i++)
	{
		const struct QuadBlock *block = &mesh->ptrQuadBlockArray[i];
		if ((block->quadFlags & QUADBLOCK_FLAG_TRIGGER) == 0 || (block->terrain_type & COLL_STEP_TRIGGER_TURBO_PAD_MASK) == 0)
		{
			continue;
		}
		for (int face = 0; face < 4; face++)
		{
			RogueGame_AddTurboTexture(block->ptr_texture_mid[face]);
		}
		RogueGame_AddTurboTexture(block->ptr_texture_low);
	}
}

bool RogueGame_IsTurboPadClut(u16 clut)
{
	for (unsigned i = 0; i < rogueTurboCluts.count; i++)
	{
		if (rogueTurboCluts.cluts[i] == clut)
		{
			return true;
		}
	}
	return false;
}

// The game builds one frame while the GPU walks the other, so keep the track's packet range per buffer.
static struct
{
	const void *buffer;
	const u8 *start;
	const u8 *end;
	const u32 *ot;
} rogueTrackPrims[2];

enum
{
	ROGUE_OT_SIZE = 0x400,
	// Ordering-table slots are depth >> 6; the fog starts past the nearby track and is black by mid-distance.
	ROGUE_FOG_NEAR_SLOT = 15,
	ROGUE_FOG_FAR_SLOT = 80,
};

void RogueGame_MarkTrackPrims(const void *buffer, const void *start, const void *end, const void *ot)
{
	unsigned slot = rogueTrackPrims[1].buffer == buffer ? 1 : (rogueTrackPrims[0].buffer == buffer || rogueTrackPrims[0].buffer == NULL) ? 0 : 1;
	bool lightsOut = RogueGame_IsLightsOut();
	if (lightsOut)
	{
		RogueGame_ScanTurboPads();
	}
	rogueTrackPrims[slot].buffer = buffer;
	rogueTrackPrims[slot].start = lightsOut ? start : NULL;
	rogueTrackPrims[slot].end = lightsOut ? end : NULL;
	rogueTrackPrims[slot].ot = ot;
}

int RogueGame_LightsOutFog(const void *otEntry)
{
	const u32 *entry = otEntry;
	for (unsigned i = 0; i < len(rogueTrackPrims); i++)
	{
		const u32 *ot = rogueTrackPrims[i].ot;
		if (ot == NULL || entry < ot || entry >= ot + ROGUE_OT_SIZE)
		{
			continue;
		}
		int depth = (int)(entry - ot);
		if (depth <= ROGUE_FOG_NEAR_SLOT)
		{
			return 256;
		}
		if (depth >= ROGUE_FOG_FAR_SLOT)
		{
			return 0;
		}
		return 256 - (depth - ROGUE_FOG_NEAR_SLOT) * 256 / (ROGUE_FOG_FAR_SLOT - ROGUE_FOG_NEAR_SLOT);
	}
	return 256;
}

bool RogueGame_IsUntexturedTrackPacket(const void *packet)
{
	if (!RogueGame_IsLightsOut())
	{
		return false;
	}
	const u8 *bytes = packet;
	for (unsigned i = 0; i < len(rogueTrackPrims); i++)
	{
		if (rogueTrackPrims[i].start != NULL && bytes >= rogueTrackPrims[i].start && bytes < rogueTrackPrims[i].end)
		{
			return true;
		}
	}
	return false;
}

void RogueGame_LightsOutTint(u8 rgb[3])
{
	uint32_t rng = rogueRun.seed ^ (UINT32_C(0x9e3779b9) * (uint32_t)rogueLoadedRace);
	rng = rng * UINT32_C(1664525) + UINT32_C(1013904223);
	unsigned hue = (rng >> 16) % (6u * 256u);
	unsigned step = hue & 0xff;
	unsigned channel[3];
	switch (hue >> 8)
	{
	case 0:
	{
		channel[0] = 255, channel[1] = step, channel[2] = 0;
		break;
	}
	case 1:
	{
		channel[0] = 255 - step, channel[1] = 255, channel[2] = 0;
		break;
	}
	case 2:
	{
		channel[0] = 0, channel[1] = 255, channel[2] = step;
		break;
	}
	case 3:
	{
		channel[0] = 0, channel[1] = 255 - step, channel[2] = 255;
		break;
	}
	case 4:
	{
		channel[0] = step, channel[1] = 0, channel[2] = 255;
		break;
	}
	default:
	{
		channel[0] = 255, channel[1] = 0, channel[2] = 255 - step;
		break;
	}
	}
	// A floor on every channel keeps the track's lighting readable under a saturated hue.
	for (unsigned i = 0; i < 3; i++)
	{
		rgb[i] = (u8)(64 + channel[i] * 191 / 255);
	}
}

char *RogueGame_RaceEventName(void)
{
	char *const *names = rogueEventNames;
	static char joined[96];
	if (!RogueGame_IsActive())
	{
		return NULL;
	}
	size_t length = 0;
	joined[0] = '\0';
	for (unsigned event = ROGUE_EVENT_NONE + 1; event < ROGUE_EVENT_COUNT; event++)
	{
		// Golden crates are part of the track's random setup, not an announced event.
		if (!RogueRun_HasEvent(&rogueRun, (enum RogueRaceEvent)event) || event == ROGUE_EVENT_GOLDEN_CRATES)
		{
			continue;
		}
		int written = snprintf(joined + length, sizeof(joined) - length, "%s%s", length != 0 ? " / " : "", names[event]);
		if (written < 0 || (size_t)written >= sizeof(joined) - length)
		{
			break;
		}
		length += (size_t)written;
	}
	return length != 0 ? joined : NULL;
}

int RogueGame_KartPaintSlot(const struct Instance *inst)
{
	if (rogueRun.phase != ROGUE_RACE || !RogueRun_HasEvent(&rogueRun, ROGUE_EVENT_DISCO_NIGHT) ||
	    inst->thread == NULL ||
	    (inst->thread->modelIndex != DYNAMIC_PLAYER && inst->thread->modelIndex != DYNAMIC_ROBOT_CAR))
	{
		return -1;
	}
	const struct Driver *driver = inst->thread->object;
	if (driver == NULL || driver->instSelf != inst || (unsigned)driver->driverID >= len(GAME_TRACKER->drivers) ||
	    GAME_TRACKER->drivers[driver->driverID] != driver)
	{
		return -1;
	}
	return driver->driverID;
}

bool RogueGame_IsRivalDriver(unsigned id)
{
	return rogueRun.phase == ROGUE_RACE && id <= ROGUE_OPPONENT_COUNT && (rogueRivalDrivers & (1u << id)) != 0;
}

static void RogueGame_GiveTurbo(struct Driver *driver)
{
	if (driver->heldItemID == HELD_ITEM_NONE)
	{
		driver->heldItemID = HELD_ITEM_TURBO;
		driver->numHeldItems = 1;
	}
}

bool RogueGame_OnRescue(struct Driver *driver)
{
	if (!RogueGame_IsPlayerRacing(driver))
	{
		return false;
	}
	rogueRaceRescues++;
	rogueCleanLap = false;
	struct RogueEffects effects = RogueRun_UpgradeEffects(&rogueRun);
	if (!rogueRecovered && effects.recoveryTurbo)
	{
		RogueGame_GiveTurbo(driver);
	}
	rogueRecovered = true;
	return effects.keepWumpaOnFalls;
}

bool RogueGame_KeepWumpaOnSpin(const struct Driver *driver)
{
	return RogueGame_IsPlayerRacing(driver) && RogueRun_UpgradeEffects(&rogueRun).keepWumpaOnSpin;
}

int RogueGame_FruitPickup(const struct Driver *driver)
{
	if (!RogueGame_IsPlayerRacing(driver))
	{
		return 1;
	}
	if (rogueCrateFruitPending > 0)
	{
		rogueCrateFruitPending--;
		return 1;
	}
	return 1 + RogueRun_UpgradeEffects(&rogueRun).extraPickupWumpa;
}

void RogueGame_AwardItemBox(struct Driver *driver)
{
	if (RogueGame_IsPlayerRacing(driver) && rogueRun.upgradeRanks[ROGUE_UPGRADE_CRATE_DIVIDEND])
	{
		RB_Player_ModifyWumpa(driver, 1);
	}
}

bool RogueGame_ProtectWallBoost(struct Driver *driver)
{
	if (!RogueGame_IsPlayerRacing(driver) || !rogueRun.upgradeRanks[ROGUE_UPGRADE_WALL_INSURANCE] || driver->reserves <= 0)
	{
		return false;
	}
	u32 time = GAME_TRACKER->elapsedEventTime;
	if (rogueWallInsuranceUsed)
	{
		// Multiple collision callbacks, including consecutive frames of scraping, are one hit.
		if (time - rogueLastProtectedContact > (u32)GAME_TRACKER->elapsedTimeMS)
		{
			return false;
		}
	}
	else
	{
		rogueWallInsuranceUsed = true;
		driver->reserves = (driver->reserves + 3) / 4;
		driver->turbo_outsideTimer = SDL_min(driver->turbo_outsideTimer, driver->reserves);
	}
	rogueLastProtectedContact = time;
	return true;
}

int RogueGame_QueueCrateFruit(const struct Driver *driver, int fruit)
{
	if (!RogueGame_IsPlayerRacing(driver))
	{
		return fruit;
	}
	// The crate replaces the HUD queue. Loose fruit picked up afterward are appended.
	rogueCrateFruitPending = SDL_min(fruit, 3);
	return rogueCrateFruitPending;
}

int RogueGame_LaunchReserves(const struct Driver *driver, int reserves)
{
	if (!RogueGame_IsPlayerRacing(driver) || driver->KartStates.RevEngine.boolMaskGrab)
	{
		return reserves;
	}
	int64_t boosted = reserves + (int64_t)reserves * RogueRun_UpgradeEffects(&rogueRun).launchReservePercent / 100;
	int headroom = INT16_MAX - driver->reserves;
	return boosted < headroom ? (int)boosted : headroom;
}

bool RogueGame_BlockItemHit(const struct Driver *driver)
{
	if (!RogueGame_IsPlayerRacing(driver) || rogueSpareShieldUsed || !RogueRun_UpgradeEffects(&rogueRun).spareShield)
	{
		return false;
	}
	rogueSpareShieldUsed = true;
	return true;
}

void RogueGame_OnDamage(const struct Driver *driver)
{
	if (RogueGame_IsPlayerRacing(driver))
	{
		rogueCleanLap = false;
	}
}

void RogueGame_UpdateMidraceRewards(struct Driver *driver)
{
	if (driver == NULL || !RogueGame_IsPlayerRacing(driver) || rogueMidraceRewardsChecked ||
	    GAME_TRACKER->trafficLightsTimer > 0 ||
	    (driver->actionsFlagSet & (ACTION_BEHIND_START_LINE | ACTION_RACE_FINISHED)) != 0)
	{
		return;
	}

	// Lap progress is stored in eighth-units. Use the validated checkpoint
	// distance so a start-line wrap does not count as reaching halfway.
	s32 distance = driver->distanceToFinish_checkpoint;
	if (distance <= 0 || distance > GAME_TRACKER->trackLength_x_numLaps_x_8 / 2)
	{
		return;
	}
	rogueMidraceRewardsChecked = true;

	struct RogueEffects effects = RogueRun_UpgradeEffects(&rogueRun);
	if (rogueCleanLap && effects.cleanLapReserves > 0)
	{
		int headroom = INT16_MAX - driver->reserves;
		int reserves = effects.cleanLapReserves < headroom ? effects.cleanLapReserves : headroom;
		if (reserves > 0)
		{
			VehFire_Increment(driver, reserves, 0, 0x180);
		}
	}
	unsigned racers = RogueGame_OpponentCount() + 1;
	if (effects.comebackTurbo && driver->driverRank >= (int)(racers / 2) && driver->driverRank < (int)racers)
	{
		RogueGame_GiveTurbo(driver);
	}
}

void RogueGame_ApplyStart(struct Driver *driver)
{
	if (!RogueGame_IsPlayerRacing(driver))
	{
		return;
	}
	struct RogueEffects effects = RogueRun_UpgradeEffects(&rogueRun);
	rogueHitVictims = 0;
	rogueCrateFruitPending = 0;
	rogueRaceItemHits = 0;
	rogueRaceRescues = 0;
	rogueCleanLap = true;
	rogueMidraceRewardsChecked = false;
	rogueSpareShieldUsed = false;
	rogueWallInsuranceUsed = false;
	rogueRecovered = false;
	driver->numWumpas = effects.startingWumpa;
	if (effects.startingItem != 0 && driver->heldItemID == HELD_ITEM_NONE)
	{
		driver->heldItemID = (u8)(effects.startingItem - 1);
		driver->numHeldItems = (u8)effects.startingItemCount;
	}
	else if (effects.startingTurbo)
	{
		RogueGame_GiveTurbo(driver);
	}
	printf("[CTR Run] Race %d start, %d Wumpa\n", GAME_TRACKER->levelID, driver->numWumpas);
	fflush(stdout);
}

static void RogueGame_Exit(void)
{
	RogueRun_Reset(&rogueRun);
	GhostTape_Destroy();
	memcpy(GAME_CHARACTER_IDS, rogueOriginalCharacters, sizeof(rogueOriginalCharacters));
	memcpy(AH_KART_SPAWN_ORDER, rogueOriginalSpawnOrder, sizeof(rogueOriginalSpawnOrder));
	GAME_TRACKER->arcadeDifficulty = rogueOriginalArcadeDifficulty;
	GAME_TRACKER->numLaps = rogueOriginalLapCount;
	GAME_TRACKER->numPlyrNextGame = rogueOriginalPlayerCount;
	GAME_TRACKER->gameMode1 &= ~PAUSE_1;
	GAME_MAIN_MENU_STATE = MAIN_MENU_TITLE;
	GAME_ADD_CONFIG_0 |= MAIN_MENU;
	GAME_REMOVE_CONFIG_0 |= ARCADE_MODE | ADVENTURE_BOSS;
	MainRaceTrack_RequestLoad(MAIN_MENU_LEVEL);
}

static void RogueGame_DrawLine(char *text, int y, int font, int color)
{
	DecalFont_DrawLine(text, SCREEN_WIDTH / 2, y, font, JUSTIFY_CENTER | color);
}

void RogueGame_DrawReserveMeter(const struct Driver *driver, int x, int y)
{
	if (!RogueGame_IsPlayerRacing(driver))
	{
		return;
	}
	enum { METER_WIDTH = 55, METER_HEIGHT = 7, FULL_MS = 5000 };
	bool unlimited = RogueGame_HasUnlimitedBoost();
	int reserves = driver->reserves > 0 ? driver->reserves : 0;
	int fill = unlimited || reserves >= FULL_MS ? METER_WIDTH : METER_WIDTH * reserves / FULL_MS;
	int left = x - 49 - 8 - METER_WIDTH;
	RECT box = {left, y - METER_HEIGHT, METER_WIDTH, METER_HEIGHT};
	RECT bar = {left, y - METER_HEIGHT, fill, METER_HEIGHT};
	Color border = {0, 0, 0, 0};
	Color background = {50, 55, 63, 0};
	Color active = {71, 206, 255, 0};
	struct PrimMem *prim = &GAME_TRACKER->backBuffer->primMem;
	u32 *ot = GAME_TRACKER->pushBuffer_UI.ptrOT;
	CTR_Box_DrawWireBox(&box, &border, ot, prim);
	if (fill > 0)
	{
		CTR_Box_DrawSolidBox(&bar, &active, ot, prim);
	}
	CTR_Box_DrawSolidBox(&box, &background, ot, prim);
	char label[20];
	if (unlimited)
	{
		snprintf(label, sizeof(label), "RES MAX");
	}
	else
	{
		snprintf(label, sizeof(label), "RES %d.%d", reserves / 1000, reserves / 100 % 10);
	}
	DecalFont_DrawLine(label, left - 6, y - 9, FONT_SMALL, JUSTIFY_RIGHT | WHITE);
}

enum { ROGUE_PAUSE_RESUME, ROGUE_PAUSE_STATUS, ROGUE_PAUSE_OPTIONS, ROGUE_PAUSE_SAVE };
static struct MenuRow roguePauseRows[] = {
    {LNG_RESUME, ROGUE_PAUSE_SAVE, ROGUE_PAUSE_STATUS, ROGUE_PAUSE_RESUME, ROGUE_PAUSE_RESUME},
    {0, ROGUE_PAUSE_RESUME, ROGUE_PAUSE_OPTIONS, ROGUE_PAUSE_STATUS, ROGUE_PAUSE_STATUS},
    {LNG_OPTIONS, ROGUE_PAUSE_STATUS, ROGUE_PAUSE_SAVE, ROGUE_PAUSE_OPTIONS, ROGUE_PAUSE_OPTIONS},
    {0, ROGUE_PAUSE_OPTIONS, ROGUE_PAUSE_RESUME, ROGUE_PAUSE_SAVE, ROGUE_PAUSE_SAVE},
    {RECTMENU_STRING_NONE},
};
static struct RectMenu roguePauseMenu;
static struct MenuRow rogueUpgradePanelRows[] = {{0, 0, 0, 0, 0}, {-1, 0, 0, 0, 0}};

static void RogueGame_DrawStatusEffect(char *label, char *value, int y, int color)
{
	DecalFont_DrawLine(label, 38, y, FONT_SMALL, WHITE);
	DecalFont_DrawLine(value, SCREEN_WIDTH - 38, y, FONT_SMALL, JUSTIFY_RIGHT | color);
}

enum { ROGUE_UPGRADES_PER_PAGE = 9 };
static unsigned rogueStatusPage;

static unsigned RogueGame_UpgradePageCount(void)
{
	unsigned active = 0;
	for (unsigned i = 0; i < ROGUE_UPGRADE_COUNT; i++)
	{
		active += rogueRun.upgradeRanks[i] != 0;
	}
	return active == 0 ? 1 : (active + ROGUE_UPGRADES_PER_PAGE - 1) / ROGUE_UPGRADES_PER_PAGE;
}

static unsigned RogueGame_SwitchPage(unsigned page, unsigned pages, u32 pressed)
{
	if (pressed & BTN_LEFT)
	{
		return (page + pages - 1) % pages;
	}
	if (pressed & BTN_RIGHT)
	{
		return (page + 1) % pages;
	}
	return page;
}

static void RogueGame_DrawUpgradePage(unsigned page)
{
	unsigned skip = page * ROGUE_UPGRADES_PER_PAGE;
	unsigned shown = 0;
	for (unsigned i = 0; i < ROGUE_UPGRADE_COUNT && shown < ROGUE_UPGRADES_PER_PAGE; i++)
	{
		uint32_t rank = rogueRun.upgradeRanks[i];
		if (rank == 0)
		{
			continue;
		}
		if (skip > 0)
		{
			skip--;
			continue;
		}
		char label[56];
		snprintf(label, sizeof(label), "%s", RogueUpgrades[i].name);
		if (RogueUpgrades[i].repeatable)
		{
			snprintf(label, sizeof(label), "%s X%lu", RogueUpgrades[i].name, (unsigned long)rank);
		}
		RogueGame_DrawLine(label, 57 + 13 * shown++, FONT_SMALL, WHITE);
	}
	if (shown == 0)
	{
		RogueGame_DrawLine("NO REWARDS EARNED", 99, FONT_SMALL, WHITE);
	}
}

static void RogueGame_StatusNumber(char *label, int64_t amount, char *suffix, int y)
{
	char value[32];
	snprintf(value, sizeof(value), "%lld%s", (long long)amount, suffix);
	RogueGame_DrawStatusEffect(label, value, y, amount > 0 ? ORANGE : WHITE);
}

static void RogueGame_UpgradePanelMenu(struct RectMenu *menu)
{
	if (menu->funcState == RECTMENU_FUNC_STATE_INPUT)
	{
		GAME_DESIRED_MENU = &roguePauseMenu;
		return;
	}
	unsigned pages = 3 + RogueGame_UpgradePageCount();
	rogueStatusPage = RogueGame_SwitchPage(rogueStatusPage, pages, GAMEPADS->gamepad[0].buttonsTapped);
	RogueGame_DrawLine("STATUS", 15, FONT_BIG, ORANGE);
	char *event = RogueGame_RaceEventName();
	if (event != NULL)
	{
		DecalFont_DrawLine(event, 38, 20, FONT_SMALL, ORANGE);
	}
	char pageLabel[30];
	snprintf(pageLabel, sizeof(pageLabel), "%u / %u", rogueStatusPage + 1, pages);
	DecalFont_DrawLine(pageLabel, SCREEN_WIDTH - 38, 20, FONT_SMALL, JUSTIFY_RIGHT | WHITE);

	struct RogueEffects effects = RogueRun_UpgradeEffects(&rogueRun);
	if (rogueStatusPage == 0)
	{
		RogueGame_DrawLine("BOOST AND DIFFICULTY", 43, FONT_SMALL, ORANGE);
		RogueGame_StatusNumber("RIVAL TIER", RogueRun_DifficultyTier(&rogueRun) + 1, " / 4", 64);
		char rivals[64] = "";
		size_t rivalTextLength = 0;
		for (unsigned id = 1; id <= RogueGame_OpponentCount(); id++)
		{
			if (RogueGame_IsRivalDriver(id) && rivalTextLength < sizeof(rivals))
			{
				int name = GAME_CHARACTER_METADATA[GAME_CHARACTER_IDS[id]].name_LNG_long;
				rivalTextLength += snprintf(rivals + rivalTextLength, sizeof(rivals) - rivalTextLength,
				                            "%s%s", rivalTextLength == 0 ? "" : " / ", GAME_LANGUAGE_STRINGS[name]);
			}
		}
		RogueGame_DrawStatusEffect("RIVALS", rivals[0] != '\0' ? rivals : "NONE", 78, WHITE);
		RogueGame_DrawStatusEffect("RIVAL BOUNTY", effects.extraBotDifficulty > 0 ? "ACTIVE" : "OFF", 92,
		                           effects.extraBotDifficulty > 0 ? ORANGE : WHITE);
		RogueGame_StatusNumber("BOOST RESERVES", effects.extraReservePercent, "% EXTRA", 106);
		RogueGame_StatusNumber("BOOST PADS", effects.extraReservePercent + effects.padReservePercent, "% EXTRA", 120);
		RogueGame_StatusNumber("DRIFT AND LANDING", effects.extraReservePercent + effects.driftReservePercent, "% EXTRA", 134);
		int64_t launchTotal = effects.extraReservePercent + effects.launchReservePercent +
		                      (int64_t)effects.extraReservePercent * effects.launchReservePercent / 100;
		RogueGame_StatusNumber("STARTING LINE BOOST", launchTotal, "% EXTRA", 148);
		if (effects.extraTechniqueFire > 0)
		{
			char fire[16];
			snprintf(fire, sizeof(fire), "STRONGER X%lu", (unsigned long)rogueRun.upgradeRanks[ROGUE_UPGRADE_TECHNIQUE_BOOST]);
			RogueGame_DrawStatusEffect("DRIFT AND LANDING FIRE", fire, 162, ORANGE);
		}
	}
	else if (rogueStatusPage == 1)
	{
		RogueGame_DrawLine("WUMPA AND ITEMS", 43, FONT_SMALL, ORANGE);
		RogueGame_StatusNumber("STARTING WUMPA", effects.startingWumpa, "", 64);
		char *startItem = "NONE";
		for (unsigned i = 0; i < ROGUE_UPGRADE_COUNT; i++)
		{
			if (RogueUpgrades[i].startItem && rogueRun.upgradeRanks[i] != 0)
			{
				static char *const startItemNames[ROGUE_UPGRADE_COUNT] = {
				    [ROGUE_UPGRADE_TURBO] = "TURBO",
				    [ROGUE_UPGRADE_START_BOMB] = "BOMB",
				    [ROGUE_UPGRADE_START_MISSILE] = "MISSILE",
				    [ROGUE_UPGRADE_START_TRIPLE_MISSILE] = "3 MISSILES",
				    [ROGUE_UPGRADE_START_MASK] = "MASK",
				};
				startItem = startItemNames[i];
			}
		}
		RogueGame_DrawStatusEffect("STARTING ITEM", startItem, 78, startItem[0] != 'N' ? ORANGE : WHITE);
		RogueGame_StatusNumber("EXTRA WUMPA PER PICKUP", effects.extraPickupWumpa, "", 92);
		RogueGame_StatusNumber("WUMPA PER ITEM HIT", effects.wumpaPerItemHit, "", 106);
		RogueGame_StatusNumber("RESERVES PER ITEM HIT", effects.reservesPerItemHit, "", 120);
		RogueGame_StatusNumber("BOMB AND TRAP SIZE", effects.extraItemSizePercent, "% LARGER", 134);
		RogueGame_DrawStatusEffect("WUMPA ON FALLS", effects.keepWumpaOnFalls ? "NO LOSS" : "STOCK PENALTY", 148,
		                           effects.keepWumpaOnFalls ? ORANGE : WHITE);
		RogueGame_StatusNumber("WUMPA BANK", rogueRun.wumpaBank, "", 162);
	}
	else if (rogueStatusPage == 2)
	{
		RogueGame_DrawLine("KART STATS AND PERKS", 43, FONT_SMALL, ORANGE);
		RogueGame_StatusNumber("ACCELERATION", effects.accelerationPercent, "% EXTRA", 64);
		RogueGame_StatusNumber("HANDLING", effects.handlingPercent, "% EXTRA", 78);
		RogueGame_StatusNumber("TOP SPEED", effects.topSpeedPercent, "% EXTRA", 92);
		RogueGame_StatusNumber("RIVAL BOUNTY WUMPA", effects.finishWumpaBonus, " PER FINISH", 106);
		RogueGame_StatusNumber("EXTRA LIFE", rogueRun.upgradeRanks[ROGUE_UPGRADE_EXTRA_LIFE], "", 120);
		RogueGame_StatusNumber("WUMPA PER ITEM BOX", rogueRun.upgradeRanks[ROGUE_UPGRADE_CRATE_DIVIDEND], "", 134);
		if (rogueRun.upgradeRanks[ROGUE_UPGRADE_WALL_INSURANCE])
		{
			RogueGame_DrawStatusEffect(RogueUpgrades[ROGUE_UPGRADE_WALL_INSURANCE].name, rogueWallInsuranceUsed ? "USED" : "READY", 148, rogueWallInsuranceUsed ? WHITE : ORANGE);
		}
		bool driftBoost = RogueRun_CanDriftBoost(&rogueRun);
		RogueGame_DrawStatusEffect("POWER SLIDE BOOSTS", driftBoost ? "UNLOCKED" : "LOCKED", 162, driftBoost ? ORANGE : WHITE);
	}
	else
	{
		RogueGame_DrawLine("ACTIVE UPGRADES", 43, FONT_SMALL, ORANGE);
		RogueGame_DrawUpgradePage(rogueStatusPage - 3);
	}
	RogueGame_DrawLine("LEFT / RIGHT FOR PAGES   CONFIRM OR BACK TO RETURN", 185, FONT_SMALL, WHITE);
	RECT panel = {24, 10, SCREEN_WIDTH - 48, SCREEN_HEIGHT - 20};
	RECTMENU_DrawInnerRect(&panel, 4, GAME_TRACKER->pushBuffer_UI.ptrOT);
}

static struct RectMenu rogueUpgradePanel = {
    .stringIndexTitle = RECTMENU_STRING_NONE,
    .state = EXECUTE_FUNCPTR | INVISIBLE,
    .rows = rogueUpgradePanelRows,
    .funcPtr = RogueGame_UpgradePanelMenu,
};

static void RogueGame_PauseMenuProc(struct RectMenu *menu)
{
	if (menu->funcState == RECTMENU_FUNC_STATE_INPUT && GAME_TRACKER->cooldownfromPauseUntilUnpause == 0)
	{
		if (menu->rowSelected == ROGUE_PAUSE_STATUS)
		{
			rogueStatusPage = 0;
			GAME_DESIRED_MENU = &rogueUpgradePanel;
			return;
		}
		if (menu->rowSelected == ROGUE_PAUSE_SAVE)
		{
			rogueSaveFailed = !RogueGame_Save(&rogueRun);
			if (!rogueSaveFailed)
			{
				RECTMENU_Hide(menu);
				RogueGame_Exit();
			}
			return;
		}
	}
	MainFreeze_MenuPtrDefault(menu);
}

struct RectMenu *RogueGame_PauseMenu(void)
{
	roguePauseMenu = data.menuArcadeRace;
	roguePauseMenu.rows = roguePauseRows;
	roguePauseMenu.funcPtr = RogueGame_PauseMenuProc;
	return &roguePauseMenu;
}

static struct MenuRow rogueTitleRows[len(D230.rowsMainMenuWithScrapbook) + 1];
static unsigned rogueTitleRowIndex;
static enum { ROGUE_TITLE_CLOSED, ROGUE_TITLE_RUNS, ROGUE_TITLE_RACERS, ROGUE_TITLE_SCORES } rogueTitlePage;
static unsigned rogueTitleChoice;
static bool rogueHasSave;
static struct RogueRun rogueSavedRun;

static void RogueGame_DrawScoreBoard(unsigned highlight, char *footer)
{
	RogueGame_DrawLine("HIGH SCORES", 23, FONT_BIG, ORANGE);
	if (!rogueScoresReadable || rogueScores.count == 0)
	{
		RogueGame_DrawLine(rogueScoresReadable ? "NO SCORES YET" : "COULD NOT LOAD HIGH SCORES", 103, FONT_SMALL, WHITE);
	}
	else
	{
		DecalFont_DrawLine("RK", 73, 48, FONT_SMALL, JUSTIFY_RIGHT | ORANGE);
		DecalFont_DrawLine("NAME", 107, 48, FONT_SMALL, JUSTIFY_CENTER | ORANGE);
		DecalFont_DrawLine("RACER", 245, 48, FONT_SMALL, JUSTIFY_CENTER | ORANGE);
		DecalFont_DrawLine("WINS", 351, 48, FONT_SMALL, JUSTIFY_RIGHT | ORANGE);
		DecalFont_DrawLine("TIME", 461, 48, FONT_SMALL, JUSTIFY_RIGHT | ORANGE);
		for (unsigned i = 0; i < rogueScores.count; i++)
		{
			struct RogueScore *entry = &rogueScores.entries[i];
			int y = 62 + 11 * i;
			int color = i == highlight ? ORANGE : WHITE;
			char value[32];
			snprintf(value, sizeof(value), "%u", i + 1);
			DecalFont_DrawLine(value, 73, y, FONT_SMALL, JUSTIFY_RIGHT | color);
			DecalFont_DrawLine(entry->initials, 107, y, FONT_SMALL, JUSTIFY_CENTER | color);
			int name = GAME_CHARACTER_METADATA[entry->character].name_LNG_short;
			DecalFont_DrawLine(GAME_LANGUAGE_STRINGS[name], 245, y, FONT_SMALL, JUSTIFY_CENTER | color);
			snprintf(value, sizeof(value), "%lu", (unsigned long)entry->wins);
			DecalFont_DrawLine(value, 351, y, FONT_SMALL, JUSTIFY_RIGHT | color);
			uint64_t time = entry->winningTimeMs / 1000;
			snprintf(value, sizeof(value), "%llu:%02u.%03u", (unsigned long long)(time / 60), (unsigned)(time % 60),
			         (unsigned)(entry->winningTimeMs % 1000));
			DecalFont_DrawLine(value, 461, y, FONT_SMALL, JUSTIFY_RIGHT | color);
		}
	}
	RogueGame_DrawLine(footer, 186, FONT_SMALL, WHITE);
}

static void RogueGame_DrawInitials(u32 pressed)
{
	if (pressed & BTN_TRIANGLE)
	{
		rogueScorePage = ROGUE_SCORE_NONE;
		return;
	}
	if (pressed & (BTN_LEFT | BTN_RIGHT))
	{
		unsigned step = pressed & BTN_LEFT ? ROGUE_INITIALS_LENGTH - 1 : 1;
		rogueInitialCursor = (rogueInitialCursor + step) % ROGUE_INITIALS_LENGTH;
		OtherFX_Play(0, 1);
	}
	if (pressed & (BTN_UP | BTN_DOWN))
	{
		int offset = pressed & BTN_UP ? 1 : 25;
		char *letter = &roguePendingScore.initials[rogueInitialCursor];
		*letter = (char)('A' + (*letter - 'A' + offset) % 26);
		OtherFX_Play(0, 1);
	}
	if (pressed & (BTN_CROSS_one | BTN_CIRCLE))
	{
		RogueGame_SubmitScore();
		if (rogueScorePage == ROGUE_SCORE_BOARD)
		{
			OtherFX_Play(1, 1);
			return;
		}
	}
	RogueGame_DrawLine("NEW HIGH SCORE", 33, FONT_BIG, ORANGE);
	char result[40];
	snprintf(result, sizeof(result), "%lu WINS", (unsigned long)roguePendingScore.wins);
	RogueGame_DrawLine(result, 63, FONT_SMALL, WHITE);
	RogueGame_DrawLine("ENTER YOUR INITIALS", 86, FONT_SMALL, WHITE);
	for (unsigned i = 0; i < ROGUE_INITIALS_LENGTH; i++)
	{
		char letter[] = {roguePendingScore.initials[i], '\0'};
		int x = SCREEN_WIDTH / 2 + ((int)i - 1) * 48;
		DecalFont_DrawLine(letter, x, 112, FONT_BIG, JUSTIFY_CENTER | (i == rogueInitialCursor ? ORANGE : WHITE));
	}
	RogueGame_DrawLine("LEFT / RIGHT TO SELECT", 144, FONT_SMALL, WHITE);
	RogueGame_DrawLine("UP / DOWN TO CHANGE LETTER", 159, FONT_SMALL, WHITE);
	RogueGame_DrawLine(rogueScoreSaveFailed ? "SAVE FAILED   CONFIRM TO RETRY" : "CONFIRM TO SAVE   TRIANGLE TO SKIP",
	                   183, FONT_SMALL, rogueScoreSaveFailed ? ORANGE : WHITE);
}

char *RogueGame_MenuRowLabel(const struct MenuRow *row)
{
	if (row == &rogueTitleRows[rogueTitleRowIndex])
	{
		return "CTR RUN";
	}
	if (row == &roguePauseRows[ROGUE_PAUSE_STATUS])
	{
		return "STATUS";
	}
	if (row == &roguePauseRows[ROGUE_PAUSE_SAVE])
	{
		return rogueSaveFailed ? "SAVE FAILED - RETRY" : "SAVE AND QUIT";
	}
	return NULL;
}

bool RogueGame_IsCharacterSelect(void)
{
	return rogueTitlePage == ROGUE_TITLE_RACERS;
}

int RogueGame_InitialCharacter(void)
{
	return rogueRun.phase == ROGUE_REWARD ? rogueRun.character : CRASH_BANDICOOT;
}

static void RogueGame_ReturnedShopMenu(struct RectMenu *menu)
{
	RogueGame_DrawResults();
	if (rogueRun.phase != ROGUE_REWARD || GAME_LOADING_STAGE != LOAD_IDLE)
	{
		RECTMENU_Hide(menu);
	}
}

static struct RectMenu rogueReturnedShop = {
    .stringIndexTitle = RECTMENU_STRING_NONE,
    .state = DISABLE_INPUT_ALLOW_FUNCPTRS | INVISIBLE,
    .funcPtr = RogueGame_ReturnedShopMenu,
};

static void RogueGame_OpenShopCharacterSelect(void)
{
	rogueSelectedEngine = rogueRun.engine;
	rogueTitlePage = ROGUE_TITLE_RACERS;
	GAME_TRACKER->numPlyrNextGame = 1;
	if (GAME_TRACKER->levelID == MAIN_MENU_LEVEL)
	{
		MM_JumpTo_Characters();
		return;
	}
	GhostTape_Destroy();
	GAME_MAIN_MENU_STATE = MAIN_MENU_CHARACTERS;
	GAME_ADD_CONFIG_0 |= MAIN_MENU;
	GAME_REMOVE_CONFIG_0 |= ARCADE_MODE;
	MainRaceTrack_RequestLoad(MAIN_MENU_LEVEL);
}

void RogueGame_CharacterSelectEngine(unsigned pressed)
{
	static char *const names[ROGUE_ENGINE_COUNT] = {"STOCK", "SPEED", "BALANCED", "TURNING"};
	if ((pressed & (BTN_L1 | BTN_R1)) != 0)
	{
		unsigned step = pressed & BTN_R1 ? 1 : ROGUE_ENGINE_COUNT - 1;
		rogueSelectedEngine = (rogueSelectedEngine + step) % ROGUE_ENGINE_COUNT;
		OtherFX_Play(0, 1);
	}
	RECT panel = {8, 24, 112, 54};
	int center = panel.x + panel.w / 2;
	DecalFont_DrawLine("ENGINE", center, 33, FONT_SMALL, JUSTIFY_CENTER | WHITE);
	DecalFont_DrawLine(names[rogueSelectedEngine], center, 47, FONT_SMALL, JUSTIFY_CENTER | ORANGE);
	DecalFont_DrawLine("L1 / R1", center, 62, FONT_SMALL, JUSTIFY_CENTER | WHITE);
	RECTMENU_DrawInnerRect(&panel, 4, GAME_TRACKER->pushBuffer_UI.ptrOT);
}

void RogueGame_FinishCharacterSelect(bool confirmed, int character)
{
	if (rogueRun.phase == ROGUE_REWARD)
	{
		if (confirmed && RogueRun_BuyUpgrade(&rogueRun, rogueRewardChoice))
		{
			rogueRun.character = character;
			rogueRun.engine = rogueSelectedEngine;
		}
		GAME_CHARACTER_IDS[0] = rogueRun.character;
		rogueTitlePage = ROGUE_TITLE_CLOSED;
		GAME_DESIRED_MENU = &rogueReturnedShop;
		return;
	}
	if (confirmed)
	{
		rogueTitlePage = ROGUE_TITLE_CLOSED;
		RogueGame_Start((uint32_t)SDL_GetPerformanceCounter(), character, rogueSelectedEngine, true, 1);
	}
	else
	{
		memcpy(GAME_CHARACTER_IDS, rogueOriginalCharacters, sizeof(rogueOriginalCharacters));
		GAME_TRACKER->numPlyrNextGame = rogueOriginalPlayerCount;
		rogueTitlePage = ROGUE_TITLE_RUNS;
	}
}

bool RogueGame_TitleMenu(struct RectMenu *menu, const struct MenuRow *stockRows, unsigned count)
{
	if (RogueGame_IsCharacterSelect())
	{
		return true;
	}
	if (menu->funcState == RECTMENU_FUNC_STATE_INPUT)
	{
		if (menu->rowSelected != (int)rogueTitleRowIndex)
		{
			return false;
		}
		rogueHasSave = RogueGame_LoadSave(&rogueSavedRun);
		rogueTitleChoice = rogueHasSave ? 1u : 0u;
		rogueTitlePage = ROGUE_TITLE_RUNS;
		menu->state |= INVISIBLE | ONLY_DRAW_TITLE;
		return true;
	}

	memcpy(rogueTitleRows, stockRows, sizeof(*rogueTitleRows) * count);
	rogueTitleRowIndex = count;
	rogueTitleRows[count - 1].rowOnPressDown = count;
	rogueTitleRows[count] = (struct MenuRow){0, count - 1, count, count, count};
	rogueTitleRows[count + 1] = (struct MenuRow){RECTMENU_STRING_NONE};
	menu->rows = rogueTitleRows;
	if (rogueTitlePage == ROGUE_TITLE_CLOSED)
	{
		return false;
	}

	u32 pressed = GAMEPADS->gamepad[0].buttonsTapped;
	if ((pressed & (BTN_TRIANGLE | BTN_SQUARE_one)) != 0)
	{
		OtherFX_Play(2, 1);
		if (rogueTitlePage == ROGUE_TITLE_SCORES)
		{
			rogueTitlePage = ROGUE_TITLE_RUNS;
		}
		else
		{
			rogueTitlePage = ROGUE_TITLE_CLOSED;
			menu->state &= ~(INVISIBLE | ONLY_DRAW_TITLE);
			RECTMENU_ClearInput();
			return true;
		}
		pressed = 0;
	}

	if (rogueTitlePage == ROGUE_TITLE_RUNS)
	{
		if ((pressed & (BTN_UP | BTN_DOWN)) != 0)
		{
			unsigned step = pressed & BTN_UP ? 2 : 1;
			do
			{
				rogueTitleChoice = (rogueTitleChoice + step) % 3;
			} while (!rogueHasSave && rogueTitleChoice == 1);
			OtherFX_Play(0, 1);
		}
		if ((pressed & (BTN_CROSS_one | BTN_CIRCLE)) != 0)
		{
			OtherFX_Play(1, 1);
			if (rogueTitleChoice == 1)
			{
				rogueRun = rogueSavedRun;
				roguePersistentRun = true;
				rogueSaveFailed = false;
				RogueGame_CaptureRaceSettings();
				rogueTitlePage = ROGUE_TITLE_CLOSED;
				menu->state &= ~INVISIBLE;
				RECTMENU_Hide(menu);
				RogueGame_LoadRace(false);
				return true;
			}
			if (rogueTitleChoice == 2)
			{
				rogueScoresReadable = RogueGame_LoadScores();
				rogueTitlePage = ROGUE_TITLE_SCORES;
			}
			else
			{
				RogueGame_CaptureRaceSettings();
				GAME_TRACKER->numPlyrNextGame = 1;
				rogueSelectedEngine = ROGUE_ENGINE_STOCK;
				rogueTitlePage = ROGUE_TITLE_RACERS;
				return true;
			}
		}
		else
		{
			RogueGame_DrawLine("CTR RUN", 35, FONT_BIG, ORANGE);
			RogueGame_DrawLine("NEW RUN", 69, FONT_SMALL, rogueTitleChoice == 0 ? ORANGE : WHITE);
			RogueGame_DrawLine(rogueHasSave ? "RESUME RUN" : "NO SAVED RUN", 89, FONT_SMALL, rogueTitleChoice == 1 ? ORANGE : WHITE);
			RogueGame_DrawLine("HIGH SCORES", 109, FONT_SMALL, rogueTitleChoice == 2 ? ORANGE : WHITE);
			if (rogueHasSave)
			{
				char saved[72];
				int name = GAME_CHARACTER_METADATA[rogueSavedRun.character].name_LNG_long;
				snprintf(saved, sizeof(saved), "%s   %lu WINS", GAME_LANGUAGE_STRINGS[name],
				         (unsigned long)rogueSavedRun.wins);
				RogueGame_DrawLine(saved, 132, FONT_SMALL, WHITE);
				RogueGame_DrawLine("STARTING A NEW RUN REPLACES THE SAVE", 151, FONT_SMALL, WHITE);
			}
			RogueGame_DrawLine("CONFIRM TO SELECT   TRIANGLE / SQUARE TO BACK", 185, FONT_SMALL, WHITE);
		}
	}
	else if (rogueTitlePage == ROGUE_TITLE_SCORES)
	{
		RogueGame_DrawScoreBoard(ROGUE_SCORE_COUNT, "TRIANGLE / SQUARE TO BACK");
	}
	RECT panel = {34, 17, SCREEN_WIDTH - 68, SCREEN_HEIGHT - 30};
	RECTMENU_DrawInnerRect(&panel, 4, GAME_TRACKER->pushBuffer_UI.ptrOT);
	return true;
}

static void RogueGame_DrawTerminal(u32 pressed)
{
	unsigned pages = 1 + RogueGame_UpgradePageCount();
	rogueResultsPage = RogueGame_SwitchPage(rogueResultsPage, pages, pressed);
	char value[40];
	RogueGame_DrawLine("RUN OVER", 19, FONT_BIG, ORANGE);
	snprintf(value, sizeof(value), "%u / %u", rogueResultsPage + 1, pages);
	DecalFont_DrawLine(value, SCREEN_WIDTH - 38, 24, FONT_SMALL, JUSTIFY_RIGHT | WHITE);
	if (rogueResultsPage == 0)
	{
		int name = GAME_CHARACTER_METADATA[rogueRun.character].name_LNG_long;
		RogueGame_DrawStatusEffect("RACER", GAME_LANGUAGE_STRINGS[name], 50, WHITE);
		snprintf(value, sizeof(value), "%llu", (unsigned long long)rogueRun.wins + rogueRun.protectedLosses + 1);
		RogueGame_DrawStatusEffect("RACES RACED", value, 64, ORANGE);
		snprintf(value, sizeof(value), "%lu", (unsigned long)rogueRun.wins);
		RogueGame_DrawStatusEffect("RACES WON", value, 78, ORANGE);
		name = GAME_LEVEL_METADATA[rogueRun.currentTrack].name_LNG;
		RogueGame_DrawStatusEffect("LAST TRACK", GAME_LANGUAGE_STRINGS[name], 92, WHITE);
		snprintf(value, sizeof(value), "%u OF %u", rogueLastPlacement,
		         RogueRun_HasEvent(&rogueRun, ROGUE_EVENT_PENGUIN_YAY) ? 2u : ROGUE_OPPONENT_COUNT + 1u);
		RogueGame_DrawStatusEffect("FINAL PLACEMENT", value, 106, WHITE);
		uint64_t seconds = rogueRun.raceTimeMs / 1000;
		snprintf(value, sizeof(value), "%llu:%02u", (unsigned long long)(seconds / 60), (unsigned)(seconds % 60));
		RogueGame_DrawStatusEffect("RECORDED RACE TIME", value, 120, WHITE);
		snprintf(value, sizeof(value), "%lu / %lu", (unsigned long)rogueRun.itemHits, (unsigned long)rogueRun.rescues);
		RogueGame_DrawStatusEffect("ITEM HITS / RESCUES", value, 134, WHITE);
		snprintf(value, sizeof(value), "%lu", (unsigned long)rogueRun.seed);
		RogueGame_DrawStatusEffect("SEED", value, 148, WHITE);
		char *event = RogueGame_RaceEventName();
		if (event != NULL)
		{
			RogueGame_DrawStatusEffect("RACE EVENT", event, 162, ORANGE);
		}
		RogueGame_StatusNumber("WUMPA BANK", rogueRun.wumpaBank, "", 176);
	}
	else
	{
		RogueGame_DrawLine("UPGRADES EARNED", 44, FONT_SMALL, ORANGE);
		RogueGame_DrawUpgradePage(rogueResultsPage - 1);
	}
	RogueGame_DrawLine("LEFT / RIGHT FOR PAGES", 185, FONT_SMALL, WHITE);
	RogueGame_DrawLine("CONFIRM FOR NEW RUN   TRIANGLE / SQUARE FOR TITLE", 195, FONT_SMALL, WHITE);
	RECT panel = {24, 10, SCREEN_WIDTH - 48, SCREEN_HEIGHT - 14};
	RECTMENU_DrawInnerRect(&panel, 4, GAME_TRACKER->pushBuffer_UI.ptrOT);
	if ((pressed & (BTN_TRIANGLE | BTN_SQUARE_one)) != 0)
	{
		RogueGame_Exit();
	}
	else if ((pressed & (BTN_CROSS_one | BTN_CIRCLE)) != 0)
	{
		RogueGame_Start(rogueRun.seed + 1, rogueRun.character, rogueRun.engine, roguePersistentRun, rogueStartRace);
	}
}

void RogueGame_DrawResults(void)
{
	if (GAME_LOADING_STAGE != LOAD_IDLE || RogueGame_IsCharacterSelect() || (GAME_TRACKER->gameMode1 & PAUSE_ALL) != 0)
	{
		return;
	}
	u32 pressed = GAMEPADS->gamepad[0].buttonsTapped;
	if (rogueRun.phase == ROGUE_DEFEAT)
	{
		if (rogueScorePage == ROGUE_SCORE_ENTRY)
		{
			RogueGame_DrawInitials(pressed);
		}
		else if (rogueScorePage == ROGUE_SCORE_BOARD)
		{
			if (pressed & (BTN_CROSS_one | BTN_CIRCLE | BTN_TRIANGLE | BTN_SQUARE_one))
			{
				rogueScorePage = ROGUE_SCORE_NONE;
			}
			else
			{
				RogueGame_DrawScoreBoard(rogueScoreHighlight, "CONFIRM TO RETURN");
			}
		}
		else
		{
			RogueGame_DrawTerminal(pressed);
			return;
		}
		RECT panel = {34, 17, SCREEN_WIDTH - 68, SCREEN_HEIGHT - 30};
		RECTMENU_DrawInnerRect(&panel, 4, GAME_TRACKER->pushBuffer_UI.ptrOT);
		return;
	}
	if (rogueRun.phase == ROGUE_REWARD)
	{
		if ((pressed & BTN_SELECT) != 0)
		{
			// Save the next grid without changing the shop if writing fails.
			struct RogueRun checkpoint = rogueRun;
			rogueSaveFailed = !(RogueRun_LeaveShop(&checkpoint) && RogueRun_BeginRace(&checkpoint) &&
			                    RogueGame_Save(&checkpoint));
			if (!rogueSaveFailed)
			{
				RogueGame_Exit();
				return;
			}
			pressed = 0;
		}
		unsigned rerollRow = rogueRun.rewardCount;
		unsigned nextRaceRow = rerollRow + !rogueRun.lastRaceProtected;
		unsigned rows = nextRaceRow + 1;
		if ((pressed & BTN_UP) != 0)
		{
			rogueRewardChoice = (rogueRewardChoice + rows - 1) % rows;
		}
		if ((pressed & BTN_DOWN) != 0)
		{
			rogueRewardChoice = (rogueRewardChoice + 1) % rows;
		}
		if ((pressed & (BTN_CROSS_one | BTN_CIRCLE)) != 0)
		{
			if (rogueRewardChoice == nextRaceRow && RogueRun_LeaveShop(&rogueRun))
			{
				RogueGame_NextRace();
				return;
			}
			if (rogueRewardChoice == rerollRow)
			{
				if (RogueRun_RerollShop(&rogueRun))
				{
					rogueRewardChoice = 0;
					OtherFX_Play(1, 1);
				}
			}
			else
			{
				if (rogueRewardChoice < rogueRun.rewardCount && rogueRun.rewards[rogueRewardChoice] == ROGUE_UPGRADE_CHANGE_CHARACTER)
				{
					if (rogueRun.wumpaBank >= RogueRun_UpgradePrice(ROGUE_UPGRADE_CHANGE_CHARACTER))
					{
						RogueGame_OpenShopCharacterSelect();
						return;
					}
				}
				else
				{
					RogueRun_BuyUpgrade(&rogueRun, rogueRewardChoice);
				}
			}
		}
		rerollRow = rogueRun.rewardCount;
		nextRaceRow = rerollRow + !rogueRun.lastRaceProtected;
		RECT panel = {24, 15, SCREEN_WIDTH - 48, 191};
		int left = panel.x + 16;
		int right = panel.x + panel.w - 16;
		RogueGame_DrawLine(rogueRun.lastRaceProtected ? "EXTRA LIFE USED" : "WUMPA SHOP", 25, FONT_BIG, ORANGE);
		char label[64];
		unsigned eventBonus = rogueRun.lastRaceProtected ? 0 : RogueRun_EventWumpaBonus(&rogueRun);
		if (eventBonus > 0)
		{
			snprintf(label, sizeof(label), "BANK %lu  EVENT +%u", (unsigned long)rogueRun.wumpaBank, eventBonus);
		}
		else
		{
			snprintf(label, sizeof(label), "BANK %lu WUMPA", (unsigned long)rogueRun.wumpaBank);
		}
		RogueGame_DrawLine(label, 49, FONT_SMALL, WHITE);
		snprintf(label, sizeof(label), "FINISH +%u  WIN +%u  BOUNTY +%u", rogueRun.finishWumpa,
		         rogueRun.lastRaceProtected ? 0 : RogueRun_RaceWinWumpaBonus(&rogueRun),
		         RogueRun_BountyWumpaBonus(&rogueRun));
		RogueGame_DrawLine(label, 63, FONT_SMALL, WHITE);
		for (unsigned i = 0; i < rogueRun.rewardCount; i++)
		{
			enum RogueUpgradeId id = rogueRun.rewards[i];
			int y = 82 + 14 * i;
			int color = i == rogueRewardChoice ? ORANGE : WHITE;
			DecalFont_DrawLine(RogueUpgrades[id].name, left, y, FONT_SMALL, color);
			snprintf(label, sizeof(label), "%u WUMPA", RogueRun_OfferPrice(&rogueRun, id));
			DecalFont_DrawLine(label, right, y, FONT_SMALL, JUSTIFY_RIGHT | color);
		}
		uint64_t rerollPrice = RogueRun_RerollPrice(&rogueRun);
		if (!rogueRun.lastRaceProtected)
		{
			int color = rogueRewardChoice == rerollRow ? ORANGE : WHITE;
			int y = 82 + 14 * rerollRow;
			DecalFont_DrawLine("REROLL SHOP", left, y, FONT_SMALL, color);
			snprintf(label, sizeof(label), "%llu WUMPA", (unsigned long long)rerollPrice);
			DecalFont_DrawLine(label, right, y, FONT_SMALL, JUSTIFY_RIGHT | color);
		}
		DecalFont_DrawLine("NEXT RACE", left, 82 + 14 * nextRaceRow, FONT_SMALL,
		                   rogueRewardChoice == nextRaceRow ? ORANGE : WHITE);
		char *prompt = "CONFIRM TO RACE";
		if (rogueRewardChoice < rogueRun.rewardCount)
		{
			enum RogueUpgradeId id = rogueRun.rewards[rogueRewardChoice];
			if (RogueUpgrades[id].description != NULL)
			{
				DecalFont_DrawMultiLine(RogueUpgrades[id].description, SCREEN_WIDTH / 2, 151, right - left,
				                        FONT_SMALL, JUSTIFY_CENTER | WHITE);
			}
			prompt = rogueRun.wumpaBank >= RogueRun_OfferPrice(&rogueRun, id) ? "CONFIRM TO BUY" : "NOT ENOUGH WUMPA";
		}
		else if (!rogueRun.lastRaceProtected && rogueRewardChoice == rerollRow)
		{
			prompt = rogueRun.wumpaBank >= rerollPrice ? "CONFIRM TO REROLL" : "NOT ENOUGH WUMPA";
		}
		RogueGame_DrawLine(prompt, 181, FONT_SMALL, WHITE);
		RogueGame_DrawLine(rogueSaveFailed ? "SAVE FAILED   SELECT TO RETRY" : "SELECT TO SAVE AND QUIT",
		                   193, FONT_SMALL, rogueSaveFailed ? ORANGE : WHITE);
		RECTMENU_DrawInnerRect(&panel, 4, GAME_TRACKER->pushBuffer_UI.ptrOT);
	}
}
