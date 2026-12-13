# Experimental expanded vehicle registration

**Experimental: back up your saves before enabling this feature. There is no
supported undo.** The allowance is 40; safe storage of 40 cars has not been
established. Validation covers a small number of extra registrations on one
console and game build. A replaced car can remain in the world.

Based on VI-Patch 1.9.5, commit `64766a7`. Test build 9 retains the registration
check, phone assignment correction, locked warning/status row, and corrected
Pay 'n' Spray counter and list. It adds automatic activation on load, remembered
opt-in for manual saves and autosaves, and isolation between opted-in and
unmodded saves. The physical garage-capacity getter remains original. No
physical spaces or phone-list slots are added. Sections marked Test1 through
Test6b below describe earlier builds, not current activation behavior.

## Use

For an upgrade from an earlier test build, fully close GTA and stop the old
VI-Patch payload. Load this release's `vi-patch.elf` before launching GTA. Never
run two VI-Patch payloads together. Early startup is necessary to observe the
initial Continue/autosave load and preserves the existing startup timing used
by VI-Patch's display patches.

The existing Unlock hidden settings option must be enabled for the menu row.
Open Settings > VI-PATCH > Experimental. Before activation, the row offers
**Enable expanded registration (X/12)** and displays this description:

> EXPERIMENTAL: This feature may permanently change your save. Please back up
> your save data BEFORE enabling it. There is no supported undo option.

The user requested this visible warning in place of a separate dialog. Selecting
the row's enable control applies the feature. The activated row becomes read-only
**Stored vehicles: X/40**, without an ordinary Disable action. L3 + R3 has been
removed. Reopen the shop or phone if it was already open during activation.

An already over-limit save activates automatically once the filtered registered
count is stable. A save with 12 or fewer registered cars also activates if its
contents match a recorded opt-in. Neither path requires opening Settings or
pausing. A separate unmodded save with 12 or fewer registered cars stays off;
its replacement autosave clears the previous autosave opt-in. The counter
follows the inspected shop filters rather than raw vehicle inventory length.
Unknown containers or unreadable state produce no inferred count.

After enabling at 12 or fewer, allow a successful manual save or autosave to
finish while VI-Patch remains running. Opt-in is remembered for that saved
state. Enabling alone does not modify the previously saved slot. The payload
records receipts under `/data/vi-patch/garage-saves/`, bound to the account,
slot, size and SHA-256 of the saved contents. Manual slots use their disk image;
autosaves use the successful save-memory API buffer. Back up this receipt
directory with your saves. Copying, editing, restoring or moving a save can
invalidate a receipt; a save at 12 or fewer may then need manual activation.
Receipts are local to this fork and are not embedded in the game's save data.

The payload briefly suspends the game for checked code changes, revalidates
the load generation and supported targets, verifies writes and resumes.
Failures attempt to restore preceding states. Recognized old capacity
overrides are restored to original code. The observers fingerprint save data
read-only; they do not edit vehicle records or game save buffers. The game
itself can save the effects of added registrations. Status and errors go to
`/data/vi-patch/payload.log`.

Stopping the payload does not uninstall resident native observers or script
patches. Fully close GTA for a clean unpatched process. A 13-car test save
survived an unpatched load, save and restart, but this does not establish
predictable behavior for all saves or all 40 registrations.

## Test build 9 validation and limits

- Console tested: GTA VI PS5 `PPSA38500`, version `01.002.001`, firmware 13.60.
  Compatibility is guarded by function fingerprints and owned/empty memory
  checks. Other game builds and combinations of mods remain unverified.
- A 13-car save activated without Settings. Loading an unmodded 12-car slot
  restored the original registration, phone and shop code.
- Manual activation at 12, saving to a new manual slot, reload and a fresh
  game process preserved opt-in. The saved image matched its receipt.
- With VI-Patch running before GTA, a fresh process using Continue loaded an
  opted-in 12-car autosave and activated without opening Settings.
