#include "renderer/ArmRenderer.h"

#include <cstddef>

#include "animation/Skeleton.h"
#include "core/Log.h"
#include "renderer/Shader.h"

namespace fps {
namespace {

static_assert(kBoneCount == 40, "update uBones[] in the shader");

const char* kVertexShader = R"(#version 300 es
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec4 aTangent;
layout(location = 3) in vec2 aUv;
layout(location = 4) in vec4 aBones;
layout(location = 5) in vec4 aWeights;
uniform mat4 uProjection;
uniform mat4 uBones[40];
out highp vec3 vView;
out mediump vec3 vNormal;
out mediump vec4 vTangent;
out highp vec2 vUv;
void main() {
    mat4 skin = uBones[int(aBones.x)] * aWeights.x + uBones[int(aBones.y)] * aWeights.y +
                uBones[int(aBones.z)] * aWeights.z + uBones[int(aBones.w)] * aWeights.w;
    vec4 p = skin * vec4(aPosition, 1.0);
    vView = p.xyz;
    vNormal = mat3(skin) * aNormal;
    vTangent = vec4(mat3(skin) * aTangent.xyz, aTangent.w);
    vUv = aUv;
    gl_Position = uProjection * p;
}
)";

const char* kFragmentShader = R"(#version 300 es
precision highp float;
in highp vec3 vView;
in mediump vec3 vNormal;
in mediump vec4 vTangent;
in highp vec2 vUv;
uniform sampler2D uBaseColor;
uniform sampler2D uNormalMap;
uniform sampler2D uOrm;  // occlusion, roughness, metallic
uniform vec3 uSun;       // camera space
uniform vec3 uUp;
out vec4 outColor;

const float PI = 3.14159265;

void main() {
    vec3 n = normalize(vNormal);
    vec3 t = normalize(vTangent.xyz - n * dot(n, vTangent.xyz));
    vec3 b = cross(n, t) * vTangent.w;
    vec3 N = normalize(mat3(t, b, n) * (texture(uNormalMap, vUv).xyz * 2.0 - 1.0));
    vec3 V = normalize(-vView);

    vec3 albedo = pow(texture(uBaseColor, vUv).rgb, vec3(2.2));
    vec3 orm = texture(uOrm, vUv).rgb;
    float rough = clamp(orm.g * 0.83, 0.08, 1.0);

    vec3 color = albedo * orm.r * mix(vec3(0.14, 0.12, 0.11), vec3(0.48, 0.55, 0.68),
                                      dot(N, uUp) * 0.5 + 0.5);

    // GGX sun light (dielectric: the material's metallic factor is 0).
    float NdL = max(dot(N, uSun), 0.0);
    vec3 H = normalize(uSun + V);
    float NdV = max(dot(N, V), 0.001);
    float NdH = max(dot(N, H), 0.0);
    float a2 = pow(rough, 4.0);
    float d = NdH * NdH * (a2 - 1.0) + 1.0;
    float D = a2 / (PI * d * d);
    float k = (rough + 1.0) * (rough + 1.0) / 8.0;
    float G = (NdV / (NdV * (1.0 - k) + k)) * (NdL / (NdL * (1.0 - k) + k));
    float F = 0.04 + 0.96 * pow(1.0 - max(dot(H, V), 0.0), 5.0);
    float specular = D * G * F / (4.0 * NdV * NdL + 0.001);
    color += (albedo * (1.0 - F) / PI + specular) * vec3(3.2, 3.0, 2.7) * NdL;
    // Camera-side fill keeps the hands readable when facing away from the sun.
    color += albedo * 0.35 * max(dot(N, normalize(vec3(-0.4, 0.5, 0.75))), 0.0);

    color = color / (color + vec3(1.0));
    outColor = vec4(pow(color, vec3(1.0 / 2.2)), 1.0);
}
)";

}  // namespace

