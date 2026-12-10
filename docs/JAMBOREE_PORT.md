# Super Mario Party Jamboree (Switch 1, v1.1.0, title 0100965017338000): PC port notes

Working log and spec for the static recompilation of Jamboree with Switch2Recomp 0.4.1 (MZ Labs).
The runtime source in `runtime/` is patched here; every change is in git (`git log` in this folder).

## 1. Status

Last updated 2026-12-10. Keep this table current with every change (see `AGENTS.md`).

| Area | State |
| --- | --- |
| Boot, loading screen | works |
| White screen freeze after the loading screen | **fixed** (bug 1) |
| Intro movie (bq_op.mp4, H.264 via NVDEC → OpenH264) | 60 FPS source, ~3 min 16 s, unskippable on first boot (same as console). See bug 24 for measured playback. |
| Title screen ("Press L+R") | renders, music plays (SM_BGM_TITLE) |
| Title screen load | **fixed** (bug 3): no stall, balloon characters no longer black |
| Pressing L+R at the title | **fixed** (bug 4): save is created, player-count screen, Party Plaza hub |
| Saves | `bqSaveData`, `bqSaveData2` written to `<name>_data/save/user/`; intro skippable (+) once a save exists |
| Menus | player count, character select (3D preview), Party Plaza hub (walk, talk, Toad's tutorial), balloon tour and mode list (`menu01.nro`), party rules, opponent/board setup |
| Party Plaza flyover | repaired blocky paving and reduced harsh water highlights on Windows OpenGL (bug 27) |
| First-hover character previews | improved, limited by the driver (bug 28): with both shader caches empty, each new character's preview waits for its own 0.8 s program and appears after about 1 s. Passing through several characters no longer queues their programs behind each other. With the runtime cache filled, previews appear within about 0.3 s. Revisits are immediate |
| Boards | all seven load and play their first turn (section 9). Mega Wiggler's Tree Party (`bd01.nro`) plays further: intro, dice/items/board menu, HUD, CPU turns, minigame and back, autosave, 55-60 FPS. Full 10-turn parties not played through yet |
| Minigames | **107 of 112** played from practice to the results in Minigame Bay (section 10); the other 5 are locked on the test save. Sandwiched also played inside a party, back to the board |
| Fast-forward | The owner confirmed fast-forward works on the updated OpenGL runtime. Heavy scenes in the opening fell short of the targets |
| Motion minigames (25) | **fixed** (bug 19): play as one Joy-Con with F9; right stick tilts, O shakes. Feel still to be checked by the owner (M10) |
| New party | works: party rules tutorial (scroll with the D-pad), board and settings, turn order, first turn, autosave |
| Pause menu on the board | works (Resume, exit to the balloon or plaza with its confirmation) |
| Load hitches | OpenGL texture preparation is faster (bug 26). On NVIDIA, cold shader compiles no longer stall the OpenGL thread (bug 29). The older 2.7-7.2 s first-entry gaps on other boards (section 9) need a recheck. Individual compressed 2D upload timings can now be logged on the OpenGL queue |
| Raceway first load | **fixed on the tested NVIDIA driver** (bug 29): with both shader caches empty, the longest frame gap fell from 4.2 s to 0.56-0.57 s and the board is complete about 5 s after entry instead of 11 s. The ground can still be black for about 1 s while its programs compile. The board looks unchanged with warm caches |
| Save dates | **fixed** (bug 6): parties were dated 12/31/1969 |
| Incomplete game data | **reported** (bug 31): a romfs missing the game's top-level entries is named at startup and in the closing message instead of a bare svcBreak |
| Mode list backdrop | not reproduced: the gray panel seen there is the game's own Offline Data dialog |
| Reading the user's dump in place | works (`game_dump=`), nothing copied |
| Start screen, setup from a `.nsp`/`.xci`, Recomp Launcher | `OpenJamboree.exe` (start screen: Play, Settings, Game files, Tools) and `recomplauncher.json` build the game from the player's own `.nsp`/`.xci` and `prod.keys`, or an unpacked folder (section 5). The start screen updates itself in place (Update, Undo). Windows release package only so far; Linux packaging and a real Recomp Launcher install are still to do |
| Dialog boxes, text bubbles, dice counters | **fixed** (bug 7): they were clipped away. Coin change popups ("-5" when buying at the shop) show too |
| Characters missing (Mario in character select and on the board) | **fixed** with bug 7: all previews render |
| Title movie / attract cutscene choppy | **fixed** (bug 8): the video texture now updates every decoded picture |
| Board spaces | **fixed** (bugs 9 and 10): the spaces along the paths show, near and far |
| Results star graph | **fixed** (bug 17) |
| Minigame Bay sea | **fixed** (bug 18): no more black stripes |
| Input | Windows reads Xbox and Switch Pro Controllers through SDL3, with XInput fallback. Local multiplayer is done: each controller is its own player (bug 36, owner-confirmed with real controllers, M20): the first is player 1 (with the keyboard), the next player 2, up to 8; `multi_controller=0` makes every controller player 1 again. A confirms Dice Block, X opens Look Around, and Y opens Board. `pad_buttons=1` forces Switch positions. F9 switches to one Joy-Con mode |
| Button prompts | Windows OpenGL follows the active controller for the shared face-button glyphs and balloon destination icons (bugs 11 and 22) |
| Minigame select background | worked around (bug 12): the board shows behind the list instead of black; the real cause is open |
| Esc | no longer quits on a tap: hold it 1.5 s (the title bar says so) |
| Audio | audren mixer runs (DSP-ADPCM voices, BFSTM streams); a stalled output device no longer freezes the game (bug 20). Not checked by ear |
| Background test evidence | Explicit milestone screenshots, bounded automatic captures, and cleanup for finished replays (bug 23) |
| In-game settings (F1) | **F1** opens one settings menu, drawn by the renderer inside the game window on Windows and Linux. It reopens on the tab used last, and Q/E, Tab, L/R or a click switch tabs. Controls: right stick from the mouse or IJKL, mouse direction and sensitivity (Windows), smooth audio slowdown, and the key list. Graphics: resolution scale (25-400%), dynamic resolution and its lowest scale, texture filtering, shadows, the FPS limit (30, 60, 90, 120 or unlimited) and an FPS counter. Changes apply immediately and are saved to the `.ini`. Scales that don't fit in free video memory are refused. The owner confirmed the in-game Graphics panel (M14, M16). The Controls tab needs a check (M17), and Linux has only been compile-checked |
| Widescreen (F1, `aspect_ratio=`) | 16:10, 21:9, 32:9 or the window's shape, changed live from F1. The 3D view widens and the HUD keeps its shape, centred (bugs 39-40). Some scenes show their edge at 32:9. Owner-confirmed in play (M21) |
| Local Windows playtest builds | `tools/dev/playtest-build.ps1` installs a successful build when the game is closed and stages it while the game is running |
| macOS (Apple Silicon) | **in development** (branch `feat/macos-arm64`, section 8 M): builds with clang, boots, runs 25 s without errors in background mode (about 1,000 images presented, audren mixing, SDL3 window with Metal, startup screen). No GPU renderer yet, so the images are only what the CPU writes (a grey clear). Bug 41 fixed the arm64 crashes |
| Owner checks | M1-M10, M12, M13, M15, M17 and M18 pending. The owner confirmed M11 on the updated runtime, M20 (several controllers) and M21 (widescreen) (section 7) |

Fastest path to a board with a save (keys): + skips the intro, Q+E at the title, A through the plaza, then in the
balloon pick Mario Party; ~2.5 min from launch. With `tools/dev/run.ps1`: `-Keys` = `12:0x0D@500,22:0x51+0x45@500,
26:0x51+0x45@500`, then `0x20` (A) every 3 s from 34 to 100 s, `104:0x28,108:0x5A,114:0x5A`, then A every 4 s.
With a party in progress the menus are shorter: A every 3 s from 34 s resumes it (board at ~70 s) and keeps playing
turns and minigames. Don't send + (Enter) on the board: it opens the pause menu. The path depends on the save, so
check screenshots rather than trusting a fixed schedule.

Keyboard (runtime defaults): arrows = D-pad, WASD = left stick, X/Space = A, Z = B, C = X, V = Y, Q = L, E = R,
1 = ZL, 3 = ZR, Enter = +, Backspace = -. The title needs L+R = **Q+E together**.

## 2. Bugs

### Bug 1: white screen after the loading screen (fixed)
- Symptom: loading screen, then white window forever. Log: `6 s without a new image`, GL thread stuck in
  `glCompressedTexSubImage*`, compile thread stuck "loading a cached shader".
- Evidence: an external stack dump (`_work/stackdump.c`) showed one NVIDIA driver thread deep in recursion (its GLSL
  compiler) while every other GL thread waited on the driver's global SRW lock. Compiling each dumped shader alone
  (`_work/glcompile.c`) found two fragment shaders (`5e9b4b7872bf24a6`, `dccc83b42d9056a8`) that never finish (> 20 s).
- Cause: they use an indirect branch (`BRX`, a switch jump table). The translator finds the table through the `LDC`
  that loads it, but looked only 8 instructions back. Jamboree loads it ~30 instructions earlier, so the translator
  made every instruction a `case` of a `while(true){switch(pc)}` loop (1211 cases), which NVIDIA can't structure.
- Fix (`runtime/shader.c`, `brx_targets2`): search up to 64 instructions back, stop at another write of the
  register or at control flow. 1211 → 23 cases, compiles in ms, the intro plays.

### Bug 2: dropped bindless texture fetch in the board vertex shader `e79ac5262cbfd67d` (fixed)
- `TEX.B (untracked handle)`: the handle comes from `IADD r19 = RZ + c[11][0x140]`; the tracker only followed RZ.
- Fix (`runtime/shader.c`, `track_src`): `IADD`/`LOP` (cbuf form) with RZ and no negate/invert is the cbuf value.
  Untranslated instruction count in the log went from 2 to 0.

### Bug 3: ~70 s freeze when the title screen loads, shader `1f72046c692943ee` (fixed)
- Same shape as bug 1 (1163 switch cases; NVIDIA works ~70 s then fails with "too many instructions", so that
  effect is also missing). Its three `BRX` all have their `LDC` close by.
- First cause found: the "another write of the register" check read bits 0-7 as a destination on every opcode. On
  `ISETP/FSETP` those bits are two predicates (P1 + PT reads as r15, the table register). Fixed.
- Second cause (from the new `shader: BRX at N: ...` log line): a predicated `BRA` between the `LDC` and the `BRX`
  stopped the search. The switch's `LDC` dominates its `BRX`, so only another write of the register stops it now.
- Result: no stall, no compile failure, and the title's balloon characters (drawn with that shader, black before)
  render correctly.

### Bug 4: pressing L+R at the title aborts the game (fixed)
- Log: `svcBreak` from `nn::diag::detail::AbortImpl(Result)` called by
  `bq::flag::GameFlagModule::On(GameFlag, bool, PlayerID)` at `0x81e0ccc`, because
  `bq::save::SaveDataMgr::FindPreselectedUserSaveData()` returned null (slot flag at `+0xE6C0` unset): the game never
  mounted a save (no `EnsureSaveData`, no fsp-srv 51).
- Chain, found with the new `SWR_TRACE_DYN` (below): `boot.nro` calls `bq::AccountMgrModule::EntryAppBootAccount`,
  which takes the uid stored at `nn::bezel::AccountModule` impl `+0` and asks the save manager to load it
  (`0x8245e90`). That needs `AccountModule::IsAccountValid(uid)`; the stored uid was **zero**, so it failed, the slot
  flag was cleared and nothing was mounted.
- Why zero: `AccountModule` init (`0x878e3e0`) first calls `nn::account::PopOpenUsers` (acc:u0 131
  `ListOpenContextStoredUsers`). Only if that returns nobody does it call `OpenPreselectedUser` and store that uid.
  The runtime answered 131 with the user, which on a console only happens when another application stored an open
  user before jumping to this one. The game took the "relaunched" path and never stored a boot account.
- Fix (`runtime/svc_core.c`): cmd 131 returns an all-zero list, as on a normal launch. `SWR_OPEN_CONTEXT_USER=1`
  brings the old answer back in case another game needs it.
- Result: `EnsureSaveData` + `OpenSaveDataFileSystem` at boot, `bqSaveData`/`bqSaveData2` written to
  `<name>_data/save/user/`. L+R loads `menu00.nro`: "How many people will play on this system?", then the Party
  Plaza hub with Mario walking. With a save, the intro shows "−/+ Skip" and + skips it.

### Bug 5: ~40 s freeze when boarding the Party Plaza balloon (fixed)
- `menu01.nro` loads, then no new image for ~40 s; GL thread inside the driver, compile thread on one shader.
- Log: `shader: BRX at 389: no LDC of r12 found before it` and `BRX at 328: no LDC of r9 ...`. With
  `SWR_BRX_DUMP=1` (lists the 64 instructions before such a BRX) neither register is written in those 64: the table
  loads are even further back than on the boards.
- Fix (`runtime/shader.c`): the search runs back to the start of the program (it still stops at another write of the
  register or at BRX/CAL/RET/JMP). No BRX warnings left, no freeze; the balloon tour plays straight through.

### Bug 6: saved parties dated 12/31/1969 (fixed)
- The party list (Mario Party, Offline Data) showed `12/31/1969` for a party saved that day: Unix time 0 shown in a
  US time zone.
- `SWR_TRACE_TIME=1`: the game never asks the time service for the clock; it maps the time shared memory (`time:u`
  cmd 20) and the SDK reads clocks from it. `SWR_TRACE_FN=a6bd2d0` (`GetStandardUserSystemClockCurrentTimespec`, called
  by libc `time()`) returned success with a zero timespec.
- `SharedMemoryClient::CalculateSystemClockCurrentTimespec` reads the 17.0+ `ContinuousAdjustmentTimePoint` at
  shared memory 0xD0: `{u32 counter; pad; 2 x 0x38}`, each `{clock_offset, multiplier, shift, SystemClockContext}`,
  and fails with 52340 unless the context's steady clock id (+0x28) matches the user clock's. The runtime wrote the
  entries 0x48 apart with the id at +0x20, so the check always failed and `time()` gave 0.
- Fix (`runtime/svc_core.c`, `time_shm_update`): 0x38 entries, id at +0x28, the rest zero (no adjustment). `time()`
  now returns the PC's time. Checked: a party started after the fix is listed as 11/24/2026 (its save called
  `StandardUserSystemClock::GetCurrentTime`, which returned the PC time). The game stamps the date when a party is
  created, so parties started before the fix keep 12/31/1969.

### Bug 7: dialog boxes, text, dice counters and some characters invisible (fixed)
- Reported from a playthrough: no text when Toad talks in the plaza or at a shop, no remaining-spaces number while
  walking, no coin change popup, Mario invisible in character select and on the board.
- F5 trace of the plaza with Toad talking: the dialog's draws are all there (window, 50-glyph text draw, choices),
  each with `result rt0: (no change)`. No scissor, no stencil, depth test off, alpha 1. Their vertices come out at
  clip z -0.003 (layout projection `cb3 d[2].w = -0.003024`), with the depth mode zero-to-one.
- `SET_VIEWPORT_CLIP_CONTROL` (method 0x1138, register 0x44E) was ignored. Its `GEOMETRY_CLIP` field decides
  near/far clipping: only PASSTHRU, FRUSTUM_XYZ_CLIP and FRUSTUM_Z_CLIP clip in z; the reset value 0 (WZERO_CLIP),
  which Jamboree leaves set, clamps depth. GL clipped the whole UI layer at z < 0.
- Fix (`runtime/gpu_gl.c`, `apply_state`): `GL_DEPTH_CLAMP` unless GEOMETRY_CLIP is 1, 3 or 5 (yuzu's
  `depth_clamp_disabled`), with the register in the state signature. `SWR_NO_DEPTH_CLAMP=1` turns it off.
- Checked: Toad's plaza dialog ("Climb aboard the Hot-Air Balloon...") and choices, the Item Shop bubble, Toad's
  "not enough coins" message, dice counters over the players, and Mario, Luigi, Daisy, Waluigi, Toadette and Toad in
  character select all render. Title, menus and the board are unchanged otherwise.

### Bug 8: title movie and attract cutscene at ~10-20 FPS (fixed)
- The movie decodes at 60 pictures a second (`video: N NVDEC jobs`), but the VIC writes each picture into guest
  memory on the CPU, and the texture over it was only re-checked on the texture cache's schedule (every 4-20 frames).
- Fix (`runtime/host1x.c`, `runtime/gpu_gl.c`): the VIC reports each output picture (`gpu_note_ext_write`); a texture
  over it is checked again on its next use. A 7 s recording of the cutscene went from 224 to 288 distinct frames,
  and the gaps of 3-4 frames between pictures are gone.

### Bug 9: board spaces missing, part 1 (target-less draws)
- Each board frame starts with two draws that have no color or depth target and no fragment shader: vertex shaders
  (`9fe02e952fb8622e`, 62 vertices; `3247054149f32e6f`, 3 vertices) that write storage buffers (an `atomicAdd`
  counter, then 0xB4 bytes of arguments the next GPFIFO entry feeds to a draw macro). The runtime dropped every
  target-less draw (`DRAW SKIPPED: no target`).
- Fixes: such draws now run with `GL_RASTERIZER_DISCARD` (`SWR_NO_SIDE_DRAWS=1` drops them like before), and a draw
  held back for instance merging is flushed before a GPFIFO entry is read, so reading the entry waits for the draw's
  storage writes (`SWR_NO_ENTRY_FLUSH=1` turns that off).
- Result: the space under the current player and some nearby ones render; most of the path's spaces still don't.
  Ruled out: depth bias (no draw uses it), EQUAL-after-prepass depth mismatch (forcing LEQUAL changed nothing), the
  buffer caches (`SWR_VB_FULLCHECK=1`, `SWR_NO_SSBO_CACHE=1`), zero-length vertex streams, occlusion queries (the
  runtime always reports visible). The rest was bug 10.

### Bug 10: most board spaces missing (flow instructions ignored their condition codes)
- Evidence: the target-less pass `9fe02e952fb8622e` is GPU culling, one vertex per board object (80 byte records):
  frustum test, then a distance bucket 0..2, an `atomicAdd` on that bucket's counter (`532b7d100`, 3 words) and the
  record copied into a per-bucket instance list (`53351b700`, 128 slots per bucket). `3247054149f32e6f` then copies
  the counters into 9 indirect draw commands at `532b7d200` (3 meshes x 3 buckets, `count, instances, first, base
  vertex, base instance`); the draw macro reads them and the space shaders (e.g. `b5973422978f2692`) take their
  matrix from slot `gl_InstanceID + base instance` (NVN keeps the base instance in `c0[0x644]`). In a trace the
  counters were `(0, 2, 42)` but every bucket 2 command had 0 instances: most spaces were in bucket 2.
