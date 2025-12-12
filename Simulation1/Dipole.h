#pragma once
#include "common.h"
#include "Particle.h"
#include <CL/cl.h>

// openCL-compatible struct for Dipole
struct OpenCLDipole {
	float MagCharge;
	float k;
	float dt;
	float positionX, positionY, positionZ; // Position stored as 3 floats
	float pointSize;
	float colorR, colorG, colorB, colorA; // Color stored as 4 floats
};

class Dipole
{
public:

	float MagCharge = 1.0f;
	float k = 1.0f;
	float dt = 0.001f;
	glm::vec3 dipoleVec = glm::vec3(0);

	Vec3 position;
	float pointSize = 20.0f;
	glm::vec4 colour = glm::vec4(1.0f);

	GLuint VAO, VBO;

	Dipole(Vec3 pos = Vec3(0,0,0), float c = 1.0f)
		: position(pos), MagCharge(c)
	{
		// Generate and bind VAO and VBO
		glGenVertexArrays(1, &VAO);
		glGenBuffers(1, &VBO);

		// Bind VAO
		glBindVertexArray(VAO);

		glm::vec3 GLPos = glm::vec3(position.x, position.y, position.z);
		// Bind and set VBO
		glBindBuffer(GL_ARRAY_BUFFER, VBO);
		glBufferData(GL_ARRAY_BUFFER, sizeof(float)*3, &position, GL_STATIC_DRAW); //size of float * 3, this is how big our vec3 structs are

		// Set vertex attribute pointers
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
		glEnableVertexAttribArray(0);

		// Unbind VAO and VBO to avoid accidental modification
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		glBindVertexArray(0);

	}

	void Update();
	void Render(GLuint shaderProgram);

	OpenCLDipole toOpenCLDipole() const {
		OpenCLDipole clDipole;
		clDipole.MagCharge = MagCharge;
		clDipole.k = k;
		clDipole.dt = dt;
		clDipole.positionX = position.x;
		clDipole.positionY = position.y;
		clDipole.positionZ = position.z;
		clDipole.pointSize = pointSize;
		clDipole.colorR = colour.r;
		clDipole.colorG = colour.g;
		clDipole.colorB = colour.b;
		clDipole.colorA = colour.a;
		return clDipole;
	}

};