- Loading the unmodded 12-car slot and allowing an autosave left all garage
  patches off and removed the old autosave receipt. The opted-in manual slot's
  receipt remained intact.
- The player verified the locked, grayed-out On row, readable warning and
  corrected shop counter/list in the earlier menu builds retained by Test9.
- 248 isolated checks and digest comparisons cover script writes, menu/count
  handling, activation, receipt matching, native observer installation and
  rollback, autosave policy, and SHA-256 reference results. These checks do not
  replace live save compatibility testing.
- Delivery animation and leftover world vehicles are unchanged. No despawn,
  forced sky animation, new physical garage, or phone capacity expansion is
  included. Forty registered cars, extended play and other save layouts have
  not been exhaustively tested.

## Building the observers

The generated native observer byte headers are committed, so the normal SDK
build does not require a game executable. To regenerate the authored observers
with LLVM 18.1.8 and Node.js, run from the repository root:

```sh
node src/build_garage_hooks.mjs /path/to/llvm/bin build/garage-hooks
python3 -B src/check_caves.py --report
```

The generator checks PC-relative relocations, section bounds and cave
reservations. Build the payload using PS5 Payload SDK 0.50 and `make -C src`.
The exact release binary was built with LLVM 18.1.8 and SDK 0.50; its checksum
is supplied with the release. Script/native fixture tests require local copies
of the supported game's original code; those fixtures and save data are not
distributed in this repository.

## Earlier test history

## Test build 5 validation

- Shared shop setup function `0x600C66`, 560 bytes, normalized FNV `0xEB40F94B`;
  list builder `0x8455BB`, 2946 bytes, normalized FNV `0xDCBAEF2D`.
- Nine-byte sites `0x600CC7` and `0x8455C1` replace the shop-only capacity calls
  with `push_u8 40` and three existing VM no-ops. Independent decoding preserves
  all subsequent instruction addresses. The original count call is retained.
- The native VI-Patch row uses its own memory and value binding, extends the
  existing row and translation tables, and never repurposes a saved setting.
- 92 isolated script-patch tests and 19 menu/count tests passed. Full PS5 payload
  builds cleanly with SDK 0.50 and LLVM 18.1.8.
- On the manually loaded 13-phone-car test save, the reader returned 13 while
  the raw inventory contained 14 vehicle records. Test5 automatically enabled
  while paused. Independent read-only validation confirmed registration, phone
  and shop patches on, with the physical-capacity getter original.
- Before/after inventory comparison retained all 14 IDs with no changes to the
  compared registration, owner, flags, property, slot or container fields.
- The player confirmed the warning/status text and both shop pages: correct
  allowance counter and the extra registered vehicle in the list. Test5's switch
  could still be moved to Off visually; that did not disable the script patches,
  and reopening the menu restored On.
- Manual activation on an at-limit save is still pending. Unregistered garaged
  cars and broader save layouts need further
  count validation; one matching save is not a universal count guarantee.

## Test build 6b menu lock

The native row's enabled/disabled state is separate from the flag used in test5.
Test6b sets the owned row to disabled once activated, and a narrowly guarded native
refresh hook preserves that state when Settings reconstructs the row. Other rows
use the original function. The complete 184-byte native function must match the
supported build before installing the hook, allowing only the exact one-byte
change made by VI-Patch's existing Unlock hidden settings patch; unknown code
is rejected.

The row's UI notification caches are left to the game so state and value changes
can reach the displayed control. This changes only the menu behavior; the three
script patches and count filters are unchanged. The player confirmed the control
is locked after reopening Settings. Both PS5 screenshots show the grayed-out On
switch and padlock, including when another row is selected; the locked row remains
selectable and its save-backup warning is readable. A read-only inventory comparison
retained the same 14 raw records and compared fields; the filtered count remains 13.
The clean payload build and all 126 isolated checks
passed (92 script checks and 34 menu/count checks, including hook rollback,
ownership checks and UI cache preservation).

