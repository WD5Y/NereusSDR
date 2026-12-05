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

## Package

- `NereusSDR-2026.12.5-Windows-x64.msi`
- Size: 227,667,968 bytes
- SHA-256: `30171F87016950E85CBABDE60C71EAE1E8FCA6EDFAD4830893374C1FD945BCD8`
- Installed; `NereusSDR --version` reports `NereusSDR 2026.12.5`.

Installed hashes:

- `NereusSDR.exe`: `A299ED8F0C82709FB2F874F9D0E4A95B96411C87E1053B76063B6F6D66B11BCE`
- `NereusSDRLib.dll`: `2A19607A490D7081664C20B24D8BCCBE7A1FDF4974D4D5557F2F26136FBCD20A`
- `NereusCore.dll`: `2E1949BDA14E3C7CEFB48C558AED33912D8FBFBF1F83C451794838BDE67BC87F`
