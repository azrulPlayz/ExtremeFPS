package com.extremefps.game;

import android.annotation.SuppressLint;
import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Insets;
import android.graphics.Paint;
import android.graphics.RectF;
import android.os.Debug;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowInsets;

/**
 * Touch controls and performance overlay.
 * Left half: floating movement joystick. Right half: camera look.
 * Each role is bound to its own pointer id, so both work at the same time.
 */
@SuppressLint("ViewConstructor")
final class HudView extends View {

    private static final int NONE = -1;
    // Order must match PoseId in animation/HandPose.h.
    private static final String[] POSE_NAMES = {"Santai", "Buka", "Kepal", "Tunjuk", "Genggam"};

    private final GameView game;
    private final int[] fpsOptions;
    private int fpsIndex;

    private final float density;
    private final float stickRadius;
    private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final RectF fpsButton = new RectF();
    private final RectF poseButton = new RectF();
    private final RectF inspectButton = new RectF();
    private int pose;

    private int movePointer = NONE;
    private int lookPointer = NONE;
    private float originX, originY, knobX, knobY;
    private float lookX, lookY;
    private int insetLeft, insetTop, insetRight;
    private String stats = "";

    private final Runnable statsTick = new Runnable() {
        @Override
        public void run() {
            Runtime rt = Runtime.getRuntime();
            long javaMb = (rt.totalMemory() - rt.freeMemory()) >> 20;
            long nativeMb = Debug.getNativeHeapAllocatedSize() >> 20;
            stats = game.hasInitFailed()
                    ? "Renderer gagal diinisialisasi (lihat logcat: ExtremeFPS)"
                    : "FPS " + game.getMeasuredFps()
                    + "   Java " + javaMb + " MB   Native " + nativeMb + " MB";
            invalidate();
            postDelayed(this, 500);
        }
    };

    HudView(Context context, GameView game, int[] fpsOptions) {
        super(context);
        this.game = game;
        this.fpsOptions = fpsOptions;
        for (int i = 0; i < fpsOptions.length; i++) {
            if (fpsOptions[i] == 60) fpsIndex = i;
        }
        game.setTargetFps(fpsOptions[fpsIndex]);
        density = getResources().getDisplayMetrics().density;
        stickRadius = 60 * density;
        NativeBridge.setPose(pose);
    }

    void start() {
        removeCallbacks(statsTick);
        post(statsTick);
    }

    void stop() {
        removeCallbacks(statsTick);
        releaseAll();
    }

    private void releaseAll() {
        movePointer = NONE;
        lookPointer = NONE;
        NativeBridge.resetInput();
        invalidate();
    }

    @Override
    public WindowInsets onApplyWindowInsets(WindowInsets insets) {
        Insets cutout = insets.getInsets(WindowInsets.Type.displayCutout());
        insetLeft = cutout.left;
        insetTop = cutout.top;
        insetRight = cutout.right;
        invalidate();
        return insets;
    }

