
#include "Particle.h"
#include <random>
#include <stdlib.h>
#include <cmath>
#include <cassert>

//class Particle;

float random_float(float min, float max) 
{
    //float num = ((float)std::drand() / RAND_MAX) * (max - min) + min;
    //std::cout << "Num: " << num << std::endl;
    //return num;

    //seed the engine/device
    std::random_device rd;
    //use the twister engine to generate a random sequence of numbers
    static thread_local std::mt19937 generator(rd());

    //the min and max of the random numbers
    std::uniform_real_distribution<float> distribution(min, max);

    //generate a new random sequence with the min and max distribution
    float randomFloat = distribution(generator);

    //std::cout << "Num: " << randomFloat << std::endl;

    return randomFloat;

}

void Particle::Update(Dipole* pole, float delta)
{

    //if we are too far, respawn the particle at a random position
    if (position.distance(Vec3(0,0,0)) > 3.0f || position.distance(pole->position) <= 0.05f)
    {
        //(rand() % 5) generates numbers between 0 and 4. By subtracting 2, it becomes -2 to 2.

        position.x = random_float(-0.5, 0.5f);
        position.y = random_float(-2.5, 2.5f);
        position.z = random_float(-2.25, 2.25f);

        colour = glm::vec4(1.0f, 0.0f, 0.0f, 1.0f);
    
        velocity = Vec3(0,0,0);
        //std::cout << position.distance(pole->position) << std::endl;
        //std::cout << "Respawn" << std::endl;
        //std::cout << position.to_string() << std::endl;
    
    }


    //pass this dipole to the force function
    Vec3 force = CalculateForce(pole);

    // acceleration (F = ma, so a = F / m)
    Vec3 acceleration = force / mass;

    dt = delta;
    // Update velocity and position
    velocity = velocity + acceleration * delta;    // Update velocity
    position = position + velocity * delta;        // Update position

}


void Particle::Render(GLuint shaderProgram)
{
    glUseProgram(shaderProgram);

    // Set uniform for point size
    GLint pointSizeLoc = glGetUniformLocation(shaderProgram, "pointSize");
    glUniform1f(pointSizeLoc, pointSize);

    // Set uniform for color
    GLint colorLoc = glGetUniformLocation(shaderProgram, "vertexColour");


    //slowly return the colour to white if changed to red after respawn
    if (colour.g != 1.0f) 
    {
        colour.g += 1 * dt;
        colour.b += 1 * dt;
    }
    glUniform4f(colorLoc, colour.r, colour.g, colour.b, colour.a);

    //glm::vec3 GLPos = glm::vec3(position.x, position.y, position.z);
    // Bind VAO to new positions
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(position), &position);  // Update VBO with new position

    glBindVertexArray(VAO);
    glDrawArrays(GL_POINTS, 0, 1);
    glBindVertexArray(0);

}


//poles force calculation using a dipole script, assuming we only have a positive charge
Vec3 Particle::CalculateForce(Dipole* dipole)
{
    // Vector from the pole's position to the particle
    Vec3 r = position - dipole->position;

    // we use a softening factor to make sure that particles dont get flung too quick when too close to the pole.
    float softening = 0.001f;
    float distanceSquared = r.dot(r) + softening;
    //float distanceSquared = r.dot(r);

    // Distance and distance cubed (r and r^3)
    float distance = sqrt(distanceSquared);
    float mod_r = distance * distance * distance;

    Vec3 force(0.0f, 0.0f, 0.0f);  // Force output vector

    // force from pos charge
    //float constant_pos = k  * charge * dipole->MagCharge;
    float constant_pos = 1.0f * charge * dipole->MagCharge;
    force = force + (r * (constant_pos / mod_r));
    
    return force;  // Return the resulting force vector
}


/*
//poles force calculation
Vec2 ParticleScript::force(Vec2 r, float k, float q, float q2)
{
    float constant = k * q * q2;
    Vec2 out;

    float mod_r = pow(r.x * r.x + r.y + r.y, 1.5);
    out.x = r.x * constant / mod_r;
    out.y = r.y * constant / mod_r;

    return out;
}
*/
