#version 330 core
out vec4 color;
uniform vec4 vertexColour = vec4(1.0, 0.0, 0.0, 1.0);

void main() 
{

    // gl_PointCoord gives coordinates in [0, 1] within the point
    vec2 center = vec2(0.5, 0.5); // get the centre
    float distanceFromCenter = length(gl_PointCoord - center);

    // dont draw if the fragment is outside the distance radius;
    if (distanceFromCenter > 0.5) {
        discard;
    }

    color = vertexColour;
}