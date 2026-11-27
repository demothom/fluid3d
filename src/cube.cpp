#include "cube.h"

Cube::Cube(QObject *parent) :
    QObject(parent)
{
    createVbo();
}


Cube::~Cube()
{
    destroyVbo();
}



void Cube::paint()
{
//    glBindBuffer(GL_ARRAY_BUFFER, vboVertBuf);
//    glVertexPointer(3, GL_FLOAT, 0, 0);

//    glBindBuffer(GL_TEXTURE_BUFFER, vboTexBuf);
//    glTexCoordPointer(3, GL_FLOAT, 0, 0);

//    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vboIdxBuf);

//    glDrawElements(GL_TRIANGLES, 3 * 2 * 6, GL_UNSIGNED_INT, 0);
    glBindVertexArray(vao);
//    glDrawArrays(GL_TRIANGLES, 0, 3 * 2 * 6);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vboIdxBuf);
    glDrawElements(GL_TRIANGLES, 3 * 2 * 6, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);


    if(glGetError() != GL_NO_ERROR) {
        qDebug() << tr("cube render error");
    }
}

void Cube::createVbo()
{
    float c = 1.f;

    GLfloat vertices[3 * 2 * 8] =
    {
       -c, -c, -c,
       -c, -c,  c,
       -c,  c, -c,
       -c,  c,  c,
        c, -c, -c,
        c, -c,  c,
        c,  c, -c,
        c,  c,  c,
    };
    GLfloat textureCoords[3 * 2 * 8] =
    {
        0.0f,  0.0f,  0.0f,
        0.0f,  0.0f,  1.0f,
        0.0f,  1.0f,  0.0f,
        0.0f,  1.0f,  1.0f,
        1.0f,  0.0f,  0.0f,
        1.0f,  0.0f,  1.0f,
        1.0f,  1.0f,  0.0f,
        1.0f,  1.0f,  1.0f,
    };
    GLuint indices[3 * 2 * 6] =
    {
        6, 2, 3, 6, 3, 7, //top
        5, 1, 0, 5, 0, 4, //bottom
        6, 7, 5, 6, 5, 4, //right
        3, 2, 0, 3, 0, 1, //left
        7, 3, 1, 7, 1, 5, //front
        2, 6, 4, 2, 4, 0  //back
    };

    glGenBuffers(1, &vboVertBuf);
    glBindBuffer(GL_ARRAY_BUFFER, vboVertBuf);
    glBufferData(GL_ARRAY_BUFFER, 3 * 8 * sizeof(GLfloat), vertices, GL_STATIC_DRAW);

    glGenBuffers(1, &vboTexBuf);
    glBindBuffer(GL_ARRAY_BUFFER, vboTexBuf);
    glBufferData(GL_ARRAY_BUFFER, 3 * 8 * sizeof(GLfloat), textureCoords, GL_STATIC_DRAW);

    glGenBuffers(1, &vboIdxBuf);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vboIdxBuf);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, 3 * 2 * 6 * sizeof(GLuint), indices, GL_STATIC_DRAW);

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

void Cube::destroyVbo()
{
    glDeleteBuffers(1, &vboVertBuf);
    glDeleteBuffers(1, &vboTexBuf);
    glDeleteBuffers(1, &vboIdxBuf);
    glDeleteBuffers(1, &vao);
}