## What is verified

- Target: GTA VI PS5 `PPSA38500`, version `01.002.001`.
- The shop's registration check compares a stored-vehicle count against an
  allowance supplied by the story vehicle manager.
- Its original getter computes a base allowance plus eligible garage spaces.
- Story script `0x0E8E47D1`, build ID `0xEADBCE67`, code size `0x44C5CF`:
  function `0x53004`, 227 bytes, FNV-1a `0x3671E620`.
- The full function matched both the locally extracted script and the running
  game's script. The same discovery/validation code used here returned success
  with the override off on the test console.
- Eight bytes at function offset `+3` replace the initial base-value load/store
  with `push_i32 40; return_1`. The original frame setup remains unchanged.
  OpenRAGE independently decoded the replacement instructions.
- Test build 1 loaded successfully but refused the toggle because firmware 13.60
  returned a 1096-byte process record while the SDK structure is 1088 bytes.
  Test build 2 uses a bounded 2048-byte buffer; a read-only console probe
  confirmed successful process-state reads. No garage write occurred in test 1.
- The payload builds with LLVM 18.1.8 and PS5 Payload SDK 0.50. Seventy isolated
  tests cover both targets and their combined toggle: discovery, changed code/
  build rejection, enable/restore, repeated requests, stale/duplicate pointers,
  read failure, mixed-patch rejection, partial-write rollback and migration
  from the legacy capacity override to the narrower registration check.

The script pool is discovered through build-specific executable RVAs; the pool
layout, script identity, build ID, code size and complete normalized function
hash must match. Unrelated executable edits are compatible if these remain
intact. This is not a claim of compatibility with later game versions.

## Live results and known issues

Test build 2 enables Register beyond the original allowance; Off restores the
12-car restriction. On December 13, 2026, the player reported registering a 13th
car on a separate save and seeing 13 cars in the phone. They subsequently
reported registering another car.

Further testing exposed unresolved problems:

- The initial report of needing to reapply the patch after loading a save was
  withdrawn by the player: they had sold the Jugular and reloaded the save.
  Earlier logs showed different script addresses, but do not establish that
  this save load removed the override. A reload-related patch failure is not
  confirmed.
- The player reported multiple personal-car map icons for Jason. A read-only
  snapshot independently found two tracked vehicles with the same owner and
  the same assigned-state flag. It found one assigned vehicle for the other
  owner. This establishes a duplicate assignment state, not its original cause.
- The player successfully requested the Jugular and reported that the previous
  car's map icon seemed to disappear. Correct assignment/storage remains
  unresolved: their confirmed PS5 screenshot shows Sandking XT above the
  Garage heading and Jugular below it, both with the same teal status badge.
  The screenshot does not independently establish the badge's meaning.

The original allowance is a base value plus eligible garage spaces. Read-only
inspection observed a base value of 2. Raising the getter does not create
additional parking/storage slots. The registration path calls a previous-car
storage routine and then assigns the new car. That storage routine can return
early if it cannot obtain a destination and has no fallback. This is a plausible
explanation for the duplicate assignments, but the exact failed runtime branch
has not been captured.

No repair of vehicle records or save data has been attempted. The investigation
is focused on assignment, phone status and storage; automatic reapplication is
not an established fix for the reported behavior.

## Test build 3: phone assignment correction

The player subsequently identified a repeatable phone-only symptom: after
requesting another car, the current and previous cars retain character badges,
although only the latest appears on the map. Code inspection found that phone
sorting and badges read the vehicle view's equipped byte at offset 8. The
saved assignment flag is exposed separately at offset 9. A read-only snapshot
found a previous car with the saved assignment bit cleared but equipped still
set, while the current car retained its assignment bit.

Test build 3 changes three operand bytes so the phone uses offset 9 for these
checks. It does not directly clear equipped flags, tracked assignments or save
records. It is intended to put a previously unassigned car in the Garage
section without a character badge; it does not establish additional storage.

