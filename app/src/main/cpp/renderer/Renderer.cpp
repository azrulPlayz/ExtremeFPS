#include "renderer/Renderer.h"

#include <cstddef>

#include "renderer/Shader.h"

namespace fps {
namespace {

const char* kVertexShader = R"(#version 300 es
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec3 iCenter;
layout(location = 3) in vec3 iHalf;
layout(location = 4) in vec3 iColor;
layout(location = 5) in vec2 iMaterial;
uniform mat4 uViewProj;
out highp vec3 vWorld;
out mediump vec3 vNormal;
flat out mediump vec3 vColor;
flat out mediump vec2 vMaterial;
void main() {
    vWorld = iCenter + aPosition * iHalf;
    vNormal = aNormal;
    vColor = iColor;
    vMaterial = iMaterial;
    gl_Position = uViewProj * vec4(vWorld, 1.0);
}
)";

const char* kFragmentShader = R"(#version 300 es
precision highp float;
in highp vec3 vWorld;
in mediump vec3 vNormal;
flat in mediump vec3 vColor;
flat in mediump vec2 vMaterial;
uniform vec3 uEye;
out vec4 outColor;

const float PI = 3.14159265;

// Cook-Torrance: GGX distribution, Smith-Schlick geometry, Schlick Fresnel.
vec3 shade(vec3 N, vec3 V, vec3 L, vec3 radiance, vec3 albedo, float rough, float metal) {
    float NdL = max(dot(N, L), 0.0);
    if (NdL <= 0.0) return vec3(0.0);
    vec3 H = normalize(V + L);
    float NdV = max(dot(N, V), 0.001);
    float NdH = max(dot(N, H), 0.0);
    float a2 = pow(rough, 4.0);
    float d = NdH * NdH * (a2 - 1.0) + 1.0;
    float D = a2 / (PI * d * d);
    float k = (rough + 1.0) * (rough + 1.0) / 8.0;
    float G = (NdV / (NdV * (1.0 - k) + k)) * (NdL / (NdL * (1.0 - k) + k));
    vec3 F0 = mix(vec3(0.04), albedo, metal);
    vec3 F = F0 + (1.0 - F0) * pow(1.0 - max(dot(H, V), 0.0), 5.0);
    vec3 specular = D * G * F / (4.0 * NdV * NdL + 0.0001);
    vec3 diffuse = (1.0 - F) * (1.0 - metal) * albedo / PI;
    return (diffuse + specular) * radiance * NdL;
}

void main() {
    vec3 N = normalize(vNormal);
    vec3 V = normalize(uEye - vWorld);
    vec3 albedo = vColor;
    float rough = vMaterial.x;
    float metal = vMaterial.y;

    // 1 m floor grid, for a sense of motion.
    if (N.y > 0.5 && vWorld.y < 0.01) {
        vec2 cell = floor(vWorld.xz);
        albedo *= mod(cell.x + cell.y, 2.0) < 0.5 ? 1.0 : 0.65;
    }

    vec3 color = albedo * mix(vec3(0.08, 0.07, 0.06), vec3(0.22, 0.27, 0.36), N.y * 0.5 + 0.5);
    color += shade(N, V, normalize(vec3(0.4, 0.8, 0.45)), vec3(3.2, 3.0, 2.7),
                   albedo, rough, metal);

    vec3 toLamp = vec3(0.0, 3.2, -6.0) - vWorld;
    float dist2 = dot(toLamp, toLamp);
    color += shade(N, V, toLamp * inversesqrt(dist2), vec3(30.0, 14.0, 5.0) / (1.0 + dist2),
                   albedo, rough, metal);

    float fog = 1.0 - exp(-length(uEye - vWorld) * 0.018);
    color = mix(color, vec3(0.30, 0.36, 0.45), fog);

    color = color / (color + vec3(1.0));  // Reinhard
    outColor = vec4(pow(color, vec3(1.0 / 2.2)), 1.0);
}
)";

