#ifndef SECTION_H
#define SECTION_H

#include <QMatrix4x4>
#include <QOpenGLBuffer>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QOpenGLVertexArrayObject>
#include <QPointF>
#include <QSizeF>
#include <QVector3D>
#include <QVector4D>

class GLMesh;

/*
 *  Section view: up to one cutting plane per axis, in model coordinates.
 *  Everything on the hidden side of any plane is cut away.
 */
class Section : protected QOpenGLFunctions
{
public:
    // Needs a current OpenGL context
    void initGL(QOpenGLShader* meshVertexShader);
    void destroyGL();

    void setBounds(const QVector3D& min, const QVector3D& max);

    bool has(int axis) const { return enabled[axis]; }
    // A new plane goes through the middle of the model and hides the side
    // facing the viewer, viewDir being the viewing direction
    void add(int axis, const QVector3D& viewDir);
    void remove(int axis);
    void removeAll();
    void flip();    // the active plane

    // The last added or dragged plane, -1 if there is none
    int activeAxis() const { return active; }
    void setActive(int axis) { active = axis; }
    float position(int axis) const { return pos[axis]; }
    // True if the side with the larger coordinates is hidden
    bool hidesPositive(int axis) const { return sign[axis] > 0; }

    void setGhost(bool b) { ghost = b; }

    // Plane as (normal, d), points with dot(normal, p) + d > 0 are hidden
    QVector4D equation(int axis) const;
    bool hidden(const QVector3D& p) const;
    void setUniforms(QOpenGLShaderProgram& shader) const;

    // Axis of the plane under the cursor, -1 if there is none
    int grab(const QMatrix4x4& mvp, const QSizeF& screen, const QPointF& cursor) const;
    // Moves a plane along its axis following the cursor
    void drag(int axis, const QMatrix4x4& mvp, const QSizeF& screen,
              const QPointF& from, const QPointF& to);

    // Draws cut faces, ghost and planes on top of the already drawn mesh
    void draw(GLMesh& mesh, const QMatrix4x4& transform, const QMatrix4x4& view);

private:
    void corners(int axis, QVector3D (&c)[4]) const;
    void drawMesh(GLMesh& mesh);
    void drawQuad(int axis, GLenum mode);

    bool enabled[3] = {false, false, false};
    float pos[3] = {0, 0, 0};
    float sign[3] = {1, 1, 1};
    int active = -1;
    bool ghost = false;
    QVector3D lower, upper;

    QOpenGLShaderProgram program;
    QOpenGLVertexArrayObject quadVao;
    QOpenGLBuffer quadBuffer;
};

#endif // SECTION_H
