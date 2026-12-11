// NereusSDR-original: the native HF-Auto panel.
// See HfAutoApplet.h.

#include "HfAutoApplet.h"

#include "gui/containers/ContainerContentRegistry.h"
#include "gui/containers/HfAutoControls.h"
#include "gui/meters/MeterItem.h"
#include "gui/meters/MeterWidget.h"

#include <QVBoxLayout>

namespace NereusSDR {

HfAutoApplet::HfAutoApplet(RadioModel* model, QWidget* parent)
    : AppletWidget(model, parent)
    , m_registry(new ContainerContentRegistry(this))
{
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(0);

    m_controls = new HfAutoControls(this);
    m_controls->setMaximumHeight(28);
    m_layout->addWidget(m_controls);

    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    rebuild();
}

void HfAutoApplet::setFace(const QVector<ContentEntry>& contents)
{
    m_face = contents;
    rebuild();
}

void HfAutoApplet::rebuild()
{
    if (m_canvas) {
        m_layout->removeWidget(m_canvas);
        delete m_canvas;
        m_canvas = nullptr;
    }
    m_canvas = new MeterWidget(this);
    m_canvas->setObjectName(QStringLiteral("hfAutoNativeCanvas"));
    m_canvas->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_canvas->setMinimumHeight(160);
    m_layout->addWidget(m_canvas);

    for (const ContentEntry& entry : m_face) {
        if (!entry.visible) { continue; }
        if (MeterItem* item = m_registry->createMeterItem(entry, m_canvas)) {
            m_canvas->addItem(item);
        }
    }

    setMinimumSize(560, 180);
    m_canvas->show();
    emit canvasChanged(m_canvas);
}

} // namespace NereusSDR
