package com.extremefps.game;

/** JNI surface of the C++ engine. */
final class NativeBridge {
    static {
        System.loadLibrary("extremefps");
    }

    private NativeBridge() {}

    // Call before the GL thread starts.
    static native void loadArmModel(byte[] data);

    // GL thread only.
    static native boolean onSurfaceCreated();
    static native void onSurfaceChanged(int width, int height);
    static native void onDrawFrame();

    // Thread safe.
    static native void setMove(float x, float y);
    static native void addLook(float dxDp, float dyDp);
    static native void setPose(int pose);
    static native void inspect();
    static native void resetInput();
    static native void onPause();
}
