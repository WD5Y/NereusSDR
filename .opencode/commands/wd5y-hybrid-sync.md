---
description: Review latest Thetis dev and upstream Nereus branches, then merge compatible improvements into a new WD5Y hybrid release
---

Run the WD5Y hybrid sync workflow for: $ARGUMENTS

If no arguments are given, use:
- Thetis: https://github.com/ramdor/Thetis.git branch `dev`
- Nereus: https://github.com/boydsoftprez/NereusSDR.git (`main` plus all active branches)

Workflow:
1. **Preserve history and overlay.** Inspect the current branch/tag/status and existing WD5Y overlay verification. Never rewrite or overwrite published tags, branches, releases or artifacts. Keep every WD5Y overlay feature intact: old WD5Y PA Gain page, PureSignal fine-tuning/Auto-tune IMD3, yellow adjusted-item highlights, Save tuning, Manual/Auto test steps, containers, HF-Auto, WaveNode, Anvelina additions, profiles/settings and schema compatibility.
2. **Review Thetis `dev` first.** Fetch or clone the latest `ramdor/Thetis` `dev` branch into a temporary folder and compare with the last Thetis baseline recorded in our release notes. Read `ReleaseNotes.txt` and the relevant source/test diffs. Triage core/audio/DSP/CAT/radio changes and desktop/UI/display/container/setup changes. Port only compatible, portable improvements or bug fixes; preserve Thetis contributor attribution and the Thetis dual-licensing statements. Skip or defer large/architecture-specific items with a clear reason.
3. **Then review upstream Nereus branches.** Fetch `boydsoftprez/NereusSDR` with all branches. Compare `main` and active branches against our WD5Y tree; ignore already-ported or superseded commits. Triage non-iOS desktop/core fixes and compatible features. Do not merge logbook/FX/phone feature sets wholesale, do not import upstream overlay re-exports, and follow J.J. Boyd's PR guidance for anything sent upstream later (one feature/fix per PR from fresh `upstream/main`, short test note, Windows/macOS/Linux, no Windows-only helper programs).
4. **Implement selectively.** Branch or continue the WD5Y release line as appropriate for the requested version. Keep changes grouped into reviewable commits with attribution comments/history. Avoid schema bumps for small additive changes. Back up live settings before any install/config edit and only edit/install while NereusSDR is closed.
5. **Reset baseline first.** Clear Nereus settings/schema migration effects from test runs; inspect and preserve live settings; do not overwrite saved profiles or WD5Y tuning.
6. **Verify.** Build affected libraries/targets and run focused and related tests using the established Qt/FFTW/OpenSSL/font/offscreen environment. Fix failures that are regressions; report pre-existing WD5Y/platform expectations separately.
7. **Release.** Update version/display strings, MSI version, release note, changelog, WD5Y README, overlay README/INVENTORY/verify checks, re-export the 15-patch overlay series against the upstream anchor, and run `overlay/verify.ps1` plus an overlay apply check. Build/package MSI, `.wixpdb` and portable zip. Install the MSI with elevation, verify installed file hashes, docs, shortcuts and firewall rules, and confirm live settings hash is unchanged from the backup. Push branch/tag only as part of the requested release workflow.
8. **Report** merged items with attribution, deferred items with reasons, test results, overlay verification count, artifact paths/hashes, installed verification, live-settings hash and git branch/tag state.