- Cause: the copy loop ends with `ISET.CC RZ, R0 >= N` then `@!P0 EXIT CC.NE` (exit only when all N are done). The
  translator ignored the condition code test of flow instructions and the `.CC` of `ISET`, so the EXIT always ran and
  the last bucket's count was never written. Found with `_work/sdis.py` (a listing from the translator's opcode table).
- Fix (`shader.c`): BRA/EXIT/BRK/CONT/SYNC/KIL/RET test their condition code (`cc_test_expr`, the same flow-test
  table yuzu uses, overflow taken as clear); a flow instruction with a test no longer counts as unconditional (stack
  resolution, dead code, structured if/else); `ISET.CC` and `FSET.CC` set the Z and S flags. Translated shaders are
  cached by their GLSL, so the old ones are rebuilt by themselves.
- Result: the spaces along the paths render, near and far, at 60 FPS.

### Bug 11: button prompts showed the Switch positions with an Xbox pad
- Symptom (playtest): with `pad_buttons=0` (Xbox A = A) the "View Board" and dice prompts showed the four-dot icon
  with the Switch position lit, so they pointed at the wrong Xbox button.
- Evidence: the prompts are characters of the picture fonts `Parts.lyt/Font/bqfont_{small,middle,large}_extension.ffnt`
  (in `romfs/Archive/font~font.nx.bea`, zstd). Each has one BC7 sheet (512x1024, 512x1024, 1024x1024 x2 layers) with
  cells (cw+1)x(ch+1) apart from (1,1), rows stored bottom-up. Glyphs 6-9 are the A/B/X/Y letter buttons, glyphs 2-5
  the diamond with the right (A), left (Y), top (X), bottom (B) button lit; the same order in all three sizes. The
  playtest screenshot's "View Board" icon has the left dot lit (Switch Y).
- Fix (`gpu_gl.c`, `k_icon_sheets`): the three sheets are recognised at texture creation by a sampled hash of their
  guest memory, uploaded decoded (BC7 -> RGBA8 on the CPU, as the BCn fallback already does) and, while the pad is
  mapped by label, cells 2<->5 and 3<->4 are swapped (right<->bottom, left<->top), which is where Xbox A/B/X/Y sit.
  The letter icons already match by label. `pad_buttons=1` keeps the original sheet; a change re-uploads it. Nothing
  of the game's art is added or shipped, the cells are only moved. `SWR_NO_ICON_SWAP=1` turns it off.
- Initial result: the graphics followed the original Switch button assignments. Bug 22 updates the board
  assignments and handles the balloon selector's separate confirm icon. Approach credit:
  mkw-recomp / SavageWindRecomp redraw their games' icon sheets on upload (MIT); this port only moves cells.

### Bug 12: minigame select background black (workaround)
- Symptom (playtest): the "4-Player Minigame" roulette showed on black instead of the blurred board, most of the time.
- Evidence: `SWR_TRACE_ON_FILE=SM_BGM_BD00_MGSEL_ROLL@1200` traced the screen. The background is draw
  `vs bc44ac40d42fc49d / fs 58ee2bd91d125591` sampling a 960x540 R11G11B10F snapshot RT, which held black.
  `SWR_PROBE_FS=974265260d1f959e` showed the copy of the board view (`513010000`, 1152x648) into the snapshot was
  correct (99% non-black). `SWR_WATCH_RT=960x540` then showed the sequence for the new snapshot RT in one frame, all
  on channel 20: created, cleared, copied, **cleared again** (full surface, colour 0, render enable override on).
  Earlier snapshots for other menus get one clear before the copy and are fine.
- Cause: not found yet. The second clear is what the command stream says; why the console keeps the copy (or does
  the copy later) is open. Candidates: CPU-side capture logic that depends on GPU fence/semaphore timing.
- Workaround (`gpu_gl.c`, clear path): a colour clear of an RT whose last write in the same frame was the snapshot
  copy shader is skipped (`SWR_KEEP_DRAWN_FS=<fs>` picks the shader, `0` turns it off). With it the board shows
  behind "Bonus Minigame!", the roulette list and the result banner.

### Bug 13: the background test runner could close a live game (fixed)
- The runner stopped every process named `Recomp` before launch, including an existing play session. It also
  stopped its own process forcibly at the time limit, bypassing runtime shutdown.
- The runner now refuses to start if Recomp is active. It requests a normal exit at the end and force-stops only
  its test instance if the request fails or the instance is still running after five seconds. `-GameDir` lets
  repeat tests use a separate save and configuration while reading the dump in place.
- During the round 3 replay, a second invocation was rejected and the first test kept running. At the time limit,
  the test process handled the close request and exited with code 0.

### Bug 14: Waluigi's initial character preview can distort (fixed)
- With Waluigi already highlighted on entry, large triangles obscure the preview across multiple frames. It
  also occurs with a warmed shader cache and with `SWR_VB_FULLCHECK=1`. Moving right to Yoshi and back to Waluigi
  restored the preview in the traced run.
- The F5 captures show the distortion in the 1232x440 preview render target, before compositing. It is visible
  after draw 31 and grows after draw 33. Both frames use vertex shader `c97c90f30af7f047`, fragment shader
  `f21a173c54461431` and the same vertex attribute formats.
- Reproduced on initial selection with `SWR_CS_SYNC=1`, `SWR_NO_UBO_RING=1` and `SWR_NO_GLQ=1` in separate
  background runs. Reselecting Waluigi restored the preview in each run.
- Paired mesh captures had identical index data for draws 31 through 33. The only differing vertex stream was
  draw 33 slot 13, a 44-byte-stride buffer at `5bef3e600`. On initial selection, 288 of the 369 referenced
  vertices had a finite position component with magnitude over one million, and 5 had a non-finite position
  component. After reselection, all referenced positions were finite and their component magnitudes were below 3.
- The GPU write log recorded three writes to that range on reselection through `cs_apply`, the shared GPU
  buffer readback path. It recorded no overlapping writes before the distorted draw. The three writes came
  from draws using vertex shaders `9d08ac149b01f6cc` and `3ef66eed5c63a8a4` with the empty fragment shader.
- With `SWR_SYNC_SHADERS=1`, all three writes ran on first entry and the preview rendered correctly. While
  shaders were pending on the default asynchronous path, those one-time draws could be skipped. The renderer
  now uses its existing bounded shader wait for draws that write storage buffers, even when they have render targets.
- Verified correct first-entry Waluigi previews in background tests with an empty runtime shader cache and a
  warmed cache. Three shader compiler threads were active in both runs. The rebuilt runtime also resumed a
  Roll 'em Raceway save and reached the turn 1 dice menu in a background replay.

### Bug 15: cached shader jobs looked unfinished in compile traces (fixed)
- Board-load triage needs to distinguish driver time spent loading a binary from time spent compiling source.
  `SWR_CMP_LOG=1` labeled all cache attempts as binary work and omitted the completion line on cache hits.
- The shader worker now identifies cache attempts and logs completion times for successful binary loads and
  source compiles. This fixes the diagnostic output used to correlate worker jobs with presentation gaps.
- The rebuilt runtime reported both completion types during the background board tests.

### Bug 16: first-visit character switching can freeze on NVIDIA OpenGL (fixed on the tested Windows driver)
- The original roster replay recorded a 1.33 s frame gap as three source shader jobs completed. Clearing only
  the runtime shader cache did not reproduce it. Appending a diagnostic comment to those three GLSL sources
  forced a driver cache miss and reproduced a 1.23 s gap with no required-draw wait over 20 ms in that window.
- One in-process worker still produced a 1.09 s gap. Its trace put 756 ms into linking the fragment shader
  (`c47f8e986c9e72e5`); the two vertex links took about 260 and 211 ms. The render context was held up during
  compilation in another context of the same process.
- The existing helper process isolated the compilation from rendering, but routing every job to it caused
  multi-second pauses before the roster. Windows NVIDIA auto mode now queues separable shaders of 48 KiB
  or more for the helper when their draws can be skipped while compiling. The first compiler worker stays
  available for the regular queue. Explicit `shader_process=0` or `1` still selects in-process or full helper mode.
- Superseded by bug 29: every skippable compile now goes to a helper, with more helpers and a rescue path for
  required draws. Full helper mode still sends required compiles to the helper too.
- In a forced-cache-miss background replay, all three shaders compiled in the helper. The same switching
  sequence stayed below 50 ms per frame gap even while the fragment shader took 856 ms. Waluigi's initial
  preview rendered correctly and the title-to-roster replay peaked at 166 ms.
- A clean build with an empty runtime shader cache rendered the initial Waluigi preview and resumed a
  Roll 'em Raceway save through active turn 1 play.

### Esc quit the game on a stray press
- Esc now has to be held 1.5 s (the window title shows "Hold Esc to quit" while it is down). Closing the window and
  Alt+F4 work as before.

### Recompiling with the hints file: slower, not adopted
- Rebuilding `Recomp_code.dll` with `Recomp.hints` (109 addresses) took the board from 60 to ~42 FPS with the GPU
  thread ~25% busy (CPU bound), and fixed nothing visible. The previous DLL stays.

### Controller: Xbox A acted as Switch B
- The XInput mapping was by position (Xbox B = Switch A), so the confirm button was on the right and Xbox A went back.
  New `[Controls] pad_buttons`: 0 (default) maps by label (Xbox A = A confirms), 1 restores the Switch positions.
  Jamboree's four-dot prompts are position glyphs; with `pad_buttons=0` they are swapped to the Xbox positions (bug 11).

### Bug 17: the results star graph had no lines (fixed)
- Owner-confirmed in the 2026-11-26 Roll 'em Raceway playthrough: the Star Graph (finale and results) showed axes
  and grid but no line for any player. Reproduced every time from a turn-10 save (`raceway-finale` in the local save
  library), about 7 minutes of background play to the results.
- F5 trace: four draws, one per player, `vs=c3378efdaffd03aa fs=df003795311b14d2`, 14 vertices, topology 11 (line
  strip with adjacency), and `result rt0: (no change)`. The vertex data was right (one point per turn). The fragment
  shader draws an anti-aliased stroke from flat segment ends and a per-pixel position, which only a geometry shader
  supplies, and stage 4 (geometry, `cfg=41`) was enabled.
- The geometry shader (`6fc84d3a1da6997a`, lines adjacency in, triangle strip out) had three untranslated
  instructions: `VMAD`, `VSETP`, `ISBERD`. They turn the input vertex number 0..3 into a vertex handle. Once they
  were translated, the attribute loads still read vertex 0: `ALD Rd, a[Ra + off], Rv` takes the vertex in `Rv`
  (bits 39-46), and the translator took `Ra` (bits 8-15, RZ here). Every vertex of every segment was vertex 0, so the
  strokes had no area.
- Fix (`shader.c`): `VMAD` and `VSETP` (byte/half selects, signedness, the `.shr7`/`.shr15` scale; fields from
  envytools `gm107.c`), `ISBERD` default mode passes its source through, and a geometry shader `ALD` uses `Rv` as the
  vertex (falls back to `Ra` when `Rv` is RZ, the old behaviour). The shader cache is keyed by the translated source,
  so stale programs aren't reused.
- Result: the graph draws its four lines (flat at 0 stars, then the bonus star step at turn 10). No other
  untranslated instruction was left among the 709 shaders that run used.
- A first guess (the provoking vertex, register `0x5A1`) was ruled out: the game sets it to "last", GL's default.

### Bug 18: black horizontal stripes across the sea at Minigame Bay (fixed)
- Found in the 2026-11-26 minigame review: on the Free Play pier and the minigame list, the open sea behind the pier
  was banded with black rows, denser towards the horizon. The beach view of the same visit was clean.
- F5 trace: the bands appear at draw `vs=01f78bc6b3571c2b fs=5c4e5aab06012d80` (the sea surface) on the 1152x648
  scene target. Its slot 0 is the bound depth buffer (`501400000`) read through TIC format `0x0e` (G24R8) with the R
  component UINT and the swizzle taking R: the stencil, as an integer. The shader does `texelFetch`, tests
  `value & 0x80` and discards where it's set (stencil bit 7 masks the pier and characters out of the water).
- Cause: GL returns the depth from a depth-stencil texture unless `DEPTH_STENCIL_TEXTURE_MODE` is `STENCIL_INDEX`,
  and the translator declared a float sampler. The shader tested bit 7 of the depth's float bits, which flips with
  distance: black rows wherever the bit was set.
- Fix (`gpu_gl.c`): a depth-stencil texture read through a TIC whose first swizzle source is a UINT component is a
  stencil read. The fragment shader key marks that slot as an integer texture (`usampler2D`), and the bind uses a
  texture view of the depth texture with `DEPTH_STENCIL_TEXTURE_MODE = STENCIL_INDEX` (kept per texture, nearest
  filtering). `SWR_NO_STENCIL_VIEW=1` turns it off.
- Result: the sea renders clean on the pier and behind the minigame list. The log notes the first stencil views
  (`gpu: depth-stencil ... read as stencil`).

### Bug 19: motion minigames could not be started (fixed)
- Found in the 2026-11-26 Minigame Bay sweep: Tilt-a-Golf, Night Lights, Hammer It Home, Twist and Sort, Shuttle
  Scuttle, Tiny Triathlon and Pickax Dash (the second row of the "All" list) answer Play with "Use one Joy-Con to play
  motion minigames. Change controller settings?". Yes and No both returned to the minigame card.
- Evidence: the runtime reported controller 1 as a Pro Controller only, with a six-axis sensor fixed at rest, and
  answered the controller applet with "1 player, controller 1" without changing anything. The game calls
  `ShowControllerSupport` from one place (`87f4e94`) with the same arguments (1..1 players, single mode and dual both
  allowed) at boot, on menu changes and on Yes, so the call can't tell that a motion minigame wants a Joy-Con.
  `SWR_TRACE_FN` on the `nn::hid` six-axis functions showed the game takes handles for Handheld and JoyRight at boot
  and reads both every frame through `GetSixAxisSensorStates`.
- Fix (`svc_hid.c`, `kernel.c`, `backend_win32.c`): a single Joy-Con mode for controller 1. It reports style JoyRight,
  device type right Joy-Con, single assignment, the right-connected attribute, its own button LIFO and six-axis LIFO,
  and `IsSixAxisSensorAtRest` false. The six-axis state follows the right stick (orientation matrix, gravity,
  angular velocity and angle, 1/60 s steps), and the right stick button adds a shake. The handheld sensor gets the
  same motion. Turned on by F9 or `single_joycon=1`, by `SWR_SINGLE_JOYCON=1`, by `SetNpadJoyAssignmentModeSingle`
  on controller 1, or when the game allows only single Joy-Con styles; `SetNpadJoyAssignmentModeDual` and F9 turn
  it off. `SWR_NO_SINGLE_JOYCON=1` disables it.
- Two things the first try got wrong, kept here: switching on every applet call that allowed single mode left the
  title screen waiting for L+R (a right Joy-Con has none: SL/SR now stand in). Pushing the handheld sensor twice per
  sample (at rest, then moving, same sampling number) froze the game at boot; it gets one entry per sample now.
- Result: after switching to one Joy-Con, Tilt-a-Golf starts without the prompt. A drops the ball, the right stick tilts the board and the
  ball rolls. Menus and an ordinary minigame (Lumber Tumble) work in this mode with the normal keys.

### Bug 20: the game froze when the audio device stopped taking sound (fixed)
- Found in the 2026-11-26 minigame sweep: during Blame It on the Crane, about 86 minutes into the session, the frame
  rate fell from 60 to 17 and 8 FPS and then stopped. The log's hang report: "the GPU finished everything sent to
  it (the stop is on the CPU side)"; the main thread waited on a light event that thread 86 signals, and thread 86
  waited on the sound system. A native stack dump (`_work/stackdump.exe` + `resolve.py`) of the frozen process showed
  the game's audio thread in `swr_audio_submit_at` (from `audren_update`), sleeping until the output queue had room,
  and the output worker in `host_write`, waiting for the waveOut device to hand back a buffer.
- Cause: the Windows audio device stopped consuming buffers (the likely trigger is the audio endpoint going away
  with no one at the PC, such as a monitor with HDMI/DP audio going to sleep). Both waits had no limit, so the
  device's stall stopped the audio thread and with it the whole game.
- Fix (`audio.c`): a buffer the device holds 250 ms gets `waveOutReset`; still held 500 ms in, or 200 ms of write
  errors, closes the device and opens the default one again. With no device, audio is dropped and a new one is tried
  every 2 s. The game's side waits at most 100 ms without progress, then drops the rest of that packet. Each step
  logs an `audio:` warning.
- Result: `SWR_AUDIO_STALL_AT=50` (pauses the device after 50 s, a stand-in for a dead endpoint) logs "stopped
  taking buffers, reset" 0.3 s later and the game stays at 60 FPS. The old code waits forever at that point.

### Bug 21. The installed runtime still used the old hotkeys (resolved)

- The owner reported that fast-forward did not engage and heard lower-pitched audio after trying the keys.
  The log identified a November 25 build, recorded screenshots from F8, and showed smooth recording starting
  during the session. No speed changes were logged.
- The branch had the new shortcuts, but the prior background tests used rebuilt executables in isolated replay
  folders. The installed game still launched the older runtime. Its F7 shortcut could start smooth recording,
  which can slow the game clock and live audio when the host falls behind.
- Rebuilt and installed the branch runtime with a rollback copy. Verified the installed executable in an isolated
  background replay. F8 logged 2x, 4x and 1x in order, and F7 saved two full-resolution captures.

### Build fixes (the source as shipped didn't build with the bundled GCC 16)
- `plat.c`: missing `#include <math.h>`; `svc_core.c`: `ipc_warn_once` used before its declaration.
- `plat.c`: prebuilt `vp9/win/libvpx.a` calls `_setjmp`, which the UCRT import library no longer exports; a jump shim
  to `__intrinsic_setjmp`.
- The GCC from `Install.bat` had no C++ compiler (the runtime needs it for `bcn/*.cpp`): `tools/get_deps.py gxx` now adds
  conda-forge `gxx_impl_win-64 16.2.0` (sha256-checked) to `deps/gcc/`. This belongs in `tools/get_deps.py`.
- The rebuilt runtime is ~5 MB; the shipped one was ~20 MB because it also had the optional `renderer=vulkan/eden`
  libraries, whose prebuilt archives aren't in this package. `renderer=opengl` (default) is what's used.

### Bug 22: Xbox board shortcuts and balloon destination prompts

- The owner's board turn menu highlighted X for Dice Block and B for Look Around. A and X both opened the
  dice. The balloon destination highlighted the right button even though Xbox A confirmed the selection.
- The board turn menu registers an X shortcut for Dice Block in addition to the usual A selection.
  It registers B for Look Around and Y for Board. Dice Block and Look Around use localized text with inline
  face-button glyphs. The balloon selector uses standalone 64×64 BC4 and BC5 masks for its normal and
  highlighted confirm icons.
