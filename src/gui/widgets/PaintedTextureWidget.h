// =================================================================
// src/gui/widgets/PaintedTextureWidget.h  (NereusSDR)
// =================================================================
//
// no-port-check: NereusSDR-original.
//
// PaintedTextureWidget: a widget drawn with QPainter whose redraws do not
// touch the window's raster backing store.
//
// A subclass draws in paintContent() (logical coordinates, rect()) exactly
// as it drew in paintEvent(), and asks for a redraw with requestRepaint()
// where its content changes.
//
// Three presentation modes:
//   * NEREUS_PAINTED_RHI: the widget is a QRhiWidget and shows one textured
//     quad (the original 2026.11 GPU path).
//   * NEREUS_GPU_SINGLE_SURFACE: the widget is an ordinary QWidget; it
//     renders its content into an image and hands it to the window's
//     GpuInstrumentOverlay.  The spectrum keeps the window's only RHI
//     surface, which is what the AMD driver requires.
//   * otherwise: paintEvent runs paintContent on the widget directly.
//
// Modification history (NereusSDR):
//   2026-11-26 - Created for the modulation meters and the SSB scope.
//                 J.J. Boyd (KG4VCF), AI-assisted via Anthropic Claude Code.
//   2026-12-02 - paintContentInto: drawing into an image keeps the text of
//                 a widget's paintEvent (WidgetDevicePainter). J.J. Boyd
//                 (KG4VCF), AI-assisted via Anthropic Claude Code.
//   2026-12-02 - Moved to another window, the widget forgets that window's
//                 QRhi when the QRhi goes before the widget draws again
//                 (watchOutgoingRhi). J.J. Boyd (KG4VCF), AI-assisted via
//                 Anthropic Claude Code.
//   2026-12-03 - Single-surface mode: the painted widgets become layer
//                 sources for GpuInstrumentOverlay. J.J. Boyd (KG4VCF),
//                 AI-assisted via Anthropic Claude Code.
// =================================================================
#pragma once

// NereusSDR: NEREUS_METER_GPU (and <QRhiWidget>, <rhi/qrhi.h> with it).
#include "gui/meters/MeterWidget.h"

#include <QImage>
#include <QPoint>
#include <QSize>
#include <QWidget>

#include <memory>

class QPainter;

namespace NereusSDR {

class WidgetDevicePainter;

// The original per-widget RHI path, unless the single-surface build replaces it.
#if defined(NEREUS_METER_GPU) && !defined(NEREUS_GPU_SINGLE_SURFACE)
#define NEREUS_PAINTED_RHI 1
#endif

#if defined(NEREUS_PAINTED_RHI)
using PaintedTextureBaseClass = QRhiWidget;
#else
using PaintedTextureBaseClass = QWidget;
#endif

class PaintedTextureWidget : public PaintedTextureBaseClass {
    Q_OBJECT
public:
    explicit PaintedTextureWidget(QWidget* parent = nullptr);
    ~PaintedTextureWidget() override;

    /// Marks the kept image stale and asks for a frame (update()).
    void requestRepaint();

    /// Runs paintContent into a transparent image of size() * dpr, without
    /// a GPU and without what lies under the widget.
    QImage renderContentForTest(qreal dpr) const;

    /// How many times paintContent has drawn the widget for the screen
    /// (renderContentForTest not counted).
    quint64 contentPaintCount() const noexcept { return m_contentPaints; }

protected:
    /// The widget's drawing, in logical coordinates (rect()).
    virtual void paintContent(QPainter& p) = 0;

    void paintEvent(QPaintEvent* event) override;
    bool event(QEvent* event) override;

#if defined(NEREUS_PAINTED_RHI)
    void initialize(QRhiCommandBuffer* cb) override;
    void render(QRhiCommandBuffer* cb) override;
    void releaseResources() override;
#endif

private:
    // A painter on `img` set up as QPainter(this) would be on the widget.
    void preparePainter(QPainter& p) const;
    // paintContent over what `img` holds (logical size(), the image's
    // pixel ratio), with text drawn as on the widget (WidgetDevicePainter).
    void paintContentInto(QImage& img);

    std::unique_ptr<WidgetDevicePainter> m_devicePainter;

    bool   m_stale{true};
    quint64 m_contentPaints{0};

#if defined(NEREUS_PAINTED_RHI) || defined(NEREUS_GPU_SINGLE_SURFACE)
    void paintBackdrop(QImage& img) const;
    void rebuildImage(const QSize& px, qreal dpr);

    // What the kept backdrop was painted for.
    struct BackdropKey {
        QSize pixels;
        qreal dpr{0.0};
        QPoint atInWindow;
        const QWidget* window{nullptr};
        bool operator==(const BackdropKey& other) const = default;
    };

    QImage m_image;
    QImage m_backdrop;
    BackdropKey m_backdropKey;
    bool m_backdropStale{true};
    bool m_readableText{false};
#endif

#if defined(NEREUS_GPU_SINGLE_SURFACE)
    // Hand the current content image to the window's overlay. False when the
    // overlay is unavailable, so the caller falls back to direct painting.
    bool updateOverlayLayer();
#endif

#if defined(NEREUS_PAINTED_RHI)
    static bool platformRendersRhi();
    void bindTexture();
    void dropGpuResources();
    // QRhiWidget keeps the outgoing window's QRhi after a window change
    // until it next draws; this clears it if that QRhi is destroyed first.
    void watchOutgoingRhi(QRhi* outgoing);
    void unwatchOutgoingRhi();

    std::unique_ptr<QRhiBuffer> m_quadVbo;
    std::unique_ptr<QRhiTexture> m_texture;
    std::unique_ptr<QRhiSampler> m_sampler;
    std::unique_ptr<QRhiShaderResourceBindings> m_srb;
    std::unique_ptr<QRhiGraphicsPipeline> m_pipeline;
    QRhi* m_rhiUsed{nullptr};
    // The outgoing window's QRhi this widget watches (watchOutgoingRhi).
    QRhi* m_outgoingRhi{nullptr};
#endif
};

} // namespace NereusSDR
