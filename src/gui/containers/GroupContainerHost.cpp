// =================================================================
// src/gui/containers/GroupContainerHost.cpp  (NereusSDR)
// =================================================================
// NereusSDR-original. See GroupContainerHost.h.
// =================================================================

#include "GroupContainerHost.h"

#include <QLabel>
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
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    m_scroll = new QScrollArea(this);
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setWidgetResizable(false);
    m_scroll->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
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

    m_overflowFlag = new QLabel(tr("Pallet too small - scroll or enlarge"), this);
    m_overflowFlag->setObjectName(QStringLiteral("groupOverflowFlag"));
    m_overflowFlag->setStyleSheet(QStringLiteral(
        "QLabel { background: #5a3a00; color: #ffcc66; border: 1px solid #a07000;"
        " border-radius: 3px; padding: 2px 6px; }"));
    m_overflowFlag->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_overflowFlag->hide();

    connect(m_splitter, &QSplitter::splitterMoved, this, [this] { m_settle.start(); });
    m_settle.setSingleShot(true);
    m_settle.setInterval(120);
    connect(&m_settle, &QTimer::timeout, this, &GroupContainerHost::redistribute);
}

void GroupContainerHost::setOrientation(Qt::Orientation orientation)
{
    if (m_splitter->orientation() == orientation) {
        return;
    }
    m_splitter->setOrientation(orientation);
    // Either axis may need a bar: the along axis when the children do not
    // fit, and the cross axis when the tier is shorter/narrower than a
    // child's natural face.
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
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
    const int previousCount = m_splitter->count();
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
    const bool membershipChanged = (m_splitter->count() != previousCount) || (m_lastOrder != widgets);
    m_lastOrder = widgets;
    QList<int> naturalW;
    QList<int> naturalH;
    for (QWidget* w : widgets) {
        naturalW.append(w != nullptr ? w->property("groupNaturalWidth").toInt() : 0);
        naturalH.append(w != nullptr ? w->property("groupNaturalHeight").toInt() : 0);
    }
    const bool naturalChanged = naturalW != m_lastNaturalW || naturalH != m_lastNaturalH;
    m_lastNaturalW = naturalW;
    m_lastNaturalH = naturalH;
    if (membershipChanged) {
        // Membership changed: go back to the natural sizes.
        m_manual = false;
        m_userExtents.clear();
        m_lastSizes.clear();
    }
    // A content-only commit (a legacy item moved inside a child) must not
    // re-fit the pallet and re-scale every child. Only membership or a saved
    // natural size change does.
    if (membershipChanged || naturalChanged) {
        refit();
    }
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

void GroupContainerHost::reflow()
{
    refit();
}

void GroupContainerHost::updateOverflowFlag(bool overflow)
{
    m_overflow = overflow;
    if (m_overflowFlag == nullptr) {
        return;
    }
    m_overflowFlag->setVisible(overflow);
    if (!overflow) {
        return;
    }
    m_overflowFlag->adjustSize();
    m_overflowFlag->move(qMax(4, width() - m_overflowFlag->width() - 6), 4);
    m_overflowFlag->raise();
}

void GroupContainerHost::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    refit();
    updateOverflowFlag(m_overflow);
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
    }
    const QList<int> base = (m_manual && m_userExtents.size() == natural.size()) ? m_userExtents : natural;
    int total = 0;
    for (int value : base) {
        total += value;
    }
    if (total <= 0) {
        return;
    }
    m_fitting = true;
    const int handles = m_splitter->handleWidth() * qMax(0, m_splitter->count() - 1);
    int crossMin = 0;
    for (int i = 0; i < m_splitter->count(); ++i) {
        QWidget* w = m_splitter->widget(i);
        if (w == nullptr || w->isHidden()) {
            continue;
        }
        const int saved = vertical ? w->property("groupNaturalWidth").toInt()
                                   : w->property("groupNaturalHeight").toInt();
        const int hint = vertical ? w->sizeHint().width() : w->sizeHint().height();
        crossMin = qMax(crossMin, saved > 0 ? saved : hint);
    }
    // Size the scrolled body ourselves. With widgetResizable off, the body
    // keeps the natural cross size even when the tier is shorter, so the
    // children keep their face and the pallet scrolls.
    const int viewportW = m_scroll->viewport()->width();
    const int viewportH = m_scroll->viewport()->height();
    const int crossViewport = vertical ? viewportW : viewportH;
    updateOverflowFlag((total + handles > viewport) || (crossMin > crossViewport));
    const int bodyW = vertical ? qMax(viewportW, crossMin) : qMax(viewportW, total + handles);
    const int bodyH = vertical ? qMax(viewportH, total + handles) : qMax(viewportH, crossMin);
    m_body->setMinimumSize(0, 0);
    m_body->resize(bodyW, bodyH);
    m_splitter->setMinimumSize(0, 0);
    const int available = vertical ? bodyH : bodyW;
    const double ratio = double(available) / total;
    QList<int> targets;
    targets.reserve(base.size());
    double running = 0;
    int assigned = 0;
    for (int i = 0; i < base.size(); ++i) {
        running += base.at(i) * ratio;
        int target = qRound(running) - assigned;
        target = qMax(1, target);
        targets.append(target);
        assigned += target;
    }
    m_splitter->setSizes(targets);
    m_fitting = false;
}

void GroupContainerHost::redistribute()
{
    if (m_fitting || m_splitter->count() < 2) {
        return;
    }
    const QList<int> sizes = m_splitter->sizes();
    if (sizes.size() != m_splitter->count()) {
        return;
    }
    if (m_lastSizes.size() != sizes.size()) {
        m_lastSizes = sizes;
        m_userExtents = sizes;
        m_manual = true;
        return;
    }
    // Pin the child that grew; share what is left across all the others in
    // proportion to their previous sizes, so the whole group re-flows.
    int pinned = -1;
    int best = 0;
    for (int i = 0; i < sizes.size(); ++i) {
        const int delta = sizes.at(i) - m_lastSizes.at(i);
        if (delta > best) {
            best = delta;
            pinned = i;
        }
    }
    if (pinned < 0) {
        m_lastSizes = sizes;
        m_userExtents = sizes;
        m_manual = true;
        return;
    }
    int total = 0;
    for (int value : sizes) {
        total += value;
    }
    int otherSum = 0;
    for (int i = 0; i < m_lastSizes.size(); ++i) {
        if (i != pinned) {
            otherSum += m_lastSizes.at(i);
        }
    }
    const int remaining = total - sizes.at(pinned);
    if (otherSum <= 0 || remaining <= 0) {
        m_lastSizes = sizes;
        m_userExtents = sizes;
        m_manual = true;
        return;
    }
    QList<int> targets(sizes.size(), 0);
    targets[pinned] = sizes.at(pinned);
    double running = 0;
    int assigned = 0;
    for (int i = 0; i < sizes.size(); ++i) {
        if (i == pinned) {
            continue;
        }
        running += double(m_lastSizes.at(i)) * remaining / otherSum;
        int target = qRound(running) - assigned;
        target = qMax(1, target);
        targets[i] = target;
        assigned += target;
    }
    int sum = 0;
    for (int value : targets) {
        sum += value;
    }
    if (sum != total) {
        for (int i = sizes.size() - 1; i >= 0; --i) {
            if (i != pinned) {
                targets[i] = qMax(1, targets.at(i) + total - sum);
                break;
            }
        }
    }
    m_fitting = true;
    m_splitter->setSizes(targets);
    m_fitting = false;
    m_lastSizes = targets;
    m_userExtents = targets;
    m_manual = true;
    emit extentsChanged();
}

} // namespace NereusSDR
