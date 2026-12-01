#ifndef ROGUE_GAME_H
#define ROGUE_GAME_H

#include <rogue_run.h>

struct Driver;
struct RectMenu;
struct MenuRow;
struct Instance;
struct InstDef;
struct Thread;
struct ScratchpadStruct;

void RogueGame_QueueLaunch(uint32_t seed, int character);
bool RogueGame_TryLaunch(void);
bool RogueGame_IsActive(void);

void RogueGame_RecordResult(bool won);
void RogueGame_ApplyStart(struct Driver *driver);
void RogueGame_ApplyDriverStats(struct Driver *driver);
int RogueGame_EngineClass(const struct Driver *driver, int stockEngine);
void RogueGame_ApplyTrackCrates(struct InstDef *definitions, int count);
bool RogueGame_IsNitroVision(void);
bool RogueGame_HasTrackNitros(void);
bool RogueGame_IsMaskUp(void);
void RogueGame_QueueBotCrateItem(const struct Driver *bot);
bool RogueGame_BotMaskProtects(const struct Driver *bot);
void RogueGame_TriggerNitroCrate(struct Instance *crate, const struct Thread *collider);
void RogueGame_ClaimGoldenCrate(struct Instance *crate, const struct Driver *driver);
void RogueGame_UpdateRaceEvent(void);
bool RB_TNT_AttachForDelivery(struct Driver *driver);
bool RogueGame_HasUnlimitedBoost(void);
void RogueGame_SustainBoost(struct Driver *driver);
void RogueGame_DrawReserveMeter(const struct Driver *driver, int x, int y);
bool RogueGame_OnRescue(struct Driver *driver);
bool RogueGame_KeepWumpaOnSpin(const struct Driver *driver);
int RogueGame_FruitPickup(const struct Driver *driver);
int RogueGame_QueueCrateFruit(const struct Driver *driver, int fruit);
int RogueGame_LaunchReserves(const struct Driver *driver, int reserves);
bool RogueGame_BlockItemHit(const struct Driver *driver);
void RogueGame_OnDamage(const struct Driver *driver);
void RogueGame_UpdateMidraceRewards(struct Driver *driver);
void RogueGame_AdjustBoost(const struct Driver *driver, unsigned type, int *reserves, int *fireLevel, int sacredFireLevel);
int RogueGame_AdjustBotDifficulty(int difficulty, int maxDifficulty);
bool RogueGame_LoadOpponents(void);
unsigned RogueGame_OpponentCount(void);
bool RogueGame_IsPenguinDuel(void);
bool RogueGame_IsMirroredTrack(void);
bool RogueGame_HasAdvancedBots(void);
// Starts a launched run at this race number, for testing scaling. Such runs record no high score.
void RogueGame_SetLaunchRace(unsigned race);
// Forces a race event by name (case-insensitive, '-' or '_' for spaces) in every race this session.
bool RogueGame_ForceEvent(const char *name);
// Records which packets in a frame's primitive buffer are track geometry; Lights Out draws them without textures.
void RogueGame_MarkTrackPrims(const void *buffer, const void *start, const void *end, const void *ot);
// Brightness 0..256 for track packets linked under this ordering-table entry; Lights Out fades distant track to black.
int RogueGame_LightsOutFog(const void *otEntry);
bool RogueGame_IsUntexturedTrackPacket(const void *packet);
// Lights Out also blacks out the sky and tints the bare track one colour per race.
bool RogueGame_IsLightsOut(void);
void RogueGame_LightsOutTint(u8 rgb[3]);
bool RogueGame_IsTurboPadClut(u16 clut);
unsigned RogueGame_BotHeadStartMs(void);
// CTR Challenge races show the track's C, T and R letters and need all three for a win.
bool RogueGame_IsCtrChallenge(void);
// The player's power slides give boosts only after buying the upgrade; CPUs always get them.
bool RogueGame_CanDriftBoost(const struct Driver *driver);
// Rolls whether the CPU starting in spawnSlot launches with a boost.
bool RogueGame_BotStartBoost(unsigned spawnSlot);
// Out of 100: how often a late-run CPU attack becomes a warp orb, clock or mask.
unsigned RogueGame_BotSpecialItemPercent(void);
bool RogueGame_CanTakeShortcuts(void);
char *RogueGame_RaceEventName(void);
int RogueGame_KartPaintSlot(const struct Instance *inst);
bool RogueGame_IsRivalDriver(unsigned id);
void RogueGame_AwardItemHit(struct Driver *attacker, const struct Driver *victim);
void RogueGame_AwardItemBox(struct Driver *driver);
bool RogueGame_ProtectWallBoost(struct Driver *driver);
int RogueGame_ItemSizePercent(const struct Instance *inst);
int RogueGame_ItemContactRadiusSquared(const struct Instance *inst, int radiusSquared);
void RogueGame_AdjustItemBlast(const struct Instance *inst, struct ScratchpadStruct *collision);
void RogueGame_DrawResults(void);
struct RectMenu *RogueGame_PauseMenu(void);
bool RogueGame_TitleMenu(struct RectMenu *menu, const struct MenuRow *stockRows, unsigned count);
bool RogueGame_IsCharacterSelect(void);
int RogueGame_InitialCharacter(void);
void RogueGame_CharacterSelectEngine(unsigned pressed);
void RogueGame_FinishCharacterSelect(bool confirmed, int character);
char *RogueGame_MenuRowLabel(const struct MenuRow *row);

#endif