- The Windows runtime removes the extra dice shortcut and registers guest X for Look Around for either layout.
  It patches the leading glyph in a copy of each resolved label, preserving the localized text. The hooks
  target the v1.1.0 main and shared board module build IDs. OpenGL rotates the identified balloon masks on
  upload so the bottom dot is filled in both states for Xbox. The Nintendo layout uses the stock texture
  positions. Keeping the guest shortcuts and glyph codes consistent lets the prompt positions update
  during a turn when switching controllers. `pad_buttons=1` forces Switch positions.
- The Windows backend uses SDL3 gamepad types and recent button or deliberate stick activity to select
  the active pad. A board replay and native SDL3 startup are separate from a physical USB/Bluetooth test.
  If an input remapper exposes a Switch pad only as a virtual Xbox controller, the game sees the Xbox layout.

### Bug 23: completed test runs accumulated too much evidence

- The owner found 7,064 images in one Minigame Bay replay. That sweep captured a frame roughly every
  1.3 seconds. The original captures stayed on disk even after evidence was collected. Replay folders
  also kept shader caches and full copies of the locally built code DLL.
- The runner takes screenshots only at requested milestones. Automatic screenshot schedules share a
  per-launch budget. Background frame traces keep draw data and omit images by default.
- Use `tools/dev/finish-replay.ps1` to review and clear captures, caches and optional binary copies from
  a completed replay. The original checkpoints, run saves and logs stay available.
- The save-library replay helper supports sharing binaries from one immutable build snapshot. Each
  replay still gets its own working save, configuration and hints.
- A background validation run wrote one draw trace with zero images. A three-image automated budget
  held with both schedulers enabled, and an explicit F7 request still produced a separate screenshot.
  Opting in to F5 images restored the trace previews.

### Bug 24: uneven playback during Kamek's opening island flyover

- The reported forest scene is in the opening 1920×1080, 60 FPS H.264 movie. The isolated background
  replay reached the same scene. It presented below 60 FPS even with a warm shader cache.
- The CPU emulates VIC by converting each decoded NV12 picture to RGBA before upload. On x86-64,
  the converter now handles eight pixels at a time with SSE2. A byte comparison against the scalar
  path passed for both channel orders and widths from 1 to 1920.
- Across six five-second samples ending about 27–52 seconds after launch, background OpenGL playback
  averaged 53.9 FPS before the change and 58.5 FPS afterward on the same machine with a warm cache.

### Bug 25: intermittent freeze entering Look Around

- The owner's image shows Look Around active on Mega Wiggler's Tree Party, turn 2. The available
  foreground log ended normally and did not contain a matching crash, so the cause is open.
- An isolated Windows OpenGL replay on the same turn opened Look Around, moved the cursor and
  returned to the turn menu repeatedly. The game closed normally. The intermittent stall remains open.

### Bug 26: texture preparation during board entry

- A cold-cache replay selected the first slot of the `galleria-opening` checkpoint. It opened
  Roll 'em Raceway (`bd04`) and recorded a 668 ms
  gap between frames. The GPU thread spent 297 ms on texture work in that frame. That timing includes
  more than untile work, so the full frame is tracked separately from the CPU routine.
- The OpenGL runtime now checks the bounds of a complete GOB row segment run once and copies four
  fixed-size segments per group. Partial groups and truncated sources still use the per-segment checks.
  Tightly packed 2D levels now use one CPU staging allocation and avoid a second copy before upload.
- A standalone comparison matched the previous untile routine byte for byte in 4,000 cases covering
  both GOB layouts, depth slices, odd widths and truncated sources. On the test PC, the median of five
  trials of 500 repeats on one 2 MiB level dropped from 87.7 ms to 49.5 ms.
- In one matched cold-cache pair, the longest frame gap in the 20 seconds after the board archive
  opened fell from 668 ms to 622 ms. Both runs had six gaps over 50 ms. Texture work in the slowest
  frame was 297 ms before and 316 ms after, so the pair does not isolate a board-wide speedup.
- The earlier timing script matched `bd04`. The Galleria party is in the fourth slot of the
  checkpoint's Offline Data menu and opens `bd05`. Use the archive opened on each run to
  identify the board when comparing timings.
- In the original Galleria run, the watchdog sampled a compressed 2D upload, about 32 MB of queued
  GL calls and 14 held guest fence writes. Its 2.4 s timing was for the whole GL batch. The readback
  timeout released the held writes about 3.2 seconds before the next frame, leaving part of the stall
  unexplained. The opt-in trace times each completed compressed 2D upload on the GL thread. It records the
  dimensions, mip level, format and byte count so the delay can be matched to the surrounding frame.

### Bug 27: blocky paving and bright fountain reflections in the Party Plaza flyover

- Reproduced the dark blocks across the paving in the first-visit overview and during the approach to
  balloon departure, on Windows OpenGL with an RTX 4060 Ti. The user's console reference shows regular
  paving and less intense fountain highlights.
- Decode-to-RGBA mode, disabling anisotropic filtering, and forcing shadow comparison to pass all
  left the paving pattern visible. The trace showed a 2048 × 2048 RGBA16F render target sampled through
  a 12-level lighting atlas. Clamping that atlas alone to level 0 restored the paving and lawn shading.