// 36 vertices, counter-clockwise from outside, interleaved position + normal.
std::vector<float> cubeVertices() {
    std::vector<float> out;
    for (int axis = 0; axis < 3; ++axis) {
        for (float sign : {-1.0f, 1.0f}) {
            const int u = (axis + 1) % 3;
            const int v = (axis + 2) % 3;
            const float corners[6][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, -1}, {1, 1}, {-1, 1}};
            for (int i = 0; i < 6; ++i) {
                // Reverse the order on negative faces to keep the winding outward.
                const float* c = corners[sign > 0 ? i : 5 - i];
                float p[3], n[3] = {0, 0, 0};
                p[axis] = sign;
                p[u] = c[0];
                p[v] = c[1];
                n[axis] = sign;
                out.insert(out.end(), {p[0], p[1], p[2], n[0], n[1], n[2]});
            }
        }
    }
    return out;
}

}  // namespace

bool Renderer::init(size_t maxInstances) {
    program_ = buildProgram(kVertexShader, kFragmentShader);
    if (!program_) return false;
    uViewProj_ = glGetUniformLocation(program_, "uViewProj");
    uEye_ = glGetUniformLocation(program_, "uEye");

    instances_.clear();
    instances_.reserve(maxInstances);

    glGenVertexArrays(1, &vao_);
    glBindVertexArray(vao_);

    const std::vector<float> vertices = cubeVertices();
    glGenBuffers(1, &vertexBuffer_);
    glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer_);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(),
                 GL_STATIC_DRAW);
    for (GLuint i = 0; i < 2; ++i) {
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float),
                              reinterpret_cast<const void*>(i * 3 * sizeof(float)));
    }

    glGenBuffers(1, &instanceBuffer_);
    glBindBuffer(GL_ARRAY_BUFFER, instanceBuffer_);
    glBufferData(GL_ARRAY_BUFFER, maxInstances * sizeof(Instance), nullptr, GL_DYNAMIC_DRAW);
    const struct {
        GLint size;
        size_t offset;
    } layout[] = {{3, offsetof(Instance, center)},
                  {3, offsetof(Instance, half)},
                  {3, offsetof(Instance, color)},
                  {2, offsetof(Instance, material)}};
    for (GLuint i = 0; i < 4; ++i) {
        glEnableVertexAttribArray(2 + i);
        glVertexAttribPointer(2 + i, layout[i].size, GL_FLOAT, GL_FALSE, sizeof(Instance),
                              reinterpret_cast<const void*>(layout[i].offset));
        glVertexAttribDivisor(2 + i, 1);
    }
    glBindVertexArray(0);
    return true;
}

void Renderer::resize(int width, int height) {
    width_ = width > 0 ? width : 1;
    height_ = height > 0 ? height : 1;
}

void Renderer::draw(const Scene& scene, Vec3 eye, float yaw, float pitch) {
    glViewport(0, 0, width_, height_);
    glClearColor(0.55f, 0.60f, 0.68f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (!program_) return;

    const float aspect = static_cast<float>(width_) / static_cast<float>(height_);
    const Mat4 viewProj = perspective(65.0f * kPi / 180.0f, aspect, 0.05f, 100.0f) *
                          viewMatrix(eye, yaw, pitch);

    const Frustum frustum(viewProj);
    instances_.clear();
    for (const Box& b : scene.boxes()) {
        if (instances_.size() == instances_.capacity()) break;
        if (!frustum.intersectsBox(b.center, b.half)) continue;
        instances_.push_back({{b.center.x, b.center.y, b.center.z},
                              {b.half.x, b.half.y, b.half.z},
                              {b.color.x, b.color.y, b.color.z},
                              {b.roughness, b.metallic}});
    }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glUseProgram(program_);
    glUniformMatrix4fv(uViewProj_, 1, GL_FALSE, viewProj.m);
    glUniform3f(uEye_, eye.x, eye.y, eye.z);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, instanceBuffer_);
    glBufferSubData(GL_ARRAY_BUFFER, 0, instances_.size() * sizeof(Instance), instances_.data());
    glDrawArraysInstanced(GL_TRIANGLES, 0, 36, static_cast<GLsizei>(instances_.size()));
    glBindVertexArray(0);
}

}  // namespace fps
