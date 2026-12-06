# NereusSDR 2026.12.6-wd5y

Released 2026-12-06. Built from `wd5y/2026.12.6`, with upstream `boydsoftprez/NereusSDR` main merged at `0184c3fa6`.

## Main panels as pallets

Both main panels are pallets. Each can be vertical or horizontal, and the fit
rules follow the panel's orientation, not its name:

- A **horizontal pallet** fills its width. The child containers share that
  width (splitter handles still adjust the proportions), and their faces scale
  with the pallet height. There is no horizontal scrollbar on the pallet; each
  child's content fills the child, so shortening the pallet scales the faces
  instead of adding per-child scrollbars.
- A **vertical pallet** fills its height and scales its children with the
  width. Only the cross axis scrolls, and only when the tier drops below the
  grip floor.

Main Panel 1 is a single container in the Right strip (S-Meter, RX, TX).
Main Panel 2 is a horizontal group in the Bottom strip (HF-Auto, WaveNode,
Output Spectrum, Phone/CW, PureSignal, AmpView). AmpView is a member of Main
Panel 2, scales with the pallet height, and stays painted while it scales.

## Minimum size: Set / Reset

Container Settings -> **Minimum** shows only the guarded axis for the selected
pallet: **Width** for a vertical pallet, **Height** for a horizontal one.

- **Set to current size** stores that axis's current size in the workspace and
  it is restored on restart.
- **Reset (free)** removes the saved minimum and the automatic content floor,
  so the pallet can be dragged fully low. Set a new minimum afterwards.
- The values (`minWidth`, `minHeight`, `minFree`) persist in the workspace
  document. There are no numeric px/% entry fields.

## Group containers

Container Settings has a **Group** selector: **None**, **Vertical**, or
**Horizontal**. A group hosts `groupParentId` children and lays them out in the
chosen direction. Membership, order, edge, placement, locks and per-child
sizes persist in the workspace.

- **Move into Group** on the container menu sends a container to either main
  panel; dragging a group child out clears its membership.
- **Allow AmpView** keeps the AmpView helper in the group. The host's flag is
  kept in sync with membership and is self-healed on load, so reopening
  Container Settings on the group or reinstalling no longer detaches AmpView.
- **Fill panels** (on by default) makes the children share the pallet.
- **Pallet too small - scroll or enlarge** appears when a child cannot fit at
  its floor; it hides again when the pallet has room, and clicking it dismisses
  the notice until the next overflow.
- **Output Spectrum button.** Toggling the WaveNode Output Spectrum control now
  shows/hides only that helper. It no longer calls `hide()` on the main console
  (a docked container's `window()` is the console), which had hidden the UI
  while audio kept running. Hiding the child also takes it out of the group's
  splitter, so the remaining five re-flow instead of leaving the group blank.
  This works with container or item locks on; locks do not block visibility.

## AmpView

AmpView is available as container content and as a dockable helper container
(`helper.ampview`), or as the standalone **AmpView 1.0** dialog. Right-click the
standalone dialog for **Install in Main Panel -> Main Panel / Main Panel 2**, or
**Keep as separate window**. Installing closes the dialog; keeping it separate
detaches the helper and leaves the dialog on screen. A docked AmpView is not
duplicated by the standalone restore at startup. Without a radio/PureSignal
session it shows the unavailable state.

## PureSignal in the pallets

The PureSignal container keeps the correction-feedback threshold bar and the
calibration readouts. Its action buttons (Auto, Calibrate, 2-Tone, IMD3, Save,
Restore, Details) are replaced by one **Settings…** call-up that opens the
PureSignal window. The TX applet's PS-A buttons remain the quick access on
Main Panel 1, so the two surfaces no longer duplicate each other.

## VFO lock and memories

- The VFO lock is a live tuning guard, not a saved preference: a lock left on
  at exit is not restored, so the red banner no longer appears on startup.
- The VFO flag now follows the model lock (Rx applet, container lock button,
  or a memory recall), so the flag and the wheel always agree.
- Memory recall releases the VFO lock and tunes the stored frequency, mode,
  filter and settings.
- While locked, a large red **VFO LOCKED - Tuning is locked. Recalling a memory
  releases the lock. Click to dismiss.** banner is shown; clicking it dismisses.

## Locks

Container Settings has workspace-wide **Lock all / Unlock all** and **Lock all
items / Unlock all items** actions, alongside the per-container **Lock** and
**Lock items** switches. They commit through the same draft as Apply and
persist with the workspace.

## Builds

- **Release:** `build\Release\NereusSDR.exe` (packaged into the MSI).
- **Debug:** `build\Debug\NereusSDR.exe`, built with `/bigobj` for the large
  generated moc files (Debug only; Release is unchanged).
- **Visual Studio solution:** `build\NereusSDR-2026.12.6-wd5y.sln` (classic) and
  `build\NereusSDR-2026.12.6-wd5y.slnx` (VS 18). The MSI project is in the solution
  but not part of the default Build; build `NereusSDR-MSI` explicitly.
- Source tree: `C:\NereusSDR-wd5y-2026.12.6`.
- Desktop shortcut: `NereusSDR 2026.12.6-wd5y bin` -> the tree's `bin` folder.

## Upstream merge

Upstream `boydsoftprez/NereusSDR` `main` was merged at `0184c3fa6`
(2026-12-06) with every wd5y change kept:

- **Display Decimation is pixel decimation (issue #813).** The analyzer keeps
  the full sample-rate/FFT resolution; the reducer draws fewer, wider columns
  over the same span, and the Hz/bin readout is `rate / FFT size` at any
  decimation. The extended view stays one column per pixel.
- **View menu edge switches.** *Show Band Edges* (on by default) and *Show
  Band Plan Edges* (off by default, cyan dashed) are saved as True/False.
- **PSK Reporter.** The client is constructed with its default server host and
  port, so records are queued only when tests ask for them.
- **Linux file dialogs.** Cinnamon/X11 (non-AppImage) routes choosers through
  `xdg-desktop-portal` so the dialog is not mapped behind the window.
- Upstream tests and website/manual updates are included; Release builds
  cleanly with them.

## Package

- `NereusSDR-2026.12.6-wd5y-Windows-x64.msi`
- Size: 227,692,544 bytes
- SHA-256: `6F7E87084A3083921BA6D868A1C76AD4C27A849610D8FBD70170B2E433DAD3C7`
- MSI product version: 1.12.6.1. `NereusSDR --version` reports
  `NereusSDR 2026.12.6-wd5y`; the title bar shows the build date.

Installed hashes:

- `NereusSDR.exe`: `B8D99C6E65D2ACADA298DEE7E19CFB438FF367B168D4EBE91C6E476C8BC6C8A2`
- `NereusSDRLib.dll`: `CC89D7856D7E9A520E7A663067DCCE2781BDA1BE04861FF9120E46FCCCBC1A24`
- `NereusCore.dll`: `4B5AD603E0E2D8C96BD2D634CE95BE390B162182B1EB51EB5B711F6EE9820979`

The 2026.12.4 DSP test suite is unchanged; this release is UI/layout, memories
and AmpView persistence work.
