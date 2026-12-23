uniform vec4 section_planes[3];
uniform bool hidden_only;    // keep the hidden part (ghost) instead of the visible one
uniform vec4 color;

in vec3 model_pos;

out vec4 fragColor;

void main() {
    bool hidden = false;
    for (int i = 0; i < 3; ++i) {
        hidden = hidden || dot(section_planes[i], vec4(model_pos, 1.0)) > 0.0;
    }
    if (hidden != hidden_only) discard;

    fragColor = color;
}
