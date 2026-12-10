# Changelog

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
