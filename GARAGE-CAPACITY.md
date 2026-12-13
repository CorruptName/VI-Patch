# Experimental expanded vehicle registration

**Experimental: back up your saves before enabling this feature. There is no
supported undo.** The allowance is 40; safe storage of 40 cars has not been
established. Validation covers a small number of extra registrations on one
console and game build. A replaced car can remain in the world.

Based on VI-Patch 1.9.5, commit `64766a7`. This feature increases the registration
allowance, corrects phone assignment display and the Pay 'n' Spray counter/list,
and adds a locked warning/status row. It activates on load, remembers opt-in for
manual saves and autosaves, and isolates opted-in and unmodded saves. The physical
garage-capacity getter remains original. No physical spaces or phone-list slots
are added.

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

## Validation and limits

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
  corrected shop counter/list, and confirmed that the installed Test9 activates
  automatically on a later save.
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

## Reproduce isolated tests

Use Clang with wasm-ld and Node.js. Keep extracted original game code local.
The script fixtures are the original allowance function (227 bytes), phone
functions (848 and 1307 bytes), registration function (845 bytes), and shop
functions (560 and 2946 bytes). The native menu fixture is 184 bytes at RVA
`0x52E95D0`; the native load fixture is 512 bytes at RVA `0x6573F20`.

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

clang --target=wasm32 -ffreestanding -fno-builtin -nostdlib -Wall -Wextra -Werror -O2 \
  -Wl,--no-entry -Wl,--export-all src/garage_activation_test.c -o garage-activation-tests.wasm
node src/test_garage_activation.mjs garage-activation-tests.wasm /path/to/save-load-original.bin

clang --target=wasm32 -ffreestanding -fno-builtin -nostdlib -Wall -Wextra -Werror -O2 \
  -Wl,--no-entry -Wl,--export-all src/garage_autosave_test.c -o garage-autosave-tests.wasm
node src/test_garage_autosave.mjs garage-autosave-tests.wasm
```

The autosave tests use synthetic buffers. Test account identifiers are synthetic.
Generated byte headers contain authored observer code and are required for
building from a fresh clone without an additional regeneration step.
