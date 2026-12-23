
in vec3 bary_pos;
uniform float wireWidth;

out vec4 fragColor;

uniform vec4 section_planes[3];
in vec3 model_pos;

void main() {
    // Section view, all zero planes cut nothing
    for (int i = 0; i < 3; ++i) {
        if (dot(section_planes[i], vec4(model_pos, 1.0)) > 0.0) discard;
    }

    vec3 d = bary_pos / fwidth(bary_pos);
    float minD = min(min(d.x, d.y), d.z);

    float alpha = 1.0 - smoothstep(wireWidth - 0.5, wireWidth + 0.5, minD);

    if (alpha < 0.01) discard;

    fragColor = vec4(1.0, 1.0, 1.0, alpha);
}

