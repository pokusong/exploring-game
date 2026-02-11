#version 330 core

in vec2 TexCoord;
out vec4 FragColor;

uniform sampler2D texture1;
uniform vec3 colorOverride;
uniform bool useColorOverride;
uniform bool useTexture;

void main() {
    if (useColorOverride) {
        FragColor = vec4(colorOverride, 1.0);
    } else if (useTexture) {
        vec4 texColor = texture(texture1, TexCoord);
        if (texColor.a < 0.1) {
            discard;  // Transparency support
        }
        FragColor = texColor;
    } else {
        FragColor = vec4(1.0, 1.0, 1.0, 1.0);
    }
}
