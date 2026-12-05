#pragma once
// =================================================================
// src/gui/containers/GroupContainerHost.h  (NereusSDR)
// =================================================================
// NereusSDR-original. The content host of a Group container: a splitter
// that stacks child containers vertically or horizontally and, in Fill
// mode, shares the host's size across them so they follow the console
// instead of keeping individual sizes.
// =================================================================

#include <QList>
#include <QWidget>

class QResizeEvent;
class QSplitter;

namespace NereusSDR {

class GroupContainerHost : public QWidget {
    Q_OBJECT
public:
    explicit GroupContainerHost(QWidget* parent = nullptr);

    void setOrientation(Qt::Orientation orientation);
    Qt::Orientation orientation() const;

    // Share the host's size across the children (proportional to their
    // natural sizes). Off leaves the splitter to the operator.
    void setFill(bool fill);
    bool fill() const { return m_fill; }

    // Places exactly these widgets, in order. Widgets no longer in the list
    // are removed (not deleted) so the manager can reparent them.
    void setContainers(const QList<QWidget*>& widgets);
    QList<QWidget*> containers() const;

    QList<int> extents() const;
    void setExtents(const QList<int>& extents);

    int contentMinimumWidth() const;
    int preferredContentHeight() const;
    // The insertion index for a point in global coordinates.
    int insertionIndexAt(const QPoint& globalPos) const;

    void setArrangeActive(bool active);
    // A locked group cannot be re-split by dragging its handles.
    void setLocked(bool locked);

signals:
    void extentsChanged();

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    void refit();

    QSplitter* m_splitter{nullptr};
    bool m_fill{true};
    bool m_fitting{false};
};

} // namespace NereusSDR
