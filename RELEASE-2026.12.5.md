# NereusSDR 2026.12.5

Released 2026-12-05. Built from `wd5y/2026.12.5`.

## Group containers (Main Panel 2)

Container Settings now has a **Group** selector: **None**, **Vertical**, or
**Horizontal**. A group container hosts other containers and stacks them in
the chosen direction, with the same automatic **Fill** behaviour as the Main
Panel's applets: the group shares its size across its children and re-fits
when a child is added, removed or shown/hidden, and when the console resizes.
Existing layouts are unchanged (the default is None).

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

## AmpView as dockable content

AmpView is no longer only a dialog. Its chart and controls are available as
container content (**AmpView** in the container contents list) and as a
dockable helper container. It subscribes to the PureSignal display only while
visible, and the facade subscription is reference-counted so the standalone
AmpView window and embedded AmpView panels can coexist.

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
  not overlap.
- **Locking.** **Lock** on a group freezes its frame and disables its splitter
  handles; **Lock items** freezes the contents of each child container. Both
  are saved in the workspace and restored on restart, as are group membership,
  order, edge, and placement.

## Package

- `NereusSDR-2026.12.5-Windows-x64.msi`
- Size: 227,676,160 bytes
- SHA-256: `6CC643DEDB3CA74E2C8B07CA1EC06575D6E19EC2FEE31313D432B3C0A3080DDC`
- Installed; `NereusSDR --version` reports `NereusSDR 2026.12.5`. The MSI
  product version is 1.12.5.3.

Installed hashes:

- `NereusSDR.exe`: `6B0B6F37BB6C34012BFCFD33A09246D42835ED5995B2665C8F2714B68935B4ED`
- `NereusSDRLib.dll`: `527FC787C0E3F642D7A7CF4708CD78A01CC95086D82A568762B349FFDF3B7C87`
- `NereusCore.dll`: `2E1949BDA14E3C7CEFB48C558AED33912D8FBFBF1F83C451794838BDE67BC87F`
