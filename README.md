# Noctaly's Editor Utils — selection-based object tools and clearer help

## Targets
- Geometry Dash 2.2091 (Windows x64 and Android arm64)
- Geode SDK 6.2.1
- C++23

## Important layout note
The source files are intentionally flat under `src/` to match the repository layout shown in the supplied GitHub Actions logs. Includes are correspondingly local (`"EditorUtilsMenu.hpp"`, `"IdCleanerPopup.hpp"`). CMake recursively discovers all `src/*.cpp`.

## CI
`.github/workflows/build.yml` uses `geode-sdk/build-geode-mod@main` with `Win64` and `Android64`, then combines the platform artifacts.

## Current implementation scope
- Editor pause menu launcher.
- Editor Utils popup.
- Id Cleaner scan/report and safe unused-group assignment cleanup with in-memory undo.
- The popup exposes 13 tool entries, with each feature implementation kept in its own source module.

## Safety / binding notes
- Cleaner does not delete trigger objects. It reports orphan/broken trigger cases only.
- Object pointers in the undo snapshot are valid only while the same editor session remains alive. The popup is owned by the editor workflow; close/reopen the editor to discard undo state.
- Review generated Geode v6.2.1 bindings for all GD member access when changing target bindings.


## Module 5 — Smart Batch / Detail Optimizer

- Scans `LevelEditorLayer::m_objects` with `CCArrayExt<GameObject*>`.
- Flags possible duplicate groups using object ID, position, rotation, scale, and content size.
- Displays an estimated High Detail / Low Detail count difference.
- Allows selecting all detected duplicate groups or clearing the selection.
- Can mark the extra object copies in selected groups as High Detail.
- Captures the prior High Detail flags in memory before changing any object and provides an Undo action.
- Does not delete objects. Exact transform matches are suggestions and may be intentional overlaps.

`GameObject::m_objectID` and `GameObject::m_isHighDetail` are used with explicit `TODO(VERIFY-BINDINGS)` notes to cross-check the generated Geode v6.2.1 GD 2.2091 headers for both platforms. This environment does not contain the Geode SDK, so this phase is source-prepared but not locally compiled.


## Module 6 — Beat-Snap & Drop Marker Generator

- Adds a Beat Markers entry to the Editor Utils popup.
- Provides BPM, millisecond offset, and transient interval controls.
- Draws temporary color-coded vertical guide lines over the editor.
- Does not create or modify gameplay objects or saved level data.
- The editor-units-per-second conversion is an approximate configurable constant and should be calibrated against the current editor/game speed before treating marker placement as exact audio synchronization.
- This source has not yet been compiled against the user's local Geode SDK build; validate both Windows x64 and Android arm64 in CI.


## Module 7 — NONG & Mashup Sync Calibrator

- Adds millisecond offset preview with ±10 ms and ±100 ms controls.
- Includes session-only save, restore, reset, and a four-step preview checkpoint selector.
- This is a calibration UI preview only; it does not alter song playback, NONG files, or saved level data.

## Pink launcher and help

- The editor pause layer now uses a pink gear icon asset as the Editor Utils launcher, with a built-in fallback icon if the asset cannot be loaded.
- The Editor Utils popup includes a `?` help button describing each available feature.
- Validate both Windows x64 and Android arm64 using the repository GitHub Actions workflow; this source has not been compiled in this environment.


## Module 8 — Smart Object Alignment
- Select objects from the current editor object list in the popup.
- Align selected object center positions to left, right, top, bottom, or the horizontal/vertical center.
- Distribute three or more selected objects evenly across the horizontal or vertical axis.
- Undo restores the positions from the most recent alignment/distribution operation.
- The tool changes object positions in the active editor session; save the level in Geometry Dash if you want to keep the changes.
- The list currently shows up to 60 objects at once. Align/distribute uses object center positions, not sprite edges.
- Validate Windows x64 and Android arm64 in GitHub Actions before relying on the build.


## Module 9 — Smart Object Grouping
- Select at least two objects and choose Make Group.
- Select Group marks the active group's members in the object list.
- Ungroup removes the active group without deleting its objects.
- Left, Right, Up, and Down move every object in the active group together by one editor unit.
- Group membership is stored in memory for the current editor session only; it is not written into the level file and does not persist across game restarts.
- Object list currently displays up to 45 objects. Group names are automatically assigned.
- This module does not clone objects; duplicate-group support is not included because safe object cloning requires verified Geode bindings.


## Module 10 — Object ID Search & Replace
- Increase/decrease the object ID to find and the replacement object ID.
- Preview scans the current editor and reports the number of matching objects without changing them.
- Apply changes the matching objects' object IDs; Undo restores the previous IDs from the latest operation.
- This version searches object IDs only. Group-ID and color-channel search, visual highlighting, and multi-result selection are not implemented.
- Save the level in Geometry Dash to keep applied changes. Test in a copy of the level first.


