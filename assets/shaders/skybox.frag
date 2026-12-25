#version 330 core
out vec4 FragColor;

in vec3 TexCoords;

uniform samplerCube skybox;
uniform vec4 colorA = vec4(0.0, 0.3, 0.8, 1.0);
uniform vec4 colorB = vec4(0.0, 0.3, 0.8, 1.0);

void main()
{    
    //FragColor = texture(skybox, TexCoords);
    float t = clamp(normalize(TexCoords).y * 0.5 + 0.5, 0.0, 1.0);
    //t = smoothstep(0.25, 0.75, t);
    FragColor = mix(colorA, colorB, t);
}