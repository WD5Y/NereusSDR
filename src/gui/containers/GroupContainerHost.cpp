// =================================================================
// src/gui/containers/GroupContainerHost.cpp  (NereusSDR)
// =================================================================
// NereusSDR-original. See GroupContainerHost.h.
// =================================================================

#include "GroupContainerHost.h"

#include <QResizeEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QSplitter>
#include <QSplitterHandle>
#include <QVBoxLayout>

#include <cmath>

namespace NereusSDR {

GroupContainerHost::GroupContainerHost(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("groupContainerHost"));
    setAutoFillBackground(false);
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    m_scroll = new QScrollArea(this);
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setWidgetResizable(true);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    m_body = new QWidget(m_scroll);
    m_body->setObjectName(QStringLiteral("groupContainerBody"));
    auto* bodyLayout = new QVBoxLayout(m_body);
    bodyLayout->setContentsMargins(0, 0, 0, 0);
    bodyLayout->setSpacing(0);
    m_splitter = new QSplitter(Qt::Vertical, m_body);
    m_splitter->setObjectName(QStringLiteral("groupContainerSplitter"));
    m_splitter->setHandleWidth(6);
    m_splitter->setChildrenCollapsible(false);
    bodyLayout->addWidget(m_splitter);
    m_scroll->setWidget(m_body);
    outer->addWidget(m_scroll);

    connect(m_splitter, &QSplitter::splitterMoved, this, &GroupContainerHost::extentsChanged);
}

void GroupContainerHost::setOrientation(Qt::Orientation orientation)
{
    if (m_splitter->orientation() == orientation) {
        return;
    }
    m_splitter->setOrientation(orientation);
    m_scroll->setHorizontalScrollBarPolicy(orientation == Qt::Horizontal
                                               ? Qt::ScrollBarAsNeeded : Qt::ScrollBarAlwaysOff);
    m_scroll->setVerticalScrollBarPolicy(orientation == Qt::Vertical
                                             ? Qt::ScrollBarAsNeeded : Qt::ScrollBarAlwaysOff);
    refit();
}

Qt::Orientation GroupContainerHost::orientation() const
{
    return m_splitter->orientation();
}

void GroupContainerHost::setFill(bool fill)
{
    if (m_fill == fill) {
        return;
    }
    m_fill = fill;
    refit();
}

void GroupContainerHost::setContainers(const QList<QWidget*>& widgets)
{
    // Remove the ones that left the group. removeWidget does not delete; the
    // manager reparents them to a strip, the pane or a floating shell.
    for (int i = m_splitter->count() - 1; i >= 0; --i) {
        QWidget* w = m_splitter->widget(i);
        if (!widgets.contains(w)) {
            w->hide();
            w->setParent(nullptr);
        }
    }
    for (int i = 0; i < widgets.size(); ++i) {
        QWidget* w = widgets.at(i);
        if (w == nullptr) {
            continue;
        }
        if (m_splitter->indexOf(w) != i) {
            m_splitter->insertWidget(i, w);
        }
    }
    refit();
}

QList<QWidget*> GroupContainerHost::containers() const
{
    QList<QWidget*> result;
    for (int i = 0; i < m_splitter->count(); ++i) {
        if (QWidget* w = m_splitter->widget(i)) {
            result.append(w);
        }
    }
    return result;
}

QList<int> GroupContainerHost::extents() const
{
    return m_splitter->sizes();
}

void GroupContainerHost::setExtents(const QList<int>& extents)
{
    if (extents.size() == m_splitter->count()) {
        m_splitter->setSizes(extents);
    }
}

int GroupContainerHost::contentMinimumWidth() const
{
    const bool vertical = m_splitter->orientation() == Qt::Vertical;
    int minimum = 0;
    for (int i = 0; i < m_splitter->count(); ++i) {
        QWidget* w = m_splitter->widget(i);
        if (w == nullptr || w->isHidden()) {
            continue;
        }
        const int child = qMax(w->minimumWidth(), w->minimumSizeHint().width());
        minimum = vertical ? qMax(minimum, child) : minimum + child;
    }
    if (!vertical) {
        minimum += m_splitter->handleWidth() * qMax(0, m_splitter->count() - 1);
    }
    return minimum;
}

