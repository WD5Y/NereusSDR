# GPU single-surface architecture (Phase 2)

## Why this exists

The 2026.12.0 GPU-meter path creates one `QRhiWidget` per instrument and
container. On the RX 9060 XT (driver 32.0.32029.2010) the app crashes in
`amdxx64.dll` immediately after `SpectrumWidget: QRhi backend: D3D11`.

Evidence gathered on 2026-12-03:

- `NEREUS_GPU_METERS=ON`: crash `c0000005` in `amdxx64.dll` at offset
  `0x113954`.
- Meter surfaces made **non-native** (`WA_NativeWindow` removed): same crash.
- Spectrum made **non-native** as well: same crash.
- App pinned to the RX 9060 XT with the Windows GPU preference: same crash.

The safe build (spectrum GPU only) runs. The driver is failing on the
**second RHI surface/device**, not on the native-window style or adapter
choice. The fix must reduce a window to **one RHI surface**.

## Design

- `GpuInstrumentCanvas : QRhiWidget`, one per top-level window.
- The canvas owns the window's only RHI swapchain.
- It draws a list of instrument layers:
  - layer = a `QImage` (rendered by the existing widget code, as
    `PaintedTextureWidget::paintContentInto` already does) + rect + z-order;
  - the canvas uploads each layer to a texture (or a shared atlas) and draws
    a textured quad at the layer rect.
- The existing `MeterWidget`, `PaintedTextureWidget` (bar instruments, scope,
  S-meter dial) and `BandwidthFilterPane` become **layer sources**:
  - ordinary `QWidget`s for geometry and input;
  - no `QRhiWidget` base, no swapchain;
  - they hand their content image + global rect to the canvas.
- The spectrum is the hard case. It is currently the one RHI surface that
  works, but a second surface is fatal, so it must render into the canvas too:
  - first make the canvas a full-window surface and have the spectrum render
    into a layer texture on the canvas's device, or
  - keep the spectrum's GPU renderer but target the canvas's texture instead
    of its own swapchain.
- Fallback: if the canvas or its QRhi init fails, the layer sources use the
  existing CPU `QPainter` path and paint themselves.

## Milestones

1. **Probe (done 2026-12-03).** One `QRhiWidget`, one dynamic atlas with a
   spectrum-like region and a meter-like region, 7 s run on the RX 9060 XT:
   exited 0, no `amdxx64.dll` fault. Source:
   `tools/gpu-single-surface-probe/`.
2. **Instrument layers.** Convert the meter/scope/dial/filter widgets to layer
   sources and draw them with the canvas. Test a main window without the
   spectrum.
3. **Spectrum layer.** Render the spectrum into the canvas (or its device) and
   remove the last separate RHI surface. Test the full main window.
4. **Hardening.** Floating/detached containers, DPI, input, z-order, remote
   desktop/VM fallback, CPU/GPU measurement with a live radio, and the
   existing test suite.

## Risks

- The spectrum renderer is the largest integration; its GPU path currently
  targets its own `QRhiWidget` render target.
- Atlas upload cost: prefer per-layer textures or dirty-rectangle uploads.
- Input/z-order/reparenting: the current code has QRhiWidget-specific
  workarounds; the layer sources should simplify those, but each path needs a
  test.
- GPU-less environments must fall back cleanly.
- The goal is CPU relief, not maximum GPU utilization: validate with the
  System Usage window and a live radio.
