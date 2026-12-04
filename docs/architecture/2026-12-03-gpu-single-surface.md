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

## Probe results (2026-12-03)

1. **Single-surface present:** one `QRhiWidget` compositing a dynamic atlas
   (spectrum-like + meter-like) ran 7 s on the RX 9060 XT and exited 0. The
   present path is viable.
2. **QRhiWidget overlay:** a `QRhiWidget` marked translucent and
   mouse-transparent, placed over ordinary widgets, rendered **opaque** on
   Windows; the widgets behind it were not visible. A QRhiWidget cannot be a
   translucent overlay.
3. **Offscreen device:** a second `QRhi` device with **no swapchain** was
   created alongside the QRhiWidget surface and the process survived. An
   offscreen instrument renderer is therefore viable without adding a second
   RHI surface.
4. **Offscreen overlay:** one QRhiWidget surface + one offscreen QRhi render
   target + readback + a normal transparent `QWidget` overlay ran 7 s on the
   RX 9060 XT and exited 0. The ordinary widgets behind the overlay were
   visible through the transparent areas; the offscreen spectrum/meter atlas
   rendered over them. Source: `tools/gpu-single-surface-probe/`.

## App-level result (2026-12-03)

- **Offscreen overlay + CPU spectrum:** the real app runs. The painted
  instruments render through the overlay, the HF-Auto/WaveNode helper faces
  and the rest of the workspace are correct, and there is no `amdxx64.dll`
  fault.
- **Offscreen overlay + GPU spectrum (`QRhiWidget` surface):** still crashes
  in `amdxx64.dll` at the spectrum's D3D11 init, even with one shared
  offscreen device and a non-native spectrum.
- Conclusion: this AMD driver tolerates **zero RHI surfaces + one offscreen
  device**, but not the spectrum's RHI surface alongside it. The single-surface
  architecture must make the spectrum an offscreen layer too, or accept the
  CPU spectrum as a stable compromise.

## Design (revised)

The canvas cannot be a translucent `QRhiWidget`. The workable shape is:

- **One RHI surface** remains: the spectrum's `QRhiWidget`.
- A **single offscreen `QRhi` device** (no swapchain) renders the instrument
  layers into an image/texture.
- A **normal transparent `QWidget` overlay** (`WA_TranslucentBackground`,
  `WA_TransparentForMouseEvents`) paints the offscreen result and passes input
  through.
- The existing instrument widgets become ordinary QWidgets that provide their
  content image, rect, z-order and input; they no longer own a `QRhiWidget`.

An alternative is to make the canvas the sole full-window surface and draw the
entire UI into it, but that is a much larger change.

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

1. **Single-surface present (done 2026-12-03).** One `QRhiWidget`, one dynamic
   atlas, 7 s on the RX 9060 XT, exited 0. Source:
   `tools/gpu-single-surface-probe/`.
2. **Overlay shape (done 2026-12-03, negative on QRhiWidget).** A translucent
   QRhiWidget overlay is opaque on Windows.
3. **Offscreen device (done 2026-12-03).** A second offscreen `QRhi` device
   coexists with the QRhiWidget surface; the process survives.
4. **Offscreen overlay (done 2026-12-03).** Offscreen renderer + readback +
   transparent `QWidget` overlay, with the one `QRhiWidget` surface alive:
   7 s on the RX 9060 XT, exited 0, content visible over ordinary widgets.
5. **App integration.** Convert `PaintedTextureWidget`, `MeterWidget` and
   `BandwidthFilterPane` to layer sources; keep the spectrum's `QRhiWidget` as
   the one surface; test the full main window.
6. **Spectrum offscreen (implemented 2026-12-03).** `SpectrumWidget` derives
   from `QWidget` under `NEREUS_GPU_SINGLE_SURFACE`; `GpuInstrumentOverlay`
   owns one spectrum render target on the shared device and drives the existing
   GPU path (`beginOffscreen` / `initialize` / `render` / `endOffscreen`), then
   composites the readback below the instrument layers. The **spectrum no
   longer owns a surface**; it shares the overlay's offscreen device. This is
   not literally a zero-surface build yet: `MeterWidget` still selects
   `QRhiWidget` whenever `NEREUS_GPU_SPECTRUM` is on, and
   `NEREUS_GPU_SINGLE_SURFACE` does not convert it, so its meter surfaces
   remain until that class gets the same treatment as `PaintedTextureWidget`.
   Tested 2026-12-03 on the RX 9060 XT (D3D11, AMD driver 32.0.32029.2010):
   the app stayed alive, the spectrum initialized once (`QRhi backend: D3D11`),
   and the HF-Auto/WaveNode containers resolved their values from the helpers.
   Live measurement with the radio connected: **2.5% CPU / 1.1% GPU**, versus
   **2.7% CPU / 1.1% GPU** for safe 2026.12.3, so the display-path change did
   not move total CPU. A later trace showed the GUI thread is the largest
   consumer (about 45% of one core) and painting is only part of it:
   `UpdateRequest` on the main window and floating containers dominates, with
   the spectrum and meter paints next. The remaining CPU is not only
   FFT/waterfall and DSP.

   Testing note: Windows Firewall rules are per executable path. A build run
   from an unlisted path (for example the deploy tree's `bin\Release`) receives
   the radio's control packets but **not** the inbound I/Q UDP, so the 2 s
   connect watchdog fires even though the code is correct. The installed
   `C:\Program Files\NereusSDR\NereusSDR.exe` path has an allow rule; run test
   builds from an allowed path or add an inbound rule for the test binary.
7. **Performance.** Measure the readback + overlay blit with a live radio.
   Start with dirty-rectangle layers and per-instrument readback; a full-window
   readback at 20 Hz is the upper bound to avoid.
8. **Hardening.** Floating/detached containers, DPI, input, z-order, remote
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
