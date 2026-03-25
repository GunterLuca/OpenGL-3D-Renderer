#version 330 core
out vec4 FragColor;

uniform float alpha;

void main() {
    FragColor = vec4(0.7, 0.8, 1.0, alpha);
}