bool ArmRenderer::init(const ArmAsset& asset) {
    program_ = 0;
    if (!asset.vertices) {
        LOGE("Arm model asset is missing or invalid");
        return false;
    }
    program_ = buildProgram(kVertexShader, kFragmentShader);
    if (!program_) return false;
    uProjection_ = glGetUniformLocation(program_, "uProjection");
    uBones_ = glGetUniformLocation(program_, "uBones");
    uSun_ = glGetUniformLocation(program_, "uSun");
    uUp_ = glGetUniformLocation(program_, "uUp");
    glUseProgram(program_);
    glUniform1i(glGetUniformLocation(program_, "uBaseColor"), 0);
    glUniform1i(glGetUniformLocation(program_, "uNormalMap"), 1);
    glUniform1i(glGetUniformLocation(program_, "uOrm"), 2);

    indexCount_ = static_cast<GLsizei>(asset.indexCount);
    glGenVertexArrays(1, &vao_);
    glBindVertexArray(vao_);
    glGenBuffers(1, &vertexBuffer_);
    glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer_);
    glBufferData(GL_ARRAY_BUFFER, asset.vertexCount * sizeof(SkinVertex), asset.vertices,
                 GL_STATIC_DRAW);
    glGenBuffers(1, &indexBuffer_);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBuffer_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, asset.indexCount * sizeof(uint16_t), asset.indices,
                 GL_STATIC_DRAW);

    const struct {
        GLint size;
        GLenum type;
        GLboolean normalized;
        size_t offset;
    } layout[] = {{3, GL_FLOAT, GL_FALSE, offsetof(SkinVertex, position)},
                  {3, GL_FLOAT, GL_FALSE, offsetof(SkinVertex, normal)},
                  {4, GL_FLOAT, GL_FALSE, offsetof(SkinVertex, tangent)},
                  {2, GL_FLOAT, GL_FALSE, offsetof(SkinVertex, uv)},
                  {4, GL_UNSIGNED_BYTE, GL_FALSE, offsetof(SkinVertex, bones)},
                  {4, GL_UNSIGNED_BYTE, GL_TRUE, offsetof(SkinVertex, weights)}};
    for (GLuint i = 0; i < 6; ++i) {
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i, layout[i].size, layout[i].type, layout[i].normalized,
                              sizeof(SkinVertex),
                              reinterpret_cast<const void*>(layout[i].offset));
    }
    glBindVertexArray(0);

    const GLsizei size = static_cast<GLsizei>(asset.textureSize);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glGenTextures(3, textures_);
    for (int i = 0; i < 3; ++i) {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, textures_[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, size, size, 0, GL_RGB, GL_UNSIGNED_BYTE,
                     asset.textures[i]);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }
    glActiveTexture(GL_TEXTURE0);
    return true;
}

void ArmRenderer::draw(const Mat4* skin, float aspect, float yaw, float pitch) {
    if (!program_) return;
    // Arms never clip into walls: they get a fresh depth buffer.
    glClear(GL_DEPTH_BUFFER_BIT);

    const Mat4 view = viewMatrix({}, yaw, pitch);
    auto toView = [&view](Vec3 d) {
        return Vec3{view.m[0] * d.x + view.m[4] * d.y + view.m[8] * d.z,
                    view.m[1] * d.x + view.m[5] * d.y + view.m[9] * d.z,
                    view.m[2] * d.x + view.m[6] * d.y + view.m[10] * d.z};
    };
    const Vec3 sun = toView(normalize({0.4f, 0.8f, 0.45f}));
    const Vec3 up = toView({0, 1, 0});
    const Mat4 projection = perspective(58.0f * kPi / 180.0f, aspect, 0.03f, 5.0f);

    glUseProgram(program_);
    for (int i = 0; i < 3; ++i) {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, textures_[i]);
    }
    glActiveTexture(GL_TEXTURE0);
    glUniformMatrix4fv(uProjection_, 1, GL_FALSE, projection.m);
    glUniformMatrix4fv(uBones_, kBoneCount, GL_FALSE, skin[0].m);
    glUniform3f(uSun_, sun.x, sun.y, sun.z);
    glUniform3f(uUp_, up.x, up.y, up.z);
    glBindVertexArray(vao_);
    glDrawElements(GL_TRIANGLES, indexCount_, GL_UNSIGNED_SHORT, nullptr);
    glBindVertexArray(0);
}

}  // namespace fps
