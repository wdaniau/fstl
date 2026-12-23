#include <QPainter>

#include "measure.h"
#include "picking.h"

void Measure::draw(QPainter& painter, const QMatrix4x4& mvp, const QSizeF& screen) const
{
    const QColor color(255, 220, 0);
    const QColor shade(0, 0, 0, 180);

    painter.save();
    QFont font = painter.font();
    font.setBold(true);
    painter.setFont(font);

    for (int i = 0; i < points.size(); i += 2)
    {
        const QPointF a = projectPoint(mvp, screen, points[i]);
        const bool complete = i + 1 < points.size();
        const QPointF b = complete ? projectPoint(mvp, screen, points[i + 1]) : a;

        // Dark border first so that it can be seen on any model color
        for (const auto& pen : {QPen(shade, 4), QPen(color, 2)})
        {
            painter.setPen(pen);
            painter.setBrush(pen.color());
            painter.drawLine(a, b);
            painter.drawEllipse(a, 3, 3);
            painter.drawEllipse(b, 3, 3);
        }

        if (complete)
        {
            // Same number format as the rulers
            const QString text = QString::number(points[i].distanceToPoint(points[i + 1]), 'f', 2);
            QRectF box = painter.fontMetrics().boundingRect(text);
            box.adjust(-4, -2, 4, 2);
            box.moveCenter((a + b) / 2);
            painter.setPen(Qt::NoPen);
            painter.setBrush(shade);
            painter.drawRoundedRect(box, 3, 3);
            painter.setPen(color);
            painter.drawText(box, Qt::AlignCenter, text);
        }
    }
    painter.restore();
}
