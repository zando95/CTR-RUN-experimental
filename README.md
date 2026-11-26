# CTR Run

CTR Run turns Crash Team Racing into an endless solo roguelite. Start at the back of the grid with one lap to take first. A win banks your Wumpa fruit and opens the shop. Spend it on your kart, save it for an Extra Life, or take Rival Bounty for a bigger payout and tougher opponents. A loss ends the run unless you have an Extra Life.

All 18 courses appear in a shuffled rotation. Pick from 15 racers and choose an engine independently. Ten race events can change the rules, from a grid of lookalikes to a duel with Penta Penguin. After ten races the rivals step up. Each run ends with a stat sheet and a shot at the local top ten.

## Play on Windows

1. Open this repository's **Releases** page and download `CTR-Run-v0.1.0-playtest.1-Windows-x86.zip`. Extract the entire ZIP to a writable folder.
2. Copy a raw disc image from your own NTSC-U PlayStation copy of Crash Team Racing into the included `assets` folder. Name it `ctr-u.bin`. The loader expects single-track MODE2/2352 data beginning at byte zero.
3. Launch `ctr-run.exe` and choose **CTR Run → New Run**. Ordinary Adventure Mode is also on the main menu. CTR Run stores its checkpoint and high scores separately.

| Action | DualSense | Keyboard |
| --- | --- | --- |
| Navigate / confirm | D-pad / Cross | Arrow keys / C |
| Change engine in character select | L1 / R1 | Left Shift / Right Shift |
| Pause and inspect Status | Options | Enter |
| Save and quit from the shop | Create | Space |

Choose **CTR Run → Resume Run** to continue from the grid. For a repeatable test, open a terminal in the extracted folder and run `.\ctr-run.exe --ctr-run=31` to start with Disco Night.

## Give feedback

Open an **Issue** in this repository. What was the first race where the opponents felt tough? Which upgrade did you buy, skip, or save for, and why? For a bug, include the seed from the results screen if available, track, race number, controller, what you expected, and what actually happened. Short reproduction steps help. Crop usernames and file paths from screenshots. A disc image, save file, or full log is unnecessary.

## Build the Windows x86 version

Install Visual Studio 2022 or Build Tools with Desktop development with C++, the x86 toolset, a Windows SDK, CMake 3.20 or newer with CTest, and Python 3. From a Developer Command Prompt in the source folder, run `build-msvc.bat`. It configures Win32, compiles the Release build, and runs the tests. The game is `build-msvc-x86\Release\ctr_native.exe`. The native build uses the vendored SDL sources and can compile and run its unit tests without a game disc.

This is a Windows native source snapshot for the November 26, 2026 playtest. It includes the modified game code, native platform code, dependencies used by this build, tests, and build definitions. The upstream revision is `4ecec959da5c3731d871caa481487a2dada0b049`. The optional historical PlayStation compiler and matching binaries are available from upstream. [CTR Native](https://github.com/CTR-tools/ctr-native)

## Credits and license

CTR Run is an unofficial fan project built on CTR Native. The team behind CTR Native made the native port possible. Mirror Mode draws on Crash Team Racing High Octane. The project distributes code under the upstream GPL-3.0 license and includes component notices. Each player supplies the retail game data. Crash Team Racing and its characters belong to their respective rights holders. [License](LICENSE) · [Third-party notices](THIRD_PARTY_NOTICES.md) · [Feature details and technical credits](docs/ROGUE_CIRCUIT.md)
