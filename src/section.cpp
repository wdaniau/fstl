#include <QLineF>
#include <QPolygonF>

#include <algorithm>
#include <cmath>
#include <limits>

#include "addshaderheader.h"
#include "glmesh.h"
#include "picking.h"
#include "section.h"

void Section::initGL(QOpenGLShader* meshVertexShader)
{
    initializeOpenGLFunctions();

    program.addShader(meshVertexShader);
    addHeaderlessShaderFromFile(program, QOpenGLShader::Fragment, ":/gl/section.frag");
    program.link();

    quadVao.create();
    quadBuffer.create();
}

void Section::destroyGL()
{
    quadVao.destroy();
    quadBuffer.destroy();
    program.removeAllShaders();
}

void Section::setBounds(const QVector3D& min, const QVector3D& max)
{
    lower = min;
    upper = max;
    for (int i = 0; i < 3; ++i)
    {
        pos[i] = qBound(lower[i], pos[i], upper[i]);
    }
}

void Section::add(int axis, const QVector3D& viewDir)
{
    enabled[axis] = true;
    pos[axis] = (lower[axis] + upper[axis]) / 2;
    sign[axis] = viewDir[axis] > 0 ? -1 : 1;
    active = axis;
}

void Section::remove(int axis)
{
    enabled[axis] = false;
    if (active == axis)
    {
        active = -1;
        for (int i = 0; i < 3; ++i)
        {
            if (enabled[i])
            {
                active = i;
            }
        }
    }
}

void Section::removeAll()
{
    for (int i = 0; i < 3; ++i)
    {
        remove(i);
    }
}

void Section::flip()
{
    if (active >= 0)
    {
        sign[active] = -sign[active];
    }
}

QVector4D Section::equation(int axis) const
{
    QVector4D e;    // all zero: hides nothing
    if (enabled[axis])
    {
        e[axis] = sign[axis];
        e[3] = -sign[axis] * pos[axis];
    }
    return e;
}

bool Section::hidden(const QVector3D& p) const
{
    // Points lying on a plane, as on the cut faces, are visible
    const float tolerance = 1e-5f * (upper - lower).length();
    for (int i = 0; i < 3; ++i)
    {
        if (enabled[i] && sign[i] * (p[i] - pos[i]) > tolerance)
        {
            return true;
        }
    }
    return false;
}

void Section::setUniforms(QOpenGLShaderProgram& shader) const
{
    const QVector4D planes[3] = {equation(0), equation(1), equation(2)};
    shader.setUniformValueArray("section_planes", planes, 3);
}

void Section::corners(int axis, QVector3D (&c)[4]) const
{
    const QVector3D size = upper - lower;
    const float margin = 0.1f * std::max(size.x(), std::max(size.y(), size.z()));
    const int u = (axis + 1) % 3;
    const int v = (axis + 2) % 3;
    for (int k = 0; k < 4; ++k)
    {
        c[k][axis] = pos[axis];
        c[k][u] = (k == 1 || k == 2) ? upper[u] + margin : lower[u] - margin;
        c[k][v] = (k >= 2) ? upper[v] + margin : lower[v] - margin;
    }
}

int Section::grab(const QMatrix4x4& mvp, const QSizeF& screen, const QPointF& cursor) const
{
    const double edgeRadius = 8;
    const QMatrix4x4 inverted = mvp.inverted();
    const QVector3D origin = unprojectPoint(inverted, screen, cursor, -1);
    const QVector3D dir = unprojectPoint(inverted, screen, cursor, 1) - origin;

    int result = -1;
    double best = std::numeric_limits<double>::max();
    for (int i = 0; i < 3; ++i)
    {
        if (!enabled[i])
        {
            continue;
        }
        QVector3D c[4];
        corners(i, c);
        QPolygonF outline;
        for (const QVector3D& corner : c)
        {
            outline << projectPoint(mvp, screen, corner);
        }

        // Outlines win over areas, then the nearest one
        double score = std::numeric_limits<double>::max();
        for (int k = 0; k < 4; ++k)
        {
            const QPointF a = outline[k];
            const QPointF ab = outline[(k + 1) % 4] - a;
            const double length2 = QPointF::dotProduct(ab, ab);
            const double s = length2 > 0 ? qBound(0.0, QPointF::dotProduct(cursor - a, ab) / length2, 1.0) : 0.0;
            const double d = QLineF(cursor, a + s * ab).length();
            if (d <= edgeRadius)
            {
                score = std::min(score, d - 1000);
            }
        }
        if (score == std::numeric_limits<double>::max() && dir[i] != 0
            && outline.containsPoint(cursor, Qt::OddEvenFill))
        {
            score = (pos[i] - origin[i]) / dir[i];
        }
        if (score < best)
        {
            best = score;
            result = i;
        }
    }
    return result;
}

