# Blade Runner: Restored Cut Content Migration

This document summarizes the architecture, reverse-engineering findings, bug fixes, and verification methodology for the **Blade Runner: Restored Cut Content** branch on top of ScummVM `master`.

## 1. Provenance & Scope

This branch selectively integrates all **162 commits** from `jakejakejake123/scummvm` (`restored-content`, `cc4e9eca485f..2d61e6b8590b`) onto current upstream ScummVM (`engines/bladerunner`), while preserving all **192** intervening upstream Blade Runner bug fixes, localization guards (`DE_DEU`, `ES_ESP`, `FR_FRA`, `IT_ITA`), and API cleanups.

- Every restored cut-content behavior is gated behind `_vm->_cutContent` so vanilla mode (`--no-restored-content`) preserves upstream ScummVM behavior and save compatibility.
- The historical 883-commit experimental migration branch has been rebuilt from scratch onto a fresh `upstream/master` base as a clean, atomic ScummVM-standard commit series with all fixes and documentation integrated directly into their owning commits.

## 2. Toggle Architecture & Granularity Decision

### Unified Toggle (`restored_content`)

Upstream ScummVM originally enabled `_cutContent` solely when `desc->gameId` contained `"bladerunner-final"` and saved mode state using a single flag bit (`kFlagGamePlayedInRestoredContentMode = 2`). This branch exposes a unified toggle across both the GUI and CLI:

- **GUI (`Edit Game -> Engine`)**: `"Enable restored cut content"` (`GAMEOPTION_RESTORED_CONTENT` defaulting to `false` on classic `bladerunner` / `bladerunner-ee`, and `GAMEOPTION_RESTORED_CONTENT_DEFAULT_ON` defaulting to `true` on `bladerunner-final`).
- **CLI**: `--restored-content` / `--no-restored-content` (compiled under `#if defined(ENABLE_BLADERUNNER)` in `base/commandLine.cpp`).
- **Precedence**:
  1. CLI `--[no-]restored-content` (`ConfigManager::kTransientDomain`)
  2. Per-game GUI setting `restored_content` (active game domain)
  3. Built-in `gameId` default (`true` for `bladerunner-final`, `false` for `bladerunner`)

### Why Not Granular Per-Scene Sub-Toggles?

Auditing the restored script graph against upstream ScummVM's engine options confirms that splitting story cut content into per-scene or per-character toggles is architecturally unsound:

