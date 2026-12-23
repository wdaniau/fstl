#include <QLineF>

#include <cmath>
#include <limits>

#include "mesh.h"
#include "picking.h"

QPointF projectPoint(const QMatrix4x4& mvp, const QSizeF& screen, const QVector3D& p)
{
    const QVector3D ndc = mvp.map(p);
    return QPointF((ndc.x() + 1) * screen.width() / 2,
                   (1 - ndc.y()) * screen.height() / 2);
}

QVector3D unprojectPoint(const QMatrix4x4& inverted, const QSizeF& screen,
                         const QPointF& pos, float depth)
{
    return inverted.map(QVector3D(2 * pos.x() / screen.width() - 1,
                                  1 - 2 * pos.y() / screen.height(), depth));
}

namespace
{
// Moller-Trumbore. The result t is relative to the length of dir.
bool intersect(const QVector3D& origin, const QVector3D& dir,
               const QVector3D (&v)[3], float& t)
{
    const QVector3D e1 = v[1] - v[0];
    const QVector3D e2 = v[2] - v[0];
    const QVector3D p = QVector3D::crossProduct(dir, e2);
    const float det = QVector3D::dotProduct(e1, p);
    if (det == 0)
    {
        return false;
    }
    const QVector3D s = origin - v[0];
    const float a = QVector3D::dotProduct(s, p) / det;
    const QVector3D q = QVector3D::crossProduct(s, e1);
    const float b = QVector3D::dotProduct(dir, q) / det;
    // A little slack so that rays do not slip between neighbouring triangles
    const float eps = 1e-5f;
    if (a < -eps || b < -eps || a + b > 1 + eps)
    {
        return false;
    }
    t = QVector3D::dotProduct(e2, q) / det;
    return std::isfinite(t);
}
} // namespace

bool pickPoint(const Mesh& mesh, const QMatrix4x4& mvp, const QSizeF& screen,
               const QPointF& pos, float snapRadius, QVector3D& result)
{
    bool invertible = false;
    const QMatrix4x4 inverted = mvp.inverted(&invertible);
    if (!invertible)
    {
        return false;
    }
    const QVector3D origin = unprojectPoint(inverted, screen, pos, -1);
    const QVector3D dir = unprojectPoint(inverted, screen, pos, 1) - origin;

    float best = std::numeric_limits<float>::max();
    QVector3D corners[3];
    for (int i = 0; i < mesh.triCount(); ++i)
    {
        QVector3D v[3];
        mesh.triangle(i, v);
        float t;
        // t in [0, 1] is the part between the near and far clipping planes
        if (intersect(origin, dir, v, t) && t >= 0 && t <= 1 && t < best)
        {
            best = t;
            std::copy(v, v + 3, corners);
        }
    }
    if (best > 1)
    {
        return false;
    }

    result = origin + best * dir;
    double closest = snapRadius;
    for (const QVector3D& corner : corners)
    {
        const double d = QLineF(projectPoint(mvp, screen, corner), pos).length();
        if (d <= closest)
        {
            closest = d;
            result = corner;
        }
    }
    return true;
}