- Pixel readbacks matched the copied source render targets exactly at each checked level. The game builds
  the lower levels with corner-origin, bilinear Fermi 2D blits. For the 2:1 copies it passes `(1,1)` as the
  first sample. OpenGL expects source rectangle edges, so passing `(1,1)` directly shifted the sampling
  footprint one texel on each axis. Each mip was used as the next source, so the
  shift accumulated down the chain. [NVIDIA Fermi 2D sample-mode fields](https://github.com/NVIDIA/open-gpu-kernel-modules/blob/main/src/common/sdk/nvidia/inc/class/cl902d.h).
- The GPU blit now converts the corner-origin position to integer rectangle edges by subtracting the whole
  texels in half a sampling step. The trial reduced the mean error against a 2 × 2 average of the parent
  level to the scale of half-float rounding and restored the paving with lower levels enabled. Removed
  the plaza-specific mip clamp.
- A trial that clamped every cubemap to level 0 darkened the jets. The proper correction is in the Maxwell
  shader translator. `TEX.B` has separate bit positions for the LOD and immediate-offset fields. Reading
  the bound `TEX` positions made the bindless samples use implicit mip selection. The corrected decoder
  restores the encoded levels for the water shaders while leaving ordinary filtering enabled. Translating
  three traced plaza shaders restored 49 explicit LOD samples with zero unsupported instructions.
  [Maxwell texture instruction encoding](https://github.com/envytools/envytools/blob/master/envydis/gm107.c).
- The combined Windows OpenGL build displayed regular brick courses around the fountain in the first
  overhead dialogue and in the departure shot. The basin retained its ripples with less white glare, and
  the jets stayed visible through takeoff. A warm replay reached the island tour. The cold replay
  still recorded multi-second gaps while loading the island scene.

### Bug 28: character preview is blank on first hover (improved, driver-limited)

- On a fresh start, first hover over a character took about 700 ms to show the 3D model. The owner
  reported immediate previews on revisiting characters in the same session. The screenshot shows
  Boo's name and highlighted portrait with an empty 3D preview. The delay is the owner's estimate.
- The screenshot captures the menu update before the model appears. It has no matching input or
  frame timestamps, so whether presents continued through the wait is unknown. The NVIDIA shader
  helper was active in the available playtest log. Bug 16 established that source shader compiles
  could interrupt presents on an earlier runtime, but that fix did not measure time to a visible model.
- Replays on 2026-11-28 (RTX 4060 Ti, driver 610.88) sampled the character select every six presents
  (about 100 ms). Each character's preview needs two separable programs of its own.
- With an empty runtime shader cache but the machine's warm NVIDIA cache, helper compiles took 7-13 ms and
  previews appeared within one sample. The exception was Monty Mole, whose second program missed the driver cache
  and took 817 ms: its preview stayed blank for the whole 460 ms highlight.
- With both caches empty (the driver cache redirected to a new folder with `__GL_SHADER_DISK_CACHE_PATH`), the two
  programs took about 300-380 ms and 800-900 ms. Boo stayed blank for 1.36 s after its name appeared. Its jobs
  queued behind those of the three characters passed on the way, so it took longer than the 0.93 s for Spike, which
  was hovered on its own. The model appeared 0.5-0.6 s after its second program completed.
- The menu kept presenting at 60 FPS throughout. The largest frame gap in the hover window was 258 ms. The skipped
  draw counter (`waiting for shader`) rose by 370 while the previews were blank. The preview draws are skipped until
  their programs are ready. They are not drawn incorrectly, and the frame does not stall.
- Revisits to Boo, Spike, Bowser Jr. and Monty Mole showed the model in the first sample. The programs are kept in the
  runtime cache, so a later launch loads their binaries. The owner's 700 ms estimate matches a cold driver compile.
  The remaining questions are what follows the compile and why the game shows the model about half a second later.
- The half second was mostly queueing. In the old auto mode, each character's two programs waited behind those of
  the characters passed on the way. With the bug 29 change, they compile in parallel helpers. In a cold run the larger
  program still took 760-800 ms in the driver. The first frame drawn with it then stalled for 160-190 ms, and the model
  appeared on the next sample. Boo appeared after 0.97 s (was 1.36 s) and Spike after 0.93 s.
- With the runtime cache filled and the driver cache empty, binaries loaded in 6-9 ms. Each new preview's first
  draw still stalled the frame for 145-256 ms, and the model appeared within about 0.3 s of the highlight. That stall is
  inside the NVIDIA driver. A cold compile takes the same time in-process, and an in-process compile would stall
  every frame. The remaining first-ever delay is the driver's compile time, and later launches use the runtime cache.

### Bug 29: assets briefly black on first Raceway entry (fixed on the tested NVIDIA driver)

- On the first Roll 'em Raceway load, the owner saw multiple assets black for about a second and
  a substantial frame-rate drop. They did not see the same black assets on the volcano board.
  There is no capture of the bad Raceway frames. The board and session conditions remain open.
- In the owner playtest logs, `bd04` opened 113.60 s after launch. Frame gaps of 1,858 ms and 3,801 ms
  followed. The slowest frame recorded 1,753 ms of GPU-thread texture work and 1,626 ms of buffer work.
  These categories include work and waits on the runtime thread. They do not time individual driver calls.
- The count of draws skipped while shaders were compiling increased from 8,965 to 11,421 in the
  five-second sample spanning the end of the longest gap. Those counts identify a candidate for the black assets, but
  do not identify the affected draws or distinguish skipped draws from a texture or material problem.
  The earlier short, cold-shader-cache Raceway resumes (417-500 ms) did not capture the visual symptom.
- Reproduced on 2026-11-28 with a new party on Roll 'em Raceway (`bd04`), using a new background replay
  with empty runtime and NVIDIA driver caches (driver cache redirected with `__GL_SHADER_DISK_CACHE_PATH`).
  In the 20 s after the archive opened there were 38 frame gaps over 50 ms. They included gaps of 1,161 ms,
  2,382 ms, 4,242 ms (3,758 ms of GPU-thread texture work) and 732 ms. The board then appeared with the track surface, tire stacks, pit
  floor and crowd black for about 0.5 s (296.7-297.2 s). The track rendered at 297.2 s and the rest followed.
- 166 shader jobs completed in that window, 130 compiled in the game process and 36 in the helper.
  27 compressed 2D uploads took 20 ms or more, for a combined 5.1 s; the longest took 1,033 ms. Every slow
  upload finished in the same log tick as an in-process source compile. On NVIDIA, a compile in a worker
  context holds up driver calls on the GL thread (as in bug 16), so the upload queue stalls behind the compiles.
- With the machine's warm NVIDIA cache and an empty runtime cache, the same route had four gaps over 50 ms and a
  402 ms maximum. This is consistent with the earlier 417-500 ms Raceway resumes, which also ran with a warm driver cache.
- Full helper mode (`SWR_SHADER_PROC=1`) with both caches empty cut the longest gap to 872 ms, with five slow uploads
  and a 94 ms maximum. However, its three helper processes compiled the 188 programs more slowly. The screen was fully
  black for about 1.8 s and then 4.3 s, and the ground stayed black for another 2 s. It is not a fix as is.
- The owner's session (`bd04` at 113.60 s) recorded 2,456 more skipped draws waiting for shaders across the gap, so
  its runtime cache was also missing programs for that party. Their cache holds 82 of the 188 programs this replay compiled.
  The cause of the gap differs by run, so the volcano-board comparison and both launch orders have not been run yet.
- Fix (NVIDIA auto mode in `gpu_gl.c`): every source compile for a draw that can be skipped goes to a helper process,
  not only programs of 48 KiB or more. Each extra compiler thread feeds its own helper: six on 20 or more
  hardware threads, four on 16, three on 10 and two on 4. Up to nine compiler threads get shared contexts on NVIDIA,
  with three elsewhere. Programs requested by draws of six vertices or fewer (full-screen and post passes) go to a
  priority helper queue, so the image does not stay black behind a long queue. If a draw that cannot be skipped
  needs a program still queued for a helper, a second job compiles it at the front of the in-game queue. The first
  to finish is used. The background pack precompile also runs in the helpers. Compiles for required draws stay in the game.
- Results with both caches empty on the same route, measured over the 20 s after `bd04` opened:

  | Build | Longest gap | Slow uploads | Black frames |
  | --- | --- | --- | --- |
  | before | 4,242 ms | 27 (5.1 s, max 1,033 ms) | track, tires, crowd for ~0.5 s after the 4.2 s freeze |
  | all to helper, 3 helpers (`SWR_SHADER_PROC=1`) | 872 ms | 5 | fully black ~1.8 s and ~4.3 s |
  | skippable to helper, 4 helpers | 859 ms | 3 | fully black ~1 s and ~3 s (FIFO queue) |
  | + full-screen priority | 914 ms | 3 | ground ~1.3 s, tires as silhouettes ~2 s |
  | + 6 helpers, required-draw rescue (final) | 559-573 ms | 0-2 (max 66 ms) | ground ~1 s, one or two frames at a camera cut |

- The 860-910 ms gaps in the intermediate builds came from a required draw waiting for an 810 ms cold compile during
  the camera transition. The baseline had a 900 ms gap at the same point. With the rescue, the title screen's 3.6 s
  pause became a 453 ms gap. A required draw had waited out the 3 s limit for a shader queued behind the burst.
- With warm runtime and driver caches, the final build's Raceway entry had four gaps over 50 ms and a 393 ms maximum.
  The earlier build had 402 ms. All 188 programs loaded from the runtime cache.
- Precompiling the owner's 2,001-program pack with an empty driver cache, which happens after a driver update:
  the old build ran at 0.4-2.6 FPS for the whole 150 s test with a 4.6 s maximum gap and never finished. The fix
  stayed at 52-60 FPS and finished in 81 s.
- Each helper process uses about 130 MB and starts on its first job. After a cold board, six helpers add about 800 MB.
- Shader preloading across runtime updates: the runtime now also saves each shader's translation inputs in
  `shader_cache/shader_inputs_v1.bin`. Those inputs are the guest code, the stage, the attribute, texture and
  render-target masks, the GS vertex count, whether a GS is bound, and the constant-buffer words the translator
  read for jump tables. At startup the records are translated with the current runtime, about 270-300 ms for 600
  records at 2 ms a frame. Programs with no binary are precompiled in the helpers. This covers translator changes,
  which made the GLSL pack's keys useless.
- Test: one run on the cold route recorded 588 records (2.8 MB; the GLSL pack is 22 MB). A new replay with only that
  file and empty caches translated all 588 in 299 ms and had them compiled by 26 s. At Raceway entry all 186
  programs came from the binary cache, matching 100%. The board was correct from its first frame, with no black
  ground or silhouettes. With all caches warm, the 603 records all matched existing binaries and the entry peaked at 392 ms.
- Frame gaps on that first entry stayed at 0.8-1.1 s, similar to a fully cold entry. With NVIDIA's own cache empty,
  each binary load in the game process took 20-36 ms on average and up to 710 ms. With a warm driver cache the same
  loads took about 4 ms. Two attempts to warm that cost ahead of time were measured and dropped. Loading each binary
  once in the helper did not change the game's load times. Loading it once in the game during the background
  precompile did not either: the board-time loads still totaled 5.5 s.

### Bug 30: the FPS counter read 60 with the 30 FPS limit (fixed)

- Owner playtest: with the FPS limit at 30 the game visibly ran at 30 FPS, but the top-left counter stayed at 60.
- Cause: the counter counted game frames. The 30 FPS limit keeps the game at 60 steps a second and skips every
  other image, so the game frame count didn't change.
- Fix: the counter counts images put on the screen (window swaps), the same figure as "window swaps/s" in the
  log's performance line. Frame generation's extra images count too, since they reach the screen.
- Check (background test): the counter read 61, 30, 90, 64 and 96 FPS at the 60, 30, 90, 120 and unlimited limits.

### Bug 31: incomplete game data closed the game with only "svcBreak" (fixed, issue #32)

- Report (issue #32, v1.0.2 started from RecompLauncher): the game closed with code 1 after 7 s. The log tail shows
  the game open its romfs, read the header and the four tables at 0x50, 0x5c, 0xb0 and 0x6e4, then call
  `IApplicationFunctions` cmd 22 (SetTerminateResult) with 0x2a2 (2162-0001) and svcBreak.
- Cause: the romfs folder was not the game's whole data. The runtime builds the tables from the folder, so the
  offsets give its shape: dir hash 3 slots (2 folders), dir table 0x54 bytes (one subfolder, a 33-36 character
  name), file hash 397 slots (about 390-397 files). A complete copy has 24 folders and 1539 files. The game misses a
  file it needs and stops itself; nothing said why.
- Fix: `romfs_check` (`runtime/svc_fs.c`) checks the top-level entries every copy of a known game has (for
  Jamboree `Archive`, `movie`, `nro`, `stream`, `boot.nbinit`, `ac.nx.archiveconfig`). When any is missing, the log
  warns at startup with the folder and file counts, and the svcBreak closing message names what's missing and says
  to set the game up again. Complete data is unaffected; unknown games and `romfs.bin` images are not checked.
- Check (background tests): a romfs with only `Archive` and `nro` (junctions to the owner's dump) reproduced the
  report exactly (same reads, SetTerminateResult 0x2a2, svcBreak at 2 s) and closed with the new message listing
  `movie, stream, boot.nbinit, ac.nx.archiveconfig`. The complete dump loaded without the warning and ran 25 s.
### Bug 32: old RecompLauncher versions cut setup off after 5 minutes (fixed: setup says to update)

- Owner report and the owner's own install: RecompLauncher showed "That Copy Didn't Work: Its setup step took too
  long." The launcher was 0.90.0-beta.64. Its trail log and the install folder showed the dump unpacked, then the
  compile stopped at 96 of 554 objects about 5 minutes after the step started, and everything had gone into a
  folder literally named `{data}`.
- Cause (RecompLauncher source at its tags): up to beta.67 a setup step had a `timeout` that defaulted to 300 s
  (`profile.rs`, `lib.rs` `run_prepare`); beta.68 removed it (current docs: no limit, stopped only after an hour
  without output). `{data}` and `RECOMPLAUNCHER_DATA` came in beta.66, so beta.64-65 passed `--data={data}` as is.
  Our build takes 10-30 minutes, so those versions can't finish it. Current schemas reject a `timeout` key, so the
  manifest can't ask the old ones for longer.
- Fix: `prepare.py` stops at once with "This RecompLauncher (<version>) is too old to set up OpenJamboree ...
  Update RecompLauncher to 0.90.0-beta.68 or newer, then press Set Up again." For a literal `{data}` it stops before
  writing anything; for `RECOMPLAUNCHER_VERSION` below beta.68 it stops only when a full recompile is needed. The
  start screen's own builds (`OPENJAMBOREE_START_SCREEN=1`) are exempt.
- Checks: the version test over beta.64-70, 0.95.0-beta.1, 1.0.0, unreadable and missing versions. Runs of
  `prepare.py` imitating beta.64 (`--data={data}`, no version) and beta.67 each stopped in under a second with the
  message as the last line and wrote nothing; imitating beta.70 it went on to the recompile. The start screen builds.

### Bug 33: setup refused a copy only after unpacking it, without saying its version (improved, issue #34)

- Report (issue #34, game713, `.nsp`, Windows 10): "This copy has game code OpenJamboree does not support yet
  (exefs/main f474d60da145ba0b)". Its package said `0100965017338000 v0 Application, no update`, the same title and
  title version as the supported copy (display version 1.1.0, `exefs/main` 3d58c3215ca0e8e8). So it is either another
  build of the base game (Nintendo can replace a base game's code without changing its title version) or a modified
  copy; the message couldn't tell which, and the player had waited through the 5.3 GB unpack before seeing it.
- Change: `OpenJamboree info` also prints each game's display version (control.nacp) and the SHA-256 of its
  `exefs/main`, read from the package without unpacking. `prepare.py` refuses an unknown code at once from those, and
  every refusal names the version: "Your copy is version X of the game (code ...); OpenJamboree supports 1.1.0 only."
  followed by "Other versions are not supported yet ..." or, when it says 1.1.0 with other code, "it may be modified or
  damaged: dump it again". `extract` writes `control.nacp` beside `exefs/` and `romfs/`; for a folder,
  `control.nacp` or `control/control.nacp` in it is read.
- Checks: `info` on the owner's `.nsp` printed version 1.1.0 and code 3d58c321... in 1 s. With the supported list
  emptied, `prepare` refused that `.nsp` in 1 s with the new message and wrote nothing; with the real list it went on
  to unpack (with `control.nacp`, read back as 1.1.0) and recompile. The 1.0.0-style and unknown-version messages were
  checked as text.
- Open: which version game713's copy is. Asked on the issue; supporting another base build would need its code
  checked against the port's version-specific fixes.

### Bug 34: crash 3 s after start on AMD graphics (cause found in the compute readback; fix to be confirmed)

- Report (issue #32, game713's log): complete dump (24 folders, 1539 files, same `main` size), AMD Radeon RX 9070,
  driver 26.11.2, OpenGL 4.6. About 30 ms after a DMA copy at 2.88 s: `Crash at host pc=00007ffd28634047, access to
  000000000001001b`, no game thread and no game function, so it was on a runtime thread inside a DLL, most likely the
  AMD OpenGL driver. Their log also shows `shader_thread=0`. AMD graphics have never been tested here.
- Change: the crash report names the program file and offset (`in atio6axx.dll +...`), says whether it was a game
  or a runtime thread, and what the OpenGL thread was running (the queued call and the GPU thread's wait). A crash in
  a known graphics driver DLL tells the player "The game crashed inside the graphics driver (<dll>). Update the
  graphics driver ..." instead of only "invalid memory access". `SWR_CRASH_TEST=driver` reproduces one (section 4).
- Check (background, RTX 4060 Ti): `SWR_CRASH_TEST=driver` logged `in nvoglv64.dll +6f0a89, on a runtime thread`,
  `OpenGL thread: ... (glGetIntegerv)`, and the driver message.
- Open: the cause. Needs a log from this build on the AMD card, or AMD hardware to test on. Asked on the issue.
- Lead (2026-12-04): the address read, `0x1001b`, is tiny and odd, far from any memory the game or runtime has. That
  is what a driver does when a draw's vertex attribute or index read has no buffer behind it: it takes the offset
  into the buffer for a memory address. In `gpu_gl.c` that could happen if `buf_cached` gives back no buffer (it
  returns 0 when its staging copy can't grow) and the attribute is still set up, or if the buffer bound when an
  attribute is set isn't the one we made. Not confirmed: nothing showed it on NVIDIA.
- Guard (2026-12-04): a vertex attribute whose buffer couldn't be made is turned off (a constant 0,0,0,1) and an
  indexed draw without its index buffer is skipped, each logged (`gpu: vertex attribute N: no buffer could be made
  ...`). A check asks the driver which buffer is bound each time an attribute is set up and before each indexed draw,
  binds ours again if it differs and logs it (`gpu: vertex input check: ...`). Each check waits for the GL thread, so
  it runs only for the first 20000 checks and only on non-NVIDIA cards (`SWR_VA_CHECK`, section 4). Check
  (background, RTX 4060 Ti, `SWR_VA_CHECK=1`, 45 s through the intro, 11755 draws): no mismatch found and no
  attribute without a buffer; frame rate the same as with `SWR_VA_CHECK=0` in the same folder. If an AMD log shows
  either message, that's the cause; if AMD still crashes with neither, the cause is elsewhere.
- Second report (issue #32, pretoleane, 2026-12-05, a 1.0.3 log): AMD Radeon RX 7800 XT, Adrenalin 26.11.2,
  Windows 10, default settings (`shader_thread` on, so not that). The same crash: the same address `0x1001b` and the
  same instruction (host pc ending `...4047` in both logs), now reported as `in atio6axx.dll +714047, on a runtime
  thread` and `OpenGL thread: ... in a batch for 38 ms (call at runtime+acf00), the GPU thread waits on it for 38 ms
  (glGetBufferSubData)`. `runtime+acf00` in the 1.0.3 release runtime is `q_sync_ex`, the queued synchronous call, so
  the driver crashed inside `glGetBufferSubData`. "video driver messages: none": the driver reported nothing first.
- Which readback: three places call `glGetBufferSubData` (compute results in flight `cs_complete`, the pending
  compute results `cs_flush_pending`, texture reads `gl_teximage_n`). A background run that logged each one showed the
  first readback of the game is `cs_complete` (269312 bytes of compute results) at about 3 s, beside the same
  `dma: lin->lin ... remap=1(34444)` clear seen right before both AMD crashes. So the AMD driver crashes on the first
  read back of compute results, not on a draw; the vertex input guard above doesn't cover it.
- Fix (2026-12-05): every buffer readback goes through `gl_buf_read`. Outside NVIDIA it maps the buffer for reading
  (`glMapBufferRange`, `GL_MAP_READ_BIT`), copies the bytes and unmaps it, a different path in the driver;
  `glGetBufferSubData` stays the fallback if the map fails (logged) and the path on NVIDIA. The log says which is used
  (`gpu: buffers are read back with ...`); `SWR_GL_READBACK=map` or `=get` picks one on any card (section 4). Check
  (background, RTX 4060 Ti, 65 s through the intro flyover with each): `map` and `get` both drew the flyover right at
  57-60 FPS, no map failure logged. Not confirmed on AMD: if it still crashes there, the crash report will name
  `glMapBufferRange` or the next call, and the next step is to stop reading compute results back on AMD at all.
- 1.0.4 result (issue #32 pretoleane, issue #47 game713, 2026-12-05): the same crash, `atio6axx.dll +714047`,
  address `0x1001b`, now inside `glMapBufferRange` (`call at runtime+ad780` is `q_sync_ex` in the 1.0.4 runtime). Two
  different read calls crash at one driver instruction, so the fault is in the driver's handling of the staging
  buffer the GPU copied the results into, not in the read call.
- Legion Go (owner's, Ryzen Z1 Extreme, Radeon 780M, Lenovo driver 25.10.20, 2026-12-05): 1.0.1-era and 1.0.4
  runtimes both run without the crash, through the first readback and compute in game. AMD's 26.11.2 package refuses
  the device (error 182, OEM lock) and forced onto it ends in Code 43, so the crash isn't reproduced locally; the
  driver version (26.x) is the likely trigger.
- Fix 2 (2026-12-05): outside NVIDIA the compute staging buffers are made with `glBufferStorage` (read, persistent,
  coherent), mapped once when made, and read with a `memcpy` once their fence has signaled (`cs_complete`), or after a
  fence and wait made on the spot (`cs_flush_pending`): no driver call on the read. A new buffer is made on growth
  (fixed storage). If the map fails it says so and falls back to the driver call. The log says which
  (`gpu: compute results are read back ...`); `SWR_CS_READBACK=persistent` or `=call` picks one (section 4). Check
  (background, RTX 4060 Ti): forced `persistent` 70 s through the intro to the Raceway flyover at 58-60 FPS, drawn
  right; default (`call` on NVIDIA) 45 s, unchanged. Legion Go: see the playtest log.
- Also added for the next report (owner's list, 2026-12-04), see section 3 "Diagnostics for bug reports": the log
  header, `Jamboree.prev.log`, `setup.log`, the pre-filled report form, the video driver's own messages, the one-time
  untested graphics note and the opt-in crash dump.

### Bug 39: after changing the picture shape, the 3D view stayed squeezed or stretched (fixed)

- Evidence: owner screenshots on Mega Wiggler's Tree Party. After switching the new Aspect ratio setting back to
  16:9 (console) in F1, Mario looked thin and more of the board showed at the sides, until the camera next changed
  (the turn menu could stay like that for a long time). The same happened the other way after switching to 21:9.
- Cause: the game reads the aspect ratio only when it sets a camera up. The perspective setter (0x884CDD4: camera,
  fovy, aspect, near, far) bakes it into the camera's matrix, while the window stretch changed at once.
- Fix: every camera move goes through 0x884CA80 (view x projection). A hook at its entry rebuilds a perspective
  camera (kind +480 = 0) through the setter when its stored aspect (+472) came from the setting but isn't the
  current one. The runtime marks the values it hands out by their two lowest bits (10, a change under 1e-7), so the
  game's own ratios (render-to-texture cameras, for example) are left alone. Checked in background play: 16:9 to
  32:9 and back on the board, Mario and the board at the right shape two seconds after each switch.

### Bug 40: the HUD and menus were stretched with a wide aspect ratio (fixed)

- Evidence: at 21:9 the HUD was about 1.3x too wide, at 32:9 2x. Fl4sh's emulator mod "Adjusted HUD" sets the
  boot-time BaseWidth setting (0x852AA70, param flags byte changed from 3 to 20 so the settings file doesn't override
  it); that works only from boot and the flags change crashed at boot here when given another value.
- Cause: the HUD and menus are drawn by one orthographic camera of the same class (kind 3, +-960 x +-540), made
  once at boot by 0x885B070 from BaseWidth/BaseHeight through 0x884D37C and never rebuilt.
- Fix: a hook records that camera's address, and the runtime widens it to +-540 x aspect while the game runs
  (projection +192, inverses +256 and +384, view x projection +320, rect +448, aspect +472), changing only values
  equal to the current half-width or its inverse and only while the rect is still a symmetric 1080-high one. The
  HUD keeps its shape, centred in the 16:9 area, and follows F1 on the next frame (log line `HUD camera: 1920 ->
  2520 wide`). Widescreen HUD off in F1 (`wide_hud=0`) keeps it stretched.

### Bug 38: the balloon map runs at 43-50 FPS (investigated, not fixed; older than local multiplayer)
- Symptom (owner, 2026-12-07, RTX 4060 Ti, i7-13700F): 60 FPS on the title, menus and Plaza, then 40-45 FPS from
  the Hot-Air Balloon map (Mario Party, minigames, Bowser, Koopathlon) on, at any resolution (100% gave 43-51 too).
- Evidence: background replays from `raceway-turn-02` to the balloon map (~1260 draws, ~134k methods per frame).
  Each run settles at either 60 or 48-50 FPS and stays there: the multi-controller branch 2 of 3 runs slow, `main`
  2 of 3, the reference build from 84a1534 (2026-11-26) 1 of 3. Not the second controller (a run with
  `SWR_VIRTUAL_PADS=1` held 60, one without dropped to 48), not P/E cores (P-cores only was slow once in three).
  With `fps_limit=0` every run (4 of 4) was 47-50: the game misses its 60 Hz vsync slot about one frame in five,
  and the present limiter (`vi_show_addr`, its own 60 Hz clock) sometimes lands in a phase that hides it.
  `profile=1`: the game threads mostly wait (49k active of 2M samples), so it isn't CPU bound; GPU time of a frame
  reads 14-25 ms, most of it one 1920x1080 pass (`rt 519c40000`, fd6) whatever the resolution.
- Next: find what the game waits for each frame on this screen (the GPU fence/semaphore vs the vsync event) and why
  that 1080p pass costs 10-14 ms; see next steps.

### Bug 37: button prompts showed player 1's controller layout for every player (fixed: they follow the player who pressed last)
- Symptom (owner, after bug 36): with player 1 on a Switch controller and player 2 on an Xbox controller, the
  four-dot prompts kept the Switch positions on player 2's turn.
- Cause: the prompt swap (bug 11) works on the game's shared button icon font sheets, which every player's prompts
  use. With one controller per player, `win_gamepads_poll` took the icon layout from player 1's gamepad only.
- Fix: the icons follow the gamepad pressed last (`active_pad` in `runtime/pad_win32.c`); on the board that is the
  player whose turn it is, from their first press. They pass to another player only after the one who has them has
  been idle for 1 s, so players pressing together in minigames don't re-upload the icon sheet every frame. Log:
  `input: button icons follow player N (Xbox|Nintendo layout)`. Limit: one shared sheet means one layout on screen at
  a time; a prompt shown before the turn player presses anything still has the previous player's layout. Showing
  each player's layout on their own prompts at once would need the game's turn/player data at draw time.
- Check: builds; background runs ignore real pads, so the mixed-controller check is part of owner check M20 (local
  multiplayer confirmed by the owner 2026-12-07; mixed-layout prompts not reported on separately).

### Bug 36: several controllers all played as player 1 (fixed: one controller per player)
- Symptom (owner): with two or more controllers paired, the game treated them as one player. Every pad drove
  controller 1, so local multiplayer needed one shared controller.
- Cause: `runtime/pad_win32.c` opened up to 8 SDL3 gamepads but merged them: the one pressed last became the
  "active pad" and fed `g_pad`, and `svc_hid.c` wrote only npad No1 (plus Handheld) as connected; No2-No8 always
  carried empty, disconnected states. The controller applet HLE (`kernel.c`) also always answered "1 player".
- Fix, after mkw-recomp's `runtime/input/input.c` (MIT, https://github.com/adriadam10/mkw-recomp; NOTICE.txt): one
  gamepad per player. A new gamepad takes the first player without one, in connection order, and keeps it while it
  stays connected; player 1 also keeps the keyboard. `win_gamepads_poll` returns each player's state and a mask of
  players with a controller (`g_pad_player`, `g_pad_players` in `rt.h`). `hid_update` sets up No2-No8 for those
  players as connected Pro Controllers (Joy-Con pair when the game doesn't take a Pro Controller, like No1),
  pushes their buttons and sticks into the full-key and Joy-Con-pair LIFOs and an at-rest six-axis state, and
  clears the style and signals the npad's style event when a controller leaves. Losing window focus keeps players
  connected and only mutes their input. The controller applet answers with the number of players with a
  controller, at most the game's maximum (Jamboree asks for "4..4" after 4 is picked on "How many people will play
  on this system?"). Without SDL3, XInput user index N is player N+1.
  `multi_controller=0` (`.ini`, start screen Settings > Controls) restores the old single-player behavior: every
  controller plays as player 1 and the one used last counts. Linux (X11) still has one player.
- Check (background, `raceway-turn-02` checkpoint, 4 picked on "How many people will play on this system?"): with
  `SWR_VIRTUAL_PADS=3` the four player cards each show a controller with its player lights (1-4) and the game goes
  on to the four-player "Change guest settings?" screen. Without, only card 1 has a controller and the game stays
  on the count screen. Owner check M20: the owner confirmed with physical controllers that each one plays as its own
  player (2026-12-07).

### Bug 35: players with the launch build (1.0.0) couldn't set up (fixed: setup applies the 1.1.0 update)

- Evidence (RecompLauncher reviews of 1.0.2, 2026-12-04, from before the new logs): both "Plays great" reviews say
  they had to install the 1.1.0 update first ("precisa do update 1.1.0", "Install game v1.1.0 update! Perfect!").
  Four "Won't run" reviews: "It does not get the NSP" (RTX 4080 SUPER), "Won't run with both the NSP and XCI, nor
  extracted folders, prompts me for the prod.keys" (RTX 4070), "An error occurred while opening, SVC Error", and
  "Game won't boot ... something was trying to write to somewhere it shouldn't" (Radeon RX 9070 XT, the crash report's
  invalid memory access). Issue #34's unknown code `f474d60da145ba0b` fits the same story.
- Cause: the port is made for the code 1.1.0. The owner's copy is a later base game that already has it (title
  version 0, display 1.1.0), so setup only ever accepted that and threw updates away (`--base-only`). Copies of the
  launch build (1.0.0) get 1.1.0 from an update, so every one of them was refused, with or without the update. Issue
  #32's romfs (2 folders, about 395 files) also looks like an update's romfs unpacked on its own (an update only
  carries the changed files).
- Fix: setup reads the code of the base game and of every update in the picked files (`info`), builds from the base
  alone when its code is known, else applies the update whose code is known (base + update, `--patch-version`), and
  only then refuses, saying what to add ("Your copy is version 1.0.0 ... Add the game's 1.1.0 update ..." or "the
  update in your files is 2.4.0 ... add the 1.1.0 update itself"). Code is also known by its NSO build ID
  (`5a7a5826...`). The start screen has "Add the 1.1.0 update..." under a picked file, and `recomplauncher.json` an
  optional `update` input (`--update=`), valid against the launcher's schema (0 errors).
- Checks: the owner's 1.1.0 `.nsp` still goes straight through (base only). With a stand-in for the unpack tool that
  reported a 1.0.0 base: no update refused with the add-the-update message; a 1.1.0 update (the owner's code) was
  applied (`--patch-version=65536` with both files); a 2.4.0 update alone was refused; 1.1.0 and 2.4.0 together picked
  1.1.0. The Game files page was drawn with the new row (`OPENJAMBOREE_SHOT`).
- Folders: an update is applied while unpacking a package, so a picked folder can't take one. A 1.0.0 folder is
  refused with "A folder can't take an update: pick your game's .nsp or .xci instead, and add the game's 1.1.0
  update ..., or unpack the game again with the 1.1.0 update applied", and an update passed with a folder is noted
  as not used.
- Open: no real 1.0.0 copy or 1.1.0 update here, so the update's code is assumed to match the 1.1.0 base's (same
  display version); if it differs, setup refuses it with the version named and the log says why. Players whose
  console only has the newest update (2.x) can't get 1.1.0 from the eShop anymore; that needs the 2.x code supported
  (issue #24). The RTX "won't run" reviews most likely were 1.0.0 copies; the keys prompt for folders came from the
  launcher's shared keys, replaced by per-game keys in 1.0.3 (#35). The RX 9070 XT review is the same crash as issue
  #32 (bug 34): AMD remains untested.

### Bug 41: random crashes on Apple Silicon only (fixed: real acquire/release in the recompiled code)

- Evidence: the first macOS runs (M4 Pro, background mode) crashed in 2 of 4 starts within 6 s, at different
  places: a call to address 0 from `nn::bezel` code (`lr=8993680`) and a load through a pointer made of random
  bytes (`2c32851a212d8755`) on another thread. The same build without a window ran longer without crashing, so
  it depended on timing.
- Cause: the recompiler wrote LDAR/LDAPR as a plain `volatile` load, STLR as a plain store followed by a full
  fence, and DMB LD as a compiler-only barrier. On x86 the hardware orders those anyway, so Windows and Linux never
  saw a problem. Apple Silicon reorders memory like the Switch: a store-release could become visible before the
  writes in front of it, so another core saw a lock released or a queue entry published with its data not yet
  there. `cpu.h` already had `LDAR_`/`STLR_`/`DMB_LD` for arm64 hosts, but `a64.py` didn't use them.
- Fix: `a64.py` emits `LDAR_`, `STLR_` and `DMB_LD` (32,553 sites in Jamboree's code). On x86 they compile to the
  same instructions as before (a `mov` load; a store with a full barrier); on arm64 they are `ldar`, `stlr` and
  `dmb ishld`. After the recompile: 6 runs of 15 s and one of 25 s without a crash. The game code is recompiled
  once on every platform because the generated C changed.

## 3. Features added

- macOS on Apple Silicon (in development, branch `feat/macos-arm64`): the recompiler builds the game with clang
  into `Jamboree_code.so` and an arm64 runtime (`--backend sdl`, the default on a Mac; `headless` also builds). The
  `sdl` backend (`runtime/backend_sdl.m`) opens an SDL3 window with a Metal layer, reads the keyboard and SDL3
  gamepads with the same keys and button positions as Windows and Linux, holds Esc 1.5 s to quit, and shows the
  startup screen and the CPU-side image path with Metal. Audio goes through SDL2 (Homebrew's `sdl2-compat`), Opus
  and VP9 through Homebrew's static `libopus.a`/`libvpx.a`. The platform layer (`plat.c`) handles 16 KB pages,
  timed condition waits, the signal context, the sampling semaphore and dialogs (`osascript`, never in background
  mode) the macOS way. `tools/dev/run.sh` is the macOS `run.ps1`. No GPU renderer yet: see section 8.
- Widescreen (F1 Graphics: Aspect ratio, Widescreen HUD; `aspect_ratio=`, `wide_hud=`): the game still draws
  its 16:9 image, with wider cameras, and the window shows it stretched to 16:10, 21:9, 32:9 or the window's own
  shape. The recompiler turns the game's 16:9 constants into reads of a live value (`nxloader.TUNE_SITES`, checked
  against the original words of 1.1.0; sites from Fl4sh's 21:9 mod), cameras follow a change on the next frame
  (bug 39) and the HUD camera is widened by the runtime (bug 40). Code and runtime must match: `RtAPI` gained
  `tune`, so the code ABI is 2. A higher resolution scale keeps a wide picture sharp.
- Diagnostics for bug reports (bugs 33-34, issues #32 and #34):
  - Log header (`main.c` `log_header`): `system:` Windows build (and Wine), CPU, threads and RAM; `build:` the
    OpenJamboree release, game version and code from `openjamboree_build.json`; `started by:` RecompLauncher and its
    version or not; `settings changed from the defaults:` every `.ini` value that differs, without paths or names.
  - The previous run's log is kept as `<name>.prev.log` (`plat.c`), so starting again after a crash keeps its log.
  - `prepare.py` writes `<data>/setup.log` (and keeps `setup.prev.log`), with a header, each step and every line,
    and the traceback of an unexpected error.
  - Start screen **Report a problem** opens the issue form with `version`, `gpu` (the game log's `OpenGL:` line, else
    Windows' first display adapter) and `windows` filled in from the link, and shows the log in Explorer
    (`Jamboree.log`, else `setup.log`). The form explains `Jamboree.prev.log`, `setup.log` and crash dumps.
  - The video driver's own error and warning messages (GL debug output, notifications switched off at the driver):
    the first 20 errors and high or medium warnings go in the log, performance notes are only counted (NVIDIA sends
    "shader recompiled based on GL state" all the time), and the crash report gives the count and the last one.
    `SWR_GL_DEBUG=0` turns it off.
  - On graphics that aren't NVIDIA the log says it is untested, and the player gets a one-time note (a message box
    on its own thread that doesn't stop the game, once per graphics card, never in background tests).
  - `crash_dump=1` (`[Debug]`, off by default) writes `crash_<date>.dmp` next to the log on a crash: a minidump with
    the threads' stacks and registers and the program files loaded, no heap and none of the game's memory. It is
    the fallback when the log can't explain a crash; every crash report without it says how to turn it on.
  - Checks (background, RTX 4060 Ti): the header read `Windows 10.0 build 26300, 13th Gen Intel(R) Core(TM)
    i7-13700F, 24 threads, 31.8 GB RAM`, `OpenJamboree dev, game 1.1.0 (code 3d58c3215ca0e8e8)` and the changed
    settings; a second run kept the first as `Jamboree.prev.log`; a normal run logged no driver noise once
    performance notes were only counted; `SWR_CRASH_TEST=driver` with `crash_dump=1` wrote a 168 KB dump and logged
    it; `setup.log` held the whole refused-copy run and, for a simulated exception, its traceback and the plain last
    line. The untested-graphics note couldn't be seen on NVIDIA; the report form's values were checked against the
    registry and log (`NVIDIA GeForce RTX 4060 Ti/PCIe/SSE2, 4.6.0 NVIDIA 610.88`, `Windows 11 26H2 (build 26300)`)
    without opening the browser.

- Hotkeys tab in the F1 menu (`settings_ui.c`): the function key actions (screenshot, FPS limit, trace, record,
  full resolution capture, fast-forward, normal speed, Pro Controller / one Joy-Con, fullscreen), each with its key.
  Enter or A waits for a new key (Esc cancels, Backspace leaves it unbound), Left / Right step through the keys, and a
  key already used by another action swaps with the old one. Bindable: F2 to F12, Insert, Delete, Home, End, Page
  Up, Page Down, Pause, Scroll Lock (none of them game keys). F1 stays the menu's key. Saved as `key_*` under
  `[Hotkeys]` in the ini. Both backends map their key codes to `HK_*` and run `hk_action()`; the X11 backend also
  gained the one Joy-Con key. New action: normal speed (F10), `swr_speed_normal()` in `main.c`.
- The OpenJamboree logo (`docs/art/logo-512.png`) is the start screen's mark and the icon of `OpenJamboree.exe`
  (`launcher/app/icon.ico`) and of the game: `recompiler/switchrecomp.py` compiles `runtime/icon/openjamboree.ico` into the
  Windows runtime as icon resource 1 with `windres`, which the win32 backend already loads for its window, so
  `Jamboree.exe` shows it in Explorer, on its window and on the taskbar.
- `OpenJamboree.exe` start screen (`launcher/app`, laid out like mkw-recomp's launcher): Play, the controller,
  Settings (the main `.ini` options in three tabs), Game files (pick the `.nsp`/`.xci` or folder and `prod.keys`, then
  Set up or Build again with progress and details), Tools (back up saves, open the saves, game folder and log, desktop
  shortcut, update check, report a problem) and Quit. A newer GitHub release is offered at the upper right, the game
  files' state at the lower left. Mouse, keyboard (arrows, Enter, Esc, Q/E, F11) and XInput controller (D-pad, A, B,
  LB/RB). `--play` starts the game without it. A checkout is an install: `launcher/build_launcher.ps1` puts the exe in
  the project folder and the game goes in `recompdata/`.
- `tools/dev/playtest-build.ps1` builds the current Windows OpenGL checkout and updates `recompdata/game/Jamboree.exe` only
  after a successful compile. It stages the executable if the game is in use and keeps one rollback copy.
  Use `-ApplyPending` after closing the game. The developer guide describes the separate bundled launcher update.
- Shader inputs file (`shader_cache/shader_inputs_v1.bin`, bug 29): every new Maxwell shader's translation
  inputs are saved. At startup they are translated with the current runtime, and anything missing from the binary
  cache is precompiled in the background. Shaders seen before therefore don't load cold after a runtime update
  that changes the generated GLSL. The file holds guest shader code, so it stays local like the rest of `shader_cache`.
- `game_dump=` (new `[Game]` section in the game's `.ini`): exefs and romfs are read from the user's own extracted
  dump where it is. Saves, `sdmc` and fonts stay in `<name>_data/`. If neither `game_dump` nor `<name>_data/` has
  `exefs/main`, a folder picker asks for the dump (3 tries, then a clear error). The dump's `main.npdm` program id
  must match the recompiled code's title id.
- `switchrecomp.py --link`: recompile without copying exefs/romfs (5.4 GB), writes `game_dump=` into the `.ini`.
- Motion minigames (bug 19): **F9** switches controller 1 between a Pro Controller and one Joy-Con (R) held on its
  own, saved as `single_joycon=0/1` in the `.ini`. As one Joy-Con, the right stick (IJKL keys, or the mouse in mouse
  mode) tilts the controller up to about 60 degrees and the right stick button (**O** on the keyboard) shakes it.
  L/R press the Joy-Con's SL/SR, and the d-pad (arrow keys) moves its stick. When the game holds it sideways (menus,
  most minigames) the face buttons are mapped to where they sit on a sideways Joy-Con, so A stays A. F1 (the Controls tab) lists F9 and
  the new **U/O** stick-click keys.

- **F1** opens the settings menu over the game while it keeps running, so a change shows right away behind the
  lightly dimmed image. It is the only menu key; F2 is unassigned. The panel is drawn by the renderer inside the game window (`runtime/settings_ui.c`).
  The Hind font is rasterized with stb_truetype (`runtime/stb/`) into a premultiplied image, which is
  redrawn on a change and every 0.5 s for the status line, then blended over the dimmed game before each
  swap. It isn't a separate window, so it works the same in a window, in fullscreen and on Linux (X11). The
  backends only forward keys, the mouse and the controller. F3/F7 screenshots and F6 recordings read the
  game image, so the panel doesn't appear in them. Options are the resolution scale (25%, 50%, 75%, 100%, 125%, 150%, 200%, 250%, 300% and
  400%), shown with the size it renders at, plus dynamic resolution, the lowest dynamic scale, shadows and the FPS
  limit (30, 60, 90, 120 or unlimited, in that order; the ends don't wrap). 90 and 120 cap the images per
  second above the console's 60. The game keeps its normal speed at any limit: in a 3-second stretch of the Raceway
  intro, the camera moved the same distance at about 96 FPS uncapped as at 60. Each change is written to the `.ini` (`resolution`, `dynamic_resolution`,
  `dynamic_resolution_min`, `shadows`, `fps_limit`). Use Up/Down (or W/S) to select a row and Left/Right
  (or A/D) to change it. Enter, Space or X steps forward. F1, Esc, Backspace or Z closes the panel, and Esc
  never quits while it is open. On a controller, the D-pad or left stick moves, A changes and B closes. With the
  mouse, a click on the right half of a row raises its value and a click on the left half lowers it. A click
  beside the panel or on its footer closes it. Other function keys keep working. While the panel is open the game
  gets no input.
  - Tabs: **Controls** and **Graphics**. The menu reopens on the tab used last in the session. Q/E, Tab, L/R on a
    controller and a click on a tab label switch tabs.
  - The Controls tab replaced the separate Windows Controls dialog, which left fullscreen while open, ignored the
    controller and didn't exist on Linux. It has the right stick source (mouse or IJKL), mouse direction and mouse
    sensitivity (Windows only; the backend supplies these rows), smooth audio slowdown, and the keyboard and F-key list.
  - The rest of this entry describes the Graphics tab. With dynamic resolution on, the resolution scale is the
    ceiling, and lowering it now takes effect at once. Before, the scale stayed above a lowered ceiling until frame
    rate dropped. The resolution and texture filtering rows need the OpenGL renderer.
  - A resolution change is applied 0.3 s after the last change, so stepping through several values resizes the
    render targets once instead of at every step. This also applies to `resolution=` edits in the `.ini`.
  - The size shown next to the scale is the game's 3D scene size, which is the largest widescreen color render
    target, times the scale. Square targets are shadow maps. On Raceway the scene is 1920x1080 in both modes.
  - Video memory guard: once a second the runtime adds up the render targets that scale, at their 100% size, and
    asks the driver for the free video memory (`GL_NVX_gpu_memory_info` on NVIDIA, `GL_ATI_meminfo` on AMD). A scale
    is allowed if those targets fit with a reserve of 10% of video memory or 512 MB, whichever is larger. The panel
    won't step above that and notes the limit. A larger `resolution=` from the `.ini` renders at the largest scale
    that fits and logs why. The limit never drops below 100%. If the driver still reports out of memory while
    resizing, the runtime goes back to the previous scale and doesn't offer the larger one again in that session.
    Intel drivers don't report free memory, so there only the out-of-memory fallback applies.
  - Texture filtering (`anisotropic_filtering=0/2/4/8/16`): 0 keeps the game's own level. Other values raise
    mipmapped linear samplers to at least that level, capped by the driver. Existing samplers are updated on change.
  - FPS counter (`show_fps=1`): images on screen per second and average frame time, updated every 0.5 s in the window's
    top-left corner. It is green at 55 FPS and up, yellow from 28 and red below. It is drawn after the game image
    with a small built-in pixel font, so F3/F7 screenshots and F6 recordings don't include it.
- **F8** cycles the OpenGL fast-forward target between 1x, 2x and 4x. The window title shows the target. The runtime starts at 1x
  by default. The setting lasts for the session. F6 returns to 1x and locks the speed until recording ends.
  Faster speeds increase the live audio pitch. Guest rendering still runs on every game frame, while OpenGL
  window updates are paced at about 60 per second during fast-forward. Heavy scenes can run below the target.

## 4. Diagnostic switches added

| Env var | Effect |
| --- | --- |
| `SWR_DRAW_SYNC=1` (with `SWR_NO_GLQ=1`) | `glFinish` after every draw, logs each draw and the slow ones |
| `SWR_NO_TUNE_SITES=1` (when recompiling) | builds without the live settings in the code (widescreen off, the game's own constants) |
| `SWR_TEST_UI_DUMP=1` | 1.5 s after the F1 settings menu opens, saves the whole window as drawn to `captures/settings_window.ppm` |
| `SWR_TEST_FPS_DUMP=1` | with the FPS counter on, saves the window's top-left corner as drawn to `captures/fps_overlay.ppm`, rewritten each time the counter updates (a desktop capture of the background GL window is black) |
| `SWR_TEST_VRAM_FREE_MB=N` | tests the settings menu's video memory guard by pretending N MB of video memory is free |
| `SWR_SHP_MIN_SOURCE=N` | NVIDIA auto mode: send skippable compiles to helper processes only from N bytes of GLSL. The default is 0, so every skippable compile goes to a helper. The old behavior was 49152 |
| `SWR_CMP_LOG=1` | logs shader worker jobs. `try binary` is a cache attempt. Completion labels distinguish binary loads from source compiles |
| `SWR_IPC_LOG=1` | logs every IPC call and result except hid/audio/nvdrv |
| `SWR_GL_DEBUG=0` | turns off logging the video driver's own error and warning messages (on by default) |
| `SWR_CS_READBACK=persistent` / `=call` | how compute (and shader-written) results are read back (bug 34): from staging buffers mapped once at creation (`persistent`, the default outside NVIDIA) or by a driver call per read (`call`, the default on NVIDIA, then `SWR_GL_READBACK` applies) |
| `SWR_GL_READBACK=map` / `=get` | how buffers are read back from the GPU (compute results, texture reads; bug 34): mapping them (`glMapBufferRange`, the default outside NVIDIA) or `glGetBufferSubData` (the default on NVIDIA) |
| `SWR_VA_CHECK=1` / `=0` | the vertex input check (bug 34): asks the driver which vertex and index buffer is bound as each draw is set up, and binds the right one if not. On by default for the first 20000 checks on non-NVIDIA cards; `1` checks every draw on any card, `0` never |
| `SWR_CRASH_TEST=driver` | right after OpenGL starts, passes the driver a bad pointer, to check the crash report names the driver DLL and the OpenGL call (bug 34) |
| `SWR_TRACE_DYN=lo-hi,clo-chi` (hex) | logs each function in `[lo,hi)` the first time it's called through the dispatch table from a return address in `[clo,chi)` (calls between modules, e.g. `boot.nro` → main, main → sdk) |
| `SWR_OPEN_CONTEXT_USER=1` | acc:u0 131 answers with the user again (pre-bug-4 behaviour) |
| `SWR_BRX_DUMP=1` | with `no LDC found`, lists the 64 instructions before the BRX |
| (always) `shader: BRX at ...` | why a jump table couldn't be resolved |
| (always) `pause: N s without a new image` | every gap over 1.5 s between frames (loads, stalls), with its length |
| `SWR_SLOW_FRAME_MS=50` | report frame gaps over 50 ms in `performance.txt`, with time since launch, frame number, GPU-thread work and shader queue depth. Default is 120 ms, up to 300 reports per run |
| `SWR_TRACE_TIME=1` | logs every time service call (clock, time zone, shared memory) |
| `SWR_TRACE_FN=addr,...` | (existing) now also shows the 16 bytes at the first argument after the call, for out pointers |
| `SWR_INPUT_UNFOCUSED=1` | keys posted to the window count while it isn't in front (`run.ps1` sets it) |
| `SWR_NO_DEPTH_CLAMP=1` | ignore the viewport clip control and clip in z (pre-bug-7 behaviour) |
| `SWR_NO_SIDE_DRAWS=1` | drop draws without targets even when they write storage buffers (pre-bug-9) |
| `SWR_NO_ENTRY_FLUSH=1` | don't flush a held-back draw before reading a GPFIFO entry (pre-bug-9) |
| `SWR_VB_FULLCHECK=1` | hash every cached vertex/index/storage buffer on every use (finds stale buffer bugs) |
| `SWR_ZALWAYS_FS=<hash>` | draws with that fragment shader skip the depth test (tells a draw lost to depth from one with no pixels) |
| `SWR_TRACE_ON_FILE=<romfs path part>[@ms]` | F5 trace that long after a romfs file is first read (screens that are hard to time, e.g. a music file) |
| `SWR_TRACE_TEX=1` | F5 traces also save a thumbnail of every sampled RT at each draw (`dNNNN_texK.ppm`) |
| `SWR_PROBE_FS=<fs>[,<rt addr>]` | after each draw with that fragment shader, log the average colour of its target (and of the given RT) |
| `SWR_WATCH_RT=<w>x<h>` | log what happens to RTs of that size: created, parked, revived, cleared (with the clear's registers), dropped, freed; `SWR_WATCH_RT_TRACE=1` traces the frame after a second clear in one frame |
| `SWR_NO_ICON_SWAP=1` | disable position transforms for the button icon sheets and balloon confirm mask (bugs 11 and 22) |
| `SWR_BACKGROUND=1` | background test mode: the window sits past the right edge of all monitors, is never activated, has no taskbar or Alt+Tab entry; sound is silenced (still sent to the device so audio timing is unchanged); the real pad, mouse and keyboard are ignored, only posted keys count. F7 captures and logs work as usual. `run.ps1` sets it unless `-Foreground` |
| `SWR_SPEED=1`, `SWR_SPEED=2` or `SWR_SPEED=4` | startup fast-forward target on OpenGL, for scripted tests. Invalid values use 1x |
| `SWR_GL_UPLOAD_MS=N` | log queued `glCompressedTexSubImage2D` driver calls taking at least N ms in `Recomp.log`. Off by default. Use with `SWR_SLOW_FRAME_MS` for board-entry stalls |
| `SWR_MUTE=1` | silence only, everything else as normal |
| `SWR_SHOT8_EVERY=N[@s[,max]]` | an F7 capture every N presented frames, optionally from s seconds after the first frame and up to max captures (default 40, also subject to the shared screenshot budget) |
| `SWR_SHOT8_FLAG=N` | while `burst.flag` exists in the game folder, an F7 capture every N presents within the shared screenshot budget |
| `SWR_TEST_SHOT_LIMIT=N` | total automated F7 captures per launch (default 12, 0 to disable, maximum 3,000). Manual F7 and runner milestones still work |
| `SWR_TRACE_EVERY=N[@s[,max]]` | an F5 trace every N presents from s seconds, up to max (default one trace) |
| `SWR_TRACE_IMAGES=0/1` | omit or enable F5 image dumps. Background tests omit them by default. Draw logs, shaders and constant buffers are retained |
| (F5 trace) | line draws also list the line widths, the shader stage registers and the first 16 vertices' float attributes; every draw lists the provoking vertex |
| `SWR_AUDIO_STALL_AT=<s>` | test: pause the Windows audio device once after s seconds, to check that a stalled device doesn't freeze the game (bug 20) |
| `SWR_VIRTUAL_PADS=N` | test: players 2..N+1 get a connected controller that presses nothing, also in background mode, to check local multiplayer without controllers (bug 36) |
| (log) `input:` / `hid: controller N` | which gamepad became which player, disconnects, the players-with-a-controller mask, npads No2-No8 connecting and leaving (bug 36), and which player's layout the button icons show (bug 37) |
| `SWR_SINGLE_JOYCON=1` / `SWR_NO_SINGLE_JOYCON=1` | start controller 1 as one Joy-Con / never switch to it (bug 19) |
| `SWR_TRACE_FN_EVERY=N` | with `SWR_TRACE_FN`, also log every Nth call with the 0x60 bytes its first argument points to (sensor states). `SWR_TRACE_FN` now also logs each new return address after the first 8 calls |
| (log) `hid:` | controller applet calls with their arguments and caller chain, single Joy-Con mode on/off, Joy-Con hold type |
| `SWR_NO_STENCIL_VIEW=1` | read depth-stencil textures as depth even when the TIC asks for the stencil (pre-bug-18) |
| `SWR_KEEP_DRAWN_FS=<fs>` / `0` | which copy shader protects its RT from a clear later in the frame (bug 12); 0 = off |
| `_work/sdis.py <sh_*.bin>` | rough listing of a dumped shader (word index = `case N` in the GLSL, guards, CC tests) |
| (F5 trace) | each draw also lists scissor, clip control, depth bias, stencil function, vertex attribute formats; a skipped target-less draw lists its targets, stream-out state and storage writes and dumps its vertex shader |

Tools in `_work/`: `run.ps1` launches in the background unless `-Foreground` is given. It posts keys to the game
window with `Q+E` chords and `vk@ms` holds, uses the runtime's F7 capture for screenshots, and requests a normal exit
when time is up. It refuses to start while Recomp is running. Use `-GameDir` for a separate test install that links
the dump in place and uses its own save directory. Other tools in `tools/dev/`: `build.py` (rebuild the runtime, ~30 s), `tools_sym.py` (symbolize trace addresses) and
`replay.c` (replay one captured draw). The one-off helpers used for earlier bugs (`fn.sh`, `dynsym.py`, `stackdump.c`,
`resolve.py`, `glcompile.c`, `syms.py`, `thr.py`) are in the git history before the move to `tools/dev`.

## 5. What the finished product is

A Windows build that plays Jamboree from the user's own dump, without shipping anything of Nintendo's.

What the user does:
1. Dumps their own copy of the game (the base game; its code reads 1.1.0, title version 0) and `prod.keys` on their
   own Switch.
2. Unzips the release and runs `OpenJamboree.exe` (Game files on its start screen), or installs it from the Recomp
   Launcher. Either one runs
   `launcher/prepare.py`: it checks the `.nsp`/`.xci` with the keys in seconds, fetches GCC once, unpacks `exefs/` and
   `romfs/` into `recompdata/dump`, checks `exefs/main` against the supported code, and recompiles into
   `recompdata/game` (`--link`: the game reads the unpacked folder). An unpacked folder is used where it is.
3. Presses Play. Settings on the start screen or in `recompdata/game/Jamboree.ini`; saves in
   `recompdata/game/Jamboree_data/save/`.

Game version: the player's base `.nsp` unpacked to the same 1,539 RomFS files and byte-identical `exefs` as the
dump this port was made from (2026-11-29). Updates change `exefs/main`, so `prepare.py` refuses other code with a
message to leave the update out. The Fulixts/OpenJamboree fork targets the 2.3.0 update instead; supporting a newer
update means rechecking this port's version-specific fixes (bug 22's build-ID hooks among them) against its code.

What the distributed package contains (no game data, no game code):

| Ship | Why |
| --- | --- |
| `recompiler/` (`switchrecomp.py`, `a64.py`, `codegen.py`, `nxloader.py`) | the recompiler that turns the user's own exefs into a DLL locally |
| `recompiler/bin/runtime_win64_win32.exe` | the runtime (OS services, GPU → OpenGL, audio, video) with the fixes above |
| `runtime/` source, `LICENSE.txt`, `NOTICE.txt`, `README.md`, `docs/CHANGELOG.txt` | AGPL v3 requires the source; NOTICE requires the MZ Labs credit and startup screen |
| `recompiler/Install.bat`, `tools/get_deps.py` | downloads Python and GCC (+ g++) on the user's PC, hash-checked |
| `OpenJamboree.exe`, `launcher/`, `recomplauncher.json`, `python/` (embedded) | the start screen and the Recomp Launcher's setup step; reads the player's `.nsp`/`.xci` with their keys (LibHac) |
| `deps/tcc/` | small compiler fallback (LGPL) |
| `docs/JAMBOREE_PORT.md` | this file |

Never shipped (each one is Nintendo's work or derived from it):

| Do not ship | What it is |
| --- | --- |
| `Recomp/exefs/`, `Recomp/romfs/`, `Recomp/control*` | the dump itself (code, 5.4 GB of assets, icon) |
| `recompdata/` (`dump/`, `game/`), `games/` | the unpacked dump, the built game, the user's saves |
| `*_code.dll`, `*_build/` | the game's code translated to C and compiled: a derivative of the game's code |
| `games/shader_cache/`, `games/captures/`, `games/*.log`, `threads.txt`, dumped `shader_*.glsl` | the game's shaders, frame dumps, logs |
| `*.hints` | addresses inside the game's code (generated per user) |
| Nintendo fonts, keys, firmware | never needed: the runtime has its own font fallback |

Rule: everything the game needs is read from the user's own dump at build or run time. A release must pass a check
that no file in it came out of the dump (`.gitignore` here already excludes `recompdata/`, `games/`, `deps/`).

## 6. Files needed at run time (per user install)

```
<Game>.exe                 runtime (copy of recompiler/bin/runtime_win64_win32.exe)
<Game>_code.dll            built locally from the user's exefs
<Game>.ini                 options; [Game] game_dump= points at the user's dump
<dump>/exefs/main, main.npdm, rtld, sdk, subsdk0           user's dump (read in place)
<dump>/romfs/...           user's dump: Archive/, movie/, nro/ (boards + minigames), stream/, boot.nbinit, ac.nx.archiveconfig
<Game>_data/control.nacp, icon_AmericanEnglish.dat         title and icon for the tool (copied, user-local)
<Game>_data/save/          created by the game
```

Note: the minigames and boards are NROs in `romfs/nro/NX_Release/`. The recompiler compiles them too
(`nxloader.romfs_nros`), so the romfs NROs are part of the code build input as well.

## 7. Playtest log (found, not all fixed yet)

Everything seen in manual and scripted play goes here first, fixed or not, so nothing gets lost.

| Date | Where | What | State |
| --- | --- | --- | --- |
| 2026-12-10 | macOS first boot (background, M4 Pro, macOS 26.5) | The owner's 1.1.0 `.nsp` unpacked with the start screen's `net10.0` build (`extract`, LibHac) and recompiled with clang in about 3 minutes (554 units, 341 MB `Jamboree_code.so`). Headless and SDL3/Metal runtimes boot: modules load, RomFS (1,539 files), SDL2 audio, `video: Metal on Apple M4 Pro`. Before bug 41's fix, 2 of 4 SDL runs crashed within 6 s; after it, 7 runs of 15-25 s without a crash, about 1,000 images presented in 25 s, audren mixing 4 voices. The images are a grey clear: no GPU renderer on macOS yet. An error box once appeared during a background run (missing dump); dialogs are now skipped in background mode. | boots; no renderer yet |
| 2026-12-07 | Widescreen with 1.0.6 merged (owner, then background) | Branch build rebuilt after main 1.0.6 (local multiplayer) was merged in: the runtime only changed, so the code DLL was kept. Background boot to a board intro, no errors. Owner playtest of that build: everything working, widescreen and several controllers (M21). | works (M21) |
| 2026-12-06 | Widescreen (background, owner) | Owner: after switching back to 16:9 the board looked squeezed (Mario thin); fixed as bug 39. Owner asked for the HUD to keep its shape before shipping; fixed as bug 40. Background: 16:9 to 21:9 to 32:9 and back on Mega Wiggler's Tree Party, 3D and HUD at the right shape 2 s after each switch, no crash. At 32:9 some scenes (the minigame preview) show black past the level's edge, as on the emulator mod. | fixed; edges at 32:9 open |
| 2026-12-03 | Release 1.0.3 (background) | Built from a fresh clone of `main` at a300468 (38.1 MB, 752 files, no game files, keys, logs or personal paths). Unzipped into an empty folder, `OpenJamboree.exe prepare` built the game from the owner's `.nsp` in 16 minutes, wrote `recompdata/setup.log`, and the marker says release `1.0.3`, game 1.1.0. The game booted into the intro movie in background mode, with the new log header (`build: OpenJamboree 1.0.3, game 1.1.0 (code 3d58c3215ca0e8e8)`) and no driver messages. GitHub's `digest` for the uploaded zip matched its local SHA-256 (4778272225b8...), and `OpenJamboree update` from that install reported "You have the latest version (1.0.3)". | works |
| 2026-12-07 | Balloon map FPS (owner, then background, bug 38) | Owner: 60 FPS up to the Plaza, 40-45 on the Hot-Air Balloon map and after, at any resolution, on the multi-controller branch build. Background replays: every build (branch, `main`, the 2026-11-26 reference) lands on either 60 or ~49 per run; `fps_limit=0` gives ~49 every time. Older than local multiplayer, not fixed |
| 2026-12-07 | Several controllers (owner, physical) | Owner: with two controllers paired, each one now plays as its own player ("Separate controllers are now working properly"). After a restart the Hot-Air Balloon map held 60 FPS (bug 38 is intermittent per launch). | works (M20) |
| 2026-12-06 | Several controllers (background, bug 36) | Owner: with several controllers paired, the game saw them all as one player. After the fix, from the `raceway-turn-02` checkpoint with `SWR_VIRTUAL_PADS=3`, picking 4 on "How many people will play on this system?" showed a controller with player lights 1-4 on each card and went on to the four-player "Change guest settings?" screen; the log listed controllers 2-4 connected. Without the virtual pads only card 1 had a controller and the game stayed on the count screen. The guest cards' name text reads "ues" (pre-existing text drawing issue, not from this change). | works with virtual pads; physical controllers pending (M20) |
| 2026-12-07 | Release 1.0.7 (background) | Built from a fresh clone of `main` at e970588 (38.2 MB, 826 files, no game files, keys, logs or personal paths). Unzipped into an empty folder, `OpenJamboree.exe prepare` built the game from the owner's `.nsp` in about 15 minutes (554 units); `setup.log` says release 1.0.7. The game booted in background mode at 57-60 FPS with `build: OpenJamboree 1.0.7`. GitHub's `digest` for the uploaded zip matched its local SHA-256 (eb428b6f85bf...), `releases/latest` is v1.0.7, and `OpenJamboree update --check` reported "You have the latest version (1.0.7)". | works |
| 2026-12-07 | Release 1.0.6 (background) | Built from a fresh clone of `main` at 6b52f63 (38.1 MB, no game files, keys, logs or personal paths). Unzipped into an empty folder, `OpenJamboree.exe prepare` built the game from the owner's `.nsp` in about 15 minutes (554 units); `setup.log` says release 1.0.6. The game booted in background mode at 59-60 FPS with `build: OpenJamboree 1.0.6`. GitHub's `digest` for the uploaded zip matched its local SHA-256 (298cc76cffdb...), and `releases/latest` is v1.0.6. | works |
| 2026-12-06 | Release 1.0.5 (background, owner's Legion Go) | Built from a fresh clone of `main` at 89dece5 (38.1 MB, same file list as 1.0.4, no game files, keys, logs or personal paths). Unzipped into an empty folder, `OpenJamboree.exe prepare` built the game from the owner's `.nsp` in 14 minutes (554 units); the game booted to the Raceway flyover at 60 FPS in background mode, drawn right, with `build: OpenJamboree 1.0.5` and `gpu: compute results are read back by a driver call` (NVIDIA keeps the old readback). The 1.0.5 runtime on the owner's Legion Go (Radeon 780M, Lenovo driver 25.10.20) used `persistently mapped buffers` and ran without a crash at 42-49 FPS (owner: ran correctly). GitHub's `digest` for the uploaded zip matched its local SHA-256 (4fa5879ee127...), and `releases/latest` is v1.0.5. Not yet confirmed on the cards that crashed (RX 9070, RX 7800 XT). | works on NVIDIA and the Legion Go; AMD cards waiting on reports (#32, #47) |
| 2026-12-05 | Release 1.0.4 (background) | Built from a fresh clone of `main` at 5b2f1d5 (38.1 MB, 752 files, no game files, keys, logs or personal paths). Unzipped into an empty folder, `OpenJamboree.exe prepare` built the game from the owner's `.nsp` in 15 minutes (554 units), `setup.log` says release 1.0.4, and the marker says release `1.0.4`, game 1.1.0. The game booted into the intro (Mega Wiggler's Tree Party scene) at 60 FPS in background mode, with `build: OpenJamboree 1.0.4` and `gpu: buffers are read back with glGetBufferSubData` (NVIDIA keeps the old readback). GitHub's `digest` for the uploaded zip matched its local SHA-256 (68c9ba5a3aaf...), and `OpenJamboree update --check` reported "You have the latest version (1.0.4)". | works |
| 2026-12-04 | RecompLauncher keys per game (manifest only) | RecompLauncher 0.95 (its #872) asks for prod.keys and title.keys as a file the player picks for each game; the old `"shared": "switch.prod-keys"` form is still read but will be dropped. `recomplauncher.json` now writes the `keys` input in the per-game form (same id and label) and adds an optional `title-keys` input, both shown only for a `.nsp`/`.xci` pick and passed as `--keys=` and `--title-keys=` (prepare.py already took `--title-keys`; an unpicked title.keys leaves its argument out). The game input now has `check.ids` with the title ID 0100965017338000 (from prepare.py and the label), so the launcher refuses another game's copy and can show Verified Copies; no update ID is listed, since the port takes the base game only. Validated against the launcher's current schema (jsonschema, Draft 7): 0 errors. | done; not yet tried in a real launcher install (M18) |
| 2026-12-01 | First real update, 1.0.1 to 1.0.2 (owner and background) | 1.0.2 (no code changes, 38.1 MB) published from a fresh clone of `main`; GitHub's `digest` matched the local SHA-256. On the built 1.0.1 test install, `OpenJamboree update` read the real `releases/latest`, downloaded the zip from `github.com` in 4 s, passed the SHA-256 check and installed 1.0.2 (`VERSION.txt` 1.0.2, the 1.0.1 files in `update-previous/`). The setup step Play runs first brought the build marker to `1.0.2` in under a second (runtime unchanged), and the game booted into the intro in background mode. The owner updated an unbuilt 1.0.1 folder from the start screen's Update button and confirmed it. | works |
| 2026-12-01 | Release 1.0.1 (background) | Built from a fresh clone of `main` (38.1 MB, 752 files, `release-files.txt` included). Unzipped into an empty folder, `OpenJamboree.exe prepare` built the game from the owner's `.nsp` in 16 minutes; the marker says release `1.0.1` and the game booted into the intro in background mode. GitHub's `digest` for the uploaded zip matched its local SHA-256, and `OpenJamboree update` from that install read the real `releases/latest` and reported "You have the latest version (1.0.1)". | works |
| 2026-12-01 | Start screen Update button (background) | Issue #25, after mkw-recomp's updater. Two test releases were staged from the branch (1.0.1-test, holding a file the newer one drops, and 1.0.2-test, adding one), and the newer zip and a `releases/latest` listing were served from a local server (`OPENJAMBOREE_UPDATE_API`). From the command line: a wrong checksum and a missing checksum were refused with the install unchanged; `RECOMPLAUNCHER=1` refused the update. The update installed 1.0.2-test while its own `OpenJamboree.exe` ran, removed the dropped file, added the new one, kept 754 files in `update-previous/`, removed the download, and left the save, `Jamboree.ini`, `deps/gcc` and `deps/lib` alone. Undo restored the old release file for file (content hashes), and the next start removed `update-old/`. In the start screen, a click on the card's Update downloaded, installed and restarted it as 1.0.2-test; Tools showed "Undo the last update · Go back to OpenJamboree 1.0.1-test". With one file locked by another program, the update failed, every file went back, and the earlier update's Undo stayed. Found and fixed during the test: the program looked for its folder (by `launcher/prepare.py`) on every call, so once Undo had moved that file the lookup climbed to the folder above and the swap failed partway; it is found once at start now. | works; the first real GitHub update is next step 12 |
| 2026-12-01 | Update over a 1.0.0 install (background) | Unzipping a release over a built folder used to leave the old game: Play only checked that the build existed, so a new runtime never went in (the Recomp Launcher reruns setup after updates itself). `prepare.py` now records the release in the build marker and Play/`--play` runs setup first when it differs. Test: the v1.0.0 zip from GitHub set up from the dump folder (recompile, `Ready`), a test save and an ini with `fps_limit=1` added, then a zip built from #22 and #26 merged together (1.0.1-test, 36.3 MB) unzipped over it. `--play` opened the start screen, which updated the runtime and started the game in 4 s; `Jamboree.exe` matched the new runtime, the marker said `1.0.1-test`, the save was kept and the ini came back with `fps_limit=60`. With `RECOMPLAUNCHER=1` on the same trimmed build, `--play` started the game without setup or a window, passed `--show_fps=1`, waited, and exited with the game; the main and Tools pages rendered ("RecompLauncher keeps it up to date"). | works |
| 2026-11-30 | Smaller release zip (background) | The zip went from 65 MB to 36.3 MB (824 entries). `OpenJamboree.exe` is published trimmed (51 MB to 26.8 MB). Trimming broke two things, found in a trimmed test program and fixed: reflection-based JSON for the start screen's state threw, so it uses a source-generated context; the desktop shortcut through `dynamic` WScript.Shell crashed the process, and a typed IShellLink first corrupted the path because trimming dropped members of .NET's `ComTypes.IPersistFile` (Save landed in another slot), so `Shortcut.cs` declares its own. The file and folder pickers open and close normally trimmed. The bundled Python leaves out pip, ensurepip, venv, pydoc_data, sqlite, include and libs (about 12 MB). Tests on the trimmed build: every start screen page rendered with the logo and saved state, `info` read the owner's `.nsp`, `extract` unpacked it in 37 s to the same 1,544 files (names and sizes) as the dump folder, and the zip from a fresh clone set up from the `.nsp` in an empty folder in 23 minutes (GCC and SDL3 fetched over HTTPS), a second run said `Already built`, and the game booted in background mode at 42-46 FPS with the PC at 50% CPU from other programs; the main install ran 43-50 FPS at the same time. | works |
| 2026-11-30 | RecompLauncher standards (background) | Checked against RecompLauncher's ADD-SUPPORT.md and DEVELOPERS.md. `recomplauncher.json` now starts `OpenJamboree.exe --play` (the shipped program) instead of the built `recompdata/game/Jamboree.exe`, adds 14 settings over `Jamboree.ini` (by `Section/key`) and the Windows 10 / OpenGL 4.3 needs, and validates against the launcher's schema with 0 errors; each settings key resolved in the owner's ini. With `RECOMPLAUNCHER=1`, `--play` stayed open while the game ran, passed `--show_fps=1` on, and exited with the game's code; without it, `--play` returned at once as before. The Tools page under the launcher shows "RecompLauncher keeps it up to date" instead of Check for updates (the automatic check was already off). `fps_limit` was written as 1 by F4 and the default but as 60 by the menus, so the launcher couldn't show one value: the runtime now writes 60, and an ini with `fps_limit=1` came back as 60 after a background run at 60 FPS. | works. A real launcher install is still M18 |
| 2026-11-30 | Release 1.0.0 prep (background) | Version 1.0.0 in the changelog and release notes, the README's download link, SmartScreen note and tested-hardware row, a GitHub bug report form that Tools > Report a problem opens, and the release zip built from a fresh clone of the branch (65 MB, 1,705 entries, paths with `/` after switching the zip step to Windows' tar). Unzipped into an empty folder, `OpenJamboree.exe prepare` built the game from the owner's `.nsp` in 17 minutes; the game booted into the intro at 58-60 FPS in background mode, and the start screen showed "OpenJamboree 1.0.0" and "Game files ready (game code 1.1.0)". | works |
| 2026-11-29 | Start screen Settings arrows (owner) | Clicking the left arrow of a value raised it: the click split was the middle of the value box, but the value is right-aligned, so the arrow sat right of the split. The split is now the middle of the drawn value. The Graphics tab rendered as before off-screen. | fixed, owner to confirm |
| 2026-11-29 | Leftovers removed (background) | `tools/nxshader` (the Vulkan renderer's shader translator; that renderer is not in this repo), the old GUI's `SwitchRecomp.ini`, `brt.py` and the two handoff notes (their open points are in section 8) left the repo. `replay.c` and `tools_sym.py` moved to `tools/dev/`. `get_gxx.py` became `tools/get_deps.py gxx`, which `recompiler/Install.bat` runs, so building from source is Install.bat then `build_runtime.bat`. `get_deps.py gxx` found G++ already in `deps/gcc`, and `build_runtime.bat` built the runtime with its icon. | works |
| 2026-11-29 | Developer scripts to tools/dev (background) | `run.ps1`, `playtest-build.ps1`, `build.py`, `get_gxx.py`, `finish-replay.ps1` and the save library's `prepare.ps1` (now `prepare-replay.ps1`) moved to `tools/dev/`, pointing at the project folder and at `_work/` for their output and the save library. Eight one-off debugging scripts left git. `_work/` is ignored as a whole. `tools/dev/build.py` built a runtime and `tools/dev/run.ps1` ran the game in background mode with its screenshot in `_work/shots`. | works |
| 2026-11-29 | One readme (docs only) | `README.txt` merged into `README.md` (setup, controls, hotkeys, options, troubleshooting, recompiling by hand); its third-party licence list moved to `NOTICE.txt`; `CHANGELOG.txt` moved to `docs/`. The runtime's "no game dump" message now points to README.md. | done |
| 2026-11-29 | Hotkeys tab and normal speed key (background) | In Party Plaza, F8 set 2x and F10 1x. In the F1 menu, E opened the Hotkeys tab; Down to Normal speed, Enter, then Insert set it to Insert (`key_normal_speed=Insert` in the ini). After closing the menu, F8 set 2x and Insert set 1x. Window dumps of the Hotkeys and Controls tabs showed every row, the help line and the pointer to the Hotkeys tab. The owner's ini was restored afterwards. The Windows runtime built with the icon again. Linux was not built. | works on Windows |
| 2026-11-29 | Project folder reorganised (background) | Top level down to `OpenJamboree.exe`, the readmes, licence, notice, changelog, the Recomp Launcher manifest and the agent rules, plus `deps/`, `docs/`, `launcher/` (start screen source in `app/`), `recompdata/`, `recompiler/` (with `bin/`), `runtime/`, `tools/` (the old `tool/` folded in) and `_work/`. GCC was fetched again into `deps/gcc` (its install path is built into it), Python, TCC and SDL3 moved there. From the new layout the runtime and the start screen built, `OpenJamboree.exe prepare` rebuilt the game from the owner's dump in 15 minutes, the game held 58 FPS in background mode, and a staged release had the same folders with `deps/python` and `recompiler/bin`. | works |
| 2026-11-29 | Start screen and the project folder as the install (background) | `OpenJamboree.exe` in the project folder built the game from the owner's dump folder into `recompdata/game` in 17 minutes, with the owner's `.ini`, saves and shader cache carried over from the old `games/` install. `OpenJamboree.exe --play` started `Jamboree.exe`, which compiled none of the 241 cached shaders again, held 46 to 48 FPS at the owner's 150% scale in background mode, and wrote to the carried-over save. Each page was drawn off-screen with `OPENJAMBOREE_SHOT` and checked. The old `games/` folder (11.5 GB, with a dump copy) and 15.4 GB of finished test snapshots in `_work` were removed; the original saves are in `recompdata/backups`. | works. The start screen by hand needs the owner (M18) |
| 2026-11-29 | Setup from the owner's base `.nsp` (staged release, background) | `make_release.ps1 -Stage` staged a 105 MB package. `OpenJamboreeSetup.exe prepare` checked the copy (0100965017338000 v0 Application), fetched GCC, unpacked 5.3 GB in about 35 s and recompiled 554 files: `progress 1.000 Ready` after 14 minutes. The unpacked folder matched the existing dump file for file. The built game booted in background mode and held 60 FPS. A second run printed `Already built` in 1 s. Another game's `.nsp`, a bad key file, no game and a folder without `exefs/main` each stopped with a plain reason. The Linux command-line build compiles. | works. The setup window and a Recomp Launcher install still need the owner (M18) |
| 2026-11-29 | Owner playtest, FPS limit | Dropping the limit from 60 to 30 halved the frame rate, but the FPS counter still read 60. Asked for 30, 60, 90, 120 and unlimited as the limit steps. | fixed (bug 30), menu steps added |
| 2026-11-29 | Roll 'em Raceway, FPS limit steps (background test) | Right and Left on FPS limit logged 30, 60, 90, 120 and unlimited, and a second Right stayed on unlimited. The counter read 61, 30, 90, 64 and 96 FPS at those limits. In this background run 120 averaged 64 and uncapped about 96, so this PC didn't reach 120. Paired uncapped and 60 FPS replays advanced the intro at the same speed. | works. 120 didn't reach its cap in background mode |
| 2026-11-28 | Roll 'em Raceway, F1 as the only menu key (background test) | F2 did nothing. F1 opened the menu on Controls, Tab switched to Graphics, F1 closed it, and F1 reopened it on Graphics (window dump checked). Esc closed it with the game running. | works |
| 2026-11-28 | Roll 'em Raceway, F1 Controls tab (background test) | F1 opened the panel on Controls with the mouse rows, audio slowdown and the key list. Smooth audio slowdown toggled. Tab switched to Graphics and Esc closed the panel. F2 opened Graphics, F1 switched to Controls and a second F1 closed the panel. Window dumps of both tabs were correct. Linux GCC compiled the backends and the panel without errors or warnings. | works on Windows. Linux has not been run |
| 2026-11-28 | Owner playtest, in-game F2 panel | Everything works in the game. | confirmed (M16) |
| 2026-11-28 | Roll 'em Raceway, F2 panel drawn in the game window (background test) | The window dump showed the panel centered over the dimmed board with antialiased Hind text, the selected row framed in cyan and the real render size (1920 x 1080). Arrow keys changed texture filtering and the FPS counter. Esc closed the panel, and after reopening, a click beside it closed it, with the game still running. Linux GCC compiled `backend_x11.c`, `settings_ui.c` and `backend_headless.c` without errors or warnings. | works on Windows. Linux has not been run |
| 2026-11-28 | Roll 'em Raceway, F2 panel additions (background test) | Four quick Right presses (90 ms apart) were logged as 125, 150, 200 and 250%, followed by one resize, 100% -> 250%. The panel showed 250% as 4800 x 2700. Texture filtering stepped 2x-16x, and all samplers were updated each time. The FPS counter read "60 FPS 16.6 ms" in green over the game. All settings were reloaded from the `.ini` on the next launch. With `SWR_TEST_VRAM_FREE_MB=3000`, the guard allowed up to 394% and refused 400%. | works. The out-of-memory fallback could not be triggered on this GPU |
| 2026-11-28 | Owner playtest, F2 settings panel | Resolution scaling works. Controller D-pad navigation in the panel is correct. | confirmed (M14) |
| 2026-11-28 | Roll 'em Raceway, F2 settings panel (background test) | F2 opened the panel on the board. Right arrow raised the scale 125% -> 150% -> 200% -> 250%, each applied within one frame (67 render targets resized), and the board rendered correctly at 250%. Shadows toggled off and on. Lowering the scale applied each step at once. F7 captured while the panel was open, and F2 and Esc both closed it with the game still running. The saved `resolution=1.25` was used on the next launch. | works. Controller, mouse and fullscreen use are owner check M14 |
| 2026-11-28 | Party Plaza lighting follow-up | Isolated the mip shift to the Fermi 2D corner-origin conversion. The final Windows OpenGL replay showed continuous paving in the overhead dialogue and on takeoff with the full mip chain enabled. | underlying blit fixed (bug 27) |
| 2026-11-28 | First-visit Party Plaza tour and balloon departure | Regular paving from above and during takeoff, with visibly softer fountain reflections. | verified in background Windows OpenGL (bug 27) |
| 2026-11-28 | Rainbow Galleria, cold board entry | Baseline and updated background replays opened the board; the longest frame gap fell in this pair, with six gaps over 50 ms in both. | exact untile output and faster CPU routine verified; repeat board timing before attributing a change (bug 26) |
| 2026-11-28 | Roll 'em Raceway, new party, cold caches, fixed build | Longest gap 559-573 ms (was 4,242 ms). No slow uploads over 66 ms. The ground is black for about 1 s while its programs compile, and the board is complete about 5 s after entry. Warm caches are unchanged (393 ms). The title screen's cold 3.6 s pause is gone. | fixed on the tested driver (bug 29), owner check M13 |
| 2026-11-28 | Character select, cold caches, fixed build | Boo after 0.97 s, Spike after 0.93 s. Each needs one 0.8 s driver compile and a 0.2 s first-draw stall. With a warm runtime cache, previews appear within about 0.3 s. | improved, driver-limited (bug 28) |
| 2026-11-28 | Roll 'em Raceway, new party, cold runtime and driver caches | Replay reproduced the owner's report: frame gaps of up to 4.2 s, then black track, tires and crowd for about 0.5 s. Slow texture uploads matched in-process shader compiles. With a warm driver cache, the longest gap was 402 ms. Full helper mode cut the longest gap to 872 ms but showed several seconds of black frames. | reproduced, fix open (bug 29) |
| 2026-11-28 | Character select, cold runtime and driver caches | Boo stayed blank for 1.36 s and Spike for 0.93 s after their names appeared. Each character compiled two programs taking 0.3-0.9 s each. The menu presented at 60 FPS, with a 258 ms maximum gap. Revisits appeared immediately. With a warm driver cache only Monty Mole was slow (817 ms compile). | reproduced, fix open (bug 28) |
| 2026-11-28 | Character select, fresh start | Newly hovered characters took about 700 ms to display. Revisited previews appeared immediately. Boo's portrait and name updated while the 3D area stayed empty. | owner screenshot and timing estimate. Preview latency remains open (bug 28) |
| 2026-11-28 | Roll 'em Raceway, first load | Owner saw temporarily black assets and low FPS. The entry log recorded a 3.8 s frame gap. The owner did not see the same visual symptom on the volcano board. | entry hitch confirmed in logs. Visual symptom needs a capture (bug 29) |
| 2026-11-28 | Rainbow Galleria, turn 1 resume, cold shader cache | Selecting Offline Data slot four opened `bd05`. The next 20 s had four frame gaps over 50 ms, with a 554 ms maximum. The slowest logged compressed 2D upload took 5.2 ms. | exited normally. Original 7.2 s new-party stall remains open |
| 2026-11-28 | Roll 'em Raceway, cold shader cache | Three isolated replays opened `bd04`. In the next 20 s the longest frame gaps were 417-500 ms. Individual compressed 2D uploads peaked at 15.4 ms. | upload trace verified. The multi-second stall did not recur |
| 2026-11-28 | Roll 'em Raceway, cold board entry | Baseline and updated background replays opened `bd04`. The longest frame gap fell in this pair, with six gaps over 50 ms in both. | exact untile output and faster CPU routine verified. This pair was previously labeled Rainbow Galleria (bug 26) |
| 2026-11-28 | Kamek's opening flyover | Matched background runs averaged 53.9 and 58.5 FPS over the sampled opening segment before and after the conversion change. | improvement measured (bug 24) |
| 2026-11-28 | Hot-Air Balloon | The open destination prompt moved its confirm dot between bottom and right after a layout change. Mock pads exercised SDL3 layout selection, drift, the Switch override and detach/reattach. | background OpenGL and automated input checks passed. Physical controller handoff pending (bug 22) |
| 2026-11-28 | Mega Wiggler's Tree Party, turn 2 | Repeatedly opened and exited Look Around from Mario's turn menu and moved the cursor between spaces. | no freeze reproduced (bug 25) |
| 2026-11-27 | Hot-Air Balloon | Mario Party and Minigame Bay showed the bottom dot with the Xbox layout. A opened Mario Party. On return from the board, the highlighted confirm dot moved between bottom and right as the layout changed. | Passed in background OpenGL (bug 22). |
| 2026-11-27 | Mega Wiggler's Tree Party, turn 2 | Background input opened Dice Block with A, Look Around with X, and Board with Y. B left the turn menu open and backed out of Look Around. A still confirmed the Items row. Captures showed the bottom, left, and top dots on the turn menu. | Passed with scripted guest input (bug 22). Physical Xbox check pending (M12). |
| 2026-11-27 | Owner fast-forward trial | F8 saved screenshots and smooth recording started on the November 25 executable. | old runtime replaced (bug 21). The owner confirmed fast-forward worked after launching the updated executable |
| 2026-11-27 | Windows/OpenGL hotkeys | The remapped keys saved an F5 trace, an F6 recording and two F7 PNGs. F6 returned the game to 1x. F8 cycled the speed before and after recording. F9 switched controller 1 to one Joy-Con and back. | background smoke check passed |
| 2026-11-27 | Windows/OpenGL opening, isolated Minigame Bay save | Background 1x, 2x and 4x runs completed and full-resolution captures showed some progression gains at the faster settings. Heavy sections stayed around 42-50 guest presents/s across all three targets. A scripted run cycled the speed through all three speeds, captured an F5 trace at 4x, and saved a video recording with 0 dropped frames and 0 lost audio packets. | controls and diagnostics verified. Full target progression and audible transitions remain open |
| 2026-11-27 | Raceway, turn 2 | A 4x-target background replay resumed the board, advanced the Jamboree Buddy tutorial and completed CPU actions without a stall report. Before board entry, a lighter scene reached 107 guest presents/s with 60 window swaps/s. | board CPU turn smoke check passed. Exact turn speed still needs matched runs |
| 2026-11-27 | Cold Front, inside the Raceway party | The 4x-target replay started the minigame from practice, awarded coins and returned to turn 3. The speed cycled back through all three speeds during the next board turn. | minigame and return to board smoke check passed. Mid-minigame speed changes remain to test |
| 2026-11-25 | board prompts | four-dot icons showed Switch positions with an Xbox pad | fixed (bug 11) |
| 2026-11-25 | minigame select | black background instead of the board | worked around (bug 12), cause open |
| 2026-11-25 | anywhere | a stray Esc closed the game | changed: hold 1.5 s |
| 2026-11-26 | character select | rapid switching hit a 1.33 s frame gap alongside three roughly 1.29 s shader compiles. The same input schedule on a warmed cache had no reported gap over 50 ms during switching. Waluigi's preview distorted on entry in both runs. | preview distortion and the reproduced NVIDIA hitch are fixed (bugs 14 and 16) |
| 2026-11-26 | board load and general play | first board load had a 449 ms frame on the installed runtime and a 468 ms frame on the rebuilt runtime. The latter included 141 ms of texture work and 47 ms of shader work on the GPU thread. | load hitch reproduced. The rest of the frame and the reported spikes during ordinary play are still open |
| 2026-11-26 | resume screen | the existing turn-2 party shows 12/31/1969 on the rebuilt runtime | matches the legacy save behavior in bug 6. The stored date belongs to party creation and is retained on resume |
| 2026-11-25 | resuming a party | a few white frames (~2 s) between "Continue?" and the board | to check against the console (probably the load fade) |
| 2026-11-26 | Granite Getaway | on the practice screen, a 1.6 s scripted Plus and Minus chord started the actual minigame. The replay reached the outdoor bridge section. | scripted start verified. Return to the board and physical controller input still need a check |
| 2026-11-26 | board | a waiting player on a far space looked see-through in an earlier playtest. Mario rendered opaque in the sampled turn-2 view across the mushroom platforms. | exact camera and position from the report still need a reproduction |
| 2026-11-26 | results (Raceway, owner-reviewed) | Star Graph empty: no player lines, in the finale and on the results screen | fixed (bug 17) |
| 2026-11-26 | board turn start (owner-reviewed) | big see-through character (Waluigi, Peach) over the board, see-through karts | frame by frame (capture every 2nd frame): a crossfade from the previous player's shot to the next player's, 20 frames (0.33 s), ending clean. Looks like the game's own transition caught mid-way; owner to compare with the console |
| 2026-11-26 | turn banner (owner-reviewed) | "Your turn" bars show without their text; a highlighted Bowser-space row ("Lose 15 coins") lost its text | frame by frame: the bars slide in for ~10 frames, then the text types in over ~6 frames. Caught mid-animation; owner to compare. The Bowser-space row is not checked yet |
| 2026-11-26 | finale (owner-reviewed) | "Congratulations!" drawn with letters missing ("n rat ations!") | open: a burst over the finale is still to be taken (letters may pop in one by one) |
| 2026-11-26 | Boo steal (owner-reviewed) | Boo see-through with Waluigi in a bubble during the steal; should be solid | probably the same crossfade (the frame also shows the board doubled); not captured frame by frame yet |
| 2026-11-26 | transitions (owner-reviewed) | fully white frames before minigames and after a duel | frame by frame: before a minigame an iris closes to white, the screen stays white ~1.1 s while the minigame loads, then fades in; after practice a 0.4 s fade through white. Load time may make the white hold longer than on the console |

### Owner manual checks (open)

The owner is checking these by hand. Results go back into the table above.
Review images are in `_work/save-library/review-2026-11-26` (local only, not committed).

| # | Check | What to compare | Owner result |
| --- | --- | --- | --- |
| M1 | Star Graph (finale and results) | player lines draw on both screens after bug 17 | pending |
| M2 | Turn change | the console blends the old player's shot into the next player's for about 1/3 s (see-through characters and karts), rather than cutting | pending |
| M3 | Boo steal | Boo and the bubbled character stay solid; the see-through look is only a short blend | pending |
| M4 | Turn banner | bars slide in empty first, then the text types in | pending |
| M5 | Bowser Space menu | the highlighted row ("Lose 15 coins") keeps its text | pending |
| M6 | Finale | "Congratulations!" shows all letters once its animation ends | pending |
| M7 | Minigame transitions | the iris closes to white and stays white about 1.1 s while the minigame loads; after practice a 0.4 s fade through white | pending |
| M8 | Jr.'s Jauntlet | the arena floor has horizontal scanlines over its pictures (screen effect?) | pending |
| M9 | Rewards screen | the area below the header is plain black | pending |
| M10 | Motion minigames | with F9 (one Joy-Con) the right stick tilts and O shakes; do the 25 motion games feel playable? | pending |
| M11 | Fast-forward audio | Check pitch and continuity at 1x, 2x and 4x during play and when switching back to 1x. | Owner confirmed fast-forward worked after launching the updated executable (bug 21) |
| M14 | F2 settings panel | In fullscreen, press F2 on a board. Change the resolution scale with the keyboard, then the controller (D-pad, A, B) and the mouse. Is the panel readable and does the board look sharper above 100%? Does the cursor show only while the panel is open? | Owner confirmed resolution scaling and controller D-pad navigation. Mouse not reported |
| M16 | F2 panel drawn in the game | In fullscreen and in a window, press F2. Is the text sharp at your resolution? Do the keyboard, controller and mouse still work? Does the cursor appear over the panel in fullscreen and hide again after closing? | Owner confirmed: everything works |
| M17 | F1 settings menu | In fullscreen, press F1. Does it stay in fullscreen? Change mouse sensitivity and the right stick source and check them in the game. Switch tabs with Q/E, Tab, L/R and a click. Close and reopen: does it come back on the same tab? | pending |
| M15 | Texture filtering and FPS counter (F1, Graphics tab) | Set Texture filtering to 16x and compare floors and roads at an angle with Game default. Turn on the FPS counter: is it readable in the top-left corner, and do the values match how smooth the game feels? Step the FPS limit through 30, 60, 90, 120 and unlimited: does the counter follow each one (30 should read 30), and does the game keep its normal speed at 90 and above? | pending |
| M13 | First load after a shader cache reset | After the next playtest update, start a new Roll 'em Raceway party and hover new characters. Is there a freeze, and how long do black areas last? | pending |
| M19 | Hotkeys tab (F1) | Open F1, go to Hotkeys, change a key with Enter and with Left / Right, and with a controller (A, then a key). Does the new key work after closing the menu and after restarting the game? Is the swap clear when you pick a key another action uses? | pending |
| M18 | Start screen and Recomp Launcher | Run `OpenJamboree.exe` in the project folder: does Play start the game with your saves? Try Settings (change a value, check it in game), Tools (back up saves, shortcut) and Game files (Build again shows progress), with the mouse, keys and a controller. F11 toggles fullscreen. Then add the release to the Recomp Launcher from a folder (Developer tools): does Easy Setup ask for the game and keys, build, and play? | pending |
| M20 | Several controllers (bug 36) | Pair two to four controllers and start the game. Is each one its own player (check the log's `input: gamepad ... player N` lines), in the order they connected? Start a party with as many players: does each controller move its own character and play its own minigame side? Unplug and replug player 2's controller: does it come back as player 2? With `multi_controller=0`, do all controllers play as player 1 again? With a Switch and an Xbox controller: on each player's turn, after their first press, do the four-dot prompts show their own controller's positions (bug 37)? | confirmed 2026-12-07: separate controllers work as separate players (owner); the mixed-layout prompts weren't reported on separately |
| M21 | Widescreen (F1, Graphics) | Set Aspect ratio to 21:9 with a 21:9 window or fullscreen on an ultrawide screen (or 32:9). Do the board, characters and HUD look right, and does switching back to 16:9 (console) look normal straight away? Play a minigame or two at the wide shape: anything cut off, stretched or empty at the sides? | confirmed 2026-12-07: the owner played the widescreen branch build (with 1.0.6 local multiplayer merged in) and everything worked |
| M12 | Xbox and Switch board and balloon buttons | Switch between physical Xbox and Switch Pro pads while each menu is open. Check A for Dice Block or the balloon destination, X for Look Around, and Y for Board. | pending |

## 8. Next steps

M. macOS (Apple Silicon), branch `feat/macos-arm64`. Done: platform layer, build, SDL3/Metal window, input, audio,
   the startup screen, and the memory ordering of the recompiled code on arm64 hosts (bug 41). The game boots and
   submits GPU work. Next, in order:
   1. A Metal renderer (`runtime/gpu_metal.m`) behind the same interface as `gpu_gl.c` (the functions `gpu_nogl.c`
      stubs): work queue and GPU thread, presenting guest framebuffers (`gpu_gl_present_buffer`), then the texture
      cache and formats (BCn/ASTC are decoded on the CPU today and can be reused), render targets, fixed state
      (blend, depth/stencil, raster), draws, constant buffers, then compute (QMD) and the readback rules of bug 34.
   2. Shaders: keep `shader.c`'s GLSL and turn it into MSL through SPIR-V (glslang, then SPIRV-Cross's MSL backend,
      whose headers are already in `runtime/spvc`). Cache the MSL and the Metal binary archive per shader hash.
   3. The F1 settings panel, the FPS counter and F7 screenshots drawn by the Metal renderer.
   4. OpenH264 for macOS (the intro movie), a start screen (the .NET `net10.0` target builds and unpacks a `.nsp`
      already) and an `.app` bundle with SDL3/SDL2 inside.
   5. More than one controller on macOS (one SDL3 gamepad for now) and motion.

0. AMD: the mapped readback (1.0.4) still crashed on both cards. A log from a build with fix 2 (persistently mapped
   compute staging, bug 34) from game713 (RX 9070) or pretoleane (RX 7800 XT), issues #32/#47. If it still crashes,
   read compute results straight from the dispatch's buffers on AMD (no staging copy). Find out which version game713's `.nsp` is (bug 33, issue #34).
1. Owner check M13 on the cold-cache fix (bug 29). Then recheck the older first-entry gaps on the other boards
   (section 9) and the Galleria `bd05` stall with the fix. Compare Raceway with the volcano board in both launch orders.
2. Remaining cold-load black areas: why skipped materials leave black silhouettes rather than nothing
   (a depth or shadow pass still draws). Trace one frame with a bounded `SWR_TRACE_EVERY`.
   NVIDIA's first in-process binary load (20-700 ms with a cold driver cache) is the remaining first-load stall.
   Shaders never seen on the machine would need precompiling from the dump's own shader archives (option B in bug 29).
3. Recheck the intermittent Mega Wiggler Look Around freeze if a subsequent session produces a matching stall log.
4. Record the results of owner checks M1-M10, M12, M13, M15, M17 and M18 in the playtest log (section 7).
   Local multiplayer (bug 36) is done on Windows; left out: motion (at rest) and single Joy-Con mode for players 2-8,
   and more than one player on Linux (X11).
   Run the F1 settings menu on Linux (X11) once, since it has only been compile-checked there.
5. Full 10-turn parties through the results screen, and board-specific events on all seven boards.
6. Bug 12's real cause (why the console keeps the snapshot copy), then drop the workaround.
7. Board: a waiting player (Mario, on a space further down the path) looked see-through. Check whether that's the
   game's own fade or a rendering bug.
8. Hold-to-start ("-/+ Start!" in minigame practice) and other hold inputs with a real pad.
9. Balloon map frame rate (bug 38): time the game's per-frame wait on that screen (vsync event vs GPU fence), and
   the 1920x1080 pass that reads 10-14 ms of GPU time at any resolution.
   Why the hints rebuild is slower (see above) before using it; audio by ear, performance on long sessions.
10. Packaging: make `--link` the tool's default, and a release check that no file in the package came from the dump. `docs/CHANGELOG.txt` has an OpenJamboree section, kept current per change.
11. Release: 1.0.7 is out (2026-12-07; 1.0.6 on 2026-12-07, 1.0.5 on 2026-12-06, 1.0.4 on 2026-12-05, 1.0.3 on 2026-12-03, 1.0.1 and 1.0.2 on 2026-12-01, 1.0.0 on 2026-11-30). Next: submit it to the RecompLauncher catalog (recomplauncher.com/submit?platform=pc,
    after a release carrying the new `recomplauncher.json`) and point the README badge at its game page, and test it on AMD and Intel graphics. Linux package: a runtime and the `OpenJamboree` command line built in an `ubuntu:22.04` container,
    as a `.tar.xz` and an AppImage.
15. Widescreen: scenes that show black past their edge at 32:9 (the minigame preview); the HUD stays in the 16:9
    area (anchoring corner elements to the window's edges would need the layouts' own panes moved).
14. Game updates (after 1.0, decided 2026-11-30): multi-version setup aimed at 2.4.0, the only update a Switch can
    still download. Setup takes an optional update file (the unpacking is already in `launcher/app/Dump.cs`), knows
    each version's `exefs/main` fingerprint, and keeps saves apart or backed up when the version changes. The board
    button hook in `runtime/kernel.c` is pinned to 1.1.0's addresses and needs them found again per version. 2.3.0
    (the Fulixts fork's target, setup-only support there, no runtime fixes of its own) can follow with its fingerprint
    `c84556140322...` once someone with a 2.3.0 dump tests it.
12. Launcher updates: the Update button is in since 1.0.1 (issue #25) and the first real update, 1.0.1 to 1.0.2 from
    GitHub, works (section 7). The 1.0.0 start screen only links to the release page, so 1.0.0 players update by hand
    once. Later, if the zip grows: download only the changed files, and set up the new version beside the current one
    while the player keeps playing (mkw-recomp's `prepare.py --next`).
13. Identify the work limiting fast-forward in heavy scenes and measure same-landmark progression on a CPU board
    turn and in an active minigame (F8 cycles 1x, 2x, 4x; `SWR_SPEED` in section 4 starts at a speed).

## 9. Board coverage

Background Party Rules smoke tests on Switch 1 v1.1.0 with an isolated save. The first pass checked board entry,
intro dialogue, the turn HUD, spaces and movement. Full parties and later board events remain open.
The game has seven boards. Western Land, Mario's Rainbow Castle and King Bowser's Keep require Silver, Gold and
Diamond Player Rank, respectively. [Nintendo's board guide](https://www.nintendo.com/au/games/nintendo-switch/super-mario-party-jamboree/)
The locked-board run used a local test build that exposed the three boards on the isolated save and ran the
reveal scenes. This covers the board paths after availability checks. Normal achievement progression remains untested.

| Board | Confirmed path | Findings |
| --- | --- | --- |
| Mega Wiggler's Tree Party | Resume, turn 1 and exit to the balloon | Existing coverage includes autosave and a minigame return |
| Rainbow Galleria | New party, turn 1 dice and walking, exit, new save slot dated correctly | Up to 7.2 s without a new frame during first entry. A later run with warmed shader caches had no gap over 1.5 s on entry |
| Goomba Lagoon | New party, turn 1 CPU dice and walking, exit, new save slot dated correctly | Up to 4.6 s without a new frame during board entry |
| Roll 'em Raceway | New party, opening, turn 1 CPU kart movement and coin result | Up to 4.8 s without a new frame during board entry. Owner later reported temporarily black assets on first load, with a 3.8 s frame gap in that run (bug 29) |
| Western Land | Reveal, new party, first CPU movement and Lucky Space roulette | Up to 2.7 s without a new frame during board entry. The slowest source shader job in that window took 1.83 s |
| Mario's Rainbow Castle | Reveal, new party, autosave, turn 1 player dice and walking, exit | Up to 4.6 s without a new frame during board entry |
| King Bowser's Keep | Reveal, new party, Impostor Bowser introduction, turn 1 CPU dice and walking, Creepy Dice Block result | Up to 4.2 s without a new frame during board entry |

On Rainbow Galleria, the stall sample caught the host GL thread in `glCompressedTexSubImage2D` with about
32 MB of queued calls and 14 guest fence writes held behind a compute readback. The timeout released the
held writes. Roll 'em Raceway also logged the compute readback timeout. Both boards resumed rendering.
This identifies where the load stalled in those samples. The cause of the slow driver call is still open.

A follow-up Rainbow Galleria resume used identical save copies and empty runtime shader caches. During the first
20 seconds after opening the board archive, the longest frame gaps were 522 ms with the default configuration
and 498 ms with `SWR_DRV_EXCL=1`. Each run recorded six gaps over 50 ms and none over 1.5 s. This resume test
did not reproduce the multi-second pause from new-party entry. The default driver configuration stays in use.

Later runs started a new Rainbow Galleria party with an empty runtime shader cache, both directly and after
resuming and exiting Mega Wiggler's Tree Party in the same process. The largest recorded frame gaps during
entry were 545 ms and 573 ms, respectively. Texture work on the GPU thread accounted for 267 ms and 298 ms of
those frames. The transition replay ran for about 41 seconds after opening the Galleria archive and logged no
pause over 1.5 s. The original 7.2 s stall remains open.

## 10. Minigame coverage

Minigame Bay, Free Play, "All" list, 2026-11-26/27, background mode with CPU opponents on Easy and the test
player pressing A only when the screen waits. The sweep captured a frame about every 1.3 s. The local evidence
at `_work/save-library/evidence/mg/NNN` now keeps representative frames for each tested game and the full
sequences for Hot Cross Blocks (6), Luigi Rescue Operation (64) and Jr.'s Jauntlet (72).
Index = position in the 14 x 8 list.

- **Played to the results: 107 of 112.** The other 5 (indices 73-77) are still locked ("?") on the test save.
- **Pro Controller, 82 games:** every one reached its results menu (or, for 1-player challenges, its score screen)
  with nothing missing or broken in the captures. Luigi Rescue Operation (64) hit the script's 5.5 minute limit:
  it's a room-by-room puzzle the idle test player never solves, and it rendered normally throughout.
- **Motion minigames, 25 games, played as one Joy-Con (bug 19):** Tilt-a-Golf, Night Lights, Hammer It Home,
  Twist and Sort, Shuttle Scuttle, Tiny Triathlon, Pickax Dash, Arch Rivals, Income Stream, Dorrie Pedal-Paddle,
  Robo Arm Wrestle, Coin Corral, Fast Fishing, Roll with It, Rosalina's Radical Race, and the ten cooking games
  (Soup Troupe, Parfait the Course, Whisk Cream, Spread 'n Butter, Short-Stack Chef, Burger Builders, Footlong
  Frenzy, Copycat Curry, En Barb!, On the Beet). All started, ran and finished. Their motion input (the right
  stick) was checked by hand only in Tilt-a-Golf.
- Bugs found and fixed on the way: the sea at Minigame Bay (bug 18), motion minigames (bug 19), and a game-wide
  freeze when the audio device stalled, hit about 86 minutes into the session (bug 20).

For the owner to compare with the console (not known to be wrong):
- Jr.'s Jauntlet (72): the arena floor shows horizontal scanlines over its pictures. It reads like a screen effect.
- Hot Cross Blocks (6): with four CPUs one round lasted 5+ minutes.
- The Rewards / achievement screen: plain black below its header.
