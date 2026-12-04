// =================================================================
// src/gui/widgets/GpuInstrumentOverlay.cpp  (NereusSDR)
// =================================================================
//
// no-port-check: NereusSDR-original.
//
// One offscreen QRhi device and one transparent QWidget overlay per
// top-level window.  See the header for why.  The spectrum renders into the
// same offscreen device, so the build has zero RHI surfaces.
// =================================================================
#ifdef NEREUS_GPU_SINGLE_SURFACE

#include "GpuInstrumentOverlay.h"

#include "gui/SpectrumWidget.h"

#include <QEvent>
#include <QFile>
#include <QPainter>
#include <rhi/qshader.h>
#include <QTimer>
#include <QVector>

#include <rhi/qrhi.h>

#include <algorithm>

namespace NereusSDR {

namespace {

constexpr float kQuad[] = {
    -1, -1, 0, 1,
     1, -1, 1, 1,
    -1,  1, 0, 0,
     1,  1, 1, 0,
};

QShader loadShader(const QString& path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        return {};
    }
    return QShader::fromSerialized(f.readAll());
}

// One offscreen device for every window's overlay. The AMD driver faults when
// the app opens several RHI devices; one shared device plus the spectrum's
// surface is the pair the probe validated.
QRhi* sharedRhi()
{
#if defined(Q_OS_WIN)
    static QRhi* rhi = nullptr;
    static bool tried = false;
    if (!tried) {
        tried = true;
        QRhiD3D11InitParams params;
        rhi = QRhi::create(QRhi::D3D11, &params);
    }
    return rhi;
#else
    return nullptr;
#endif
}

} // namespace

// ---------------------------------------------------------------------------
// The transparent overlay widget: a normal QWidget, so alpha and input work.
// ---------------------------------------------------------------------------
class GpuInstrumentOverlay::Overlay : public QWidget {
public:
    explicit Overlay(QWidget* parent) : QWidget(parent)
    {
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_NoSystemBackground);
        setAutoFillBackground(false);
    }

    void setImage(const QImage& image)
    {
        m_image = image;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        if (m_image.isNull()) {
            return;
        }
        QPainter p(this);
        p.drawImage(QPoint(0, 0), m_image);
    }

private:
    QImage m_image;
};

// ---------------------------------------------------------------------------
// Offscreen renderer: no swapchain, one render target, read back to QImage.
// ---------------------------------------------------------------------------
class GpuInstrumentOverlay::Renderer {
public:
    ~Renderer() { release(); }

    bool init(const QSize& size)
    {
        m_rhi = sharedRhi();
        if (!m_rhi) {
            return false;
        }
        const QShader vs = loadShader(QStringLiteral(":/shaders/resources/shaders/meter_textured.vert.qsb"));
        const QShader fs = loadShader(QStringLiteral(":/shaders/resources/shaders/meter_textured.frag.qsb"));
        if (!vs.isValid() || !fs.isValid()) {
            return false;
        }
        m_vbo.reset(m_rhi->newBuffer(QRhiBuffer::Immutable, QRhiBuffer::VertexBuffer, sizeof(kQuad)));
        m_vbo->create();
        m_sampler.reset(m_rhi->newSampler(QRhiSampler::Nearest, QRhiSampler::Nearest,
                                          QRhiSampler::None, QRhiSampler::ClampToEdge,
                                          QRhiSampler::ClampToEdge));
        m_sampler->create();
        m_vs = vs;
        m_fs = fs;
        return createTarget(size);
    }

    bool resize(const QSize& size)
    {
        if (!m_rhi) {
            return false;
        }
        releaseTarget();
        return createTarget(size);
    }

    bool ready() const { return m_pipeline != nullptr && m_dst != nullptr; }

