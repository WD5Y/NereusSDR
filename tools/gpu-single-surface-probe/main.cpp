// NereusSDR GPU single-surface probe, milestone 4.
//
// One QRhiWidget surface (the "spectrum") plus one offscreen QRhi device (no
// swapchain) that renders the instrument atlas.  A normal transparent QWidget
// overlay paints the offscreen result over ordinary widgets.  If this runs on
// the target GPU, the single-surface architecture is viable without a second
// swapchain.

#include <QApplication>
#include <QColor>
#include <QDebug>
#include <QFile>
#include <QImage>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QTimer>
#include <QWidget>

#include <QRhiWidget>
#include <rhi/qrhi.h>
#include <rhi/qshader.h>

#include <cstdio>
#include <memory>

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
        qWarning() << "probe: cannot open shader" << path;
        return {};
    }
    const QShader s = QShader::fromSerialized(f.readAll());
    if (!s.isValid()) {
        qWarning() << "probe: invalid shader" << path;
    }
    return s;
}

QImage buildAtlas(const QSize& px, double phase)
{
    QImage atlas(px, QImage::Format_RGBA8888_Premultiplied);
    atlas.fill(Qt::transparent);
    QPainter p(&atlas);
    p.setRenderHint(QPainter::Antialiasing, true);
    const double w = px.width();
    const double h = px.height();
    const double s = qMax(0.6, w / 1200.0);

    // ---- "spectrum" region ----
    const QRectF spec(20 * s, 20 * s, w - 40 * s, h * 0.44);
    p.fillRect(spec, QColor(12, 18, 30, 220));
    p.setPen(QColor(40, 60, 80));
    for (int i = 1; i < 10; ++i) {
        const double x = spec.left() + spec.width() * i / 10.0;
        p.drawLine(QPointF(x, spec.top()), QPointF(x, spec.bottom()));
    }
    for (int i = 1; i < 5; ++i) {
        const double y = spec.top() + spec.height() * i / 5.0;
        p.drawLine(QPointF(spec.left(), y), QPointF(spec.right(), y));
    }
    QPainterPath trace;
    for (int x = 0; x <= 240; ++x) {
        const double t = x / 240.0;
        const double y = spec.center().y()
            + std::sin(t * 18.0 + phase * 2.0) * spec.height() * 0.08
            + std::sin(t * 63.0 + phase) * spec.height() * 0.03;
        if (x == 0) { trace.moveTo(spec.left() + t * spec.width(), y); }
        else { trace.lineTo(spec.left() + t * spec.width(), y); }
    }
    p.setPen(QPen(QColor(80, 200, 255), 1.5 * s));
    p.drawPath(trace);
    p.setPen(QColor(200, 220, 240));
    p.setFont(QFont(QStringLiteral("Segoe UI"), int(11 * s), QFont::DemiBold));
    p.drawText(spec.adjusted(10 * s, 6 * s, 0, 0), Qt::AlignLeft | Qt::AlignTop,
               QStringLiteral("SPECTRUM  (QRhiWidget surface)"));

    // ---- "meter" region ----
    const QRectF meter(20 * s, h * 0.50, w - 40 * s, h * 0.46);
    p.fillRect(meter, QColor(14, 16, 24, 220));
    const QPointF c(meter.center().x(), meter.bottom() - 20 * s);
    const double rad = qMin(meter.width() * 0.30, meter.height() * 0.72);
    p.setPen(QPen(QColor(70, 90, 110), 3 * s));
    p.drawArc(QRectF(c.x() - rad, c.y() - rad, rad * 2, rad * 2), -35 * 16, 250 * 16);
    for (int i = 0; i <= 10; ++i) {
        const double a = (-35.0 + 250.0 * i / 10.0) * M_PI / 180.0;
        const QPointF p1(c.x() + std::cos(-a) * rad * 0.88, c.y() + std::sin(-a) * rad * 0.88);
        const QPointF p2(c.x() + std::cos(-a) * rad, c.y() + std::sin(-a) * rad);
        p.setPen(QPen(QColor(180, 200, 210), 1.2 * s));
        p.drawLine(p1, p2);
    }
    const double needle = -35.0 + 250.0 * (0.5 + 0.45 * std::sin(phase));
    const double na = needle * M_PI / 180.0;
    p.setPen(QPen(QColor(255, 80, 60), 2.5 * s));
    p.drawLine(c, QPointF(c.x() + std::cos(-na) * rad * 0.92,
                          c.y() + std::sin(-na) * rad * 0.92));
    p.setBrush(QColor(255, 80, 60));
    p.setPen(Qt::NoPen);
    p.drawEllipse(c, 5 * s, 5 * s);
    p.setPen(QColor(200, 220, 240));
    p.setFont(QFont(QStringLiteral("Segoe UI"), int(11 * s), QFont::DemiBold));
    p.drawText(meter.adjusted(10 * s, 6 * s, 0, 0), Qt::AlignLeft | Qt::AlignTop,
               QStringLiteral("METER  (offscreen QRhi + transparent QWidget overlay)"));
    p.end();
    return atlas;
}

} // namespace

