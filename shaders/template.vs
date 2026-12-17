#version 330 core

layout(location=0) in vec3 norm;
layout(location=1) in vec3 pos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat4 trs;
uniform float morph;

out vec3 frag_norm;
out vec3 frag_pos;

void main() {
        vec3 model_pos = vec3(trs * vec4(pos, 1.0));
        vec3 model_norm = normalize(mat3(transpose(inverse(trs))) * norm);
        float vector_len = length(model_pos);
        vec3 sphere_dir = vector_len > 0.0 ? model_pos / vector_len : model_norm;
        vec3 morphed_pos = mix(model_pos, 0.5 * sphere_dir, morph);

        frag_pos = vec3(model * vec4(morphed_pos, 1.0));
        frag_norm = mat3(transpose(inverse(model))) * mix(model_norm, sphere_dir, morph);

        mat4 mvp = projection * view * model;
        gl_Position = mvp * vec4(morphed_pos.xyz, 1.0);
}