    QImage render(const QImage& atlas)
    {
        if (!ready() || atlas.isNull()) {
            return {};
        }
        if (m_src->pixelSize() != atlas.size()) {
            if (!resize(atlas.size())) {
                return {};
            }
        }

        // Frame 1: upload and draw into the offscreen target.
        QRhiResourceUpdateBatch* batch = m_rhi->nextResourceUpdateBatch();
        batch->uploadTexture(m_src.get(),
                             atlas.convertToFormat(QImage::Format_RGBA8888_Premultiplied));
        QRhiCommandBuffer* cb = nullptr;
        m_rhi->beginOffscreenFrame(&cb);
        cb->beginPass(m_rt.get(), Qt::transparent, {1.0f, 0}, batch);
        cb->setGraphicsPipeline(m_pipeline.get());
        cb->setShaderResources(m_srb.get());
        cb->setViewport(QRhiViewport(0, 0, static_cast<float>(atlas.width()),
                                     static_cast<float>(atlas.height())));
        const QRhiCommandBuffer::VertexInput vbuf(m_vbo.get(), 0);
        cb->setVertexInput(0, 1, &vbuf);
        cb->draw(4);
        cb->endPass();
        m_rhi->endOffscreenFrame();

        // Frame 2: read the target back into a QImage.
        auto result = std::make_shared<QRhiReadbackResult>();
        auto image = std::make_shared<QImage>();
        result->completed = [result, image] {
            *image = QImage(reinterpret_cast<const uchar*>(result->data.constData()),
                            result->pixelSize.width(), result->pixelSize.height(),
                            QImage::Format_RGBA8888_Premultiplied).copy();
        };
        QRhiResourceUpdateBatch* rb = m_rhi->nextResourceUpdateBatch();
        rb->readBackTexture(QRhiReadbackDescription(m_dst.get()), result.get());
        m_rhi->beginOffscreenFrame(&cb);
        cb->resourceUpdate(rb);
        m_rhi->endOffscreenFrame();
        m_rhi->finish();
        return image->copy();
    }

    // Render the spectrum widget's GPU frame into the shared offscreen
    // device and read it back as an image the overlay can composite.  This
    // is the spectrum-offscreen milestone: the spectrum has no swapchain of
    // its own, only the one shared device.
    QImage renderSpectrum(SpectrumWidget* spectrum)
    {
        if (!m_rhi || spectrum == nullptr) {
            return {};
        }
        const qreal dpr = spectrum->devicePixelRatioF();
        const QSize px = (spectrum->size() * dpr).expandedTo(QSize(1, 1));
        const bool newTarget = (!m_specRt || m_specSize != px);
        if (!ensureSpectrumTarget(px)) {
            return {};
        }
        if (newTarget) {
            // The pipelines capture the target's render pass descriptor, so
            // a new target means the spectrum rebuilds its GPU resources.
            spectrum->resetOffscreenGpuResources();
        }

        QRhiCommandBuffer* cb = nullptr;
        m_rhi->beginOffscreenFrame(&cb);
        spectrum->beginOffscreen(m_rhi, m_specRt.get());
        spectrum->initialize(cb);
        spectrum->render(cb);
        spectrum->endOffscreen();
        m_rhi->endOffscreenFrame();

        QImage image = readBackTexture(m_specDst.get());
        if (!image.isNull()) {
            image.setDevicePixelRatio(dpr);
        }
        return image;
    }

private:
    bool createTarget(const QSize& size)
    {
        const QSize px = size.expandedTo(QSize(1, 1));
        m_src.reset(m_rhi->newTexture(QRhiTexture::RGBA8, px));
        m_src->create();
        m_dst.reset(m_rhi->newTexture(QRhiTexture::RGBA8, px, 1,
            QRhiTexture::RenderTarget | QRhiTexture::UsedAsTransferSource));
        m_dst->create();
        m_rt.reset(m_rhi->newTextureRenderTarget({QRhiColorAttachment(m_dst.get())}));
        m_rp.reset(m_rt->newCompatibleRenderPassDescriptor());
        m_rt->setRenderPassDescriptor(m_rp.get());
        m_rt->create();
        m_srb.reset(m_rhi->newShaderResourceBindings());
        m_srb->setBindings({
            QRhiShaderResourceBinding::sampledTexture(
                1, QRhiShaderResourceBinding::FragmentStage, m_src.get(), m_sampler.get()),
        });
        m_srb->create();

        auto pipeline = std::unique_ptr<QRhiGraphicsPipeline>(m_rhi->newGraphicsPipeline());
        pipeline->setShaderStages({
            {QRhiShaderStage::Vertex, m_vs},
            {QRhiShaderStage::Fragment, m_fs},
        });
        QRhiVertexInputLayout layout;
        layout.setBindings({{4 * sizeof(float)}});
        layout.setAttributes({
            {0, 0, QRhiVertexInputAttribute::Float2, 0},
            {0, 1, QRhiVertexInputAttribute::Float2, 2 * sizeof(float)},
        });
        pipeline->setVertexInputLayout(layout);
        pipeline->setTopology(QRhiGraphicsPipeline::TriangleStrip);
        pipeline->setShaderResourceBindings(m_srb.get());
        pipeline->setRenderPassDescriptor(m_rp.get());
        QRhiGraphicsPipeline::TargetBlend blend;
        blend.enable = true;
        pipeline->setTargetBlends({blend});
        if (!pipeline->create()) {
            releaseTarget();
            return false;
        }
        m_pipeline = std::move(pipeline);

        auto* batch = m_rhi->nextResourceUpdateBatch();
        batch->uploadStaticBuffer(m_vbo.get(), kQuad);
        QRhiCommandBuffer* cb = nullptr;
        m_rhi->beginOffscreenFrame(&cb);
        cb->resourceUpdate(batch);
        m_rhi->endOffscreenFrame();
        return true;
    }