// One RHI surface, exactly like the app's spectrum.
class ProbeCanvas : public QRhiWidget {
    Q_OBJECT
public:
    explicit ProbeCanvas(QWidget* parent = nullptr) : QRhiWidget(parent)
    {
#ifdef Q_OS_WIN
        setApi(QRhiWidget::Api::Direct3D11);
#endif
        m_timer.setInterval(33);
        connect(&m_timer, &QTimer::timeout, this, [this] {
            m_phase += 0.04;
            m_dirty = true;
            update();
        });
        m_timer.start();
    }

protected:
    void initialize(QRhiCommandBuffer* cb) override
    {
        QRhi* r = rhi();
        if (m_pipeline && r == m_rhiUsed) {
            return;
        }
        dropGpu();
        if (r == nullptr) { return; }
        const QShader vs = loadShader(QStringLiteral(":/shaders/resources/shaders/meter_textured.vert.qsb"));
        const QShader fs = loadShader(QStringLiteral(":/shaders/resources/shaders/meter_textured.frag.qsb"));
        if (!vs.isValid() || !fs.isValid()) { return; }

        m_vbo.reset(r->newBuffer(QRhiBuffer::Immutable, QRhiBuffer::VertexBuffer, sizeof(kQuad)));
        m_vbo->create();
        m_sampler.reset(r->newSampler(QRhiSampler::Nearest, QRhiSampler::Nearest,
                                      QRhiSampler::None, QRhiSampler::ClampToEdge,
                                      QRhiSampler::ClampToEdge));
        m_sampler->create();
        const QSize px = renderTarget()->pixelSize().expandedTo(QSize(1, 1));
        m_tex.reset(r->newTexture(QRhiTexture::RGBA8, px));
        m_tex->create();
        m_srb.reset(r->newShaderResourceBindings());
        bindTexture();

        auto pipeline = std::unique_ptr<QRhiGraphicsPipeline>(r->newGraphicsPipeline());
        pipeline->setShaderStages({
            {QRhiShaderStage::Vertex, vs},
            {QRhiShaderStage::Fragment, fs},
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
        pipeline->setRenderPassDescriptor(renderTarget()->renderPassDescriptor());
        if (!pipeline->create()) { dropGpu(); return; }
        m_pipeline = std::move(pipeline);

        auto* batch = r->nextResourceUpdateBatch();
        batch->uploadStaticBuffer(m_vbo.get(), kQuad);
        cb->resourceUpdate(batch);
        m_rhiUsed = r;
        m_dirty = true;
    }

    void render(QRhiCommandBuffer* cb) override
    {
        QRhi* r = rhi();
        if (!m_pipeline || r == nullptr || r != m_rhiUsed) { return; }
        const QSize px = renderTarget()->pixelSize();
        if (px.isEmpty() || width() <= 0 || height() <= 0) { return; }
        auto* batch = r->nextResourceUpdateBatch();
        if (m_tex->pixelSize() != px) {
            m_tex->setPixelSize(px);
            m_tex->create();
            bindTexture();
            m_dirty = true;
        }
        if (m_dirty) {
            m_dirty = false;
            batch->uploadTexture(m_tex.get(),
                                 buildAtlas(px, m_phase).convertToFormat(QImage::Format_RGBA8888_Premultiplied));
        }
        cb->beginPass(renderTarget(), QColor(16, 24, 36), {1.0f, 0}, batch);
        cb->setGraphicsPipeline(m_pipeline.get());
        cb->setShaderResources(m_srb.get());
        cb->setViewport(QRhiViewport(0, 0, static_cast<float>(px.width()),
                                     static_cast<float>(px.height())));
        const QRhiCommandBuffer::VertexInput vbuf(m_vbo.get(), 0);
        cb->setVertexInput(0, 1, &vbuf);
        cb->draw(4);
        cb->endPass();
    }

private:
    void bindTexture()
    {
        m_srb->setBindings({
            QRhiShaderResourceBinding::sampledTexture(
                1, QRhiShaderResourceBinding::FragmentStage, m_tex.get(), m_sampler.get()),
        });
        m_srb->create();
    }

    void dropGpu()
    {
        m_pipeline.reset();
        m_srb.reset();
        m_tex.reset();
        m_sampler.reset();
        m_vbo.reset();
        m_rhiUsed = nullptr;
    }

    std::unique_ptr<QRhiBuffer> m_vbo;
    std::unique_ptr<QRhiSampler> m_sampler;
    std::unique_ptr<QRhiTexture> m_tex;
    std::unique_ptr<QRhiShaderResourceBindings> m_srb;
    std::unique_ptr<QRhiGraphicsPipeline> m_pipeline;
    QRhi* m_rhiUsed = nullptr;
    bool m_dirty = true;
    double m_phase = 0.0;
    QTimer m_timer;
};

// The offscreen device: no swapchain, one render target, read back into a
// QImage for the transparent overlay.
class OffscreenRenderer {
public:
    bool init(const QSize& size)
    {
        QRhiD3D11InitParams params;
        m_rhi.reset(QRhi::create(QRhi::D3D11, &params));
        if (!m_rhi) { return false; }
        m_src.reset(m_rhi->newTexture(QRhiTexture::RGBA8, size));
        m_src->create();
        m_dst.reset(m_rhi->newTexture(QRhiTexture::RGBA8, size, 1,
            QRhiTexture::RenderTarget | QRhiTexture::UsedAsTransferSource));
        m_dst->create();
        m_rt.reset(m_rhi->newTextureRenderTarget({QRhiColorAttachment(m_dst.get())}));
        m_rp.reset(m_rt->newCompatibleRenderPassDescriptor());
        m_rt->setRenderPassDescriptor(m_rp.get());
        m_rt->create();
        m_vbo.reset(m_rhi->newBuffer(QRhiBuffer::Immutable, QRhiBuffer::VertexBuffer, sizeof(kQuad)));
        m_vbo->create();
        m_sampler.reset(m_rhi->newSampler(QRhiSampler::Nearest, QRhiSampler::Nearest,
                                          QRhiSampler::None, QRhiSampler::ClampToEdge,
                                          QRhiSampler::ClampToEdge));
        m_sampler->create();
        m_srb.reset(m_rhi->newShaderResourceBindings());
        m_srb->setBindings({
            QRhiShaderResourceBinding::sampledTexture(
                1, QRhiShaderResourceBinding::FragmentStage, m_src.get(), m_sampler.get()),
        });
        m_srb->create();
        auto pipeline = std::unique_ptr<QRhiGraphicsPipeline>(m_rhi->newGraphicsPipeline());
        pipeline->setShaderStages({
            {QRhiShaderStage::Vertex, loadShader(QStringLiteral(":/shaders/resources/shaders/meter_textured.vert.qsb"))},
            {QRhiShaderStage::Fragment, loadShader(QStringLiteral(":/shaders/resources/shaders/meter_textured.frag.qsb"))},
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
        if (!pipeline->create()) { return false; }
        m_pipeline = std::move(pipeline);
        auto* batch = m_rhi->nextResourceUpdateBatch();
        batch->uploadStaticBuffer(m_vbo.get(), kQuad);
        QRhiCommandBuffer* cb = nullptr;
        m_rhi->beginOffscreenFrame(&cb);
        cb->resourceUpdate(batch);
        m_rhi->endOffscreenFrame();
        return true;
    }

    QImage render(const QImage& atlas)
    {
        if (!m_rhi || !m_pipeline) { return {}; }

        // Frame 1: upload the atlas and draw it into the offscreen target.
        QRhiResourceUpdateBatch* batch = m_rhi->nextResourceUpdateBatch();
        batch->uploadTexture(m_src.get(), atlas.convertToFormat(QImage::Format_RGBA8888_Premultiplied));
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

        // Frame 2: read the rendered target back into a QImage.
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

private:
    std::unique_ptr<QRhi> m_rhi;
    std::unique_ptr<QRhiTexture> m_src;
    std::unique_ptr<QRhiTexture> m_dst;
    std::unique_ptr<QRhiTextureRenderTarget> m_rt;
    std::unique_ptr<QRhiRenderPassDescriptor> m_rp;
    std::unique_ptr<QRhiBuffer> m_vbo;
    std::unique_ptr<QRhiSampler> m_sampler;
    std::unique_ptr<QRhiShaderResourceBindings> m_srb;
    std::unique_ptr<QRhiGraphicsPipeline> m_pipeline;
};

// A normal widget overlay: alpha works, and input passes through.
class Overlay : public QWidget {
public:
    explicit Overlay(QWidget* parent) : QWidget(parent)
    {
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_TransparentForMouseEvents);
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
        if (m_image.isNull()) { return; }
        QPainter p(this);
        p.drawImage(QPoint(0, 0), m_image);
    }
private:
    QImage m_image;
};

int main(int argc, char** argv)
{
    QApplication app(argc, argv);

    QWidget window;
    window.setWindowTitle(QStringLiteral("NereusSDR GPU single-surface offscreen probe"));
    window.resize(1200, 760);
    window.setObjectName(QStringLiteral("probeRoot"));
    window.setStyleSheet(QStringLiteral("QWidget#probeRoot { background: #203040; }"));

    auto* left = new QLabel(QStringLiteral("ordinary widget A\n(seen through the transparent overlay)"), &window);
    left->setGeometry(40, 40, 500, 320);
    left->setAlignment(Qt::AlignCenter);
    left->setStyleSheet(QStringLiteral(
        "background:#3a2020; color:#ffd0d0; font-size:22px; border:2px solid #a04040;"));

    auto* right = new QLabel(QStringLiteral("ordinary widget B\n(the overlay passes input through)"), &window);
    right->setGeometry(640, 400, 500, 300);
    right->setAlignment(Qt::AlignCenter);
    right->setStyleSheet(QStringLiteral(
        "background:#202a3a; color:#d0e0ff; font-size:22px; border:2px solid #4060a0;"));

    // The one RHI surface, exactly like the app's spectrum.
    auto* surface = new ProbeCanvas(&window);
    surface->setGeometry(20, 20, 260, 120);

    OffscreenRenderer offscreen;
    if (!offscreen.init(window.size())) {
        std::fprintf(stderr, "PROBE_OFFSCREEN_INIT=failed\n");
        return 2;
    }
    std::fprintf(stderr, "PROBE_OFFSCREEN_INIT=ok\n");

    auto* overlay = new Overlay(&window);
    overlay->setGeometry(window.rect());
    overlay->raise();

    double phase = 0.0;
    QTimer frame;
    frame.setInterval(50);
    QObject::connect(&frame, &QTimer::timeout, [&] {
        phase += 0.08;
        overlay->setImage(offscreen.render(buildAtlas(window.size(), phase)));
    });
    frame.start();

    window.show();
    QTimer::singleShot(7000, &app, &QCoreApplication::quit);
    const int rc = app.exec();
    std::fprintf(stderr, "PROBE_OK rc=%d\n", rc);
    return rc;
}

#include "main.moc"
