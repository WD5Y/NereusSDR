# NereusSDR 2026.12.5

Released 2026-12-05. Built from `wd5y/2026.12.5`.

## Group containers (Main Panel 1 and Main Panel 2)

Container Settings now has a **Group** selector: **None**, **Vertical**, or
**Horizontal**. A group container hosts other containers and stacks them in
the chosen direction, with the same automatic **Fill** behaviour as the Main
Panel's applets: the group shares its size across its children and re-fits
when a child is added, removed or shown/hidden, and when the console resizes.
Existing layouts are unchanged (the default is None).

Main Panel 1 is itself a vertical group whose applets live in a **Main 1
Applets** child container, so both main panels are pallets and can host other
panels or AmpView the same way.

To build a horizontal Main Panel 2 below the console:

1. Create a container and name it (for example, **Main Panel 2**).
2. In its Settings set **Group: Horizontal** and **Placement: Panel**.
3. Open each container to include (HF-Auto, WaveNode, Output Spectrum,
   PureSignal, Phone/CW, AmpView) and set **Group parent: Main Panel 2**.
4. The group lays them out side by side and keeps them fitted to the width.

Group membership is stored in the workspace document (`groupLayout`,
`groupParentId`), validated for cycles, self-parenting, nesting depth (8) and
the main container. A removed group releases its children back to the normal
panel rather than deleting them.

Right-click a container and choose **Move into Group** to send it to either
main panel; the same action is on the native popped-out shell menu. Dragging a
container onto a group works as before.

## AmpView as dockable content

AmpView is no longer only a dialog. Its chart and controls are available as
container content (**AmpView** in the container contents list) and as a
dockable helper container. It subscribes to the PureSignal display only while
visible, and the facade subscription is reference-counted so the standalone
AmpView window and embedded AmpView panels can coexist.

Right-click the standalone **AmpView 1.0** dialog for **Install in Main
Panel ▸ Main Panel / Main Panel 2**, or **Keep as separate window** to leave
it outside. Installing moves the AmpView helper into the chosen pallet and
closes the dialog; keeping it separate detaches the helper and leaves the
dialog on screen. If AmpView is docked at startup the standalone dialog is not
restored as well.

The group's **Allow AmpView** checkbox ensures an AmpView helper container is
present in the group (creating it when needed) and releases it when unticked.

## Notes

- AmpView needs a radio/PureSignal session; without one it shows the
  unavailable state.
- The group is opt-in; old workspaces load with no groups.
- This build is UI/layout work; the 2026.12.4 DSP test suite is unchanged.

## Placement, tiers and locking

- **Edge positioning.** Container Settings has an **Edge: Left / Right / Top /
  Bottom** selector. With **Placement: Panel**, a group becomes a tier on that
  edge; multiple groups on one edge stack as tiers. Left/Right are vertical
  tiers beside the console, Top/Bottom are horizontal tiers above/below it.
  With all four edges occupied the console sits inside a complete rectangular
  panel. Docked tiers live inside the main window and resize with it.
- **Outside the window.** **Placement: Floating** lets a group be positioned
  and sized beyond the console window (another monitor or overlapping it).
  Floating groups persist like any other container.
- **Drag into a group.** Drag a docked container's header, or a floating
  container's window, onto a group; it joins the group at the drop position.
  Dragging a group child out to an edge removes it from the group. Popped-out
  shell windows (PureSignal, Phone/CW) join when their native window move
  ends, so their title bar works too.
- **Group overflow scrolls.** When the children do not fit, the group keeps
  their natural sizes and scrolls along its orientation instead of squeezing
  them. A meter container such as WaveNode keeps its aspect and its items do
  not overlap. A short horizontal tier also scrolls vertically, so a
  fixed-size meter face keeps its natural height. A lone child fills the
  pallet and scrolls its own contents; when its face is wider than the pallet
  the scroll starts centred, so the column reads as centred rather than pushed
  to one side.
- **Resize one, the rest re-flow.** Dragging a splitter handle pins the panel
  you resized and shares the rest of the pallet across the other panels in
  proportion to their previous sizes. The split is kept when the tier resizes.
- **No shrink below the natural face.** In a multi-panel group each child keeps
  its saved natural size along the group axis, so a splitter cannot crush
  WaveNode or any other panel into overlapping items. A panel may be made
  larger (or the pallet enlarged); stretchable single-face panels take the
  extra room.
- **Fill panels.** Container Settings has a **Fill panels** checkbox for a
  group (on by default), the group equivalent of Main Panel 1's Fill height.
  It stretches the child panels to fill the pallet.
- **Pallet too small flag.** When the panels' natural size exceeds the pallet,
  a small amber **Pallet too small - scroll or enlarge** flag appears; it hides
  again when the pallet has room. This includes a lone child whose face is
  wider or taller than its pallet.
- **Legacy item edits don't re-flow the pallet.** Moving an item inside a
  child container (for example WaveNode's SWR Protect button) commits without
  re-fitting the group, so the other legacy items no longer scramble.
- **Locking.** **Lock** on a group freezes its frame and disables its splitter
  handles; **Lock items** freezes the contents of each child container. Both
  are saved in the workspace and restored on restart, as are group membership,
  order, edge, and placement.
- **Lock all / Unlock all.** Container Settings has a workspace-wide row:
  **Lock all** and **Unlock all** for the container lock, and **Lock all
  items** / **Unlock all items** for the item lock. They apply to every
  container and commit through the same draft as Apply, so they persist.

## Package

- `NereusSDR-2026.12.5-Windows-x64.msi`
- Size: 227,684,352 bytes
- SHA-256: `118CB15BF6F24136C4B0E4F7ACEF7C3D8C3E64F8230173B7A45B3F90EB47BDDB`
- Installed; `NereusSDR --version` reports `NereusSDR 2026.12.5`. The MSI
  product version is 1.12.5.16.

Installed hashes:

- `NereusSDR.exe`: `6656D6CA7B3C2B84491F0F4B9D5A51A44889A733AB8590D438E934B4266F78B7`
- `NereusSDRLib.dll`: `81C9ABA05ADD95AB954614407A92F6595D2418292CA184630E3CB7ABA619D9BB`
- `NereusCore.dll`: `2E1949BDA14E3C7CEFB48C558AED33912D8FBFBF1F83C451794838BDE67BC87F`
