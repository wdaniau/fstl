#ifndef MEASURE_H
#define MEASURE_H

#include <QMatrix4x4>
#include <QSizeF>
#include <QVector>
#include <QVector3D>

class QPainter;

/* Point to point measurements, in model coordinates */
class Measure
{
public:
    // Points are taken in pairs, a pair is one measurement
    void addPoint(const QVector3D& p) { points.append(p); }
    void clear() { points.clear(); }

    void draw(QPainter& painter, const QMatrix4x4& mvp, const QSizeF& screen) const;

private:
    QVector<QVector3D> points;
};

#endif // MEASURE_H
