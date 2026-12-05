// Host tests: logic checks plus one offscreen frame through the real Renderer (Mesa).
#include <GLES3/gl3.h>

#include <cassert>
#include <cstdio>
#include <vector>

#include <cmath>
#include <cstring>
#include <string>

#include "animation/ArmAnimator.h"
#include "player/PlayerController.h"
#include "renderer/ArmAsset.h"
#include "renderer/ArmRenderer.h"
#include "renderer/Renderer.h"

using namespace fps;

// Minimal EGL declarations.
extern "C" {
typedef void* EGLDisplay;
typedef void* EGLContext;
typedef int EGLint;
EGLDisplay eglGetPlatformDisplay(unsigned, void*, const intptr_t*);
unsigned eglInitialize(EGLDisplay, EGLint*, EGLint*);
unsigned eglBindAPI(unsigned);
EGLContext eglCreateContext(EGLDisplay, void*, EGLContext, const EGLint*);
unsigned eglMakeCurrent(EGLDisplay, void*, void*, EGLContext);
}

static void testLogic() {
    InputSystem input;
    input.addLook(3, 0);
    input.addLook(2, 0);
    input.setMove(0, 1);
    assert(input.consume().lookX == 5);
    const InputFrame second = input.consume();
    assert(second.lookX == 0 && second.moveY == 1);

    Scene scene;
    PlayerController player;
    const float startZ = player.position().z;
    for (int i = 0; i < 60; ++i) player.update(1.0f / 60, second, scene);
    assert(player.position().z < startZ - 3.0f);  // walked forward (-Z)

    // Keep walking: the far wall (inner face z = -19.5) must stop the player.
    for (int i = 0; i < 1200; ++i) player.update(1.0f / 60, second, scene);
    assert(player.position().z >= -19.5f + PlayerController::kRadius - 1e-3f);

    const Frustum f(perspective(1.1f, 1.7f, 0.05f, 100) * viewMatrix({0, 1, 0}, 0, 0));
    assert(f.intersectsBox({0, 1, -5}, {1, 1, 1}));
    assert(!f.intersectsBox({0, 1, 5}, {1, 1, 1}));
    std::puts("logic: OK");
}

static std::vector<uint8_t> readFile(const char* name) {
    FILE* f = std::fopen(name, "rb");
    assert(f);
    std::fseek(f, 0, SEEK_END);
    std::vector<uint8_t> data(static_cast<size_t>(std::ftell(f)));
    std::rewind(f);
    assert(std::fread(data.data(), 1, data.size(), f) == data.size());
    std::fclose(f);
    return data;
}

static float tipToPalm(const ArmAnimator& a, int arm, int finger) {
    const Vec3 d = a.joint(arm, fingerBone(finger, 2)) - a.joint(arm, kHand);
    return std::sqrt(dot(d, d));
}

static void testArms() {
    ArmAnimator arms;
    const float open = tipToPalm(arms, 1, 2);
    // Bone lengths are preserved and fingers move independently.
    arms.setPose(kPosePoint);
    for (int i = 0; i < 120; ++i) arms.update(1.0f / 60, {});
    assert(tipToPalm(arms, 1, 2) < open * 0.75f);                   // middle curled
    assert(tipToPalm(arms, 1, 1) > tipToPalm(arms, 1, 2) * 1.4f);   // index extended
    for (int arm = 0; arm < 2; ++arm)
        for (int b = 1; b < kBonesPerArm; ++b) {
            const Bone& bone = arms.skeleton(arm).bones[b];
            const Vec3 bind = bone.bind - arms.skeleton(arm).bones[bone.parent].bind;
            const Vec3 now = arms.joint(arm, b) - arms.joint(arm, bone.parent);
            assert(std::fabs(std::sqrt(dot(bind, bind)) - std::sqrt(dot(now, now))) < 1e-4f);
        }
    // Transitions are continuous: no joint jumps within one frame.
    arms.setPose(kPoseFist);
    arms.startInspect();
    for (int i = 0; i < 300; ++i) {
        const Vec3 before = arms.joint(1, fingerBone(2, 2));
        arms.update(1.0f / 60, {3.8f, 0.02f, 0});
        const Vec3 d = arms.joint(1, fingerBone(2, 2)) - before;
        assert(std::sqrt(dot(d, d)) < 0.04f);
    }
    assert(!arms.inspecting());

    const std::vector<uint8_t> file = readFile("arms.bin");
    ArmAsset asset;
    assert(parseArmAsset(file.data(), file.size(), asset));
    assert(!parseArmAsset(file.data(), file.size() - 1, asset));  // truncated file
    for (uint32_t i = 0; i < asset.indexCount; ++i) {
        uint16_t index;
        std::memcpy(&index, asset.indices + i * 2, 2);
        assert(index < asset.vertexCount);
    }
    for (uint32_t i = 0; i < asset.vertexCount; ++i) {
        SkinVertex v;
        std::memcpy(&v, asset.vertices + i * sizeof(SkinVertex), sizeof(v));
        int sum = 0;
        for (int k = 0; k < 4; ++k) {
            assert(v.bones[k] < kBoneCount);
            sum += v.weights[k];
        }
        assert(sum == 255);
    }
    std::printf("arms: OK, %u vertices, %u triangles\n", asset.vertexCount, asset.indexCount / 3);
}

int main() {
    testLogic();
    testArms();

    const EGLDisplay display = eglGetPlatformDisplay(0x31DD /* surfaceless */, nullptr, nullptr);
    assert(display && eglInitialize(display, nullptr, nullptr));
    eglBindAPI(0x30A0 /* OpenGL ES */);
    const EGLint attributes[] = {0x3098 /* major */, 3, 0x3038 /* none */};
    const EGLContext context = eglCreateContext(display, nullptr, nullptr, attributes);
    assert(context && eglMakeCurrent(display, nullptr, nullptr, context));

    const int w = 1200, h = 540;
    GLuint fbo, rb[2];
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glGenRenderbuffers(2, rb);
    glBindRenderbuffer(GL_RENDERBUFFER, rb[0]);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, w, h);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, rb[0]);
    glBindRenderbuffer(GL_RENDERBUFFER, rb[1]);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, w, h);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rb[1]);
    assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);

    Scene scene;
    PlayerController player;
    Renderer renderer;
    assert(renderer.init(scene.boxes().size()));
    renderer.resize(w, h);
    ArmRenderer armRenderer;
    const std::vector<uint8_t> file = readFile("arms.bin");
    ArmAsset asset;
    assert(parseArmAsset(file.data(), file.size(), asset));
    assert(armRenderer.init(asset));

    std::vector<unsigned char> pixels(w * h * 4);
    for (int shot = 0; shot <= kPoseCount; ++shot) {
        ArmAnimator arms;
        if (shot < kPoseCount) arms.setPose(static_cast<PoseId>(shot));
        else arms.startInspect();
        for (int i = 0; i < 90; ++i) arms.update(1.0f / 60, {});
        renderer.draw(scene, player.eye(), player.yaw(), player.pitch());
        armRenderer.draw(arms.skin(), static_cast<float>(w) / h, player.yaw(), player.pitch());
        assert(glGetError() == 0);
        glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
        const std::string name = "frame" + std::to_string(shot) + ".ppm";
        FILE* out = std::fopen(name.c_str(), "wb");
        std::fprintf(out, "P6\n%d %d\n255\n", w, h);
        for (int y = h - 1; y >= 0; --y)
            for (int x = 0; x < w; ++x) std::fwrite(&pixels[(y * w + x) * 4], 1, 3, out);
        std::fclose(out);
    }
    std::puts("render: OK");
}
