package com.extremefps.game;

import android.content.Context;
import android.opengl.GLSurfaceView;
import android.view.Choreographer;

import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

/** OpenGL ES 3 surface with a software frame-rate cap paced by Choreographer. */
final class GameView extends GLSurfaceView
        implements GLSurfaceView.Renderer, Choreographer.FrameCallback {

    private long framePeriodNanos = 1_000_000_000L / 60;
    private long nextFrameNanos;
    private boolean running;

    private volatile int measuredFps;
    private volatile boolean initFailed;
    private int frameCount;
    private long fpsWindowStart;

    GameView(Context context) {
        super(context);
        setEGLContextClientVersion(3);
        setEGLConfigChooser(8, 8, 8, 0, 24, 0);
        setPreserveEGLContextOnPause(true);
        setRenderer(this);
        setRenderMode(RENDERMODE_WHEN_DIRTY);
    }

    void setTargetFps(int fps) {
        framePeriodNanos = 1_000_000_000L / fps;
        nextFrameNanos = 0;
    }

    int getMeasuredFps() {
        return measuredFps;
    }

    boolean hasInitFailed() {
        return initFailed;
    }

    void resumeGame() {
        onResume();
        if (!running) {
            running = true;
            nextFrameNanos = 0;
            Choreographer.getInstance().postFrameCallback(this);
        }
    }

    void pauseGame() {
        running = false;
        Choreographer.getInstance().removeFrameCallback(this);
        NativeBridge.onPause();
        onPause();
    }

    @Override
    public void doFrame(long frameTimeNanos) {
        if (!running) return;
        Choreographer.getInstance().postFrameCallback(this);
        // 2 ms tolerance absorbs vsync jitter.
        if (frameTimeNanos + 2_000_000L >= nextFrameNanos) {
            nextFrameNanos += framePeriodNanos;
            if (nextFrameNanos < frameTimeNanos) {
                nextFrameNanos = frameTimeNanos + framePeriodNanos;
            }
            requestRender();
        }
    }

    // A new EGL context means all GPU objects are gone; native code rebuilds them here.
    @Override
    public void onSurfaceCreated(GL10 gl, EGLConfig config) {
        initFailed = !NativeBridge.onSurfaceCreated();
    }

    @Override
    public void onSurfaceChanged(GL10 gl, int width, int height) {
        NativeBridge.onSurfaceChanged(width, height);
    }

    @Override
    public void onDrawFrame(GL10 gl) {
        NativeBridge.onDrawFrame();

        frameCount++;
        long now = System.nanoTime();
        long elapsed = now - fpsWindowStart;
        if (elapsed >= 500_000_000L) {
            measuredFps = (int) Math.round(frameCount * 1e9 / elapsed);
            frameCount = 0;
            fpsWindowStart = now;
        }
    }
}
