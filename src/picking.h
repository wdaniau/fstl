#ifndef PICKING_H
#define PICKING_H

#include <QMatrix4x4>
#include <QPointF>
#include <QSizeF>
#include <QVector3D>

class Mesh;
class Section;

/*
 *  Finds the model point under the cursor.
 *
 *  mvp maps model coordinates to normalized device coordinates, screen is the
 *  widget size and pos the cursor position in widget coordinates.
 *  If the cursor is within snapRadius pixels of a corner of the triangle that
 *  was hit, the corner is returned instead of the hit point.
 *
 *  With a section, only the visible part can be hit, including the cut faces,
 *  and the corners of the cut outlines can be snapped to as well.
 *
 *  Returns false if the cursor is not over the model.
 */
bool pickPoint(const Mesh& mesh, const QMatrix4x4& mvp, const QSizeF& screen,
               const QPointF& pos, float snapRadius, QVector3D& result,
               const Section* section = nullptr);

/* Model coordinates to widget coordinates */
QPointF projectPoint(const QMatrix4x4& mvp, const QSizeF& screen, const QVector3D& p);

/* Widget coordinates to model coordinates, depth in [-1 (near), 1 (far)] */
QVector3D unprojectPoint(const QMatrix4x4& inverted, const QSizeF& screen,
                         const QPointF& pos, float depth);

#endif // PICKING_H
