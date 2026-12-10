#pragma once

#include "../dsa/DynamicArray.h"
#include "../dsa/TreeVisualNode.h"
#include <QString>
#include <QWidget>

namespace campus::ui {

/**
 * @brief Custom QPainter widget that renders live BST and AVL trees.
 *
 * Positions nodes horizontally by inorder index and vertically by depth,
 * draws parent-child edges, highlights active/searched keys, and displays
 * height & balance factor (BF) badges when in AVL mode.
 */
class TreeVisualizerWidget : public QWidget {
    Q_OBJECT

public:
    explicit TreeVisualizerWidget(QWidget* parent = nullptr);

    void setTreeData(const dsa::DynamicArray<dsa::TreeNodeVisual>& nodes,
                     bool showBalanceFactor,
                     const QString& highlightedKey = QString());

protected:
    void paintEvent(QPaintEvent* event) override;
    QSize sizeHint() const override;

private:
    dsa::DynamicArray<dsa::TreeNodeVisual> nodes_;
    bool showBalanceFactor_ = false;
    QString highlightedKey_;
};

} // namespace campus::ui
