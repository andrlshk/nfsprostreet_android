package com.nfsps.online.launcher;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.DashPathEffect;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.Rect;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import java.io.InputStream;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;

/**
 * Fullscreen drag-and-drop HUD layout editor for NFS ProStreet.
 * Top compact bar (never blocks pedals/steering), 100% custom ProStreet styling (zero stock Android widgets),
 * real 192x192 icons from assets/touch_icons/, and Add/Remove panel for optional game buttons.
 */
public final class TouchHudEditorView extends FrameLayout {
    public static final class Slot {
        public final String id;
        public final String title;
        public final float defCx, defCy, defSizeH;
        public final boolean roundedSquare;
        public final boolean optionalInPicker;
        public final boolean defaultEnabled;
        public final boolean isHudElement;
        public final float aspectW; // width / height ratio (1.0f for normal buttons)
        public final int modeMask; // bit0=always, bit1=H-pattern, bit2=seq-btn, bit3=seq-swipe
        public float cx, cy, scale = 1.0f;
        public boolean enabled;
        public final RectF bounds = new RectF();

        Slot(String id, String title, float defCx, float defCy, float defSizeH,
             boolean roundedSquare, int modeMask, boolean defaultEnabled, boolean optionalInPicker) {
            this(id, title, defCx, defCy, defSizeH, roundedSquare, modeMask, defaultEnabled, optionalInPicker, false, 1.0f);
        }

        Slot(String id, String title, float defCx, float defCy, float defSizeH,
             boolean roundedSquare, int modeMask, boolean defaultEnabled, boolean optionalInPicker,
             boolean isHudElement, float aspectW) {
            this.id = id;
            this.title = title;
            this.defCx = defCx;
            this.defCy = defCy;
            this.defSizeH = defSizeH;
            this.roundedSquare = roundedSquare;
            this.modeMask = modeMask;
            this.defaultEnabled = defaultEnabled;
            this.optionalInPicker = optionalInPicker;
            this.isHudElement = isHudElement;
            this.aspectW = aspectW;
            this.cx = defCx;
            this.cy = defCy;
            this.enabled = defaultEnabled;
        }
    }

    private static final int C_ACID = Color.parseColor("#D4FF00");
    private static final int C_CYAN = Color.parseColor("#4CE6FF");
    private static final int C_BLACK = Color.parseColor("#080A0C");
    private static final int C_PANEL = Color.argb(232, 12, 15, 18);
    private static final int C_BORDER = Color.argb(200, 74, 86, 62);

    private final MainActivity act;
    private final int shiftMode;
    private final Runnable onClose;
    private final List<Slot> slots = new ArrayList<>();
    private final Map<String, Slot> byId = new LinkedHashMap<>();
    private final EditorCanvas canvasView;
    private final TextView infoTv;
    private final TextView scaleTv;
    private final ScaleSlider scaleSlider;
    private final FrameLayout pickerOverlay;
    private final LinearLayout pickerList;
    private final TextView toastTv;
    private Slot selected;

    public TouchHudEditorView(Context ctx, MainActivity activity, int shiftMode, Runnable onClose) {
        super(ctx);
        this.act = activity;
        this.shiftMode = shiftMode;
        this.onClose = onClose;

        initSlots();
        loadFromDisk();

        setBackgroundColor(C_BLACK);

        canvasView = new EditorCanvas(ctx);
        addView(canvasView, new LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        // Compact TOP toolbar (keeps bottom driving area 100% clear)
        LinearLayout bar = new LinearLayout(ctx);
        bar.setOrientation(LinearLayout.HORIZONTAL);
        bar.setGravity(Gravity.CENTER_VERTICAL);
        GradientDrawable barBg = new GradientDrawable();
        barBg.setColor(C_PANEL);
        barBg.setStroke(dp(1.5f), C_ACID);
        barBg.setCornerRadius(dp(4));
        bar.setBackground(barBg);
        bar.setPadding(dp(10), dp(6), dp(10), dp(6));

        Typeface tfBold = Typeface.create("sans-serif-condensed", Typeface.BOLD);

        infoTv = new TextView(ctx);
        infoTv.setText("DRAG BUTTONS");
        infoTv.setTextColor(Color.WHITE);
        infoTv.setTypeface(tfBold);
        infoTv.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11);
        infoTv.setSingleLine(true);
        bar.addView(infoTv, new LinearLayout.LayoutParams(dp(130), ViewGroup.LayoutParams.WRAP_CONTENT));

        scaleTv = new TextView(ctx);
        scaleTv.setText("100%");
        scaleTv.setTextColor(C_ACID);
        scaleTv.setTypeface(tfBold);
        scaleTv.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11);
        scaleTv.setGravity(Gravity.CENTER);
        bar.addView(scaleTv, new LinearLayout.LayoutParams(dp(42), ViewGroup.LayoutParams.WRAP_CONTENT));

