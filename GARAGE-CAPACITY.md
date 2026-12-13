# Experimental registration allowance toggle

**Known regression: do not use this prototype for normal play.** Extra
registrations were followed by multiple assigned cars for one protagonist and
inconsistent phone status. Preserve the pre-test save. Registration beyond 12
does not establish safe storage.

Based on VI-Patch 1.9.5, commit `64766a7`. This prototype overrides the
story vehicle manager's allowance getter with 40. Pay 'n' Spray uses this
getter, but so do other vehicle-management paths. It does not add physical
garage spaces or enlarge the phone list. The new feature does not activate
automatically on launch.

## Use

Load `vi-patch-garage-test2.elf` in place of the regular VI-Patch payload.
Open the pause menu and hold **L3 + R3** (both stick buttons, no other buttons)
for one second. Release both before toggling again. A notification reports
whether the override was enabled or the original calculation was restored.
Close and reopen the shop menu after changing the allowance.

The toggle is deliberately limited to the pause menu. The payload briefly
suspends the process, verifies that suspension completed, rechecks the script,
writes eight bytes and reads them back, then resumes the process. If verification
fails, it tries to restore the previous eight bytes. An unfamiliar script is
left alone. Status and errors go to `/data/vi-patch/payload.log`.

The setting is not persisted. A fresh game process starts with its original
scripts. Restarting only the payload does not clear an override already in
game memory; the next toggle detects its actual state. Test build 2 has no
automatic reapplication mechanism. The player corrected their initial report:
reapplying the patch after loading the save was not necessary in that test.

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
- The payload builds with LLVM 18.1.8 and PS5 Payload SDK 0.50. Twenty isolated
  tests cover discovery, changed code/build rejection, enable/restore, repeated
  requests, stale/duplicate pointers, read failure and partial-write rollback.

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

## Validation still required

This is not a validated 40-car release. Forty is the requested override target.
Save Garage reports a 40-entry phone-list limit, but that is a different count
and is not independently confirmed here. The registration count excludes
certain records, so this override does not enforce a 40-entry phone total.

Further work must establish correct previous-car storage, single-car assignment
per protagonist, delivery, and save/load behavior before more registrations.
Whether excess cars are preserved with the override off remains unverified.
The toggle itself writes script instructions, not vehicle records or saves;
the changed game behavior can nevertheless affect saved vehicle state.

References: [OpenRAGE](https://github.com/ragetools/openrage),
[Save Garage's vehicle-limit description](https://savegarage.dev/vehicles),
[PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk).

## Reproduce isolated tests

Extract the owner's original 227-byte function into a local file. Do not commit
game resources or save files. With Clang, wasm-ld and Node available:

```sh
clang --target=wasm32 -ffreestanding -fno-builtin -nostdlib -Wall -Wextra -Werror -O2 \
  -Wl,--no-entry -Wl,--export-all src/garage_capacity_test.c -o garage-tests.wasm
node src/test_garage.mjs garage-tests.wasm /path/to/capacity-original.bin
```

Build the PS5 payload with the repository's existing SDK build instructions.
