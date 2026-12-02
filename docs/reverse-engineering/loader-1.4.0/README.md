# D2RLoader 1.4.0-beta audit: d2r-tools (lane C)

Audit only, of `main` @ac4b552b: nothing here is a fix. Change IDs (CI-SDK-*, CI-LOG-*, Q*) refer to the central loader 1.4.0
change index kept by the mod audit (lane A1). Evidence marks: **V** = verified (log, build or byte check), **S** = static reading of
source or headers, **H** = hypothesis. Static reading alone never makes a plugin "verified compatible".

Environments: **target** = a game install running D2RLoader/D2RCore 1.4.0-beta on D2R.exe 3.4.95032; **baseline** = an install
running 1.3.1-beta on D2R 3.3.93847; **game slots** run 1.3.1-beta on D2R 3.4.95032. No game was launched and no DLL installed by
this lane.

## 1. Inventory

SDK pin of this repo: `third_party/PluginSDK` = `717f727` (0.3.0 line, ABI 4). That is older than the toolkit pin `03a5af9`
(0.4.0 pre-release, ABI 4) and HEAD `27491ca` (0.4.0, ABI 5). Every plugin declares `.abiVersion = D2RL_PLUGIN_ABI_VERSION`
(4 at the pin). Loader 1.4.0 accepts ABI 2..5, so ABI 4 still loads (change index section 3, V by header and changelog).
No plugin has a stamp or version gate; byte guards fail open (feature off, logged); every plugin carries `crash_guard.h`.

| Plugin | Released | Version | Flags | Engine access | Shipped by a mod's companion set |
|---|---|---|---|---|---|
| better-auras | no | - | Shared, NativeHooks | fixed RVAs, 5 inline hooks + 5 sound_guard hooks | no |
| better-automap | no | - | Client, NativeHooks | fixed RVAs, 2 inline hooks + 1 table-slot write | no |
| better-xp-bar | yes | 1.0.1 | Client | fixed RVAs, calls only | no |
| cartographer | yes | 0.1.3 | Shared, NativeHooks | 94 signatures (109 parts), 29 hooks, 1 byte patch | was; retired by that mod |
| dps-counter | yes | 1.0.1 | Shared, NativeHooks | signatures, 1 inline hook | yes (1.0.1) |
| monster-count | no (WIP, builds `mod-core.dll`) | - | Shared, NativeHooks | fixed RVAs, hooks | no |
| multispec | yes | 1.0.1 | Shared | fixed RVAs, calls only, D2RCore ordinal 14 | no |
| player-bars | yes | 1.0.0 | Client | signatures, calls only | no |
| potion-counter | yes | 1.0.1 | Client | signatures, calls only | yes (1.0.1) |
| quick-npc | yes | 1.0.1 | Client, NativeHooks | fixed RVAs, 2 hooks via MutationService | no |
| scrollable-waypoints | yes | 1.0.1 | Client, NativeHooks | signature, 1 hook | no |

Release metadata: `release/suite.json` (and the packaging script) still name game 3.3 and D2RLoader 1.3.1 (finding C-08).
Built DLLs import only KERNEL32, USER32, SHELL32 and ole32 (V, dumpbin); none links D2RCore.

Sibling worktrees (not audited, `main` only):

