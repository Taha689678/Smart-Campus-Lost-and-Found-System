#include "TreeVisualizerWidget.h"

#include <QFontMetrics>
#include <QPainter>
#include <QPaintEvent>
#include <algorithm>

namespace campus::ui {

TreeVisualizerWidget::TreeVisualizerWidget(QWidget* parent) : QWidget(parent) {
    setMinimumSize(420, 290);
}

void TreeVisualizerWidget::setTreeData(const dsa::DynamicArray<dsa::TreeNodeVisual>& nodes,
                                       bool showBalanceFactor,
                                       const QString& highlightedKey) {
    nodes_ = nodes;
    showBalanceFactor_ = showBalanceFactor;
    highlightedKey_ = highlightedKey;

    int maxDepth = 0;
    for (int i = 0; i < nodes_.size(); ++i) {
        if (nodes_[i].depth > maxDepth) {
            maxDepth = nodes_[i].depth;
        }
    }
    const int minW = std::max(540, nodes_.size() * 88 + 60);
    const int minH = std::max(290, (maxDepth + 1) * 76 + 70);
    setMinimumSize(minW, minH);
    update();
}

QSize TreeVisualizerWidget::sizeHint() const {
    return minimumSize();
}

void TreeVisualizerWidget::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // Background canvas
    painter.fillRect(rect(), QColor("#0B1120"));
    painter.setPen(QPen(QColor("#1E293B"), 1));
    painter.drawRoundedRect(rect().adjusted(1, 1, -1, -1), 10, 10);

    if (nodes_.isEmpty()) {
        painter.setPen(QColor("#64748B"));
        QFont f = font();
        f.setPointSize(11);
        painter.setFont(f);
        painter.drawText(rect(), Qt::AlignCenter, "Tree is empty. Insert an Item ID to visualize.");
        return;
    }

    int maxDepth = 0;
    for (int i = 0; i < nodes_.size(); ++i) {
        if (nodes_[i].depth > maxDepth) {
            maxDepth = nodes_[i].depth;
        }
    }

    const int n = nodes_.size();
    const double padX = 52.0;
    const double padY = 44.0;
    const double availW = std::max(100.0, static_cast<double>(width()) - 2.0 * padX);
    const double availH = std::max(100.0, static_cast<double>(height()) - 2.0 * padY);
    const double stepX = (n > 1) ? (availW / (n - 1)) : 0.0;
    const double stepY = (maxDepth > 0) ? std::min(78.0, availH / maxDepth) : 0.0;

    auto nodeCenter = [&](const dsa::TreeNodeVisual& node) -> QPointF {
        const double x = (n == 1) ? (width() / 2.0) : (padX + node.inorderIndex * stepX);
        const double y = padY + node.depth * stepY;
        return QPointF(x, y);
    };

    // 1. Draw parent-child edges
    for (int i = 0; i < n; ++i) {
        const dsa::TreeNodeVisual& child = nodes_[i];
        if (child.parentKey.empty()) {
            continue;
        }
        for (int p = 0; p < n; ++p) {
            if (nodes_[p].key == child.parentKey) {
                QPointF p1 = nodeCenter(nodes_[p]);
                QPointF p2 = nodeCenter(child);
                painter.setPen(QPen(QColor("#475569"), 2.0));
                painter.drawLine(p1, p2);
                break;
            }
        }
    }

    // 2. Draw nodes
    const int radiusX = 36;
    const int radiusY = 20;
    QFont keyFont = font();
    keyFont.setBold(true);
    keyFont.setPointSize(9);

    QFont badgeFont = font();
    badgeFont.setPointSize(7);
    badgeFont.setBold(true);

    for (int i = 0; i < n; ++i) {
        const dsa::TreeNodeVisual& node = nodes_[i];
        const QPointF center = nodeCenter(node);
        const QRectF box(center.x() - radiusX, center.y() - radiusY, radiusX * 2, radiusY * 2);

        const bool isHighlighted = !highlightedKey_.isEmpty() &&
                                   QString::fromStdString(node.key).compare(highlightedKey_, Qt::CaseInsensitive) == 0;

        QColor fillColor("#1E293B");
        QColor borderColor("#6366F1");
        if (node.parentKey.empty()) {
            fillColor = QColor("#1E1B4B");
            borderColor = QColor("#22D3EE");
        }
        if (isHighlighted) {
            fillColor = QColor("#065F46");
            borderColor = QColor("#34D399");
        }

        painter.setBrush(fillColor);
        painter.setPen(QPen(borderColor, isHighlighted ? 2.6 : 1.8));
        painter.drawRoundedRect(box, 10, 10);

        painter.setFont(keyFont);
        painter.setPen(QColor("#F8FAFC"));
        painter.drawText(box, Qt::AlignCenter, QString::fromStdString(node.key));

        if (showBalanceFactor_) {
            const QString badge = QString("h:%1 bf:%2").arg(node.height).arg(node.balanceFactor);
            QColor badgeColor = (std::abs(node.balanceFactor) > 1) ? QColor("#F43F5E") : QColor("#22D3EE");
            painter.setFont(badgeFont);
            painter.setPen(badgeColor);
            QRectF badgeRect(center.x() - 40, center.y() + radiusY + 2, 80, 14);
            painter.drawText(badgeRect, Qt::AlignCenter, badge);
        }
    }
}

} // namespace campus::ui