    @Override
    @SuppressLint("ClickableViewAccessibility")
    public boolean onTouchEvent(MotionEvent e) {
        switch (e.getActionMasked()) {
            case MotionEvent.ACTION_DOWN:
            case MotionEvent.ACTION_POINTER_DOWN: {
                int i = e.getActionIndex();
                float x = e.getX(i);
                float y = e.getY(i);
                int id = e.getPointerId(i);
                if (fpsButton.contains(x, y)) {
                    fpsIndex = (fpsIndex + 1) % fpsOptions.length;
                    game.setTargetFps(fpsOptions[fpsIndex]);
                } else if (poseButton.contains(x, y)) {
                    pose = (pose + 1) % POSE_NAMES.length;
                    NativeBridge.setPose(pose);
                } else if (inspectButton.contains(x, y)) {
                    NativeBridge.inspect();
                } else if (x < getWidth() * 0.45f && movePointer == NONE) {
                    movePointer = id;
                    originX = knobX = x;
                    originY = knobY = y;
                } else if (x >= getWidth() * 0.45f && lookPointer == NONE) {
                    lookPointer = id;
                    lookX = x;
                    lookY = y;
                }
                break;
            }
            case MotionEvent.ACTION_MOVE: {
                for (int i = 0; i < e.getPointerCount(); i++) {
                    int id = e.getPointerId(i);
                    if (id == movePointer) {
                        float dx = e.getX(i) - originX;
                        float dy = e.getY(i) - originY;
                        float length = (float) Math.hypot(dx, dy);
                        if (length > stickRadius) {
                            dx *= stickRadius / length;
                            dy *= stickRadius / length;
                        }
                        knobX = originX + dx;
                        knobY = originY + dy;
                        // Screen y points down; engine forward is +y.
                        NativeBridge.setMove(dx / stickRadius, -dy / stickRadius);
                    } else if (id == lookPointer) {
                        float x = e.getX(i);
                        float y = e.getY(i);
                        NativeBridge.addLook((x - lookX) / density, (y - lookY) / density);
                        lookX = x;
                        lookY = y;
                    }
                }
                break;
            }
            case MotionEvent.ACTION_UP:
            case MotionEvent.ACTION_POINTER_UP: {
                int id = e.getPointerId(e.getActionIndex());
                if (id == movePointer) {
                    movePointer = NONE;
                    NativeBridge.setMove(0, 0);
                } else if (id == lookPointer) {
                    lookPointer = NONE;
                }
                break;
            }
            case MotionEvent.ACTION_CANCEL:
                releaseAll();
                break;
            default:
                break;
        }
        invalidate();
        return true;
    }

    private void drawButton(Canvas canvas, RectF box, String label) {
        paint.setStyle(Paint.Style.FILL);
        paint.setColor(0x66000000);
        canvas.drawRoundRect(box, 8 * density, 8 * density, paint);
        paint.setColor(0xFFFFFFFF);
        canvas.drawText(label, box.left + 14 * density, box.centerY() + 5 * density, paint);
    }

    @Override
    protected void onDraw(Canvas canvas) {
        float margin = 16 * density;
        float left = insetLeft + margin;
        float top = insetTop + margin;

        paint.setStyle(Paint.Style.FILL);
        paint.setTextSize(14 * density);
        paint.setColor(0xFFFFFFFF);
        canvas.drawText(stats, left, top + 14 * density, paint);

        fpsButton.set(left, top + 24 * density, left + 110 * density, top + 64 * density);
        paint.setColor(0x66000000);
        canvas.drawRoundRect(fpsButton, 8 * density, 8 * density, paint);
        paint.setColor(0xFFFFFFFF);
        canvas.drawText("Batas: " + fpsOptions[fpsIndex],
                fpsButton.left + 16 * density, fpsButton.centerY() + 5 * density, paint);

        // Phase 2 test buttons, top right (thumbs stay free for aiming below).
        float right = getWidth() - insetRight - margin;
        poseButton.set(right - 140 * density, top, right, top + 48 * density);
        inspectButton.set(right - 140 * density, top + 60 * density, right, top + 108 * density);
        drawButton(canvas, poseButton, "Pose: " + POSE_NAMES[pose]);
        drawButton(canvas, inspectButton, "Periksa");

        // Required attribution (CC-BY-4.0).
        paint.setTextSize(10 * density);
        paint.setColor(0x99FFFFFF);
        canvas.drawText("Model tangan: \"First Person arms\" oleh DJMaesen, CC-BY-4.0 (dimodifikasi)",
                left, getHeight() - 6 * density, paint);
        paint.setTextSize(14 * density);
        paint.setColor(0xFFFFFFFF);

        // Crosshair.
        canvas.drawCircle(getWidth() * 0.5f, getHeight() * 0.5f, 2 * density, paint);

        boolean active = movePointer != NONE;
        float cx = active ? originX : insetLeft + 110 * density;
        float cy = active ? originY : getHeight() - 110 * density;
        paint.setStyle(Paint.Style.STROKE);
        paint.setStrokeWidth(2 * density);
        paint.setColor(0x88FFFFFF);
        canvas.drawCircle(cx, cy, stickRadius, paint);
        paint.setStyle(Paint.Style.FILL);
        canvas.drawCircle(active ? knobX : cx, active ? knobY : cy, 24 * density, paint);
    }
}