- Phone program: `0x17CA1D94`, build `0xEADBCE67`, code size `0x2EDE2D`.
- Badge function: `0x1A341D`, 848 bytes, normalized FNV-1a `0x101217BD`.
- List function: `0x28A5F8`, 1307 bytes, normalized FNV-1a `0x2D78DE1B`.
- Patch code offsets: `0x1A34BC`, `0x1A373C`, `0x28A92E`.
- OpenRAGE independently decoded the changes as two extraction offsets and
  one load offset changing from 8 to 9. Complete normalized function hashes
  must match; partial or unfamiliar modifications are refused.
- The read-only console preflight matched both programs with the toggle off.
  Test build 3 compiled and passed 41 isolated tests. After deployment, the
  payload log confirmed successful enablement of both targets and process
  resumption. The player reported that the phone assignment issue appears fixed.

The player also observed a car remaining on the map at its previous location
after requesting another vehicle. They believe it is the first car that lacked
a garage destination, rather than necessarily the immediately previous car;
this identification has not been independently verified. Requesting that car
initially showed Unavailable, but became possible after driving farther away.
This is consistent with a proximity restriction, not proof of its implementation
or of successful storage. Persistent world vehicles remain a separate issue
from the corrected phone badges. Save/load and eventual cleanup still need
validation; no additional runtime changes were made for this observation.

Test on the separate save: enable the toggle, reopen the phone, and request
two cars in succession. Check that only the latest car has the current
character's badge, the previous car is in Garage without that badge, the other
protagonist's assignment remains correct, and delivery still works. Off should
restore the original allowance and phone behavior, without deleting records.

## Test build 4: registration-only limit

The first unpatched delivery test stored the previous car successfully. Test4
therefore tests a narrower allowance change before adding any despawn fallback.
It changes only the limit operand in the registration eligibility comparison
and the matching limit in its error text. All other eligibility checks remain.

- Shared program `0x08D17348`, build `0xEADBCE67`, code size `0x9D2547`.
- Function `0x272BE3`, 845 bytes, normalized FNV-1a `0xA7A0B94B`.
- Code offsets `0x272EA4` and `0x272EDB`: `89 82 4D` -> `B9 3E 4D`.
- Independent decoding confirms exactly two changes from loading the supplied
  allowance to pushing 40. Instruction lengths and all branch targets remain.
- Live read-only preflight matched registration, phone and original capacity
  code. Seventy isolated tests passed. The player subsequently registered an
  additional car with test4 enabled. Read-only inspection confirmed one new
  registered inventory record, no missing records, registration and phone
  patches enabled, and the original physical-capacity calculation intact.

The shop screenshots show `13/12 Stored vehicles` before registration and a
12-entry Stored Vehicles list afterward. Test4 does not change these UI paths.
The inspected list builder uses a capacity-based row budget, reserves
protagonist rows, and groups remaining entries before filling the remaining
rows. It is not simply the first or last 12 registrations; the complete visible
subset has not been mapped to inventory IDs. This truncated shop list does not
by itself indicate that extra registered records were lost.

An instant delivery without the sky-look transition still left an old car in
the world. The snapshot retained an additional tracked record for the current
protagonist, but a tracker alone does not establish a live persistent entity.
Accumulation after repeated deliveries and travel remains unverified. Cleanup
is conditional on that investigation, rather than required merely because a
previous vehicle remains nearby.

Enabling test4 also removes a recognized test2/3 capacity override; failed
migration attempts restore the preceding states. The toggle follows the new
registration patch's actual state. No custom world cleanup, animation forcing,
save edits, or automatic per-save enablement is included.

The player observed that a brief sky-look/loading transition sometimes precedes
delivery, while other deliveries appear when the phone closes. They associate
the leftover vehicle with the latter path. This remains a user-observed lead;
forcing that transition is not implemented or an established cleanup fix.