    void releaseTarget()
    {
        m_pipeline.reset();
        m_srb.reset();
        m_rt.reset();
        m_rp.reset();
        m_dst.reset();
        m_src.reset();
    }

    bool ensureSpectrumTarget(const QSize& size)
    {
        if (!m_rhi) {
            return false;
        }
        if (m_specRt && m_specSize == size) {
            return true;
        }
        releaseSpectrumTarget();
        m_specDst.reset(m_rhi->newTexture(QRhiTexture::RGBA8, size, 1,
            QRhiTexture::RenderTarget | QRhiTexture::UsedAsTransferSource));
        m_specDst->create();
        m_specRt.reset(m_rhi->newTextureRenderTarget({QRhiColorAttachment(m_specDst.get())}));
        m_specRp.reset(m_specRt->newCompatibleRenderPassDescriptor());
        m_specRt->setRenderPassDescriptor(m_specRp.get());
        m_specRt->create();
        m_specSize = size;
        return true;
    }

    void releaseSpectrumTarget()
    {
        m_specRt.reset();
        m_specRp.reset();
        m_specDst.reset();
        m_specSize = QSize();
    }

    QImage readBackTexture(QRhiTexture* tex)
    {
        if (!tex) {
            return {};
        }
        auto result = std::make_shared<QRhiReadbackResult>();
        auto image = std::make_shared<QImage>();
        result->completed = [result, image] {
            *image = QImage(reinterpret_cast<const uchar*>(result->data.constData()),
                            result->pixelSize.width(), result->pixelSize.height(),
                            QImage::Format_RGBA8888_Premultiplied).copy();
        };
        QRhiResourceUpdateBatch* rb = m_rhi->nextResourceUpdateBatch();
        rb->readBackTexture(QRhiReadbackDescription(tex), result.get());
        QRhiCommandBuffer* cb = nullptr;
        m_rhi->beginOffscreenFrame(&cb);
        cb->resourceUpdate(rb);
        m_rhi->endOffscreenFrame();
        m_rhi->finish();
        return image->copy();
    }

    void release()
    {
        releaseTarget();
        releaseSpectrumTarget();
        m_sampler.reset();
        m_vbo.reset();
        m_rhi = nullptr;  // the shared device is process-lifetime
    }

    QRhi* m_rhi{nullptr};
    std::unique_ptr<QRhiBuffer> m_vbo;
    std::unique_ptr<QRhiSampler> m_sampler;
    std::unique_ptr<QRhiTexture> m_src;
    std::unique_ptr<QRhiTexture> m_dst;
    std::unique_ptr<QRhiTextureRenderTarget> m_rt;
    std::unique_ptr<QRhiRenderPassDescriptor> m_rp;
    std::unique_ptr<QRhiShaderResourceBindings> m_srb;
    std::unique_ptr<QRhiGraphicsPipeline> m_pipeline;
    QShader m_vs;
    QShader m_fs;

    // Spectrum layer: its own render target on the same shared device.
    std::unique_ptr<QRhiTexture> m_specDst;
    std::unique_ptr<QRhiTextureRenderTarget> m_specRt;
    std::unique_ptr<QRhiRenderPassDescriptor> m_specRp;
    QSize m_specSize;
};

// ---------------------------------------------------------------------------
// Manager
// ---------------------------------------------------------------------------
GpuInstrumentOverlay::GpuInstrumentOverlay(QWidget* window)
    : QObject(window), m_window(window)
{
    m_overlay = new Overlay(window);
    m_overlay->setGeometry(window->rect());
    m_overlay->show();
    m_overlay->raise();
    m_renderer = std::make_unique<Renderer>();
    if (!m_renderer->init(window->size())) {
        m_renderer.reset();
    }
    window->installEventFilter(this);
}

GpuInstrumentOverlay::~GpuInstrumentOverlay()
{
    if (m_window) {
        m_window->removeEventFilter(this);
    }
}

