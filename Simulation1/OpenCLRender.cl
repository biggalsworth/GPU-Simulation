void renderVBO(Particle* parts, float partAmount, GLuint shaderProgram)
{
    GLuint vao;
    GLuint vbo;

    // create the CUDA VAO & VBO
    glGenVertexArrays(1, &vao);
    glBindBuffer(GL_ARRAY_BUFFER, vao);
    glBindVertexArray(vao);

    //assign all the particles to the vbo first thing
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(Particle) * partSize, nullptr, GL_DYNAMIC_DRAW);

    // Set vertex attribute pointers
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vec6), (void*)offsetof(Vec6, position));
    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);



    glUseProgram(shaderProgram);

    // Set uniform for point size
    GLint pointSizeLoc = glGetUniformLocation(shaderProgram, "pointSize");
    glUniform1f(pointSizeLoc, 5.0f);


    // Set uniform for color
    GLint colorLoc = glGetUniformLocation(shaderProgram, "vertexColour");
    glUniform4f(colorLoc, 1, 1, 1, 1);

    glBindVertexArray(vao);

    // Draw all particles in one call
    glDrawArrays(GL_POINTS, 0, partAmount);

    // Clean up
    glBindVertexArray(0);
    glDisableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

