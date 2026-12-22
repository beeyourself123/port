#version 330 core

out vec4 FragColor;
in vec3 worldPos;
uniform vec4 color;

uniform bool inFront;
uniform vec3 portalNormal;
uniform vec3 portalPosition;



void main()
{             

    float portalPlane = portalNormal.x * (worldPos.x - portalPosition.x) +
    portalNormal.y * (worldPos.y - portalPosition.y) +
    portalNormal.z * (worldPos.z - portalPosition.z);

    if (inFront && portalPlane < 0.0) {
        discard;
    } else if (!inFront && portalPlane > 0.0) {
        discard;
    } 

    FragColor = color;
}


