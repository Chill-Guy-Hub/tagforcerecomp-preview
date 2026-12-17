# `libduel_draw`: duel presentation

`libduel_draw` is loaded at `0x09A15300` with `libduel_eng` and `libduel_mgr` for a duel. It draws the field, the cards, the effects and the HUD from the rules engine's state. The module has about 3700 functions; this directory covers the first small helpers.

## Current C++ swaps (`helpers.cpp`, names in `draw_data.h`)

| C++ | Original | What it does |
|---|---|---|
| `SetDrawFlags` | `FUN_09a1779c` | Clears (mode 0), sets (mode > 0) or only queries (mode < 0) bits of the drawing-option word; returns the bits that were set before. |
| `FindSortedTableIndex` | `FUN_09a16494` | Binary search of an unsigned key in a table of records sorted by their first word; index or -1. |
| `GetSceneRecord` | `FUN_09a21638` | Address of one slot's scene record (0xB0 bytes) of one player; slots 0xB..0xD live in the player block named by a lookup table. |
| `GetSideWord14`, `GetSideWord1C` | `FUN_09a76514`, `FUN_09a7652c` | The engine's words at +0x14 / +0x1C of the player record behind a screen side (meaning not mapped yet). |
| `IsSideTargetAllowed`, `IsSideActing` | `FUN_09a76808`, `FUN_09a76644` | The engine's target-allowed / can-act answers for the player behind a screen side. |
| `IsViewSide`, `IsSideType0` | `FUN_09a765d0`, `FUN_09a765e8` | View-player and type-0 checks for the player behind a screen side. |
| `FindHandUid`, `CanAttackAny` | `FUN_09a76718`, `FUN_09a76730` | Find a card UID in a hand, and query whether a slot can attack any target. |
| `GetSlotCounter1A90`, `GetSlotCounter1513`, `GetSlotCounter1439` | `FUN_09a767a8`, `FUN_09a767c0`, `FUN_09a767d8` | Forward slot-counter lookups to the rules engine after translating screen side to engine player. |
| `GetZoneCount`, `GetListCardLevel` | `FUN_09a76868`, `FUN_09a76898` | Query a player's zone count and a card level in the current list. |
| `IsDrawStateWordSet` | `FUN_09a7ab70` | Tests a state word for "not zero" (meaning not mapped yet). |
| `GetNeutralTurnCode` | `FUN_09a765a4` | 2 when the engine reports the neutral turn player, else 0. |
| `GetDuelDrawHeapHandle` | `FUN_09a2d8dc` | Reads the shared heap handle from the module's draw-heap global. |
| `DepthEnable`, `BlendEnable` | `FUN_09a37898`, `FUN_09a378e4` | Toggle GE depth/blend state and configure depth writes or the blend equation. |
| `CameraEnd`, `ClearStencil`, `SetDrawOffset` | `FUN_09a37ef0`, `FUN_09a37f90`, `FUN_09a37fd8` | Restore camera matrix stacks and append viewport, clear, and offset commands to a layer's display list. |
| `GetFramebufferAddress`, `MultiplyModelViewProjection` | `FUN_09a38024`, `FUN_09a38248` | Select a framebuffer in EDRAM and combine projection, view, and current model matrices. |
| `RestoreProjection`, `StripMatrixTranslation` | `FUN_09a3844c`, `FUN_09a3849c` | Rebuild perspective projection from saved values and clear translation from a 4x4 matrix. |
| `PushIdentityMatrices`, `PopAllMatrixStacks` | `FUN_09a384f8`, `FUN_09a3856c` | Push identity transforms or pop the projection, view, texture, and model matrix stacks. |
| `SaveCameraMatrices`, `PushSavedCameraMatrices` | `FUN_09a385c0`, `FUN_09a3863c` | Save the active camera matrices and projection parameters, then restore the matrices onto the GE stacks. |
| `MultiplyMatrix3ByRotationX`, `MultiplyMatrix4ByRotationX` | `FUN_09a387e8`, `FUN_09a38848` | Post-multiply 3x3 or 4x4 transforms by an X-axis rotation. |
| `ConfigureHelpIndexFont`, `IsHelpHeading` | `FUN_09a72664`, `FUN_09a726d8` | Set the help index's text style and recognize its localized heading marker. |
| `DrawUiRectangle`, `DrawScaledUiSprite` | `FUN_09a72718`, `FUN_09a727d8` | Append a solid rectangle or a scaled sprite to the UI display list. |
| `ClearHelpText`, `ConfigureHelpTextFont` | `FUN_09a72d98`, `FUN_09a72f38` | Release and reset the help-text window state, then configure its font. |
| `GetHelpSceneAction`, `ConfigureHelpSceneHeadingFont` | `FUN_09a73d68`, `FUN_09a74088` | Map pad input to help-scene actions and set the heading font. |
| `ClearHelpGuide`, `ConfigureHelpGuideFont` | `FUN_09a745e0`, `FUN_09a74614` | Release and reset the help-guide window state, then configure its font. |
| `EndLifePoint2D`, `DrawLifePointCounterBack`, `GetLifePointDigit`, `DrawLifePointDigit2D`, `DrawLifePointShowBack`, `DrawLifePointGlyph`, `DrawLifePointPanel2D` | `FUN_09a66310`, `FUN_09a67084`, `FUN_09a67acc`, `FUN_09a67734`, `FUN_09a67fd4`, `FUN_09a682d4`, `FUN_09a683b0` | Restore the life-point projection, select visible decimal digits, and draw the compact or wide LP counter panels, backgrounds, and glyphs. |
| `RestoreSavedProjection`, `StripMatrixTranslation`, `PushIdentityMatrices`, `PopAllMatrixStacks`, `SaveDuelMatrices`, `PushSavedDuelMatrices` | `FUN_09a3844c`, `FUN_09a3849c`, `FUN_09a384f8`, `FUN_09a3856c`, `FUN_09a385c0`, `FUN_09a3863c` | Restore projection settings, strip translation from a matrix, and save or push the duel's projection, view, texture, and model matrix stacks. |
| `SetSceneMode`, `MarkEffectRequests`, `CloseSceneMode5` (`scene_helpers.cpp`) | `FUN_09a2deac`, `FUN_09a2ff1c`, `FUN_09a2e9f8` | Store the scene mode and raise the engine request flag of the same number; raise request flags 42 and 45; leave scene mode 5 (drawing options 0..2, scene step 2, a 16-frame fade to black). |
| `ResetBoardViewport`, `SetPileColour`, `DrawSpriteAt`, `CursorAlphaTestHook` (`scene_helpers.cpp`) | `FUN_09a1f668`, `FUN_09a20b94`, `FUN_09a22698`, `FUN_09a27214` | Record the board list with a full-screen viewport; tint the card piles dark grey or plain; draw one sprite-sheet rectangle unscaled; switch the cursor model's alpha test. |
| `GetFieldCursor` (`scene_helpers.cpp`) | `FUN_09a2652c` | Copy the packed field cursor (side, zone, index) with the index made valid for its zone: 0 in zones 12/13, the last card in zones 14/15. |
| `IsModelAnimationDone`, `RewindModel` (`scene_helpers.cpp`) | `FUN_09a38d30`, `FUN_09a38d80` | Whether a model's animation reached its last frame; select animation 0 and update by zero frames. |
| `small_helpers_a.cpp` (23) | `0x09A15300`..`0x09A2D8F8` | Module start and archive registration, sorting the module's lookup tables, clearing draw/scene blocks, the scene list walk, keyframe-curve colour, speed tables, the left card panel, texture setup, and the two draw heaps (alloc/free). |
| `small_helpers_b.cpp` (23) | `0x09A2D908`..`0x09A39150` | The scene-mode state block (`SceneState`, handler table), scene draw bits, scene input and window, the card picture panel, framebuffer-as-texture, matrix scale/translate/transpose and model-view-projection, sounds started or stopped at a frame, duel speed values. |
| `small_helpers_c.cpp` (22) | `0x09A391A4`..`0x09A764E4` | A handler record, the centred window, stencil list reset, LP/overlay/camera block clears, the card-name banner, a vector tween, storing the view matrix, UI flags, the help-scene close fade, sorting four tables, card-name lookups, the side-to-player map, hand and deck counts. |
| `small_helpers_d.cpp` (22) | `0x09A764FC`..`0x09A769BC` | Wrappers that turn a screen side into the engine player and ask libduel_eng: extra deck count, field slots and zones, card commands, field-card statistics, the UID search, effect values, zone entries, and two unmapped engine actions. |

