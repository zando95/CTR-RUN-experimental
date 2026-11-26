# CTR Run

CTR Run is an endless solo mode on the main menu. Choose **New Run** to open the Arcade character selector with its rotating 3D previews. All 15 retail playable racers are available in CTR Run. Every race is one lap and starts the player in the last grid slot. Each win opens the Wumpa Shop before the next course. All 18 standard tracks appear once per cycle, and the first track of a new cycle differs from the last track of the previous one. A finish outside first place ends the run unless you have an Extra Life.

The results screen shows races entered and won, racer, final track and placement, recorded race time, item hits, rescues, seed, and every upgrade and stack earned. Use Left and Right to page through the results.

## Build and launch

Build for Win32 using the existing MSVC build process or the `windows-msvc-x86` CMake presets. Put your own NTSC-U image at `assets/ctr-u.bin` relative to the executable and launch without arguments to use the main menu. On DualSense, use the D-pad to choose and Cross to confirm. Triangle or Square goes back. Options pauses during a race.

- **Status** shows the Wumpa bank, featured rivals, difficulty, owned upgrades and combined effects.
- In character select, use **L1/R1** on DualSense or **Left Shift/Right Shift** on keyboard to cycle **Stock**, **Speed**, **Balanced**, and **Turning**. Stock uses the racer’s original engine. Other selections change CTR Run’s handling, acceleration and speed profile without changing the racer. The checkpoint preserves the choice.
- The reserve meter next to the powerslide meter shows stored boost time. The bar fills at five seconds and the number continues to show larger reserves. Incredibly Gassy shows **RES MAX**.
- **CTR Run → High Scores** shows up to ten local records, ranked by wins and then by fastest total time across wins. Runs need at least one win to qualify. A qualifying finish prompts for three initials. Use Left and Right to select a letter, Up and Down to change it, Cross to save, or Triangle to skip. Scores live in `ctr-run-scores.dat` beside the executable.
- **Save and Quit** in the pause menu checkpoints the current race. Press **Select** in the Wumpa Shop or on the **Extra Life Used** screen to keep your bank and purchases, checkpoint the next race, and return to the main menu. Select is **Create** on DualSense and **Space** on keyboard. **CTR Run → Resume Run** starts the saved race from its grid.
- The game checkpoints a menu-started run at each race start. The checkpoint records the racer, current track and event, remaining tracks in the cycle, seed, RNG, wins, recorded stats, upgrade ranks and unspent Wumpa. Resume restarts the race from the grid with the same event. Earlier saves keep their upgrades and start with an empty Wumpa bank.
- There is one checkpoint at `ctr-run.dat` beside the executable. Confirming a racer for a new run replaces it. A loss that ends the run clears it. Adventure memory cards are separate. Saves from the four-race build carry over the current track, wins and upgrades. A save at the old finale advances to another course. Time, hits and rescues are tracked from the new build onward.
- For reproducible testing, use `--ctr-run=12345` with optional `--rogue-character=0` through `14`. This shortcut leaves an existing checkpoint alone unless you manually choose Save and Quit.

## Rewards and difficulty

Choose **Reroll Shop** to refresh the offers for 5 Wumpa. Further rerolls in that shop cost 10, 15, 20 Wumpa and so on. The next shop starts at 5 again.

The shop banks the Wumpa held at the finish plus a win bonus of five Wumpa for races 1–10 and 10 Wumpa starting with race 11. Rival Bounty adds another four at the finish. Wumpa crates give up to three fruit in a race. Unspent Wumpa carry across races within the run. Default prices are 10 for Common, 20 for Uncommon, 35 for Rare, and 50 for Legendary. The table lists rewards with individual prices. Each shop offers three different upgrades drawn with relative weights of 8, 4, 2 and 1. Buy any affordable offers, then choose **Next Race**. Repeatable upgrades can return in a later shop.

