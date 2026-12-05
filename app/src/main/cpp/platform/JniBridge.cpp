#include <jni.h>

#include "core/Engine.h"

namespace {
// Process lifetime, so no UI/GL thread teardown race.
fps::Engine& engine() {
    static fps::Engine instance;
    return instance;
}
}  // namespace

#define JNI_FN(ret, name) \
    extern "C" JNIEXPORT ret JNICALL Java_com_extremefps_game_NativeBridge_##name

JNI_FN(void, loadArmModel)(JNIEnv* env, jclass, jbyteArray bytes) {
    if (engine().hasArmModel() || !bytes) return;
    std::vector<uint8_t> data(static_cast<size_t>(env->GetArrayLength(bytes)));
    env->GetByteArrayRegion(bytes, 0, static_cast<jsize>(data.size()),
                            reinterpret_cast<jbyte*>(data.data()));
    engine().setArmModel(std::move(data));
}
JNI_FN(jboolean, onSurfaceCreated)(JNIEnv*, jclass) {
    return engine().onSurfaceCreated() ? JNI_TRUE : JNI_FALSE;
}
JNI_FN(void, onSurfaceChanged)(JNIEnv*, jclass, jint width, jint height) {
    engine().onSurfaceChanged(width, height);
}
JNI_FN(void, onDrawFrame)(JNIEnv*, jclass) { engine().onDrawFrame(); }
JNI_FN(void, setMove)(JNIEnv*, jclass, jfloat x, jfloat y) { engine().input().setMove(x, y); }
JNI_FN(void, addLook)(JNIEnv*, jclass, jfloat dx, jfloat dy) { engine().input().addLook(dx, dy); }
JNI_FN(void, setPose)(JNIEnv*, jclass, jint pose) { engine().input().setPose(pose); }
JNI_FN(void, inspect)(JNIEnv*, jclass) { engine().input().requestInspect(); }
JNI_FN(void, resetInput)(JNIEnv*, jclass) { engine().input().reset(); }
JNI_FN(void, onPause)(JNIEnv*, jclass) { engine().onPause(); }