New engine NID names used by these four files are declared at the top of each file (`nid_more` / `eng_more`, marked "(guess)" where the meaning is inferred); they should move to `ehsys.h` / `draw_data.h` once reviewed. `0xE32C01D3` is named `GetActiveStepCode` in `small_helpers_a.cpp` and `GetCardCommandQueryMode` in `small_helpers_d.cpp`: one engine word read two ways, meaning not settled.

## Notes from reading the generated code

- **Field cursor** (`kFieldCursor`, `0x09E64380`): one halfword, bit 0 the screen side, bits 1..5 the zone, bits 6..15 the index in the zone. `GetFieldCursor` shows that zones 14 and 15 count their cards with `GetSideWord14` / `GetSideWord1C` (the cursor goes to the last card), so those two engine words are card counts of two piles of a player (which piles is not mapped yet). Zones 12 and 13 always use index 0.
- **Scene mode** (`kSceneModeIndex`, `0x09E6718C`): `SetSceneMode` stores it and, for 0 or more, raises BOOT's request flag with the same number (`kRequestFlags`, `0x08A653B8`, 96 bytes; `ehsys::nid::SetRequestFlag`). `MarkEffectRequests` raises flags 42 and 45. `CloseSceneMode5` sets `kSceneModeStep` (`0x09E671C8`) to 2.
- **Pile tint** (`SetPileColour`): dims only when the word at `0x09E4D650` is non-zero and bit 4 of the ehsys graphics state word is set.
- **Model animation**: `IsModelAnimationDone` compares `GetModelFrame` (a float in f0) with `GetModelProperty` (the last frame); `RewindModel` selects animation 0 and updates by a step of 0.0 (an all-zero parameter block).
- **Projection parameters**: `0x09E6A48C` holds the current projection parameters (`kProjectionParameters`, read by `FUN_09a3844c`); `0x09E6A5A0` is the copy `FUN_09a385c0` saves after the four matrices (`kSavedProjectionParameters`). They used to share one name with two values.
- **Duplicate swaps (open)**: `camera_matrix.cpp` and `matrix_stack.cpp` both register swaps for the same six functions (`0x09A3844C`, `0x09A3849C`, `0x09A384F8`, `0x09A3856C`, `0x09A385C0`, `0x09A3863C`). Only one of each pair can be active; one set should be removed after comparing them.
- **Running the replay check**: `tfdecomp.py check --session` runs `tools/test/replay.sh` in MSYS2, which needs `python`. In a plain MSYS shell `/ucrt64/bin` is not on the path; start it with `MSYSTEM=UCRT64` (as the replay of this batch had to be).

