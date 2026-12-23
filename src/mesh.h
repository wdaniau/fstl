#ifndef MESH_H
#define MESH_H

#include <QString>
#include <QVector3D>
#include <QtOpenGL/QtOpenGL>

#include <vector>

class Mesh
{
public:
    Mesh(std::vector<GLfloat>&& vertices, std::vector<GLuint>&& indices);

    float min(size_t start) const;
    float max(size_t start) const;

    float xmin() const { return min(0); }
    float ymin() const { return min(1); }
    float zmin() const { return min(2); }
    float xmax() const { return max(0); }
    float ymax() const { return max(1); }
    float zmax() const { return max(2); }

    int triCount() const;
    // Corners of triangle number i
    void triangle(int i, QVector3D (&v)[3]) const
    {
        for (int k = 0; k < 3; ++k)
        {
            const GLfloat* p = &vertices[indices[i * 3 + k] * 3];
            v[k] = QVector3D(p[0], p[1], p[2]);
        }
    }
    bool empty() const;

private:
    std::vector<GLfloat> vertices;
    std::vector<GLuint> indices;

    friend class GLMesh;
};

#endif // MESH_H
