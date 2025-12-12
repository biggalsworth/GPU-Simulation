#include "Dipole.h"
#include "../Tracy.hpp"
class Dipole;

void Dipole::Update()
{

}

void Dipole::Render(GLuint shaderProgram)
{
    // Set uniform for point size
    GLint pointSizeLoc = glGetUniformLocation(shaderProgram, "pointSize");
    glUniform1f(pointSizeLoc, pointSize);

    // Set uniform for color
    GLint colorLoc = glGetUniformLocation(shaderProgram, "vertexColour");
    glUniform4f(colorLoc, colour.r, colour.g, colour.b, colour.a);

    // Bind VAO and draw
    glBindVertexArray(VAO);
    glDrawArrays(GL_POINTS, 0, 1);
    glBindVertexArray(0);

}