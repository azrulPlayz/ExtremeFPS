package com.extremefps.game;

import android.app.Activity;
import android.os.Bundle;
import android.util.Log;
import android.view.Display;
import android.view.Window;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;
import android.widget.FrameLayout;

import java.io.IOException;
import java.io.InputStream;
import java.util.stream.IntStream;

public final class MainActivity extends Activity {

    private GameView gameView;
    private HudView hudView;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        Window window = getWindow();
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);

        // Highest refresh rate at the current resolution decides which caps are offered.
        Display display = getWindowManager().getDefaultDisplay();
        Display.Mode current = display.getMode();
        Display.Mode best = current;
        for (Display.Mode mode : display.getSupportedModes()) {
            if (mode.getPhysicalWidth() == current.getPhysicalWidth()
                    && mode.getPhysicalHeight() == current.getPhysicalHeight()
                    && mode.getRefreshRate() > best.getRefreshRate()) {
                best = mode;
            }
        }
        float maxHz = best.getRefreshRate();
        int[] fpsOptions = IntStream.of(30, 45, 60, 90)
                .filter(fps -> fps == 30 || fps <= maxHz + 1f)
                .toArray();

        WindowManager.LayoutParams params = window.getAttributes();
        params.preferredDisplayModeId = best.getModeId();
        params.layoutInDisplayCutoutMode =
                WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_ALWAYS;
        window.setAttributes(params);

        loadArmModel();
        gameView = new GameView(this);
        hudView = new HudView(this, gameView, fpsOptions);

        FrameLayout root = new FrameLayout(this);
        root.addView(gameView);
        root.addView(hudView);
        setContentView(root);
    }

    private void loadArmModel() {
        try (InputStream in = getAssets().open("models/arms.bin")) {
            NativeBridge.loadArmModel(in.readAllBytes());
        } catch (IOException e) {
            // The renderer reports the missing model on screen.
            Log.e("ExtremeFPS", "Cannot read arms model", e);
        }
    }

    @Override
    protected void onResume() {
        super.onResume();
        hideSystemBars();
        gameView.resumeGame();
        hudView.start();
    }

    @Override
    protected void onPause() {
        hudView.stop();
        gameView.pauseGame();
        super.onPause();
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) hideSystemBars();
    }

    private void hideSystemBars() {
        WindowInsetsController controller = getWindow().getInsetsController();
        if (controller == null) return;
        controller.hide(WindowInsets.Type.systemBars());
        controller.setSystemBarsBehavior(
                WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
    }
}
