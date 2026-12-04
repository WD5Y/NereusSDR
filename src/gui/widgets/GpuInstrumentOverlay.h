// =================================================================
// src/gui/widgets/GpuInstrumentOverlay.h  (NereusSDR)
// =================================================================
//
// no-port-check: NereusSDR-original.
//
// One transparent overlay per top-level window for the GPU single-surface
// build.  The overlay owns one offscreen QRhi device (no swapchain) and
// composites the registered instrument layers, and the spectrum's offscreen
// frame, into an image that a normal transparent QWidget paints.  There are
// zero RHI surfaces in this build, so the AMD multi-surface crash cannot
// occur.
//
// Only built when NEREUS_GPU_SINGLE_SURFACE is defined.
// =================================================================
#pragma once

#ifdef NEREUS_GPU_SINGLE_SURFACE

#include <QHash>
#include <QImage>
#include <QObject>
#include <QPointer>
#include <QSize>
#include <QVector>
#include <QWidget>

#include <memory>

namespace NereusSDR {

class GpuInstrumentOverlay : public QObject {
    Q_OBJECT
public:
    /// The overlay for `widget`'s top-level window, created on first use.
    static GpuInstrumentOverlay* forWidget(QWidget* widget);

    /// Register or update a layer.  The image is in the source's logical
    /// coordinates; the overlay maps the source's rect into the window.
    void setLayer(QWidget* source, const QImage& image, int z = 0);
    void removeLayer(QWidget* source);

    /// Register the spectrum widget whose GPU frame the overlay renders into
    /// the shared offscreen device, below the instrument layers.
    void setSpectrumSource(QWidget* spectrum);

    /// Re-composite now (normally coalesced through a zero timer).
    void refresh();
    /// Coalesced refresh: schedules one refresh from the next event loop turn.
    void requestRefresh() { scheduleRefresh(); }

    bool isReady() const;

private:
    explicit GpuInstrumentOverlay(QWidget* window);
    ~GpuInstrumentOverlay() override;

    bool eventFilter(QObject* watched, QEvent* event) override;
    void scheduleRefresh();

    struct Layer {
        QPointer<QWidget> source;
        QImage image;
        int z{0};
    };
    class Renderer;
    class Overlay;

    QWidget* m_window{nullptr};
    Overlay* m_overlay{nullptr};
    std::unique_ptr<Renderer> m_renderer;
    QPointer<QWidget> m_spectrum;
    QVector<Layer> m_layers;
    bool m_scheduled{false};
    QSize m_size;
};

} // namespace NereusSDR

#endif // NEREUS_GPU_SINGLE_SURFACE
