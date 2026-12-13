# Experimental registration allowance toggle

Based on VI-Patch 1.9.5, commit `64766a7`. This prototype overrides the
registration allowance used by Pay 'n' Spray with 40. It does not add physical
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
game memory; the next toggle detects its actual state.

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

## Live results so far

Test build 2 loaded successfully. Enabling and restoring the override both
completed with successful byte verification and process resume. The player
confirmed that On makes Register available and Off restores the 12-car
restriction. On December 13, 2026, the player reported registering an additional
car using a separate save and seeing 13 cars in the phone list. This confirms
registration beyond 12 and phone-list visibility. Delivery and persistence after
reloading the test save remain unverified.

## Remaining live tests

This is a test build, not a validated 40-car release. Registration and phone-list
visibility have been demonstrated at 13 cars; delivery and preservation across a
save/load cycle still need testing. Forty is the requested override target. Save Garage reports a
40-entry phone-list limit, but that is a different count and is not independently
confirmed here. The registration count excludes certain records, so this
override does not enforce a 40-entry phone total.

Start with a separate manual save and test only one additional eligible car:

1. At the existing allowance, confirm Register is disabled.
2. Pause, enable the override, reopen the shop, and confirm Register is available.
3. Register one car, check the phone list and request that car.
4. Save to a separate test slot. Keep the pre-test manual slot.
5. Reload the test slot and check all previously owned cars and the new car.
6. Re-enable after a game restart before attempting another registration.

Do not interpret a successful 13th-car test as proof that 40 entries work.
Behavior of excess registrations when the override is off remains to be tested.
The toggle itself does not delete vehicles or edit saves.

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
