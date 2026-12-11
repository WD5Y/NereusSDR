// NereusSDR-original: the native HF-Auto panel.
//
// Same contract as WaveNodeApplet: the imported Thetis .dat face is owned by
// this applet's own MeterWidget, with the native HF-Auto control strip above
// it. The enclosing container is an ordinary Nereus container.

#pragma once

#include "AppletWidget.h"
#include "gui/containers/ContainerDocument.h"

#include <QVector>

class QVBoxLayout;

namespace NereusSDR {

class ContainerContentRegistry;
class HfAutoControls;
class MeterWidget;

class HfAutoApplet : public AppletWidget {
    Q_OBJECT
public:
    explicit HfAutoApplet(RadioModel* model, QWidget* parent = nullptr);
    ~HfAutoApplet() override = default;

    QString appletId() const override { return QStringLiteral("hfauto"); }
    QString appletTitle() const override { return QStringLiteral("HF-Auto"); }
    void syncFromModel() override {}

    void setFace(const QVector<ContentEntry>& contents);
    QSize sizeHint() const override { return QSize(720, 220); }
    QSize minimumSizeHint() const override { return QSize(560, 180); }
    MeterWidget* canvas() const { return m_canvas; }

signals:
    void canvasChanged(MeterWidget* canvas);

private:
    void rebuild();

    QVBoxLayout* m_layout{nullptr};
    HfAutoControls* m_controls{nullptr};
    MeterWidget* m_canvas{nullptr};
    ContainerContentRegistry* m_registry{nullptr};
    QVector<ContentEntry> m_face;
};

} // namespace NereusSDR
