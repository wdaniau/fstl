
uniform float zoom;

in vec3 ec_pos;

out vec4 fragColor;

uniform vec4 section_planes[3];
in vec3 model_pos;

void main() {
    // Section view, all zero planes cut nothing
    for (int i = 0; i < 3; ++i) {
        if (dot(section_planes[i], vec4(model_pos, 1.0)) > 0.0) discard;
    }

    vec3 ec_normal = normalize(cross(dFdx(ec_pos), dFdy(ec_pos)));
    ec_normal.z *= zoom;
    ec_normal = normalize(ec_normal);

    // rotated 10deg around the red axis for better color match
    float x = dot(ec_normal, vec3(1.0, 0.0, 0.0));
    float y = dot(ec_normal, vec3(0.0, 0.985, 0.174));
    float z = dot(ec_normal, vec3(0.0, -0.174, 0.985));

    fragColor = vec4(0.5-0.5*x, 0.5-0.5*y, 0.5+0.5*z, 1.0);
}
