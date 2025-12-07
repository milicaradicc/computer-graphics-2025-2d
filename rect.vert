#version 330 core

layout(location = 0) in vec2 inPos;
layout(location = 1) in vec2 inTex;

out vec2 chTex;

uniform float uX; 
uniform float uY; 
uniform float uS; 

void main()
{
    vec2 scaledPos = inPos * uS;
    vec2 finalPos = scaledPos + vec2(uX, uY);
    
    gl_Position = vec4(finalPos, 0.0, 1.0);
    chTex = inTex;
}
