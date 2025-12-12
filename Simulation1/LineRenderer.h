#pragma once
#include "common.h"

class LineRenderer
{
public:
	Vec3 StartPos = Vec3(0, 0, 0);
	Vec3 EndPos = Vec3(0, 0, 0);

	//Shader* shader = new Shader("LineVert.glsl", "LineFrag.glsl");

	// Make line
	float line[];


	LineRenderer() 
	{
		//// Make line
		//float line[] = {
		//	StartPos.x, StartPos.y, StartPos.z,
		//	EndPos.x, EndPos.y, EndPos.z
		//};
		//
		//unsigned int buffer; // The ID, kind of a pointer for VRAM
		//glGenBuffers(1, &buffer); // Allocate memory for the triangle
		//glBindBuffer(GL_ARRAY_BUFFER, buffer); // Set the buffer as the active array
		//glBufferData(GL_ARRAY_BUFFER, 2 * sizeof(float), line, GL_STATIC_DRAW); // Fill the buffer with data
		//glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), 0); // Specify how the buffer is converted to vertices
		//glEnableVertexAttribArray(0); // Enable the vertex array
		//
		//UpdateCamera(*shader);

	}

	~LineRenderer() 
	{
		//delete shader;
	}


	void Render()
	{
		//glUseProgram(shader->programId);
		// Draw the line
		//glDrawArrays(GL_LINES, 0, 2);
	}


};