| Reward | Rarity | Effect |
| --- | --- | --- |
| Extended Reserves | Common | Adds five percentage points per pick to boost reserves. |
| Start with 3 Extra Wumpa | Common | Begin each race with three extra fruit. |
| Start with a Turbo | Common | Begin each race with a Turbo. |
| Pad Specialist | Common | Adds 15 percentage points per pick to pad reserves. |
| Drift Bank | Common | Adds 10 percentage points per pick to drift and landing reserves. |
| Launch Bank | Common | Adds 15% per pick to starting-line boost reserves. |
| Start with 5 Extra Wumpa | Uncommon | Begin each race with five extra fruit. |
| Rival Bounty | Common | Adds 15% boost reserves and four Wumpa per finish, raises CPU difficulty, and advances the rival tier. |
| Technique Boost | Uncommon | Strengthens drift and landing fire up to Sacred Fire. |
| Wumpa Bounty | Uncommon | Awards two fruit per credited item hit. |
| Bounty Boost | Uncommon | Adds 120 boost-reserve units per credited item hit per pick. |
| Big Haul | Uncommon | Each loose fruit pickup awards one extra Wumpa. |
| Comeback Turbo | Uncommon | Receive a Turbo if you reach halfway in the bottom half with an empty item slot. |
| Tight Pockets | Uncommon | Keep Wumpa when spun out. |
| Quick Pickup | Uncommon | Adds 10% to the kart's engine acceleration stat. |
| Sharp Steering | Uncommon | Adds 10% to the forward turn rate. |
| High Gear | Rare | Increases the base top speed and boost speed caps by 5%. |
| Extra Life | Rare | Costs 30 Wumpa. Carry one at a time. A loss spends it and unlocks the next course without opening a shop. |
| Change Character | Rare | Costs 30 Wumpa. Choose a racer and engine in the Arcade selector, then return to the same shop. Confirm to pay, or back out for free. Can appear again. |
| A Little Bit Extra | Uncommon | Costs 25 Wumpa. Every item box your kart breaks gives one fruit, up to the usual ten carried. Works with a full item slot and during Mask Up. |
| Reserve Insurance | Legendary | Costs 100 Wumpa. Once each race, the first wall hit that would clear your reserves preserves your fire level and one quarter of your reserves. A continuous scrape counts as one hit. |
| Lose No Wumpa on Falls | Rare | Keep all Wumpa when rescued. |
| Oversized Items | Rare | Adds 50% to bomb and trap size and hit range. |
| Clean Lap | Rare | Gain reserves at halfway if you have avoided hits and falls. |
| Recovery Turbo | Rare | The first rescue in each race fills an empty item slot with a Turbo. |
| Spare Shield | Legendary | Blocks the first attributed spin or blast from another racer. |
| Juiced Start | Legendary | Start every race with ten Wumpa. |

The opening grid draws from the base roster and N. Tropy. A featured rival appears in one third of level 2 grids, two thirds of level 3 grids, and every level 4 grid. At level 4, Oxide takes that spot 1 time in 32. When selecting a racer, the grid excludes that racer. The regular rival pool contains Ripper Roo, Papu Papu, Komodo Joe, Pinstripe, Fake Crash and Penta Penguin. The first four use their Adventure AI difficulty parameters and weapons. Oxide uses his final Adventure profile, early launch and opening boost. Fake Crash has missiles and Nitro. Penta has juiced Turbos.

The regular CPU field starts at the stock Medium blend and moves one twentieth of the way from Easy to Hard after each win. It reaches Hard after 14 wins, or 11 with Rival Bounty. Featured rivals retain their Adventure AI profiles.

Starting with race 11, opponents can take faster routes where the track has a suitable bot navigation link. A race survived with an Extra Life counts toward the ten completed races, including after saving and resuming.

After ten wins, regular opponents check distance, heading and race order before using bombs, missiles or traps. Eligible grids roll independently for Penta Penguin at 35% and Oxide at 15%, so both can appear together at about 5.25%. Each rival keeps a separate weapon script and AI profile.

## Random race events

Each race rolls one event from a separate deterministic stream. The race intro, Status page and Run Over screen show the event name.

