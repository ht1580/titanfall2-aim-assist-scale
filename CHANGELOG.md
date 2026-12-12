# Changelog

## 0.3.7

- Separate console dismissal and menu navigation across frames. Cancel stale opens if a dialog appears or the active menu changes.
- Preserve non-default live values during JSON restore, save the merged result and keep the modes independent.
- Log startup values, save events and effective multipliers with local timestamps and process IDs.
- Add startup ordering and menu checks. In-game verification on the affected launcher is pending.

## 0.3.6

- Defer menu navigation to the next UI frame to avoid a crash while the game clears old footer callbacks.
- Add Chinese and English labels, a centered dark panel, paired mode buttons and one native back footer.
- Only show and apply the active mode's strength fields. Saved values in the other mode are retained.
- Keep default strength, bounds and calculations unchanged. The new layout has offline coverage and still needs in-game verification.

## 0.3.5

- Fix a startup UI compile error by checking whether the active menu is a dialog.
- Accept both bare menu/reset commands and calls with an argument array.
- Check menu call signatures and the packaged UI script offline. In-game verification remains pending.

## 0.3.4

- Reuse validated controller settings and publish the four output values only on installation or a change in effective strength.
- Keep inactive mode edits, legacy migration and save retries independent of live effect updates.
- Cover mode changes, return to 100%, delayed client loading and failed writes in offline tests. The cap, defaults and effect calculations are unchanged.

## 0.3.3

- Scale percentages after existing settings validation, omitting redundant validation each frame.
- The 100% limit, effects, menu, JSON settings and loader support are unchanged.

## 0.3.2

- Reuses the normalized General multiplier across effects and checks the previous zero state only when the next strength is zero.
- Saves named settings in JSON and imports existing settings on first use. The 0.3.0 effect equations, menu, and loader support still apply.

## 0.3.0

- Added General and Detail modes, a standalone settings menu, per-effect commands, zero reset, and local preferences.
- Full-stick turn suppression now follows the effective percentage. Candidate geometry and native spatial falloff use the stock path.
- Rebuilt the Windows installer with the new menu resource. Game and loader behavior await live verification.

## 0.2.3

- Limit the native strength ConVar to [0,100] on the verified retail engine and normalize an already-saved out-of-range value.
- Preserve the independent 100% cap on the computed multiplier.
- Ordinary edition candidate. In-game verification is pending.

## 0.2.1

- At 0%, prevent aim-assist target detection from suppressing full-stick turn acceleration. Positive settings retain the stock acceleration gate.
- Log when the native plugin applies 0%. A visible slider only confirms that the companion mod loaded.
- Offline candidate. In-game behavior remains to be verified.

## 0.2.0

- Target the shared v3 ABI of NSEN v1.31.16, VanillaPlus 2.5.1 on NSEN, Ion v1.31.15 Patch 1 and NSCN v1.18.0 with one x64 DLL.
- Accept module load notifications with bare names or either path separator. Resolve VEngineCvar007 once per notified module and log a missing interface.
- Add simulated host tests and include bilingual loader guides in the ZIP.
- Candidate build. Verified offline. The stock client hashes, hook sites and scaling formulas follow 0.1.0.

## 0.1.0

- First candidate. Added a 0–100% live controller gun aim-assist slider with a default of 50%.
- Scaled ADS contraction against the effective outer radius, including the game's angle limit.
- Scaled sustained slowdown and independent rotational tracking. Preserved the original calculation paths at 100%.
- Added a client-build SHA-256 gate, live-byte validation, and offline stub tests.
- Candidate build. No game session tested.
