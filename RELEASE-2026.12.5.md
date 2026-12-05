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
  Dragging a group child out to an edge removes it from the group.
- **Locking.** **Lock** on a group freezes its frame and disables its splitter
  handles; **Lock items** freezes the contents of each child container. Both
  are saved in the workspace and restored on restart, as are group membership,
  order, edge, and placement.

## Package

- `NereusSDR-2026.12.5-Windows-x64.msi`
- Size: 227,672,064 bytes
- SHA-256: `71716DBE1040C682D325C59286A9B8D22D1C4D5BA179C5E26E5145ABFDC261CE`
- Installed; `NereusSDR --version` reports `NereusSDR 2026.12.5`. The MSI
  product version is 1.12.5.2.

Installed hashes:

- `NereusSDR.exe`: `564589FAEF0FD866D35D7772AB7AE272EA0CC1D14E167A5AACA26E1DA2A20E49`
- `NereusSDRLib.dll`: `4A7C877D6547DCBC322091EF625B2D0269A770D3B276768B967A3BD437A2AF9B`
- `NereusCore.dll`: `2E1949BDA14E3C7CEFB48C558AED33912D8FBFBF1F83C451794838BDE67BC87F`
