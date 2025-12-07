#version 330 core
layout(location = 0) in vec2 inPos;
uniform vec2 uPos;  
uniform bool useOffset;  
void main()
{
    if (useOffset) {
        gl_Position = vec4(inPos + uPos, 0.0, 1.0);
    } else {
        gl_Position = vec4(inPos, 0.0, 1.0);
    }
}