void Section::drag(int axis, const QMatrix4x4& mvp, const QSizeF& screen,
                   const QPointF& from, const QPointF& to)
{
    QVector3D center = (lower + upper) / 2;
    center[axis] = pos[axis];
    const float step = 0.1f * (upper - lower).length();

    // How many pixels one unit along each axis covers
    QPointF direction;
    double longest = 0;
    for (int i = 0; i < 3; ++i)
    {
        QVector3D end = center;
        end[i] += step;
        const QPointF d = (projectPoint(mvp, screen, end) - projectPoint(mvp, screen, center)) / step;
        longest = std::max(longest, std::hypot(d.x(), d.y()));
        if (i == axis)
        {
            direction = d;
        }
    }
    if (longest <= 0)
    {
        return;
    }

    const QPointF delta = to - from;
    double move;
    if (std::hypot(direction.x(), direction.y()) < 0.2 * longest)
    {
        // Looking along the axis, the cursor cannot follow: up means more
        move = -delta.y() / longest;
    }
    else
    {
        move = QPointF::dotProduct(delta, direction) / QPointF::dotProduct(direction, direction);
    }
    pos[axis] = qBound(lower[axis], float(pos[axis] + move), upper[axis]);
}

void Section::drawMesh(GLMesh& mesh)
{
    // -1: this program does not use the barycentric coordinates
    mesh.draw(program.attributeLocation("vertex_position"), -1);
}

void Section::drawQuad(int axis, GLenum mode)
{
    QVector3D c[4];
    corners(axis, c);

    QOpenGLVertexArrayObject::Binder bind(&quadVao);
    quadBuffer.bind();
    quadBuffer.allocate(c, sizeof(c));
    const int vp = program.attributeLocation("vertex_position");
    glEnableVertexAttribArray(vp);
    glVertexAttribPointer(vp, 3, GL_FLOAT, GL_FALSE, sizeof(QVector3D), nullptr);
    glDrawArrays(mode, 0, 4);
    quadBuffer.release();
}

void Section::draw(GLMesh& mesh, const QMatrix4x4& transform, const QMatrix4x4& view)
{
    if (active < 0)
    {
        return;
    }

    program.bind();
    program.setUniformValue("transform_matrix", transform);
    program.setUniformValue("view_matrix", view);
    program.setUniformValue("hidden_only", false);

    // Cut faces. A point of a plane is inside the model if the view ray through
    // it crosses the surface an odd number of times on the visible side of the
    // plane, which the stencil buffer counts. Needs a watertight model.
    glEnable(GL_STENCIL_TEST);
    glStencilMask(0xff);
    for (int i = 0; i < 3; ++i)
    {
        if (!enabled[i])
        {
            continue;
        }
        QVector4D planes[3];

        glClear(GL_STENCIL_BUFFER_BIT);
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        glDepthMask(GL_FALSE);
        glDisable(GL_DEPTH_TEST);
        glStencilFunc(GL_ALWAYS, 0, 0xff);
        glStencilOp(GL_KEEP, GL_KEEP, GL_INVERT);
        planes[i] = equation(i);
        program.setUniformValueArray("section_planes", planes, 3);
        drawMesh(mesh);

        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDepthMask(GL_TRUE);
        glEnable(GL_DEPTH_TEST);
        glStencilFunc(GL_NOTEQUAL, 0, 0xff);
        glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
        // The cut face itself is only clipped by the other planes
        for (int k = 0; k < 3; ++k)
        {
            planes[k] = k == i ? QVector4D() : equation(k);
        }
        program.setUniformValueArray("section_planes", planes, 3);
        // A shade per axis, so that adjoining faces can be told apart
        const float shade = 1.0f - 0.15f * i;
        program.setUniformValue("color", QVector4D(0.93f * shade, 0.55f * shade, 0.22f * shade, 1));
        drawQuad(i, GL_TRIANGLE_FAN);
    }
    glDisable(GL_STENCIL_TEST);

    glEnable(GL_BLEND);
    // Keep the framebuffer alpha, or the window would turn translucent
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
    glDepthMask(GL_FALSE);

    if (ghost)
    {
        setUniforms(program);
        program.setUniformValue("hidden_only", true);
        program.setUniformValue("color", QVector4D(1, 1, 1, 0.1f));
        drawMesh(mesh);
        program.setUniformValue("hidden_only", false);
    }

    // The planes themselves are never clipped
    const QVector4D none[3];
    program.setUniformValueArray("section_planes", none, 3);
    for (int i = 0; i < 3; ++i)
    {
        if (!enabled[i])
        {
            continue;
        }
        QVector4D color(i == 0, i == 1, i == 2, i == active ? 0.14f : 0.07f);
        color += QVector4D(0.3f, 0.3f, 0.3f, 0) * (QVector4D(1, 1, 1, 0) - color);
        program.setUniformValue("color", color);
        drawQuad(i, GL_TRIANGLE_FAN);

        // The outline stays visible through the model, to be grabbed
        color.setW(i == active ? 1.0f : 0.5f);
        program.setUniformValue("color", color);
        glDisable(GL_DEPTH_TEST);
        drawQuad(i, GL_LINE_LOOP);
        glEnable(GL_DEPTH_TEST);
    }

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    program.release();
}