1. **Tightly coupled cross-scene state graph**: Restored plot arcs span multiple acts and scenes (for example, Bullet Bob's murder in `RC04` -> ballistic comparison in `UG02` -> police/conspiracy reactions in `RC01`, `PS06`, `KP07`; `kFlagGuzzaIsStupid` across 5 scenes; Moonbus survivor recount across 11 AI scripts and `KP07`). Toggling individual scenes independently causes dead ends and inconsistent dialog state.
2. **Save-game state contract**: Blade Runner saves record only a single mode flag (`kFlagGamePlayedInRestoredContentMode`) and prompt a mode-adjustment dialog on load mismatch. Granular bitmasks would break upstream save compatibility.
3. **Upstream convention**: All 7 existing Blade Runner GUI options (`sitcom`, `shorty`, `nodelaymillisfl`, `frames_per_secondfl`, `disable_stamina_drain`, `use_crawl_subs`, `correct_spanish_credits`) are independent engine/UX switches; story restoration remains a single cohesive mode.

## 3. Constant Allocation & Save Compatibility

Inspecting the 1997 retail `STARTUP.MIX` (`GAMEINFO.DAT` and `INDEX.DAT`) establishes the hard runtime bounds:

| Resource | Retail Limit | Clean Allocation | Spare Capacity |
| --- | ---: | ---: | ---: |
| `GameFlags` (`GAMEINFO.DAT` `flagCount`) | `800` | `788` flags (max ID `787`, 0 duplicates) | `12` slots (`788..799`) |
| `SuspectsDatabase` (`GAMEINFO.DAT` `suspectCount`) | `12` | `12` suspects (`0..11`: adds Crazylegs, Grigorian, Early Q) | `0` slots |
| `SliceAnimations` (`INDEX.DAT` `animationCount`) | `997` | Max restored ID `994` (`kModelAnimationAmmoType00`) | `2` (`995..996` existing) |

### Eliminating Flag Cannibalization

In the original restored-content fork, 42 existing upstream flags (mostly scene transition flags such as `kFlagRC03toRC04`, `kFlagTB07ShadeDown`, `kFlagSteeleDead`, and post-fork upstream flags `66`, `67`, `188`) were overwritten in `game_constants.h` and their `Game_Flag_Set`/`Reset` calls deleted from scene scripts.

In this clean port:

- All **647** upstream flags remain at their exact upstream IDs (including `kFlagNotUsed0 = 0` and all 15 upstream-referenced `kFlagNotUsed*` symbols).
- **83** non-colliding restored flags occupy unused slots `< 730`.
- **58** remapped restored flags occupy contiguous spare `GAMEINFO.DAT` slots `730..787`.
- **75** previously deleted upstream transition/state flag calls (including `TB07`'s shade-down default loop and `STEELE`'s `kFlagSteeleDead`) have been restored, allowing 4 scenes (`kp04.cpp`, `ps03.cpp`, `ps12.cpp`, `ug14.cpp`) to remain completely untouched relative to upstream.

## 4. 1997 Retail Binary & Asset Forensics

All contested restored logic and assets were audited directly against original 1997 4-CD retail files (`BLADE.EXE`, all 117 PE32 script DLLs, `STARTUP.MIX`, and all 5 `.TLK` voice archives containing 5,495 distinct speech entries) using Ghidra 12.2 C decompilation (`_INIT.DLL`, `_KIA.DLL`, `RC04.DLL`, `UG02.DLL`, `UG18.DLL`, `AR02.DLL`), Rizin disassembly, and automated archive scanners:

- **`kClueMcCoysWeaponUsedonBob` (Clue 198)**: Confirmed to have **zero** `_Actor_Clue_Acquire` call sites across all 117 retail DLLs; it appears only as an unacquired `_Actor_Clue_Add_To_Database` seed in `_INIT.DLL` (Klein, Walls, Gaff, weight 90). Jake's branch also never authored a producer for Clue 198. No synthetic producer has been fabricated.
- **`kCluePoliceWeaponUsed` (Clue 197) & `kClueBobShotInColdBlood` (Clue 201)**: Both appear only as `_INIT.DLL` database seeds in retail. Jake's restored `RC04` -> `UG02` ballistic test arc is preserved and fixed so Clue 197 can be obtained regardless of whether McCoy inspects `UG02` before or after `RC04`, and `RC04` properly sets `kFlagRC04Entered` to avoid an infinite cutscene softlock.
- **`kModelAnimationAmmoType00` (994)**: Confirmed present in retail `INDEX.DAT` (valid 1-frame 65,536-byte voxel slice model at 30 fps) even though unreferenced by retail DLLs.
- **Retail Speech Coverage**: All **12,273** speech calls across the modified script tree were verified against `SPCHSFX.TLK`, `A.TLK`, `1.TLK`, `2.TLK`, and `3.TLK` with zero newly missing audio files and zero speech-ID mismatches.

## 5. Summary of Bugs Fixed During Migration

Every defect uncovered during static analysis, conflict resolution, and retail verification was folded directly into its owning commit:

| Category | Count | Root Cause & Fix |
| --- | ---: | --- |
| `GameFlags` UB, leak & `PageFile` handle leak | 3 | Fixed signed `1 << (flag % 32)` shift UB (flags `31, 63, ..., 799`) to `1u << ...`, freed old `_flags` buffer in `setFlagCount()`, and closed `_files[fileIdx]` on timestamp mismatch in `SliceAnimations::PageFile::open()` to prevent `assert(!_handle)` crashes during `CDFRAMESx.DAT` fallback. |
| Wrong set/scene enum arguments | 45 | Fixed 39 `Actor_Put_In_Set(..., kScene*)`, 2 `Actor_Query_In_Set(..., kScene*)` (`runciter.cpp`), 1 `Item_Add_To_World(..., kSceneRC04, ...)` (`rc04.cpp`), 2 `Set_Enter(kScene*, ...)` (`early_q.cpp`, `ma04.cpp`), and 1 `Player_Query_Current_Scene() == kSetKP05_KP06` (`clovis.cpp`). |
| Terminal goal `>` off-by-one checks | 16 | Changed `Actor_Query_Goal_Number(...) > kGoal*Gone/Dead` to `>=` across 10 scripts (`clovis`, `sadik`, `hf06`, `kp06`, `ma01`, `ma07`, `ps06`, `rc01`, `rc02`, `rc03`) where terminal goals are already the maximum value (`99` or `599`). |
| Silent / wrong-actor / wrong-line speech | 37 | Fixed 10 silent wrong-actor speech IDs (`steele`, `kia_script`, `hf01`, `ug19`) and 27 wrong-line/wrong-actor calls (15x Runciter `590` copy-paste lines in `runciter.cpp`/`rc02.cpp`, `kActorLucy` used for `kActorAnsweringMachine` `39-0450`, `kActorMcCoy` used for `kActorDektora` in `nr11.cpp`/`kia_script.cpp`, `ps07` VO `99-4190`, `kia_script` typos `3900->3990`, `7690->7960`, `10->20`, `hf06` `530->540`, `ps09` `6795->4130`, `zuben` `600->490`, `runciter` `3970->8605`). |
| `Actor_Says` used inside KIA script | 6 | Replaced `Actor_Says(...)` in `kia_script.cpp` with `KIA_Play_Actor_Dialogue(...)`. |
| Impossible `Player_Query_Agenda()` booleans | 8 | Fixed `== Surly && == Erratic` (`||`) and `!= Surly || != Erratic` (`&&`) in `bullet_bob`, `early_q`, `hf05`, `hf06`, `kp07`, `ps04`. |
| Precedence & wrong-argument script bugs | 6 | Fixed 3 `Actor_Query_Intelligence(kActorIzo == 85)` typos (`izo`, `ma07`, `ps06`), 2 `hasan.cpp` `Actor_Query_Goal_Number(kGoalBulletBob*)` calls, and 1 `!Player_Query_Agenda() == kPlayerAgendaPolite` bug in `kia_script.cpp`. |
| Critical control-flow & companion bugs | 5 | Removed stray `return;` in `ug18.cpp` making the entire `kActorSadik` handler unreachable; fixed `hf05.cpp` Lucy branch walking `kActorDektora` instead of `kActorLucy`; fixed `rc04.cpp` `kFlagRC04Entered` cutscene loop and ammo lockout; made `ug02.cpp` Clue 197 retryable across chapters. |
| Overlay case, bool args & vanilla gating | 30+ | Uppercased 20 lowercase overlay names (`CT02OVER`, `CT05OVER`, `DR06OVER`, `DR06OVR2`, `NR04OVER`), converted `Actor_Retired_Here` int flags to `bool`, preserved all upstream `DE_DEU`/`ES_ESP`/`FR_FRA`/`IT_ITA` localization guards, and gated `ug09`, `fish_dealer`, `mia`, `hysteria_patron3`, `shoeshine_man`, `ma06`, `nr05`, `nr07`, `ps05`, `ps09`, and `ug02` cleanly for vanilla invariance. |

## 6. Verification & Testing

- **CxxTest Unit Tests** (`test/engines/bladerunner/`):
  - `game_flags.h`: exercises all 800 flag slots, bit-31 shift boundaries (`31, 63, ..., 735, 767, 799`), repeated `setFlagCount()` reallocation, and binary save/load round-trips.
  - `restored_content.h`: validates CLI > GUI > `gameId` toggle precedence and verifies flag, suspect, and animation constant bounds and uniqueness.
- **Headless Retail Gameplay & EventRecorder Automation**:
  - Uses ScummVM's built-in EventRecorder (`--enable-eventrecorder`, `--record-mode=record`/`fast_playback`), `devtools/event_recorder_tool.py` (`splice` + `shot`), text-console debugger (`--enable-text-console`), and `-b CTTTSSS` boot parameters headlessly (`SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy`) against original 1997 4-CD retail archives under both `--no-restored-content` and `--restored-content`.