| Event | Chance | Effect | First-race test seed |
| --- | --- | --- | --- |
| Mirror Match | 1% | All seven opponents use your selected racer. | `170` |
| Penguin Yay One | 1% | Race Penta Penguin one-on-one. He starts at maximum difficulty, holds a faster pace and uses juiced Turbos. | `208` |
| Disco Night | 5% | Painted body panels change color at three times the former rate with brighter, pulsing hues. | `31` |
| Mirrored Track | 0.5% | Uses High Octane's Mirror Mode projection and input handling on the selected retail course, with a matching minimap. | `20` |
| Incredibly Gassy | 5% | Any course can give the player and CPU unlimited Sacred Fire boost while driving. | `19` |
| Golden Crates | 5% | Up to three Wumpa crates turn gold. Each distinct golden crate the player breaks adds 5 Wumpa if they win. | `39` |
| Nitro Vision | 2% | All item and Wumpa crates become explosive Nitro hazards. The win bonus is 10 Wumpa. | `37` |
| TNT Delivery | 3% | Every eight seconds, racers get a TNT crate. The player can remove it with three hops before it explodes. | `141` |
| Double Trouble | 2% from race 11 | Penta Penguin and Nitros Oxide both appear in a full field with their rival abilities. Winning pays 10 extra Wumpa. | |
| Mask Up | 1% | Driving into an item crate activates or refreshes a mask and rolls an item. Players reroll the held slot, and CPU racers roll and use an item. | `33` |
| Standard race | 76.5% through race 10, then 74.5% | Uses the usual grid and kart colors. | |

Mirror Mode uses the standard course load and reflects the projected world during rendering. The port follows High Octane's [frame render path](https://github.com/Rinnegatamante/Crash-Team-Racing-High-Octane/blob/vita/game/MAIN/MainFrame_RenderFrame.c), [GTE projection](https://github.com/Rinnegatamante/Crash-Team-Racing-High-Octane/blob/vita/platform/native_gte_core.c), and [gamepad mapping](https://github.com/Rinnegatamante/Crash-Team-Racing-High-Octane/blob/vita/game/GAMEPAD.c).

## Source audit and integration

| Area | Verified source and call flow |
| --- | --- |
| Title and other modes | `MM_MenuProc_Main` in `game/230/MM_MenuFlow.c` dispatches title rows. Its native hook adds the CTR Run row and delegates to `RogueGame_TitleMenu`. `RECTMENU_GetWidth` and `RECTMENU_DrawSelf` render the custom title and pause labels. |
| Character selection | New Run follows `MM_EXIT_ROUTE_CHARACTER_SELECT` through `MM_Title_MenuUpdate`. `MM_Characters_RestoreIDs`, `MM_Characters_MenuProc` and `MM_Characters_DrawWindows` handle the roster, inputs and 3D turnaround. The selector uses a copy of the full one-player roster for CTR Run, and `RogueGame_FinishCharacterSelect` starts the run or returns to its submenu. |
| Adventure initialization | `MM_MenuProc_Main` sets Adventure and opens its new/load menu. `GAMEPROG_NewProfile_InsideAdv` initializes its profile. Garage selection uses `CS_Garage`. `SelectProfile_Finalize` and `QueueLoadTrack_MenuProc` choose and load the Adventure hub. |
| Adventure hub and portals | `MainInit_FinalizeInit` initializes the level. `AH_WarpPad_LInB` configures portals and `AH_WarpPad_ThTick` handles their proximity and load requests. `AH_Door_ThTick` and `LOAD_Hub_Main` manage inter-hub transitions. |
| Loading and roster | `RogueRun_BeginRace` draws from the remaining tracks with the run RNG. `RogueGame_LoadRace` requests a solo arcade load through `MainRaceTrack_RequestLoad`. `MainRaceTrack_StartLoad`, `LOAD_LevelFile` and `LOAD_TenStages` complete the transition. `LOAD_DriverMPK` uses the retail 1P packs and standalone guest kart models in native buffers. |
| Race initialization and results | `MainInit_Drivers` initializes the drivers and AI. `MainGameStart_Initialize` calls `VehBirth_TeleportAll`. `PlayLevel_UpdateLapStats` calls `MainGameEnd_Initialize`, which records the CTR Run result once. `RenderAllHUD` dispatches to `RogueGame_DrawResults` before the stock reward handler. |
| Next race and Adventure return | `RogueGame_NextRace` loads the next course after a reward choice. In Adventure, `AA_EndEvent_DrawMenu`, `UI_RaceEnd_MenuProc` and `MainFreeze_MenuPtrDefault` handle returning through `prevLEV`. `AH_WarpPad_GetSpawnPosRot` resolves the return portal. |
| Bosses | `AH_Garage_LInB` and `AH_Garage_ThTick` check Adventure trophies and configure its boss race. In CTR Run, `BOTS_Adv_AdjustDifficulty` prepares featured rival pace parameters, and `PickupBots_UpdateBoss` runs the weapon scripts with phases mapped to progress on the current track. |
| Vehicle and item perks | `VehBirth_TeleportSelf` applies starting items after stock reset. `VehFire_Increment` applies boost perks. `VehStuckProc_MaskGrab_Init` and `VehStuckProc_PlantEaten_Init` handle rescue penalties. `RB_Hazard_HurtDriver` credits item hits. The render queue, hazard collision, `RB_Burst` and `RB_Blowup` apply item size. |
| Status and saves | `MainFreeze_GetMenuPtr` selects CTR Run's pause menu. `RogueRun_EncodeCheckpoint` and `RogueRun_DecodeCheckpoint` handle the versioned slot. Adventure continues to use `AH_SaveObj_ThTick`, `SelectProfile_LoadAdvProfile`, `SelectProfile_SaveAdvProfile` and the native memory card bridge. |

