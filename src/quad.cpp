#include "quad.h"

Quad::Quad(QObject *parent) :
    QObject(parent)
{
    createVbo();
}

Quad::~Quad()
{
    destroyVbo();
}

void Quad::paint()
{
    glBindVertexArray(vao);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vboIdxBuf);
    glDrawElements(GL_TRIANGLES, 3 * 2, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);


    if(glGetError() != GL_NO_ERROR) {
        qDebug() << tr("quad render error");
    }
}

void Quad::createVbo()
{
    float c = 1.f;

    GLfloat vertices[3 * 4] =
    {
       -c,  c, 0.0f,
       -c, -c, 0.0f,
        c,  c, 0.0f,
        c, -c, 0.0f
    };
    GLfloat textureCoords[3 * 4] =
    {
        0.0f,  0.0f,  0.0f,
        0.0f,  1.0f,  0.0f,
        1.0f,  0.0f,  0.0f,
        1.0f,  1.0f,  0.0f
    };
    GLuint indices[3 * 2] =
    {
        0, 3, 2, 0, 1, 3
    };

    glGenBuffers(1, &vboVertBuf);
    glBindBuffer(GL_ARRAY_BUFFER, vboVertBuf);
    glBufferData(GL_ARRAY_BUFFER, 3 * 4 * sizeof(GLfloat), vertices, GL_STATIC_DRAW);

    glGenBuffers(1, &vboTexBuf);
    glBindBuffer(GL_ARRAY_BUFFER, vboTexBuf);
    glBufferData(GL_ARRAY_BUFFER, 3 * 4 * sizeof(GLfloat), textureCoords, GL_STATIC_DRAW);

    glGenBuffers(1, &vboIdxBuf);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vboIdxBuf);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, 3 * 2 * sizeof(GLuint), indices, GL_STATIC_DRAW);

    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, vboVertBuf);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);

    glBindBuffer(GL_ARRAY_BUFFER, vboTexBuf);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0 , 0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);


    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

    if(glGetError() != GL_NO_ERROR) {
        qDebug() << tr("cube vbo error");
    }
}

void Quad::destroyVbo()
{
    glDeleteBuffers(1, &vboVertBuf);
    glDeleteBuffers(1, &vboTexBuf);
    glDeleteBuffers(1, &vboIdxBuf);
    glDeleteBuffers(1, &vao);
}
