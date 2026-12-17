#version 330 core

in vec3 frag_norm;
in vec3 frag_pos;

uniform vec3 view_pos;
uniform vec3 directional_dir;
uniform float directional_intensity;
uniform vec3 spot_pos;
uniform vec3 spot_dir;
uniform float spot_intensity;
uniform float spot_angle_cos;

out vec4 out_col;

vec2 phong_factors(vec3 normal, vec3 light_dir, vec3 view_dir) {
        float diffuse_cosine = max(dot(normal, light_dir), 0.0);

        float specular_power = 32;
        vec3 reflect_dir = reflect(-light_dir, normal);
        float reflection_cosine = max(dot(view_dir, reflect_dir), 0.0);
        float specular_factor = diffuse_cosine > 0.0 ? pow(reflection_cosine, specular_power) : 0.0;

        return vec2(diffuse_cosine, specular_factor);
}

void main() {
        float ambient_strength = 0.4f;
        float diffuse_strength = 0.3f;
        float specular_strength = 0.3f;
        vec3 frag_color = vec3(1.0, 1.0, 1.0);

        vec3 ambient = ambient_strength * frag_color.rgb;

        vec3 normal = normalize(frag_norm);
        vec3 light_dir = -directional_dir;
        vec3 view_dir = normalize(view_pos - frag_pos);

        vec2 directional = directional_intensity * phong_factors(normal, light_dir, view_dir);

        vec3 spot_light_dir = normalize(spot_pos - frag_pos);
        vec2 spot = spot_intensity * float(dot(spot_dir, -spot_light_dir) >= spot_angle_cos) * phong_factors(normal, spot_light_dir, view_dir);

        vec3 diffuse = diffuse_strength * (directional.x + spot.x) * frag_color.rgb;
        vec3 specular = specular_strength * (directional.y + spot.y) * frag_color.rgb;

        vec3 result = ambient + diffuse + specular;
        out_col = vec4(result, 1.0f);
}