## Integration checks

| Check | Procedure |
| --- | --- |
| Title and controller | Open **CTR Run → New Run**. Check that the selected racer rotates in 3D and that an unlockable racer can be selected. Cancel back to the CTR Run submenu, then reopen New Run and confirm that the chosen racer starts the first race. Open Arcade with a fresh profile to check the standard roster locks. |
| Progression | Finish first and leave the shop with **Next Race**. From race 11, watch the CPU on Sewer Speedway and check for late-run rivals and more targeted item use. |
| Wumpa Shop | Break a crate with room for three fruit, including once with Big Haul active. Finish first with eight fruit and confirm the shop adds 13 to the bank. Buy a Common upgrade, save and resume to check the purchase and remaining bank balance. |
| High Scores | Win at least one race, then lose to end the run. Enter and save initials on a qualifying run. Restart and open **CTR Run → High Scores** to verify the record. |
| Save and resume | Win a race, buy an upgrade in the Wumpa Shop, and press Select to save and return to the main menu. Choose Resume Run and check that the next race starts with your racer, purchase, remaining bank and win count. During a race, test Save and Quit in the pause menu to checkpoint that race. |
| Defeat and reset | Lose with an Extra Life and check that the next race is available. Lose again after spending it and verify the results and cleared run slot. |
| Starting grid and reserves | Check the player starts eighth in a full field and second in Penguin Yay One. Gain boost and check that the reserve bar grows beside the powerslide meter. With seed 19, check **RES MAX** and active boost on the CPU field. |
| Random events | Launch each test seed and check the event name and effect. With seed 20, verify the world and minimap are reflected, the HUD is readable, and left and right steer as shown. Save and resume during an event and confirm the same event returns. |
| Crate events | On seed 39, break a golden crate twice and verify only one 5-Wumpa bonus on a win. On seed 37, check both item and Wumpa crate placements for Nitro, then win and check the 10-Wumpa win bonus. On seed 141, hop off the crate from the first delivery and check for another at 16 seconds. |
| Adventure | Load a regular Adventure slot and check its character, progress and hub behavior. Verify the Adventure save remains usable after a CTR Run. |

The asset-free unit tests cover deterministic track and reward draws, course uniqueness, rival gating, repeatable rewards, rare offer weighting, checkpoint validation and the run state machine.