## Module 11 — Batch Position Nudge
- Choose a target object ID and a movement step (1, 5, or 10 editor units).
- Preview shows how many objects match the target ID without moving anything.
- Left, Right, Up, and Down move all matching objects by the selected step.
- Undo restores the positions from the latest batch nudge.
- Test on a copy of the level and save in Geometry Dash to keep changes.

## Module 12 — Level Object Audit
- Read-only scan of total objects, unique object IDs, and High Detail versus normal objects.
- Shows the 12 most common object IDs and approximate position bounds.
- Rescan refreshes the report after edits.
- This module does not modify the level.


## Module 13 — Batch Object Rotation
- Select a target Object ID using the ID decrement/increment controls.
- Choose a rotation step of 15, 30, or 45 degrees.
- Preview captures the matching objects without modifying them.
- Apply Rotation adds the chosen angle to each matching object's current rotation.
- Undo restores the previous rotations from the last operation.

## Module 14 — Batch Object Scale
- Select a target Object ID.
- Cycle through uniform scale multipliers of 1.25x, 0.75x, and 1.5x.
- Preview captures matching objects; Apply Scale multiplies both scale axes by the chosen factor.
- Undo restores each object's previous X/Y scale.

## Module 15 — Object Position Mirror
- Select a target Object ID and choose a mirror axis.
- Preview captures all matching objects.
- Mirror reflects their positions around the average center line of the matched objects.
- The horizontal-axis option mirrors left/right around a vertical line; the vertical option mirrors up/down around a horizontal line.
- Undo restores previous positions. This changes positions only; it does not flip sprite artwork or rotate objects.

All three tools operate on every object with the chosen Object ID, not on the editor's current selection. Preview before applying and test on a duplicate level. Changes are in the current editor session until the level is saved in Geometry Dash.


## Version 1.1.0 — Eclipse-style UI pass
- Reduced the Editor Utils popup height so it stays inside the editor viewport.
- Kept the two-column tool list scrollable and gave rows more vertical spacing.
- Replaced plain tool launch buttons with Geometry Dash's native square check togglers. One-shot tools open their own panels and use the checkbox as a selection indicator. Heatmap is the true on/off overlay toggle.
- Replaced the tall Help alert with a compact, one-feature-at-a-time guide. The next-feature button stays at the middle-right, with a previous button on the left.
- Increased the bottom-right gear launcher sprite scale from 0.12 to 0.36 and enlarged its touch target.
- This source has not been compiled in this environment. Validate Windows x64 and Android arm64 with GitHub Actions before installing.


## Version 1.1.0 — Persistent tool controls
- Tool rows now use square gear controls to open each tool's settings popup.
- Heatmap remains a checkmark-style on/off toggle and restores its checked state when the menu is reopened during the same game session.
- Mod metadata and CMake project version are bumped to 1.1.0.
- Windows and Android targets remain Geometry Dash 2.2091.


## Version 1.1.1 — Tool UI polish
- Refined the Editor Utils launcher list and removed the separate all-features guide.
- Added a small contextual help button to each implemented tool popup.
- Added a compact Heatmap help button at the top-right of the Heatmap row.
- Reduced the vertical size of the tallest tool panels and tightened their scroll areas.
- Kept Geometry Dash 2.2091 as the Windows and Android target.
- Source prepared for Geode SDK 6.2.1; compile and in-game layout checks are still required on both platforms.


## Version 1.2.0 — UI overhaul
- Replaced font-based gear glyphs in the main tool list with Geometry Dash's native options gear sprite inside square buttons.
- Shortened tool labels to prevent clipping in the two-column menu.
- Improved tool-label contrast and spacing.
- Added a dark report card and clearer section headings to Dead-ID & Orphan Cleaner so scan results are readable against the pink popup.
- Updated the mod version to 1.2.0.

Build targets remain Geometry Dash 2.2091 for Windows x64 and Android arm64 with Geode SDK 6.2.1. This source has not been compiled locally; verify both targets in GitHub Actions.


## Version 1.2.1 — Selection-based batch tools
- Batch Nudge, Batch Rotation, Batch Scale, Object Mirror, and Object ID Replace now operate on the objects selected in the Geometry Dash editor instead of scanning the whole level for an Object ID.
- These tools capture the selected-object set when Preview is pressed; changing settings requires a new preview.
- Each tool's help text explains what selection is affected, what Preview does, what Apply changes, and what Undo restores.
- Object ID Replace still asks for a replacement Object ID, but no longer asks for a search Object ID.