GpuInstrumentOverlay* GpuInstrumentOverlay::forWidget(QWidget* widget)
{
    if (widget == nullptr) {
        return nullptr;
    }
    QWidget* window = widget->window();
    if (window == nullptr) {
        return nullptr;
    }
    static QHash<QWidget*, QPointer<GpuInstrumentOverlay>> overlays;
    auto it = overlays.find(window);
    if (it != overlays.end() && it.value()) {
        return it.value();
    }
    auto* overlay = new GpuInstrumentOverlay(window);
    overlays.insert(window, overlay);
    QObject::connect(window, &QObject::destroyed, [window, overlay] {
        Q_UNUSED(overlay);
        // The QPointer makes the entry harmless; a later window with the same
        // address replaces it.
        Q_UNUSED(window);
    });
    return overlay;
}

void GpuInstrumentOverlay::setSpectrumSource(QWidget* spectrum)
{
    if (m_spectrum == spectrum) {
        return;
    }
    m_spectrum = spectrum;
    scheduleRefresh();
}

void GpuInstrumentOverlay::setLayer(QWidget* source, const QImage& image, int z)
{
    if (source == nullptr) {
        return;
    }
    for (Layer& layer : m_layers) {
        if (layer.source == source) {
            layer.image = image;
            layer.z = z;
            scheduleRefresh();
            return;
        }
    }
    m_layers.append({source, image, z});
    scheduleRefresh();
}

void GpuInstrumentOverlay::removeLayer(QWidget* source)
{
    const auto before = m_layers.size();
    m_layers.removeIf([source](const Layer& layer) { return layer.source == source; });
    if (m_layers.size() != before) {
        scheduleRefresh();
    }
}

void GpuInstrumentOverlay::scheduleRefresh()
{
    if (m_scheduled) {
        return;
    }
    m_scheduled = true;
    QTimer::singleShot(0, this, [this] {
        m_scheduled = false;
        refresh();
    });
}

void GpuInstrumentOverlay::refresh()
{
    if (!m_overlay || !m_window) {
        return;
    }
    const QSize windowSize = m_window->size();
    if (windowSize != m_size) {
        m_size = windowSize;
        m_overlay->setGeometry(m_window->rect());
        if (m_renderer) {
            m_renderer->resize(windowSize);
        }
    }
    if (windowSize.isEmpty()) {
        return;
    }

    const qreal dpr = m_window->devicePixelRatioF();
    QImage atlas(windowSize * dpr, QImage::Format_ARGB32_Premultiplied);
    atlas.setDevicePixelRatio(dpr);
    atlas.fill(Qt::transparent);
    QVector<Layer> ordered;
    ordered.reserve(m_layers.size());
    for (const Layer& layer : m_layers) {
        if (layer.source && layer.source->isVisible()) {
            ordered.append(layer);
        }
    }
    std::stable_sort(ordered.begin(), ordered.end(),
                     [](const Layer& a, const Layer& b) { return a.z < b.z; });
    {
        QPainter p(&atlas);
        // Spectrum first: in the single-surface build the overlay replaces
        // the spectrum's own surface, so its offscreen frame is the base
        // layer under every instrument.
        if (m_spectrum && m_spectrum->isVisible()) {
            if (auto* spectrum = qobject_cast<SpectrumWidget*>(m_spectrum.data())) {
                const QImage spectrumImage =
                    m_renderer ? m_renderer->renderSpectrum(spectrum) : QImage();
                if (!spectrumImage.isNull()) {
                    const QPoint at = m_spectrum->mapTo(m_window, QPoint(0, 0));
                    p.drawImage(at, spectrumImage);
                }
            }
        }
        for (const Layer& layer : ordered) {
            const QPoint at = layer.source->mapTo(m_window, QPoint(0, 0));
            p.drawImage(at, layer.image);
        }
    }

    QImage composed;
    if (m_renderer) {
        composed = m_renderer->render(atlas);
    }
    if (composed.isNull()) {
        composed = atlas;
    }
    composed.setDevicePixelRatio(dpr);
    m_overlay->setImage(composed);
    m_overlay->raise();
    m_overlay->show();
}

bool GpuInstrumentOverlay::isReady() const
{
    return m_renderer && m_renderer->ready();
}

bool GpuInstrumentOverlay::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_window && event->type() == QEvent::Resize) {
        m_size = QSize();
        scheduleRefresh();
    }
    return QObject::eventFilter(watched, event);
}

} // namespace NereusSDR

#endif // NEREUS_GPU_SINGLE_SURFACE