## Verification

The ten scene helpers in `scene_helpers.cpp` and the 90 functions in `small_helpers_a..d.cpp` pass the static function-start check (100 new swaps, no errors) and the full build. None of the 100 has been exercised in a replay yet, so they are unverified at runtime. `SetSceneMode`, `MarkEffectRequests` and `GetFieldCursor` declare the memory they write and `IsModelAnimationDone` is pure, so these four can be checked with `TF_DECOMP_VERIFY`; the other six write display lists or start a fade and can only be compared by captures.

Chosen from `tools/decomp/decomp_cobertura.sh` on the Free Duel session `sessao_20261014_205658` (frames 0..6000): 426 of the module's functions run there; these are the hottest tiny ones. A complete Free Duel played by the CPU on both sides (`python tools/test/tf.py duelo --auto --fim --lento`) ends identically with and without the swaps (frame 28926, J0 = 0 LP, J1 = 800 LP, turn 24). `TF_DECOMP_VERIFY` was not run clean on this module yet: the verify run of the recorded session diverges on a `libtitle.InitTitleList` mismatch before the duel starts, and the duel route of `tf.py` did not finish under verify.

`GetDuelDrawHeapHandle` (`FUN_09a2d8dc`) was verified on `sessao_20261213_172841` through frame 18,000. The replay called it and reported no mismatch with `TF_DECOMP_VERIFY=1 TF_DECOMP_VERIFY_ONLY=libduel_draw.GetDuelDrawHeapHandle`.

The card-selection window helpers and picked-entry accessor are grouped in `card_selection.cpp`. The picked-entry accessor optionally copies the active list to its output buffer and returns the list count; the two reset entry points clear the shared selection subwindow, while the three draw entry points pass a stack-backed value through the window renderer.

The seven render-state and camera helpers above are submitted as a grouped batch. The six display-list/matrix functions call GE helpers with stateful side effects and therefore are not eligible for automatic result comparison. `DepthEnable`, `BlendEnable` and `GetFramebufferAddress` ran in the focused replay of `sessao_20261213_172841` through frame 18,000; `GetFramebufferAddress` had no mismatch. The other four helpers were not reached by that session and remain unverified at runtime.

The nine side-to-player wrappers above were included in a focused verify replay of `sessao_20261213_172841` through frame 18,000. The replay finished without mismatch or crash, but it did not call any of these nine functions, so they remain unverified at runtime.

The eight camera/matrix helpers above are a grouped batch. They call stateful GE matrix routines and are not eligible for `TF_DECOMP_VERIFY` result comparison; the static function-start check and a full build pass, but these eight replacements have not yet been exercised in a replay.

The ten help UI functions above are a grouped batch. The font, window, and drawing helpers change engine or display-list state and are not eligible for result-only verification; the action and heading queries are eligible. Runtime coverage depends on opening the help screens, and this batch has not yet been exercised in a replay.

The seven life-point display functions above are a grouped batch. The digit selector is pure; the other six update projection or graphics display-list state. This batch has passed static registration checking and the isolated build, but has not been exercised in a runtime replay.

The six matrix-stack functions above are a grouped batch. They change GE matrix state or write the module's matrix snapshots, so they are not eligible for result-only verification. Static registration and the isolated MSYS2 build passed; runtime replay has not yet exercised them.
