#version 330 core
out vec4 FragColor;

in vec3 TexCoords;

uniform samplerCube skybox;
uniform vec4 colorA = vec4(0.0, 0.3, 0.8, 1.0);
uniform vec4 colorB = vec4(0.0, 0.3, 0.8, 1.0);

void main()
{    
    //FragColor = texture(skybox, TexCoords);
    FragColor = mix(colorA, colorB, TexCoords.y);
}