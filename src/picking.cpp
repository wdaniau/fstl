#include <QLineF>

#include <algorithm>
#include <cmath>
#include <limits>
#include <tuple>
#include <vector>

#include "mesh.h"
#include "picking.h"
#include "section.h"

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

// Is p, at parameter t of the ray, inside the model? All hits of the ray with
// the surface are given: an odd number of them lie beyond an inner point.
bool inside(std::vector<float> hits, float t)
{
    std::sort(hits.begin(), hits.end());
    int count = 0;
    float previous = -std::numeric_limits<float>::max();
    for (float hit : hits)
    {
        // A ray through an edge hits both neighbouring triangles
        if (hit > t && hit - previous > 1e-6f)
        {
            ++count;
        }
        previous = hit;
    }
    return count % 2 == 1;
}

struct CutPoint
{
    QVector3D pos, normal;
};

/*
 *  Corners of the cut outlines within radius of the cursor. A plane also crosses
 *  edges inside flat faces, those are not corners: the faces on both sides
 *  of a corner have different normals.
 */
std::vector<QVector3D> cutCorners(const Mesh& mesh, const Section& section, const QMatrix4x4& mvp,
                                  const QSizeF& screen, const QPointF& pos, float radius)
{
    std::vector<CutPoint> points;
    for (int axis = 0; axis < 3; ++axis)
    {
        if (!section.has(axis))
        {
            continue;
        }
        const float level = section.position(axis);
        for (int i = 0; i < mesh.triCount(); ++i)
        {
            QVector3D v[3];
            mesh.triangle(i, v);
            for (int k = 0; k < 3; ++k)
            {
                QVector3D a = v[k];
                QVector3D b = v[(k + 1) % 3];
                // Same end first for both triangles, to get identical results
                if (b[axis] < a[axis])
                {
                    std::swap(a, b);
                }
                if (a[axis] > level || b[axis] < level || a[axis] == b[axis])
                {
                    continue;
                }
                QVector3D p = a + (level - a[axis]) / (b[axis] - a[axis]) * (b - a);
                p[axis] = level;
                if (!section.hidden(p) && QLineF(projectPoint(mvp, screen, p), pos).length() <= radius)
                {
                    points.push_back({p, QVector3D::normal(v[0], v[1], v[2])});
                }
            }
        }
    }

    // Sorted, so that all entries of one point are next to each other: there can
    // be many points on a detailed model seen from far away
    std::sort(points.begin(), points.end(), [](const CutPoint& a, const CutPoint& b) {
        return std::make_tuple(a.pos.x(), a.pos.y(), a.pos.z())
             < std::make_tuple(b.pos.x(), b.pos.y(), b.pos.z());
    });
    std::vector<QVector3D> result;
    size_t first = 0;
    for (size_t i = 1; i < points.size(); ++i)
    {
        if (points[i].pos != points[first].pos)
        {
            first = i;
        }
        else if (QVector3D::dotProduct(points[i].normal, points[first].normal) < 0.9999f)
        {
            result.push_back(points[i].pos);
        }
    }
    return result;
}
} // namespace

bool pickPoint(const Mesh& mesh, const QMatrix4x4& mvp, const QSizeF& screen,
               const QPointF& pos, float snapRadius, QVector3D& result,
               const Section* section)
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
    bool onSurface = false;
    QVector3D corners[3];
    std::vector<float> hits;
    for (int i = 0; i < mesh.triCount(); ++i)
    {
        QVector3D v[3];
        mesh.triangle(i, v);
        float t;
        if (!intersect(origin, dir, v, t))
        {
            continue;
        }
        hits.push_back(t);
        // t in [0, 1] is the part between the near and far clipping planes
        if (t >= 0 && t <= 1 && t < best && !(section && section->hidden(origin + t * dir)))
        {
            best = t;
            onSurface = true;
            std::copy(v, v + 3, corners);
        }
    }

    // A cut face may be in front of the surface
    for (int axis = 0; section && axis < 3; ++axis)
    {
        if (!section->has(axis) || dir[axis] == 0)
        {
            continue;
        }
        const float t = (section->position(axis) - origin[axis]) / dir[axis];
        if (t >= 0 && t <= 1 && t < best && !section->hidden(origin + t * dir) && inside(hits, t))
        {
            best = t;
            onSurface = false;
        }
    }
    if (best > 1)
    {
        return false;
    }

    result = origin + best * dir;
    double closest = snapRadius;
    const auto snap = [&](const QVector3D& corner) {
        const double d = QLineF(projectPoint(mvp, screen, corner), pos).length();
        if (d <= closest)
        {
            closest = d;
            result = corner;
        }
    };
    if (section)
    {
        // Not the ones far behind what was clicked on
        const float depth = mvp.map(origin + best * dir).z() + 0.05f;
        for (const QVector3D& corner : cutCorners(mesh, *section, mvp, screen, pos, snapRadius))
        {
            if (mvp.map(corner).z() <= depth)
            {
                snap(corner);
            }
        }
    }
    if (onSurface)
    {
        for (const QVector3D& corner : corners)
        {
            if (!(section && section->hidden(corner)))
            {
                snap(corner);
            }
        }
    }
    return true;
}