## Save compatibility and remaining validation

A fresh-process test on December 13, 2026 loaded an extra-car save without
VI-Patch. The player clarified that this was the 13-car save, not the save with
the 14th car. They reported 13 cars available and the duplicate-assignment phone
glitch as the only apparent issue. They subsequently confirmed successful car
delivery without leaving an ungaraged car behind, and saved into another slot.

Read-only validation confirmed both script patches absent. The pre-restart and
post-load snapshots contain the same 14 inventory vehicle IDs, all marked
registered; none were added or missing. This inventory count must not be
equated with the phone count or used to claim a verified 14-car-save round trip.
The difference has not been reconciled. One vehicle's flags changed from 0x860
to 0x840 while its registration remained set.

The newly written unpatched save was then loaded after another full game
restart. Both patches remained absent, and all 14 inventory records matched
the post-delivery/pre-restart snapshot in ID, registration, owner, flags,
property, slot and container. There was one tracked car per protagonist.
This supports preservation through an unpatched save/reload for this test;
it does not establish compatibility for every save or game build.

Stopping the payload alone does not remove its existing script patches; the
test above restarted GTA. A fresh backup of the manually saved test state was
taken beforehand, separately from the original pre-mod backup.

At the end of test4, follow-ups were correcting the shop counter/list, checking
whether leftover cars accumulate, and per-save activation. Test5 now supplies
the shop change and count-based activation described above. The player's later
delivery sequence left only the first overflow car behind; subsequent requests
replaced the latest assigned car, without an accumulating set in that sequence.
Cleanup remains deferred. Durable per-save opt-in requires a verified
loaded-save identity; a raw phone count, slot filename or modification time is
not sufficient. Any required startup protection would still depend on the
payload actually running, and must precede relevant save-load validation.

This is not a validated 40-car release. Forty is the requested override target.
Save Garage reports a 40-entry phone-list limit, but that is a different count
and is not independently confirmed here. The registration count excludes
certain records, so this override does not enforce a 40-entry phone total.

Further work must establish correct previous-car storage, single-car assignment
per protagonist, delivery, and save/load behavior before more registrations.
Broader excess-car preservation beyond the tested 13-car save remains unverified.
The toggle itself writes script instructions, not vehicle records or saves;
the changed game behavior can nevertheless affect saved vehicle state.

References: [OpenRAGE](https://github.com/ragetools/openrage),
[Save Garage's vehicle-limit description](https://savegarage.dev/vehicles),
[PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk).

## Reproduce isolated tests

Extract the owner's original 227-byte allowance function and the two original
phone functions (848 and 1307 bytes), plus the original 845-byte registration
function, into local files. Do not commit game
resources or save files. With Clang, wasm-ld and Node available:

```sh
clang --target=wasm32 -ffreestanding -fno-builtin -nostdlib -Wall -Wextra -Werror -O2 \
  -Wl,--no-entry -Wl,--export-all src/garage_capacity_test.c -o garage-tests.wasm
node src/test_garage.mjs garage-tests.wasm /path/to/capacity-original.bin \
  /path/to/phone-original-1a341d.bin /path/to/phone-original-28a5f8.bin \
  /path/to/registration-original.bin /path/to/shop-builder-original.bin \
  /path/to/shop-list-original.bin

clang --target=wasm32 -ffreestanding -fno-builtin -nostdlib -Wall -Wextra -Werror -O2 \
  -Wl,--no-entry -Wl,--export-all src/garage_menu_test.c -o garage-menu-tests.wasm
node src/test_garage_menu.mjs garage-menu-tests.wasm /path/to/menu-enable-original.bin
```

The menu fixture is the owner's original 184-byte native row-state function at
RVA `0x52E95D0`, FNV `0x01945E60`. Keep this extracted fixture local.
Build the PS5 payload with the repository's existing SDK build instructions.