| Worktree | Branch | Content |
|---|---|---|
| d2r-tools-automap-marker | better-automap/player-marker | better-automap player marker |
| d2r-tools-better-auras | better-auras/regen-drain | better-auras regen/drain work |
| d2r-tools-l593 | l593-fixed-layout | cartographer fixed layout (#593) |
| d2r-tools-no-pet-collision | no-pet-collision/initial | new unreleased plugin `no-pet-collision` |
| d2r-tools-quick-npc-hooks | quick-npc/hook-checks | quick-npc hook checks |

Other `d2r-tools-*` folders (bootstrap, notes, pc-release, plugin-info, potion-counter-shots) are not branch worktrees.

## 2. Engine touchpoints per plugin

Fixed RVAs are for D2R 3.3 build 93847 under loader 1.3.1 (logged image stamp `0x6ab3782c`). Under 1.3.1 the stamp is the same on
D2R 3.3 and 3.4 (it is the D2RLoader.exe stamp); under 1.4.0 the plugins log image `0x69a774a9` (V, target logs).

- **better-auras** (S). Inline hooks with entry-byte guards: AuraTick 0x437460, StartRightAura 0x43b680, SelectSkillBody
  0x438a7a, StartSkill 0x43b3e0, UnitDeath 0x44db20. `AlreadyHooked()` sees `FF 25` at any of them and turns every feature off.
  sound_guard hooks on fixed RVAs 0xd8c70, 0xd9180, 0xd9030, 0xd9e60, 0xda360 (count fn 0x3b20c0). About 20 called fixed RVAs.
  **`aura_api.cpp:19` binds `tickArg` to `exeBase + 0x3e2b64c` with no guard**: that address is inside the loader's own `.maho`
  section, and it is called from `auras.cpp:191,209` (`scheduleAuraTick(..., api.tickArg(game), ...)`).
- **better-automap** (S). Hooks AutoMapPanel::Draw 0x14e3480 and OnMessage 0x14e4470, fixed RVAs with entry guards. Writes the
  Tab key slot 0x22a79d8 (key table 0x22a7930 + 7 * 0x18) with `PatchWriteU64` after comparing its value to the loader thunk
  `exeBase + 0x3e2b16c` (`.maho`); a mismatch leaves the key alone (fails open). Globals 0x2a2ada0, 0x2a2add0, 0x2a2add5,
  0x2a26bb0; calls 0xd3d80, 0x8460d0, 0x843fc0. Mouse wheel via the OnMessage hook.
- **better-xp-bar** (S). No hooks. Calls 0x8b2d0, 0x9a480, 0x349860, 0x2f48c0 (stat base), 0x2f5020 (stat total), 0x34a0e0,
  data/UI 0x2a9a580, 0x846170, 0x856220, 0x86d960, 0x86dd50, 0x14cc700, 0x876180. The guards for the two stat functions are the
  full loader thunk including its displacement (`FF 25 4A 59 B3 03 90 90 90 90`, `FF 25 F2 51 B3 03 ...`): any move of the thunk
  target turns the XP reader off. Services: Input actions (Ctrl+X, Ctrl+R), Lifecycle gameplay events (per kind), Overlay,
  Panels, Resources, Threads.
- **cartographer** (S). 94 signatures (`core/part_signatures.h`, wildcarded thunk signatures included), 109 parts found on 1.3.1;
  29 hooked parts (item spell check/use, player tick, level build and maze/room growers, room tile lookup, automap save/restore,
  arrival spot, monster setup, leech step, item prop/quality/drop/make, chest operate, populate room, visual apply, LUT
  upload/submit); one MutationService byte patch (`portal.cpp:1307`). Services: DataTables, Lifecycle (gameplay events per kind,
  MonsterDeath), Localization, Mutation, Network (map sync, wire v2), Overlay, Panels, PluginCommunication (publishes
  `cartographer.arena.v1`, `room-populate.v1`, `open-extra.v1`, `map-drop.v1`), Resources, Threads, Widgets.
- **dps-counter** (S, V for load). Signatures DealDamage, MissileOwner, FindPanel, FindChild, SetText. `InstallInlineHook` on
  damage apply (0x44a9b0 on both builds). Reads the landed total after life is taken. Services: Overlay, Panels, Resources,
  Threads.
- **monster-count** (S). Example hook HitDelay 0x56ac00 plus the sound_guard hooks; many fixed RVAs in `d2r.h`; Lifecycle
  DataTablesLoaded. WIP, never released.
- **multispec** (S). No hooks. About 22 called fixed RVAs, each with entry-byte guards; for loader-thunked functions (stat base
  0x2f48c0, GetSkillLevel 0x33d1e0) the guard checks the bytes after the 6-byte `FF 25`, so a moved thunk target does not trip
  it. `ExecuteConsoleCommand` comes from `GetProcAddress(GetModuleHandleW(L"D2RCore.dll"), 14)` (`spec_panel.cpp:240-246`).
  Reads the savepath from `modinfo.json`. Services: Panels, Resources, SharedEvents, Threads, Widgets, console commands.
- **player-bars** (S). Signatures only, no hooks; calls through the stat thunk and the native widget position 0x8562f0.
  Services: Overlay, Panels, Resources, Threads, Widgets.
- **potion-counter** (S, V for load). Signatures FindPanel, FindChild, SetVisible (+0x51), belt widget update (+0x6a4, +0x6a0).
  No hooks. Services: Inventory, Overlay, Panels, Resources, Threads.
- **quick-npc** (S). MutationService `stageInlineHook`, one transaction, on Interact 0x101910 and OpenNpcMenu 0x1141d0 (entry
  guards). Calls 0x112f30, 0x114000, 0x113130, 0x1162f0, 0x8b2d0, 0x9a480, 0x34a0e0, 0x76010; globals 0x2a48830..0x2a487b0.
  Left Ctrl via `GetAsyncKeyState(VK_LCONTROL)`.
- **scrollable-waypoints** (S). Signature hook SetActiveTab (`wp_scroll.cpp:469`); SharedEvents UiMessage; Threads.

## 3. Mapping to 1.4.0

### What the binaries show (V, PE headers of D2RLoader.exe, target vs baseline)

The game sections of D2RLoader.exe (`.text`, `.rdata`, `.data`, `.pdata`, `_RDATA`, `.rodata`, `.rsrc`, `.reloc`) have the same
VA and size in 1.3.1 and 1.4.0. Only the loader sections changed: `.maho` grew 0x2a00 -> 0x3a00, `.seija` moved 0x3e2c000 ->
0x3e2d000, `.koishi` moved 0x3e2d000 -> 0x3e2e000 (0x1200 -> 0x1400). The sections are virtual (raw size 0) and filled at run
time, so the code bytes can only be checked from a memory dump of the 1.4.0 image (none exists yet; runtime request RR-08).

Consequences (H unless noted): game-code RVAs are likely unchanged; any fixed RVA **into `.maho`** (0x3e2b64c, 0x3e2b16c) and any
guard that includes a thunk displacement is likely wrong on 1.4.0, because `.maho` grew by 0x1000 and its contents were rebuilt.

D2RCore.dll export ordinals 1..8 and 14 (`ExecuteConsoleCommand`) are unchanged between 1.3.1 and 1.4.0 (V, dumpbin), so
multispec's ordinal lookup still resolves.

### Target runtime evidence (V, plugin logs on the target, 1.4.0)

- dps-counter 1.0.1: `counter on: damage apply rva 0x44a9b0 (total at +0x134), window 5 s`.
- potion-counter 1.0.1: `counter on: find panel rva 0x846170, find child rva 0x856220, visible flag +0x51, belt boxes +0x6a4,
  belt popped +0x6a0`.

The RVAs equal the 93847 ones, every signature was unique and the hook installed. So at load time 1.4.0 does not own the entry of
damage apply (0x44a9b0). This is load-time evidence only; nothing was exercised. The mod audit's core plugins on the same run
resolved 361 of 367 addresses; the misses (poison apply, path target, cheat key) hint at new loader-owned regions (Q2), none of
which a d2r-tools plugin touches by name.

### Per touchpoint

| Touchpoint | Plugins | 1.4.0 change | Required? | Native replacement | Equivalent? |
|---|---|---|---|---|---|
| Fixed RVA into `.maho` (tickArg 0x3e2b64c) | better-auras | `.maho` rebuilt and grown (V headers) | **required** | none | - |
| Key slot compare to thunk 0x3e2b16c + PatchWriteU64 | better-automap | same; CI-LOG-01, Q2 (relies on loader-replaced code) | required (or loses Tab) | CI-SDK-17 key listeners / input bindings | yes for a toggle key |
| Guard includes thunk displacement | better-xp-bar | same | required (else XP reader off) | CI-SDK-24 `readUnitStat` (ABI 5) | yes for reading stats |
| Fixed game RVAs (hooks and calls) | better-auras, better-automap, better-xp-bar, monster-count, multispec, quick-npc | game sections unchanged (V headers), bytes unverified | verify | - | - |
| Hooks near combat | dps-counter (0x44a9b0), better-auras (0x44db20) | CI-SDK-19/22/23 combat service adds loader code around damage | verify (RR-05) | CI-SDK-23 per-type damage event | **no**: before the sum, per type, includes immune targets, attacker may be a missile |
| Stat thunk calls | better-xp-bar, player-bars, multispec | CI-SDK-24 stat rules may add loader hooks around stat functions | verify | CI-SDK-24 `readUnitStat` | yes |
| Native widget find/set text/position | dps-counter, potion-counter, player-bars, better-xp-bar, cartographer | CI-SDK-02, -05, -18 | optional | WidgetService get/set text, `getWidgetScreenRect`, `releaseHandle` | yes |
| `GetAsyncKeyState` left Ctrl | quick-npc | CI-SDK-17 | optional | Control key 0x11 (cannot tell left from right) | partly |
| NPC interact / menu hooks | quick-npc | CI-SDK-11/12 command observers | optional | client command wrapper | H, unchecked |
| Gameplay event listeners | better-xp-bar, cartographer | CI-SDK-21 `TownChanged` kind 9 (Q3) | no | - | listeners filter per kind (S) |
| Map sync channel | cartographer | CI-SDK-09 payload 224 -> 4096 | no | - | wire v2 fits the old limit |
| Widget handles | multispec, player-bars, cartographer | CI-SDK-18 cap 256 -> 16,384 | no | - | benign |
| Overlay text | all overlay users | CI-LOG-10 separate render pass | verify (RR-02) | - | H |
| Mod-folder trust prompt | companions shipped inside a mod | CI-SDK-08/10 | no code change | - | any DLL bump re-prompts; global folder never prompts |

## 4. Compile check

Command, per plugin, out of tree (scratch folder outside the repo, never `build/`), same logic as `tools/build.ps1`:
`cmake -S <plugin CMake dir> -B <scratch>/<plugin> -A x64 -D<PLUGIN>_SDK_DIR=<sdk>` then
`cmake --build <scratch>/<plugin> --config Release -- /m /v:m`.

| SDK | Result |
|---|---|
| pinned `717f727` (ABI 4) | 11/11 plugins build, exit 0, 0 errors |
| HEAD `27491ca` (ABI 5) | 11/11 plugins build, exit 0, 0 errors |

Both runs give the same 15 unique warnings, all pre-existing: 11 MSB8029 (intermediate folder under Temp, an artefact of the
scratch location), 3 C4456 and 1 C4996 in cartographer. Unit tests were not run. Note: a build at HEAD silently declares ABI 5
(`D2RL_PLUGIN_ABI_VERSION`), which loader 1.3.1 (the game slots) would reject (C-07).

## 5. Compatibility on 1.4.0

| Plugin | Classification | Basis |
|---|---|---|
| dps-counter | at risk (low-medium) | Load and hook verified on target (V); damage feed unexercised; loader combat code near 0x44a9b0 (H) |
| potion-counter | at risk (low) | Load verified on target (V); belt squares unexercised |
| better-auras | at risk (high), unreleased | Unguarded call through `.maho` address (C-01) |
| better-xp-bar | at risk; likely partially functional | Thunk-displacement guard likely fails: XP text off, rest on (C-02) |
| better-automap | at risk; likely partially functional | Tab thunk compare likely fails: Tab toggle off, wheel zoom on (C-03) |
| multispec | untested-blocked (low risk) | Fixed game RVAs with robust guards; ordinal 14 unchanged (V) |
| quick-npc | untested-blocked (low-medium) | Fixed game RVAs with entry guards; no 1.4.0 log |
| player-bars | untested-blocked (low) | Signatures only, but calls through the stat thunk |
| scrollable-waypoints | untested-blocked (low) | One signature hook |
| cartographer | untested-blocked | Signatures only; no 1.4.0 log (retired by the mod in the target) |
| monster-count | untested-blocked, WIP | Fixed RVAs; not built for release |

None is "verified compatible": no feature was exercised on 1.4.0.

## 6. Runtime requests (lane R)

Town only unless marked owner-run. One 1.4.0 slot with the d2r-tools set in the global plugins folder.

- **RR-01** Install the 11 plugins built at the pin, start to town, collect every plugin log: on/off line, resolved RVAs, guard
  failures, image stamp.
- **RR-02** better-xp-bar: is the XP text drawn and does it move (Ctrl+R resets)? Screenshot, overlay draw order (CI-LOG-10).
- **RR-03** better-automap: Tab toggles the overlay map? Wheel zoom on the full-screen map?
- **RR-04** better-auras: town only, select an aura and walk. Any crash goes to the crash log with its RVA (C-01).
- **RR-05** owner-run: dps-counter numbers in a fight; compare against the 1.3.1 control.
- **RR-06** In town: multispec panel opens and switches; player-bars draws; potion-counter belt squares; scrollable-waypoints
  scrolls the waypoint list; quick-npc Ctrl+click opens trade with a town NPC.
- **RR-07** owner-run: cartographer map runs.
- **RR-08** Dump the 1.4.0 in-memory D2RLoader.exe image once (any slot, in town) so signatures, guards and the `.maho`
  addresses can be checked statically.

## 7. Findings

| ID | Plugin | Root cause | Severity | Player impact | Confidence | Fix |
|---|---|---|---|---|---|---|
| C-01 | better-auras | Unguarded fixed RVA 0x3e2b64c into loader `.maho`, which 1.4.0 rebuilt (V headers; target of the address unverified); Q2 | high | possible crash when an aura ticks; plugin unreleased | medium | required before release: resolve by signature or drop the call, and guard it |
| C-02 | better-xp-bar | Guard bytes include the thunk displacement; `.maho` changed | medium | XP reader off (fails open, logged) | medium | required: guard the bytes after `FF 25`, as multispec does, or use `readUnitStat` (CI-SDK-24) |
| C-03 | better-automap | Key slot compared to fixed thunk 0x3e2b16c; CI-LOG-01, Q2 | medium | Tab toggle off, rest on; unreleased | medium | required before release: use an input binding (CI-SDK-17) |
| C-04 | all fixed-RVA plugins | Fixed RVAs for build 93847 / image `0x6ab3782c`; game sections unchanged (V), bytes unchecked | medium | features off if a guard fails | medium | verify with RR-01/RR-08; long-term signature migration |
| C-05 | dps-counter, better-auras | Combat service (CI-SDK-19/22/23) and stat rules (CI-SDK-24) add loader code around damage, death and stats (H) | medium | wrong numbers or hook clash | low | verify RR-05; CI-SDK-23 event is not a drop-in replacement |
| C-06 | repo | SDK pin `717f727` is behind the toolkit pin `03a5af9` and HEAD `27491ca` | low | none now | high (V) | optional: bump to 03a5af9 (ABI 4); HEAD only once slots run 1.4.0 |
| C-07 | build | Building at HEAD silently declares ABI 5; loader 1.3.1 rejects it (change index section 3) | medium | plugins vanish on 1.3.1 | high (S) | required on any bump: pin ABI 4 explicitly or move slots to 1.4.0 first |
| C-08 | release | `release/suite.json` and packaging name game 3.3 and loader 1.3.1 | low | wrong support claim | high (V) | required at the next release |
| C-09 | mod-bundled copies | Trust prompt (CI-SDK-08/10): mod-folder DLLs are hashed and locked while the game runs | low | re-prompt on every companion bump; install while running fails | high (S) | none in d2r-tools; note for mod installers |
| C-10 | several | Native widget, key and combat services now cover home-made code (CI-SDK-02, -05, -11/12, -17, -18) | info | none | high (S) | optional modernisation |

## 8. Open questions

- What exactly sits at `.maho` + 0x3e2b64c / 0x3e2b16c on 1.4.0 (RR-08)?
- Does 1.4.0 place loader code at or near damage apply 0x44a9b0, unit death 0x44db20, or the stat functions (Q2)?
- Is the 1.3.1 game-code layout identical on 1.4.0 byte for byte, or only by section table?
