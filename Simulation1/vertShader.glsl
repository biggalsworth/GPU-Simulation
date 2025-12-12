#version 330 core

layout(location = 0) in vec3 position;

// Uniforms for transformation matrices
uniform mat4 model;        // store model for transformations
uniform mat4 view;         // store a view for camera transformations
uniform mat4 projection;    // store the projection matrix for perspective 
uniform float pointSize;    // Point size

void main()
{
    // Apply the model, view, and projection transformations
    gl_Position = projection * view * model * vec4(position, 1.0);

    // Set the size of the point
    gl_PointSize = pointSize;
}