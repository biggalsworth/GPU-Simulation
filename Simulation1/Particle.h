#pragma once

#ifndef PARTICLE_H
#define PARTICLE_H

#include "common.h"
#include "Dipole.h"
//#include "kernel.cu"

float random_float(float min, float max);

class Dipole;

class Particle
{
public:

	float charge = 1.0f;
	float dt = 0.001f;
	float mass = 1.0f;

	Vec3 position;
	Vec3 velocity; 
	float pointSize = 5.0f;
	glm::vec4 colour = glm::vec4(1.0f);

	GLuint VAO, VBO;

	Particle(Vec3 pos = Vec3(0,0,0), float c = 1.0f, float m = 0.1f) :
		position(pos), charge(c), mass(m)
	{

		// Generate and bind VAO and VBO
		glGenVertexArrays(1, &VAO);
		glGenBuffers(1, &VBO);

		// Bind VAO
		glBindVertexArray(VAO);
		glm::vec3 GLPos = glm::vec3(position.x, position.y, position.z);
		// Bind and set VBO
		glBindBuffer(GL_ARRAY_BUFFER, VBO);
		glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 3, &GLPos, GL_DYNAMIC_DRAW); //size of float * 3, this is how big our vec3 structs are
		//glBufferData(GL_ARRAY_BUFFER, sizeof(position), &position, GL_STATIC_DRAW);

		// Set vertex attribute pointers
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
		glEnableVertexAttribArray(0);

		// Unbind VAO and VBO to avoid accidental modification
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		glBindVertexArray(0);


		velocity = Vec3(0,0,0);
		
	}

	void Update(Dipole* pole, float dt);
	void Render(GLuint shaderProgram);
	Vec3 CalculateForce(Dipole* dipole);

	//glm::vec3 CalculateForce(DipoleScript dipole);
};

/*
__device__ class Particle
{
public:

	float charge = 1.0f;
	float k = 1.0f;
	float dt = 0.001f;
	float mass = 1.0f;

	Vec3 position;
	Vec3 velocity; 
	float pointSize = 10.0f;
	glm::vec4 colour = glm::vec4(1.0f);

	GLuint VAO, VBO;

	Particle(Vec3 pos = Vec3(0,0,0), float c = 1.0f, float m = 0.1f) :
		position(pos), charge(c), mass(m)
	{

		// Generate and bind VAO and VBO
		glGenVertexArrays(1, &VAO);
		glGenBuffers(1, &VBO);

		// Bind VAO
		glBindVertexArray(VAO);
		glm::vec3 GLPos = glm::vec3(position.x, position.y, position.z);
		// Bind and set VBO
		glBindBuffer(GL_ARRAY_BUFFER, VBO);
		glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 3, &GLPos, GL_DYNAMIC_DRAW); //size of float * 3, this is how big our vec3 structs are
		//glBufferData(GL_ARRAY_BUFFER, sizeof(position), &position, GL_STATIC_DRAW);

		// Set vertex attribute pointers
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
		glEnableVertexAttribArray(0);

		// Unbind VAO and VBO to avoid accidental modification
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		glBindVertexArray(0);


		velocity = Vec3(0,0,0);
		
	}

	__device__ void Update(Dipole* pole, float dt);
	__device__ void Render(GLuint shaderProgram);

	__device__ Vec3 CalculateForce(Dipole* dipole);

	//glm::vec3 CalculateForce(DipoleScript dipole);
};
*/
#endif