int GroupContainerHost::preferredContentHeight() const
{
    const bool vertical = m_splitter->orientation() == Qt::Vertical;
    int height = 0;
    for (int i = 0; i < m_splitter->count(); ++i) {
        QWidget* w = m_splitter->widget(i);
        if (w == nullptr || w->isHidden()) {
            continue;
        }
        const int child = qMax(w->minimumHeight(), [&] {
            const int natural = w->property("groupNaturalHeight").toInt();
            return natural > 0 ? natural : w->sizeHint().height();
        }());
        height = vertical ? height + child : qMax(height, child);
    }
    if (vertical) {
        height += m_splitter->handleWidth() * qMax(0, m_splitter->count() - 1);
    }
    return height;
}

int GroupContainerHost::insertionIndexAt(const QPoint& globalPos) const
{
    const QPoint pos = m_splitter->mapFromGlobal(globalPos);
    const bool vertical = m_splitter->orientation() == Qt::Vertical;
    const int along = vertical ? pos.y() : pos.x();
    for (int i = 0; i < m_splitter->count(); ++i) {
        QWidget* w = m_splitter->widget(i);
        if (w == nullptr || w->isHidden()) {
            continue;
        }
        const QRect r(w->mapTo(m_splitter, QPoint(0, 0)), w->size());
        const int centre = vertical ? r.center().y() : r.center().x();
        if (along < centre) {
            return i;
        }
    }
    return m_splitter->count();
}

void GroupContainerHost::setArrangeActive(bool active)
{
    // The manager drives each child container's own arrange state; the host
    // only keeps the splitter usable while arranging.
    Q_UNUSED(active);
}

void GroupContainerHost::setLocked(bool locked)
{
    for (int i = 0; i < m_splitter->count(); ++i) {
        if (QSplitterHandle* handle = m_splitter->handle(i)) {
            handle->setEnabled(!locked);
        }
    }
}

void GroupContainerHost::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    refit();
}

void GroupContainerHost::refit()
{
    if (!m_fill || m_fitting) {
        return;
    }
    if (m_splitter->count() == 0) {
        m_body->setMinimumWidth(0);
        m_body->setMinimumHeight(0);
        return;
    }
    const bool vertical = m_splitter->orientation() == Qt::Vertical;
    const int viewport = vertical ? m_scroll->viewport()->height() : m_scroll->viewport()->width();
    if (viewport <= 0) {
        return;
    }
    QList<int> natural;
    int total = 0;
    for (int i = 0; i < m_splitter->count(); ++i) {
        QWidget* w = m_splitter->widget(i);
        int size = 1;
        if (w != nullptr && !w->isHidden()) {
            const int saved = vertical ? w->property("groupNaturalHeight").toInt()
                                       : w->property("groupNaturalWidth").toInt();
            size = saved > 0 ? saved
                             : (vertical ? qMax(1, w->sizeHint().height())
                                         : qMax(1, w->sizeHint().width()));
        }
        natural.append(size);
        total += size;
    }
    if (total <= 0) {
        return;
    }
    m_fitting = true;
    const int handles = m_splitter->handleWidth() * qMax(0, m_splitter->count() - 1);
    if (total + handles <= viewport) {
        // Fits: share the extra room proportionally.
        m_body->setMinimumWidth(0);
        m_body->setMinimumHeight(0);
        const double ratio = double(viewport) / total;
        QList<int> targets;
        targets.reserve(natural.size());
        double running = 0;
        int assigned = 0;
        for (int i = 0; i < natural.size(); ++i) {
            running += natural.at(i) * ratio;
            int target = qRound(running) - assigned;
            target = qMax(1, target);
            targets.append(target);
            assigned += target;
        }
        m_splitter->setSizes(targets);
    } else {
        // Does not fit: keep every child at its natural size and scroll.
        if (vertical) {
            m_body->setMinimumWidth(0);
            m_body->setMinimumHeight(total + handles);
        } else {
            m_body->setMinimumHeight(0);
            m_body->setMinimumWidth(total + handles);
        }
        m_splitter->setSizes(natural);
    }
    m_fitting = false;
}

} // namespace NereusSDR
