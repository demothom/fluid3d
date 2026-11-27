#version 400

layout(location  = 0) in vec3 vertexPosition;
layout(location  = 1) in vec3 textureCoord;

//uniform vec3 eye;
//uniform mat4 modelViewMatrix;
//uniform mat4 modelViewMatrixInv;
//uniform mat4 MVP;

out vec3 texCoord;
//out vec3 rayDir;

void main(void)
{
//    rayDir = vertexPosition - eye;
    texCoord = textureCoord;
//    gl_Position = MVP * vec4(vertexPosition, 1.0);
    gl_Position = vec4(vertexPosition, 1.0);
}