        scaleSlider = new ScaleSlider(ctx, pct -> {
            if (selected != null) {
                selected.scale = pct / 100f;
                scaleTv.setText(pct + "%");
                updateInfo();
                canvasView.invalidate();
            }
        });
        bar.addView(scaleSlider, new LinearLayout.LayoutParams(dp(120), dp(26)));

        bar.addView(makeBtn("+ / −", false, v -> togglePicker(true)));
        bar.addView(makeBtn("RESET", false, v -> {
            for (Slot s : slots) {
                s.cx = s.defCx;
                s.cy = s.defCy;
                s.scale = 1.0f;
                s.enabled = s.defaultEnabled;
            }
            if (selected != null) {
                scaleSlider.setValue(100);
                scaleTv.setText("100%");
            }
            updateInfo();
            rebuildPickerList();
            canvasView.invalidate();
            showBanner("LAYOUT RESET");
        }));
        bar.addView(makeBtn("SAVE", true, v -> {
            saveToDisk();
            showBanner("HUD SAVED");
            postDelayed(() -> {
                if (onClose != null) onClose.run();
            }, 220);
        }));
        bar.addView(makeBtn("✕", false, v -> {
            if (onClose != null) onClose.run();
        }));

        LayoutParams blp = new LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT,
                Gravity.TOP | Gravity.CENTER_HORIZONTAL);
        blp.topMargin = dp(8);
        addView(bar, blp);

        // Custom ProStreet Add/Remove Buttons Overlay
        pickerOverlay = new FrameLayout(ctx);
        pickerOverlay.setBackgroundColor(Color.argb(170, 0, 0, 0));
        pickerOverlay.setVisibility(GONE);
        pickerOverlay.setOnClickListener(v -> togglePicker(false));

        LinearLayout card = new LinearLayout(ctx);
        card.setOrientation(LinearLayout.VERTICAL);
        GradientDrawable cardBg = new GradientDrawable();
        cardBg.setColor(Color.parseColor("#111519"));
        cardBg.setStroke(dp(2), C_ACID);
        cardBg.setCornerRadius(dp(4));
        card.setBackground(cardBg);
        card.setPadding(dp(16), dp(12), dp(16), dp(12));
        card.setClickable(true);

        LinearLayout hdr = new LinearLayout(ctx);
        hdr.setOrientation(LinearLayout.HORIZONTAL);
        hdr.setGravity(Gravity.CENTER_VERTICAL);
        TextView hTitle = new TextView(ctx);
        hTitle.setText("ADD / REMOVE BUTTONS");
        hTitle.setTextColor(C_ACID);
        hTitle.setTypeface(tfBold);
        hTitle.setTextSize(TypedValue.COMPLEX_UNIT_SP, 14);
        hdr.addView(hTitle, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        hdr.addView(makeBtn("DONE", true, v -> togglePicker(false)));
        card.addView(hdr, new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));

        ScrollView sv = new ScrollView(ctx);
        sv.setVerticalScrollBarEnabled(false);
        pickerList = new LinearLayout(ctx);
        pickerList.setOrientation(LinearLayout.VERTICAL);
        pickerList.setPadding(0, dp(10), 0, 0);
        sv.addView(pickerList);
        card.addView(sv, new LinearLayout.LayoutParams(dp(340), dp(250)));

        pickerOverlay.addView(card, new LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT, Gravity.CENTER));
        addView(pickerOverlay, new LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        // Custom ProStreet inline toast banner (replaces stock Android Toast)
        toastTv = new TextView(ctx);
        toastTv.setTextColor(C_BLACK);
        toastTv.setTypeface(tfBold);
        toastTv.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12);
        toastTv.setPadding(dp(16), dp(7), dp(16), dp(7));
        GradientDrawable tBg = new GradientDrawable();
        tBg.setColor(C_ACID);
        tBg.setCornerRadius(dp(3));
        toastTv.setBackground(tBg);
        toastTv.setVisibility(GONE);
        LayoutParams tlp = new LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT,
                Gravity.TOP | Gravity.CENTER_HORIZONTAL);
        tlp.topMargin = dp(58);
        addView(toastTv, tlp);

        rebuildPickerList();
        if (!slots.isEmpty()) selectSlot(slots.get(0));
    }

    private void showBanner(String msg) {
        toastTv.setText(msg);
        toastTv.setVisibility(VISIBLE);
        toastTv.setAlpha(1f);
        toastTv.animate().alpha(0f).setStartDelay(900).setDuration(300)
                .withEndAction(() -> toastTv.setVisibility(GONE)).start();
    }

    private void togglePicker(boolean show) {
        if (show) rebuildPickerList();
        pickerOverlay.setVisibility(show ? VISIBLE : GONE);
    }

    private void rebuildPickerList() {
        pickerList.removeAllViews();
        Typeface tfBold = Typeface.create("sans-serif-condensed", Typeface.BOLD);
        for (Slot s : slots) {
            if (!s.optionalInPicker) continue;
            LinearLayout row = new LinearLayout(act);
            row.setOrientation(LinearLayout.HORIZONTAL);
            row.setGravity(Gravity.CENTER_VERTICAL);
            GradientDrawable rBg = new GradientDrawable();
            rBg.setColor(s.enabled ? Color.parseColor("#202A12") : Color.parseColor("#181C21"));
            rBg.setStroke(dp(1), s.enabled ? C_ACID : C_BORDER);
            rBg.setCornerRadius(dp(3));
            row.setBackground(rBg);
            row.setPadding(dp(12), dp(8), dp(12), dp(8));
            LinearLayout.LayoutParams rlp = new LinearLayout.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
            rlp.bottomMargin = dp(6);
            row.setLayoutParams(rlp);

            TextView tv = new TextView(act);
            tv.setText(s.title);
            tv.setTextColor(s.enabled ? C_ACID : Color.parseColor("#CDD4DA"));
            tv.setTypeface(tfBold);
            tv.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12);
            row.addView(tv, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

            TextView st = new TextView(act);
            st.setText(s.enabled ? "ON" : "OFF");
            st.setTextColor(s.enabled ? C_BLACK : Color.parseColor("#8A939B"));
            st.setTypeface(tfBold);
            st.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10);
            GradientDrawable pill = new GradientDrawable();
            pill.setColor(s.enabled ? C_ACID : Color.parseColor("#252B31"));
            pill.setCornerRadius(dp(2));
            st.setBackground(pill);
            st.setPadding(dp(10), dp(3), dp(10), dp(3));
            row.addView(st);

            row.setOnClickListener(v -> {
                s.enabled = !s.enabled;
                if (s.enabled) selectSlot(s);
                rebuildPickerList();
                canvasView.invalidate();
            });
            pickerList.addView(row);
        }
    }

    private View makeBtn(String text, boolean accent, OnClickListener clk) {
        TextView tv = new TextView(act);
        tv.setText(text);
        tv.setTextColor(accent ? C_BLACK : Color.WHITE);
        GradientDrawable gd = new GradientDrawable();
        gd.setColor(accent ? C_ACID : Color.parseColor("#22272D"));
        gd.setStroke(dp(1), accent ? C_ACID : Color.parseColor("#47515A"));
        gd.setCornerRadius(dp(3));
        tv.setBackground(gd);
        tv.setTypeface(Typeface.create("sans-serif-condensed", Typeface.BOLD));
        tv.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11);
        tv.setPadding(dp(10), dp(5), dp(10), dp(5));
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.leftMargin = dp(6);
        tv.setLayoutParams(lp);
        tv.setOnClickListener(clk);
        return tv;
    }

    private int dp(float v) {
        return Math.round(TypedValue.applyDimension(
                TypedValue.COMPLEX_UNIT_DIP, v, getResources().getDisplayMetrics()));
    }

    private void addSlot(String id, String title, float cx, float cy, float sh,
                         boolean sq, int mask, boolean defEn, boolean optPicker) {
        Slot s = new Slot(id, title, cx, cy, sh, sq, mask, defEn, optPicker);
        slots.add(s);
        byId.put(id, s);
    }

    private void initSlots() {
        // In-game FEng HUD elements (drawn behind touch buttons, saved as hud=<name>,<dx>,<dy>)
        // Real ProStreet calibrated anchors from vc202 2400x1080 screenshot:
        //   Minimap = (0.120, 0.780), Speedometer cluster = (0.810, 0.920).
        Slot mm = new Slot("hud_minimap", "MINIMAP", 0.120f, 0.780f, 0.22f, true, 1, true, false, true, 1.05f);
        Slot tc = new Slot("hud_tach",    "SPEEDO",  0.810f, 0.920f, 0.24f, true, 1, true, false, true, 1.10f);
        Slot fp = new Slot("hud_fps",     "FPS",     0.915f, 0.095f, 0.105f, true, 1, true, false, true, 1.75f);
        slots.add(mm); byId.put(mm.id, mm);
        slots.add(tc); byId.put(tc.id, tc);
        slots.add(fp); byId.put(fp.id, fp);

        // Core driving (always ON)
        addSlot("left",      "STEER LEFT",  0.075f, 0.83f,  0.20f,  false, 1, true,  false);
        addSlot("right",     "STEER RIGHT", 0.190f, 0.83f,  0.20f,  false, 1, true,  false);
        addSlot("brake",     "BRAKE",       0.795f, 0.85f,  0.18f,  false, 1, true,  false);
        addSlot("gas",       "GAS",         0.920f, 0.80f,  0.22f,  false, 1, true,  false);
        addSlot("pause",     "PAUSE / ESC", 0.042f, 0.085f, 0.11f,  false, 1, true,  true);
        addSlot("handbrake", "HANDBRAKE",   0.705f, 0.87f,  0.135f, false, 1, true,  true);
        addSlot("clutch",    "CLUTCH",      0.615f, 0.87f,  0.135f, false, 1, true,  true);
        addSlot("nitro",     "NITRO (N2O)", 0.920f, 0.47f,  0.13f,  false, 1, true,  true);
        // Utility (default ON)
        addSlot("cam_change", "CAMERA",     0.945f, 0.10f,  0.105f, false, 1, true,  true);
        addSlot("reset_car",  "RESET CAR",  0.865f, 0.10f,  0.105f, false, 1, true,  true);
        // Extra ProStreet actions (default OFF — add from + / − menu)
        addSlot("lookback",           "LOOK BACK",          0.785f, 0.10f,  0.105f, false, 1, false, true);
        addSlot("toggle_minimap",     "TOGGLE MINIMAP",     0.120f, 0.085f, 0.095f, false, 1, false, true);
        addSlot("toggle_bestline",    "TOGGLE BEST LINE",   0.195f, 0.085f, 0.095f, false, 1, false, true);
        addSlot("toggle_arrows",      "TOGGLE ARROWS",      0.270f, 0.085f, 0.095f, false, 1, false, true);
        addSlot("toggle_leaderboard", "TOGGLE STANDINGS",   0.345f, 0.085f, 0.095f, false, 1, false, true);
        // Sequential buttons (mode == 2)
        addSlot("shift_down", "SHIFT DOWN", 0.800f, 0.61f,  0.135f, false, 4, true, false);
        addSlot("shift_up",   "SHIFT UP",   0.800f, 0.44f,  0.135f, false, 4, true, false);
        // Sequential swipe (mode == 3)
        addSlot("swipe_shift", "SWIPE SHIFT", 0.810f, 0.52f, 0.22f, true,  8, true, false);
        // H-pattern manual (mode == 1)
        addSlot("gear_r", "GEAR R", 0.720f, 0.36f, 0.105f, true, 2, true, false);
        addSlot("gear_n", "GEAR N", 0.785f, 0.36f, 0.105f, true, 2, true, false);
        addSlot("gear_1", "GEAR 1", 0.720f, 0.49f, 0.105f, true, 2, true, false);
        addSlot("gear_2", "GEAR 2", 0.785f, 0.49f, 0.105f, true, 2, true, false);
        addSlot("gear_3", "GEAR 3", 0.850f, 0.49f, 0.105f, true, 2, true, false);
        addSlot("gear_4", "GEAR 4", 0.720f, 0.62f, 0.105f, true, 2, true, false);
        addSlot("gear_5", "GEAR 5", 0.785f, 0.62f, 0.105f, true, 2, true, false);
        addSlot("gear_6", "GEAR 6", 0.850f, 0.62f, 0.105f, true, 2, true, false);
    }

    private boolean isVisible(Slot s) {
        if (!s.enabled) return false;
        if ((s.modeMask & 1) != 0) return true;
        if (shiftMode == 1 && (s.modeMask & 2) != 0) return true;
        if (shiftMode == 2 && (s.modeMask & 4) != 0) return true;
        if (shiftMode == 3 && (s.modeMask & 8) != 0) return true;
        return false;
    }

    private void loadFromDisk() {
        String txt = act.loadTouchLayout();
        if (txt == null || txt.isEmpty()) return;
        for (String line : txt.split("\n")) {
            String t = line.trim();
            if (t.startsWith("btn=")) {
                String[] p = t.substring(4).split(",");
                if (p.length >= 4) {
                    Slot s = byId.get(p[0].trim());
                    if (s != null) {
                        try {
                            s.cx = Math.max(0.03f, Math.min(0.97f, Float.parseFloat(p[1]) / 10000f));
                            s.cy = Math.max(0.05f, Math.min(0.95f, Float.parseFloat(p[2]) / 10000f));
                            s.scale = Math.max(0.5f, Math.min(2.0f, Float.parseFloat(p[3]) / 1000f));
                        } catch (Throwable ignored) {}
                    }
                }
            } else if (t.startsWith("vis=")) {
                String[] p = t.substring(4).split(",");
                if (p.length >= 2) {
                    Slot s = byId.get(p[0].trim());
                    if (s != null && !s.isHudElement) s.enabled = "1".equals(p[1].trim());
                }
            } else if (t.startsWith("hud_abs=")) {
                String[] p = t.substring(8).split(",");
                if (p.length >= 3) {
                    Slot s = byId.get("hud_" + p[0].trim());
                    if (s != null) {
                        try {
                            s.cx = Math.max(0.05f, Math.min(0.95f, Float.parseFloat(p[1]) / 10000f));
                            s.cy = Math.max(0.08f, Math.min(0.95f, Float.parseFloat(p[2]) / 10000f));
                        } catch (Throwable ignored) {}
                    }
                }
            } else if (t.startsWith("hud=")) {
                String[] p = t.substring(4).split(",");
                if (p.length >= 3) {
                    Slot s = byId.get("hud_" + p[0].trim());
                    if (s != null) {
                        try {
                            float dx = Float.parseFloat(p[1]) / 10000f;
                            float dy = Float.parseFloat(p[2]) / 10000f;
                            s.cx = Math.max(0.05f, Math.min(0.95f, s.defCx + dx));
                            s.cy = Math.max(0.08f, Math.min(0.95f, s.defCy + dy));
                        } catch (Throwable ignored) {}
                    }
                }
            }
        }
    }

    private void saveToDisk() {
        StringBuilder sb = new StringBuilder();
        for (Slot s : slots) {
            if (s.isHudElement) {
                String key = s.id.substring(4); // strip "hud_"
                sb.append(String.format(Locale.US, "hud_abs=%s,%d,%d\n",
                        key,
                        Math.round(s.cx * 10000f),
                        Math.round(s.cy * 10000f)));
                continue;
            }
            sb.append(String.format(Locale.US, "btn=%s,%d,%d,%d\n",
                    s.id,
                    Math.round(s.cx * 10000f),
                    Math.round(s.cy * 10000f),
                    Math.round(s.scale * 1000f)));
            sb.append(String.format(Locale.US, "vis=%s,%d\n", s.id, s.enabled ? 1 : 0));
        }
        act.saveTouchLayout(sb.toString());
    }

    private void selectSlot(Slot s) {
        selected = s;
        if (s != null) {
            int pct = Math.round(s.scale * 100f);
            scaleSlider.setValue(pct);
            scaleTv.setText(pct + "%");
        }
        updateInfo();
        canvasView.invalidate();
    }

    private void updateInfo() {
        if (selected == null) {
            infoTv.setText("DRAG BUTTONS");
        } else {
            infoTv.setText(String.format(Locale.US, "%s (%d,%d)",
                    selected.id.toUpperCase(Locale.US),
                    Math.round(selected.cx * 100f),
                    Math.round(selected.cy * 100f)));
        }
    }

    private interface ScaleListener { void onChanged(int val); }

    /** Custom ProStreet horizontal slider (50%..200%, zero stock Android SeekBar). */
    private final class ScaleSlider extends View {
        private final ScaleListener cb;
        private int val = 100;
        private final Paint track = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint fill = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint thumb = new Paint(Paint.ANTI_ALIAS_FLAG);

        ScaleSlider(Context c, ScaleListener cb) {
            super(c);
            this.cb = cb;
            track.setColor(Color.parseColor("#2A3138"));
            fill.setColor(C_ACID);
            thumb.setColor(Color.WHITE);
        }

        void setValue(int v) {
            val = Math.max(50, Math.min(200, v));
            invalidate();
        }

        @Override protected void onDraw(Canvas c) {
            int w = getWidth(), h = getHeight();
            float cy = h * 0.5f, pad = dp(6);
            float t = (val - 50f) / 150f;
            float x = pad + t * (w - pad * 2f);
            c.drawRect(pad, cy - dp(2.5f), w - pad, cy + dp(2.5f), track);
            c.drawRect(pad, cy - dp(2.5f), x, cy + dp(2.5f), fill);
            Path p = new Path();
            p.moveTo(x - dp(4), cy - dp(8));
            p.lineTo(x + dp(6), cy - dp(8));
            p.lineTo(x + dp(4), cy + dp(8));
            p.lineTo(x - dp(6), cy + dp(8));
            p.close();
            c.drawPath(p, thumb);
        }

        @Override public boolean onTouchEvent(MotionEvent ev) {
            if (ev.getActionMasked() == MotionEvent.ACTION_DOWN || ev.getActionMasked() == MotionEvent.ACTION_MOVE) {
                float pad = dp(6);
                float t = Math.max(0f, Math.min(1f, (ev.getX() - pad) / Math.max(1f, getWidth() - pad * 2f)));
                int nv = Math.round(50f + t * 150f);
                if (nv != val) {
                    val = nv;
                    if (cb != null) cb.onChanged(val);
                    invalidate();
                }
                return true;
            }
            return true;
        }
    }

    private final class EditorCanvas extends View {
        private final Paint grid = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint stroke = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint dash = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint bmpPaint = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
        private final Paint dim = new Paint();
        private final Paint hudFill = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint hudLabel = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint hudSub = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Map<String, Bitmap> icons = new HashMap<>();
        private Bitmap bgBmp;
        private boolean dragging = false;
        private float dx0, dy0, ocx, ocy;

        EditorCanvas(Context c) {
            super(c);
            grid.setColor(Color.argb(38, 255, 255, 255));
            grid.setStrokeWidth(1f);
            dim.setColor(Color.argb(150, 8, 10, 14));
            dash.setStyle(Paint.Style.STROKE);
            dash.setColor(Color.argb(145, 76, 230, 255));
            dash.setStrokeWidth(dp(1.5f));
            dash.setPathEffect(new DashPathEffect(new float[]{dp(6), dp(6)}, 0));
            hudFill.setColor(Color.argb(120, 12, 24, 30));
            hudLabel.setColor(C_CYAN);
            hudLabel.setTypeface(Typeface.create("sans-serif-condensed", Typeface.BOLD));
            hudLabel.setTextAlign(Paint.Align.CENTER);
            hudLabel.setTextSize(dp(12));
            hudSub.setColor(Color.argb(190, 210, 224, 232));
            hudSub.setTypeface(Typeface.create("sans-serif-condensed", Typeface.BOLD));
            hudSub.setTextAlign(Paint.Align.CENTER);
            hudSub.setTextSize(dp(9));
            try (InputStream is = c.getAssets().open("bg_prostreet.jpg")) {
                bgBmp = BitmapFactory.decodeStream(is);
            } catch (Throwable ignored) {}
            for (Slot s : slots) {
                try (InputStream is = c.getAssets().open("touch_icons/" + s.id + ".png")) {
                    Bitmap b = BitmapFactory.decodeStream(is);
                    if (b != null) icons.put(s.id, b);
                } catch (Throwable ignored) {}
            }
        }

        @Override protected void onDraw(Canvas c) {
            int w = getWidth(), h = getHeight();
            if (w <= 0 || h <= 0) return;

            if (bgBmp != null) {
                float scale = Math.max((float) w / bgBmp.getWidth(), (float) h / bgBmp.getHeight());
                int dw = Math.round(bgBmp.getWidth() * scale);
                int dh = Math.round(bgBmp.getHeight() * scale);
                int ox = (w - dw) / 2, oy = (h - dh) / 2;
                c.drawBitmap(bgBmp, null, new Rect(ox, oy, ox + dw, oy + dh), bmpPaint);
                c.drawRect(0, 0, w, h, dim);
            } else {
                c.drawColor(C_BLACK);
            }

            for (int i = 1; i < 10; i++) {
                float gx = w * i / 10f, gy = h * i / 10f;
                c.drawLine(gx, 0, gx, h, grid);
                c.drawLine(0, gy, w, gy, grid);
            }

            Slot gas = byId.get("gas");
            Slot nitro = byId.get("nitro");
            if (gas != null && nitro != null && isVisible(gas) && isVisible(nitro)) {
                c.drawLine(gas.cx * w, gas.cy * h, nitro.cx * w, nitro.cy * h, dash);
            }

            for (Slot s : slots) {
                if (!isVisible(s)) continue;
                float sh = s.defSizeH * (s.isHudElement ? 1.0f : s.scale) * h;
                float sw = sh * s.aspectW;
                float left = s.cx * w - sw * 0.5f;
                float top = s.cy * h - sh * 0.5f;
                s.bounds.set(left, top, left + sw, top + sh);

                if (s.isHudElement) {
                    if ("hud_fps".equals(s.id)) {
                        Paint fpsBg = new Paint();
                        fpsBg.setColor(Color.argb(238, 10, 10, 10));
                        c.drawRect(s.bounds, fpsBg);
                        Paint bar = new Paint();
                        bar.setColor(C_ACID);
                        c.drawRect(left, top, left + dp(6), top + sh, bar);
                        c.drawRect(left, top, left + sw, top + dp(2), bar);
                        stroke.setStyle(Paint.Style.STROKE);
                        stroke.setStrokeWidth(s == selected ? dp(2.5f) : dp(1.5f));
                        stroke.setColor(s == selected ? C_ACID : Color.parseColor("#0A0A0A"));
                        c.drawRect(s.bounds, stroke);
                        Paint fpNum = new Paint(Paint.ANTI_ALIAS_FLAG);
                        fpNum.setColor(C_ACID);
                        fpNum.setTypeface(Typeface.create("sans-serif-condensed", Typeface.BOLD));
                        fpNum.setTextSize(sh * 0.46f);
                        fpNum.setTextAlign(Paint.Align.CENTER);
                        c.drawText("84 FPS", s.bounds.centerX() + dp(3), s.bounds.centerY() + sh * 0.08f, fpNum);
                        Paint fpSub = new Paint(Paint.ANTI_ALIAS_FLAG);
                        fpSub.setColor(Color.parseColor("#E3E4E1"));
                        fpSub.setTypeface(Typeface.create("sans-serif-condensed", Typeface.BOLD));
                        fpSub.setTextSize(sh * 0.20f);
                        fpSub.setTextAlign(Paint.Align.CENTER);
                        c.drawText("G:0.0 C:0.5 68C", s.bounds.centerX() + dp(3), top + sh - dp(5), fpSub);
                        continue;
                    }
                    c.drawRect(s.bounds, hudFill);
                    stroke.setStyle(Paint.Style.STROKE);
                    stroke.setStrokeWidth(s == selected ? dp(2.5f) : dp(1.5f));
                    stroke.setColor(s == selected ? C_ACID : C_CYAN);
                    c.drawRect(s.bounds, stroke);
                    float tabH = dp(16);
                    Paint tabP = new Paint();
                    tabP.setColor(s == selected ? C_ACID : C_CYAN);
                    c.drawRect(left, top, left + sw, top + tabH, tabP);
                    Paint tabTxt = new Paint(Paint.ANTI_ALIAS_FLAG);
                    tabTxt.setColor(C_BLACK);
                    tabTxt.setTypeface(Typeface.create("sans-serif-condensed", Typeface.BOLD));
                    tabTxt.setTextSize(dp(9));
                    tabTxt.setTextAlign(Paint.Align.CENTER);
                    c.drawText("DRAG " + s.title, s.bounds.centerX(), top + tabH - dp(4), tabTxt);
                    c.drawText(s.title, s.bounds.centerX(), s.bounds.centerY() + dp(4), hudLabel);
                    int dxPct = Math.round((s.cx - s.defCx) * 100f);
                    int dyPct = Math.round((s.cy - s.defCy) * 100f);
                    c.drawText(String.format(Locale.US, "Δ %+d%%,%+d%%", dxPct, dyPct),
                            s.bounds.centerX(), s.bounds.centerY() + dp(18), hudSub);
                    continue;
                }

                Bitmap bmp = icons.get(s.id);
                if (bmp != null) {
                    c.drawBitmap(bmp, null, s.bounds, bmpPaint);
                }
                if (s == selected) {
                    stroke.setStyle(Paint.Style.STROKE);
                    stroke.setStrokeWidth(dp(2.5f));
                    stroke.setColor(C_ACID);
                    if (s.roundedSquare) {
                        c.drawRoundRect(s.bounds, sh * 0.18f, sh * 0.18f, stroke);
                    } else {
                        c.drawCircle(s.bounds.centerX(), s.bounds.centerY(), sw * 0.5f, stroke);
                    }
                }
            }
        }

        @Override public boolean onTouchEvent(MotionEvent ev) {
            int w = getWidth(), h = getHeight();
            if (w <= 0 || h <= 0) return true;
            float x = ev.getX(), y = ev.getY();
            switch (ev.getActionMasked()) {
                case MotionEvent.ACTION_DOWN:
                    for (int i = slots.size() - 1; i >= 0; i--) {
                        Slot s = slots.get(i);
                        if (!isVisible(s)) continue;
                        if (s.bounds.contains(x, y)) {
                            selectSlot(s);
                            dragging = true;
                            dx0 = x; dy0 = y;
                            ocx = s.cx; ocy = s.cy;
                            return true;
                        }
                    }
                    break;
                case MotionEvent.ACTION_MOVE:
                    if (dragging && selected != null) {
                        selected.cx = Math.max(0.03f, Math.min(0.97f, ocx + (x - dx0) / w));
                        selected.cy = Math.max(0.05f, Math.min(0.93f, ocy + (y - dy0) / h));
                        updateInfo();
                        invalidate();
                        return true;
                    }
                    break;
                case MotionEvent.ACTION_UP:
                case MotionEvent.ACTION_CANCEL:
                    dragging = false;
                    return true;
            }
            return true;
        }
    }
}
