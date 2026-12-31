package com.nfsps.online.launcher;

import android.app.AlertDialog;
import android.app.NativeActivity;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.hardware.input.InputManager;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.text.InputType;
import android.view.Gravity;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.Window;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;
import android.view.inputmethod.EditorInfo;
import android.view.inputmethod.InputMethodManager;
import android.widget.EditText;
import android.widget.FrameLayout;
import android.widget.TextView;
import android.window.OnBackInvokedCallback;
import android.window.OnBackInvokedDispatcher;

/**
 * Custom NativeActivity host for the :game process.
 * - True sticky immersive fullscreen (hides status bar + nav bar, cutout SHORT_EDGES)
 * - Routes Android Back button and Back swipe gesture (incl. API 33+ predictive back)
 *   to DIK_ESCAPE in game via nativePushEscPulse() instead of finishing the game.
 * - Always lets hardware volume keys pass through to Android media volume control.
 */
public final class GameActivity extends NativeActivity implements InputManager.InputDeviceListener {
    static {
        try {
            System.loadLibrary("nfsps_online");
        } catch (Throwable ignored) {}
    }

    private static native void nativePushEscPulse();
    private static native void nativeSetGamepadConnected(int connected);
    private static native void nativePostChar(int ch);
    private static native int nativeIsInRace();
    private static native int nativeShouldAutoKeyboard();
    private OnBackInvokedCallback backCallback;
    private InputManager inputMgr;
    private Handler uiHandler;
    private TextView kbEditPill;
    private int lastAutoKbKey = 0;
    private boolean kbDialogOpen = false;
    private AlertDialog activeKbDlg = null;
    private final Runnable kbVisTick = new Runnable() {
        @Override public void run() {
            int kbKey = 0;
            try { kbKey = nativeShouldAutoKeyboard(); } catch (Throwable ignored) {}
            if (kbEditPill != null) {
                int wantVis = (kbKey != 0) ? View.VISIBLE : View.GONE;
                if (kbEditPill.getVisibility() != wantVis) kbEditPill.setVisibility(wantVis);
            }
            if (kbKey != 0) {
                if (kbKey != lastAutoKbKey && !kbDialogOpen) {
                    lastAutoKbKey = kbKey;
                    showSoftKeyboardDialog();
                }
            } else {
                lastAutoKbKey = 0;
            }
            if (uiHandler != null) uiHandler.postDelayed(this, 250L);
        }
    };

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        requestWindowFeature(Window.FEATURE_NO_TITLE);
        super.onCreate(savedInstanceState);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.P) {
            WindowManager.LayoutParams lp = getWindow().getAttributes();
            lp.layoutInDisplayCutoutMode =
                    WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
            getWindow().setAttributes(lp);
        }
        applyImmersive();
        if (Build.VERSION.SDK_INT >= 33) {
            backCallback = () -> triggerEsc();
            getOnBackInvokedDispatcher().registerOnBackInvokedCallback(
                    OnBackInvokedDispatcher.PRIORITY_DEFAULT, backCallback);
        }
        inputMgr = (InputManager) getSystemService(INPUT_SERVICE);
        if (inputMgr != null) {
            inputMgr.registerInputDeviceListener(this, null);
        }
        setupKeyboardOverlay();
        updateGamepadState();
    }

    private void setupKeyboardOverlay() {
        try {
            float d = getResources().getDisplayMetrics().density;
            TextView pill = new TextView(this);
            pill.setText("EDIT TEXT");
            pill.setTextColor(Color.BLACK);
            pill.setTextSize(12f);
            pill.setTypeface(Typeface.DEFAULT_BOLD);
            pill.setPadding(Math.round(14f * d), Math.round(7f * d), Math.round(14f * d), Math.round(7f * d));
            GradientDrawable bg = new GradientDrawable();
            bg.setColor(Color.parseColor("#D8C8F000"));
            bg.setCornerRadius(18f * d);
            pill.setBackground(bg);
            pill.setVisibility(View.GONE);
            pill.setOnClickListener(v -> showSoftKeyboardDialog());

            FrameLayout.LayoutParams lp = new FrameLayout.LayoutParams(
                    ViewGroup.LayoutParams.WRAP_CONTENT,
                    ViewGroup.LayoutParams.WRAP_CONTENT,
                    Gravity.TOP | Gravity.CENTER_HORIZONTAL);
            lp.topMargin = Math.round(10f * d);
            addContentView(pill, lp);
            kbEditPill = pill;

            uiHandler = new Handler(Looper.getMainLooper());
            uiHandler.post(kbVisTick);
        } catch (Throwable ignored) {}
    }

    private void showSoftKeyboardDialog() {
        if (kbDialogOpen || isFinishing()) return;
        kbDialogOpen = true;
        final EditText et = new EditText(this);
        et.setSingleLine(true);
        et.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_VISIBLE_PASSWORD | InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS);
        et.setImeOptions(EditorInfo.IME_ACTION_DONE);
        et.setHint("Nickname / Text");
        et.setTextColor(Color.WHITE);
        et.setHintTextColor(Color.GRAY);
        et.setBackgroundColor(Color.parseColor("#181818"));
        int pad = Math.round(14f * getResources().getDisplayMetrics().density);
        et.setPadding(pad, pad, pad, pad);

        final AlertDialog dlg = new AlertDialog.Builder(this)
                .setTitle("INPUT TEXT")
                .setView(et)
                .setPositiveButton("OK", (d, w) -> sendTextToGame(et.getText().toString(), false))
                .setNeutralButton("CLEAR", (d, w) -> {
                    for (int i = 0; i < 16; i++) {
                        try { nativePostChar(0x08); } catch (Throwable ignored) {}
                    }
                })
                .setNegativeButton("CANCEL", null)
                .create();
        dlg.setCanceledOnTouchOutside(false);
        et.setOnEditorActionListener((v, actionId, event) -> {
            if (actionId == EditorInfo.IME_ACTION_DONE) {
                sendTextToGame(et.getText().toString(), true);
                dlg.dismiss();
                return true;
            }
            return false;
        });
        dlg.setOnShowListener(d -> {
            et.requestFocus();
            InputMethodManager imm = (InputMethodManager) getSystemService(INPUT_METHOD_SERVICE);
            if (imm != null) imm.showSoftInput(et, InputMethodManager.SHOW_IMPLICIT);
        });
        dlg.setOnDismissListener(d -> {
            if (activeKbDlg == dlg) activeKbDlg = null;
            kbDialogOpen = false;
            applyImmersive();
        });
        activeKbDlg = dlg;
        dlg.show();
    }

    private void sendTextToGame(String s, boolean sendEnter) {
        if (s != null) {
            for (int i = 0; i < s.length(); i++) {
                char ch = s.charAt(i);
                if (ch >= 32 && ch < 127) {
                    try { nativePostChar(ch); } catch (Throwable ignored) {}
                }
            }
        }
        if (sendEnter) {
            try { nativePostChar(0x0D); } catch (Throwable ignored) {}
        }
    }

    @Override
    protected void onResume() {
        super.onResume();
        applyImmersive();
        updateGamepadState();
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) applyImmersive();
    }

    @Override
    protected void onDestroy() {
        if (activeKbDlg != null) {
            try { activeKbDlg.dismiss(); } catch (Throwable ignored) {}
            activeKbDlg = null;
        }
        kbDialogOpen = false;
        if (uiHandler != null) {
            uiHandler.removeCallbacksAndMessages(null);
            uiHandler = null;
        }
        if (inputMgr != null) {
            try { inputMgr.unregisterInputDeviceListener(this); } catch (Throwable ignored) {}
            inputMgr = null;
        }
        if (Build.VERSION.SDK_INT >= 33 && backCallback != null) {
            try {
                getOnBackInvokedDispatcher().unregisterOnBackInvokedCallback(backCallback);
            } catch (Throwable ignored) {}
            backCallback = null;
        }
        super.onDestroy();
    }

    private void updateGamepadState() {
        /* Do NOT hide touch HUD based purely on InputManager enumeration:
         * Xiaomi/Android 17 devices often expose non-virtual Game Turbo / trigger / sensor
         * InputDevices with SOURCE_GAMEPAD or SOURCE_JOYSTICK even with no controller attached.
         * Instead, hide touch HUD only on real gamepad input events and restore it on screen touch. */
        try {
            nativeSetGamepadConnected(0);
        } catch (Throwable ignored) {}
    }

    @Override public void onInputDeviceAdded(int deviceId) { /* wait for real gamepad input */ }
    @Override public void onInputDeviceRemoved(int deviceId) { updateGamepadState(); }
    @Override public void onInputDeviceChanged(int deviceId) { /* wait for real gamepad input */ }

    @Override
    public boolean dispatchTouchEvent(android.view.MotionEvent ev) {
        if (ev.getActionMasked() == android.view.MotionEvent.ACTION_DOWN) {
            try { nativeSetGamepadConnected(0); } catch (Throwable ignored) {}
        }
        return super.dispatchTouchEvent(ev);
    }

    @Override
    public boolean dispatchGenericMotionEvent(android.view.MotionEvent ev) {
        if ((ev.getSource() & InputDevice.SOURCE_JOYSTICK) == InputDevice.SOURCE_JOYSTICK
                && ev.getAction() == android.view.MotionEvent.ACTION_MOVE) {
            float lx = ev.getAxisValue(android.view.MotionEvent.AXIS_X);
            float ly = ev.getAxisValue(android.view.MotionEvent.AXIS_Y);
            float rx = ev.getAxisValue(android.view.MotionEvent.AXIS_Z);
            float ry = ev.getAxisValue(android.view.MotionEvent.AXIS_RZ);
            float lt = ev.getAxisValue(android.view.MotionEvent.AXIS_LTRIGGER);
            float rt = ev.getAxisValue(android.view.MotionEvent.AXIS_RTRIGGER);
            if (Math.abs(lx) > 0.25f || Math.abs(ly) > 0.25f ||
                Math.abs(rx) > 0.25f || Math.abs(ry) > 0.25f ||
                lt > 0.25f || rt > 0.25f) {
                try { nativeSetGamepadConnected(1); } catch (Throwable ignored) {}
            }
        }
        return super.dispatchGenericMotionEvent(ev);
    }

    private void triggerEsc() {
        try {
            nativePushEscPulse();
        } catch (Throwable ignored) {}
    }

    @SuppressWarnings("deprecation")
    @Override
    public void onBackPressed() {
        triggerEsc();
    }

    @Override
    public boolean dispatchKeyEvent(KeyEvent event) {
        int kc = event.getKeyCode();
        // Never swallow hardware volume keys in game.
        if (kc == KeyEvent.KEYCODE_VOLUME_UP ||
            kc == KeyEvent.KEYCODE_VOLUME_DOWN ||
            kc == KeyEvent.KEYCODE_VOLUME_MUTE) {
            return super.dispatchKeyEvent(event);
        }
        if (kc == KeyEvent.KEYCODE_BACK) {
            if (event.getAction() == KeyEvent.ACTION_DOWN && event.getRepeatCount() == 0) {
                triggerEsc();
            }
            return true;
        }
        if (event.getAction() == KeyEvent.ACTION_DOWN &&
                ((event.getSource() & InputDevice.SOURCE_GAMEPAD) == InputDevice.SOURCE_GAMEPAD ||
                 KeyEvent.isGamepadButton(kc))) {
            try { nativeSetGamepadConnected(1); } catch (Throwable ignored) {}
        }
        return super.dispatchKeyEvent(event);
    }

    @SuppressWarnings("deprecation")
    private void applyImmersive() {
        Window w = getWindow();
        if (w == null) return;
        View decor = w.peekDecorView();
        if (decor == null) return;
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            w.setDecorFitsSystemWindows(false);
            WindowInsetsController c = decor.getWindowInsetsController();
            if (c != null) {
                c.hide(WindowInsets.Type.statusBars() | WindowInsets.Type.navigationBars());
                c.setSystemBarsBehavior(
                        WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
            }
        }
        decor.setSystemUiVisibility(
                View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                        | View.SYSTEM_UI_FLAG_FULLSCREEN
                        | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                        | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                        | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                        | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
    }
}
