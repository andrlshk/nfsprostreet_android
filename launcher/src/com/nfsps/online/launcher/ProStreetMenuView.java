package com.nfsps.online.launcher;

import android.animation.ValueAnimator;
import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.Rect;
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
import java.util.List;

/**
 * Authentic Need for Speed ProStreet (2007) menu launcher UI.
 * Matches the original print-graphic visual language:
 * - Solid #000000 sharp header bars with bold condensed white uppercase text
 * - Matte light-grey #E2E3E0 sharp 0dp panels with thick solid #0A0A0A borders
 * - Flat #C2D100 acid lime-yellow active row + right-pointing black notch triangle
 * - Horizontal #C0C2BE hairline dividers, zero rounded corners, zero dark glass
 * - Bright car-free ProStreet studio/asphalt/graffiti-monolith background (assets/bg_prostreet.jpg)
 * - 100% custom widgets (zero stock Android SeekBar / AlertDialog / Toast)
 */
public final class ProStreetMenuView extends FrameLayout {
    private static final int C_INK      = Color.parseColor("#0A0A0A");
    private static final int C_PAPER    = Color.parseColor("#E3E4E1");
    private static final int C_PAPER_DK = Color.parseColor("#D4D6D2");
    private static final int C_LINE     = Color.parseColor("#BCBFBA");
    private static final int C_LIME     = Color.parseColor("#C2D100");
    private static final int C_TEXT     = Color.parseColor("#181917");
    private static final int C_DIM      = Color.parseColor("#5C5F5A");
    private static final int C_WHITE    = Color.parseColor("#F5F6F3");
    private static final int C_RED      = Color.parseColor("#C42626");

    private static final String[] MENU_IDS = {
            "play", "graphics", "controls", "language", "audio", "files", "updates", "feedback"
    };

    private final MainActivity act;
    private final Typeface tfBold = Typeface.create("sans-serif-condensed", Typeface.BOLD);
    private final Typeface tfReg  = Typeface.create("sans-serif-condensed", Typeface.NORMAL);
    private final BgView bgView;
    private TextView menuHeader;
    private LinearLayout menuList;
    private FrameLayout rightHolder;
    private ScrollView currentScroll;
    private TextView statusTitle;
    private TextView statusSub;
    private TextView bannerTv;
    private FrameLayout crashModalOverlay;

    private int selectedIdx = 0;
    private boolean panelOpen = true;
    private String lastUpdateMsg = null;
    private String lastUpdateUrl = "";
    private boolean updateAvailable = false;
    private boolean autoUpdateChecked = false;

    public ProStreetMenuView(Context ctx, MainActivity activity) {
        super(ctx);
        this.act = activity;
        setBackgroundColor(Color.parseColor("#BFC3C6"));

        bgView = new BgView(ctx);
        addView(bgView, new LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        buildLayout();
        renderMenuList();
        renderRightPanel(MENU_IDS[selectedIdx], 0);
        checkUpdatesSilentlyOnce();
    }

    public boolean handleBack() {
        if (crashModalOverlay != null && crashModalOverlay.getVisibility() == VISIBLE) {
            crashModalOverlay.setVisibility(GONE);
            return true;
        }
        if (panelOpen) {
            panelOpen = false;
            if (rightHolder != null) rightHolder.setVisibility(GONE);
            renderMenuList();
            return true;
        }
        return false;
    }

    public void setAnimRunning(boolean running) {
        bgView.setRunning(running);
    }

    public void refreshStatus() {
        if (statusTitle == null || statusSub == null) return;
        boolean ok = act.hasStoragePermission() && act.isGameDataReady();
        statusTitle.setText(ok ? "READY" : (!act.hasStoragePermission() ? "STORAGE REQ" : "MISSING nfs.exe"));
        statusTitle.setTextColor(ok ? C_INK : C_RED);
        statusSub.setText(act.getRealVersionName() + " · VC " + act.getRealVersionCode());
    }

    private void showBanner(String msg) {
        if (bannerTv == null) return;
        bannerTv.setText(msg);
        bannerTv.setVisibility(VISIBLE);
        bannerTv.setAlpha(1f);
        bannerTv.animate().cancel();
        bannerTv.animate().alpha(0f).setStartDelay(1500).setDuration(300)
                .withEndAction(() -> bannerTv.setVisibility(GONE)).start();
    }

    private GradientDrawable sharpBox(int fillColor, int borderColor, float borderDp) {
        GradientDrawable gd = new GradientDrawable();
        gd.setColor(fillColor);
        gd.setCornerRadius(0f);
        if (borderDp > 0f) gd.setStroke(dp(borderDp), borderColor);
        return gd;
    }

    private void buildLayout() {
        while (getChildCount() > 1) removeViewAt(1);

        LinearLayout root = new LinearLayout(act);
        root.setOrientation(LinearLayout.HORIZONTAL);
        root.setPadding(dp(26), dp(22), dp(26), dp(18));

        // LEFT: Black header strip + crisp #E3E4E1 bordered menu box + bottom status badge
        LinearLayout leftCol = new LinearLayout(act);
        leftCol.setOrientation(LinearLayout.VERTICAL);
        LinearLayout.LayoutParams llp = new LinearLayout.LayoutParams(
                dp(232), ViewGroup.LayoutParams.MATCH_PARENT);
        llp.rightMargin = dp(14);
        leftCol.setLayoutParams(llp);

        menuHeader = new TextView(act);
        menuHeader.setText(act.i18n().t("title"));
        menuHeader.setTextColor(C_WHITE);
        menuHeader.setTypeface(tfBold);
        menuHeader.setTextSize(TypedValue.COMPLEX_UNIT_SP, 16);
        menuHeader.setLetterSpacing(0.05f);
        menuHeader.setBackgroundColor(C_INK);
        menuHeader.setPadding(dp(12), dp(6), dp(14), dp(6));
        LinearLayout.LayoutParams hlp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        hlp.bottomMargin = dp(10);
        leftCol.addView(menuHeader, hlp);

        // Main menu container: flat matte #E3E4E1 + thick 3dp solid black border (matches original)
        FrameLayout menuFrame = new FrameLayout(act);
        menuFrame.setBackground(sharpBox(C_PAPER, C_INK, 3f));
        menuFrame.setPadding(dp(3), dp(3), dp(3), dp(3));

        ScrollView menuScroll = new ScrollView(act);
        menuScroll.setVerticalScrollBarEnabled(false);
        menuList = new LinearLayout(act);
        menuList.setOrientation(LinearLayout.VERTICAL);
        menuScroll.addView(menuList);
        menuFrame.addView(menuScroll, new LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));

        leftCol.addView(menuFrame, new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));

        // Flexible spacer pushing the ProStreet-style mini status plaque to the bottom
        View spacer = new View(act);
        leftCol.addView(spacer, new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f));

        // Bottom-left plaque (mirrors the original track info box with black bar icon block)
        LinearLayout plaque = new LinearLayout(act);
        plaque.setOrientation(LinearLayout.HORIZONTAL);
        plaque.setBackground(sharpBox(C_PAPER, C_INK, 2.5f));
        plaque.setGravity(Gravity.CENTER_VERTICAL);

        View eqBlock = new EqIconView(act);
        plaque.addView(eqBlock, new LinearLayout.LayoutParams(dp(42), dp(42)));

        LinearLayout pTxt = new LinearLayout(act);
        pTxt.setOrientation(LinearLayout.VERTICAL);
        pTxt.setPadding(dp(9), dp(4), dp(9), dp(4));
        statusTitle = new TextView(act);
        statusTitle.setTypeface(tfBold);
        statusTitle.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12);
        statusTitle.setLetterSpacing(0.04f);
        pTxt.addView(statusTitle);
        statusSub = new TextView(act);
        statusSub.setTextColor(C_DIM);
        statusSub.setTypeface(tfReg);
        statusSub.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10);
        pTxt.addView(statusSub);
        plaque.addView(pTxt, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        refreshStatus();

        LinearLayout.LayoutParams plp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        plp.topMargin = dp(8);
        leftCol.addView(plaque, plp);

        root.addView(leftCol);

        // RIGHT: Sharp ProStreet submenu / settings box aligned directly beside the menu box
        rightHolder = new FrameLayout(act);
        LinearLayout.LayoutParams rlp = new LinearLayout.LayoutParams(
                0, ViewGroup.LayoutParams.MATCH_PARENT, 1f);
        rlp.topMargin = dp(38); // align top with main menu box below black header bar
        rightHolder.setLayoutParams(rlp);
        root.addView(rightHolder);

        addView(root, new LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        // Custom inline banner (replaces stock Android Toast)
        bannerTv = new TextView(act);
        bannerTv.setTextColor(C_INK);
        bannerTv.setTypeface(tfBold);
        bannerTv.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12);
        bannerTv.setPadding(dp(18), dp(8), dp(18), dp(8));
        bannerTv.setBackground(sharpBox(C_LIME, C_INK, 2.5f));
        bannerTv.setVisibility(GONE);
        LayoutParams blp = new LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT,
                Gravity.BOTTOM | Gravity.CENTER_HORIZONTAL);
        blp.bottomMargin = dp(16);
        addView(bannerTv, blp);

        // Custom Crash / Abnormal Exit modal holder
        crashModalOverlay = new FrameLayout(act);
        crashModalOverlay.setBackgroundColor(Color.argb(170, 0, 0, 0));
        crashModalOverlay.setVisibility(GONE);
        crashModalOverlay.setClickable(true);
        addView(crashModalOverlay, new LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
    }

    private String menuLabel(String id) {
        LauncherI18n l = act.i18n();
        switch (id) {
            case "play":     return l.t("play");
            case "graphics": return l.t("graphics");
            case "controls": return l.t("controls");
            case "language": return l.t("language");
            case "audio":    return l.t("audio");
            case "files":    return l.t("files");
            case "updates":  return l.t("updates") + (updateAvailable ? "  • NEW" : "");
            case "feedback": return l.t("feedback");
            default:         return id.toUpperCase();
        }
    }

    private void renderMenuList() {
        if (menuHeader != null) {
            menuHeader.setText(act.i18n().t("title"));
        }
        menuList.removeAllViews();
        for (int i = 0; i < MENU_IDS.length; i++) {
            final int idx = i;
            final String id = MENU_IDS[i];
            final boolean sel = (i == selectedIdx) && panelOpen;
            final boolean showDiv = (i < MENU_IDS.length - 1);
            MenuRowButton btn = new MenuRowButton(act, menuLabel(id), sel, showDiv);
            LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT, dp(33));
            btn.setLayoutParams(lp);
            btn.setOnClickListener(v -> {
                if (selectedIdx == idx && panelOpen) {
                    panelOpen = false;
                    rightHolder.setVisibility(GONE);
                    renderMenuList();
                } else {
                    selectedIdx = idx;
                    panelOpen = true;
                    rightHolder.setVisibility(VISIBLE);
                    renderMenuList();
                    renderRightPanel(id, 0);
                }
            });
            menuList.addView(btn);
        }
    }

    public void reloadCurrentPanel() {
        if (!panelOpen) return;
        int sy = (currentScroll != null) ? currentScroll.getScrollY() : 0;
        renderRightPanel(MENU_IDS[selectedIdx], sy);
    }

    private void renderRightPanel(String id, int restoreScrollY) {
        rightHolder.removeAllViews();
        if (!panelOpen) {
            rightHolder.setVisibility(GONE);
            return;
        }
        rightHolder.setVisibility(VISIBLE);

        // Outer sharp #E3E4E1 box with thick 3dp solid black border (exact ProStreet submenu style)
        LinearLayout outer = new LinearLayout(act);
        outer.setOrientation(LinearLayout.VERTICAL);
        outer.setBackground(sharpBox(C_PAPER, C_INK, 3f));

        // Solid black header bar with white condensed title + crisp square close button
        LinearLayout topBar = new LinearLayout(act);
        topBar.setOrientation(LinearLayout.HORIZONTAL);
        topBar.setGravity(Gravity.CENTER_VERTICAL);
        topBar.setBackgroundColor(C_INK);
        topBar.setPadding(dp(14), dp(6), dp(8), dp(6));

        TextView title = new TextView(act);
        title.setText(menuLabel(id));
        title.setTextColor(C_WHITE);
        title.setTypeface(tfBold);
        title.setTextSize(TypedValue.COMPLEX_UNIT_SP, 15);
        title.setLetterSpacing(0.05f);
        topBar.addView(title, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        TextView closeBtn = new TextView(act);
        closeBtn.setText("✕");
        closeBtn.setTextColor(C_INK);
        closeBtn.setTypeface(tfBold);
        closeBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12);
        closeBtn.setGravity(Gravity.CENTER);
        closeBtn.setBackgroundColor(C_LIME);
        closeBtn.setPadding(dp(10), dp(2), dp(10), dp(2));
        closeBtn.setOnClickListener(v -> {
            panelOpen = false;
            rightHolder.setVisibility(GONE);
            renderMenuList();
        });
        topBar.addView(closeBtn);
        outer.addView(topBar);

        ScrollView sv = new ScrollView(act);
        sv.setVerticalScrollBarEnabled(false);
        LinearLayout body = new LinearLayout(act);
        body.setOrientation(LinearLayout.VERTICAL);
        body.setPadding(dp(10), dp(8), dp(10), dp(10));
        sv.addView(body);
        currentScroll = sv;
        outer.addView(sv, new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f));

        switch (id) {
            case "play":     buildPlayPanel(body); break;
            case "graphics": buildGraphicsPanel(body); break;
            case "controls": buildControlsPanel(body); break;
            case "language": buildLanguagePanel(body); break;
            case "audio":    buildAudioPanel(body); break;
            case "files":    buildFilesPanel(body); break;
            case "updates":  buildUpdatesPanel(body); break;
            case "feedback": buildFeedbackPanel(body); break;
        }

        rightHolder.addView(outer, new LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        if (restoreScrollY > 0) {
            sv.post(() -> sv.scrollTo(0, restoreScrollY));
        }
    }

    private void buildPlayPanel(LinearLayout p) {
        addInfoRow(p, "BUILD", act.getRealVersionName() + " (VC " + act.getRealVersionCode() + ")");
        addInfoRow(p, "DRIVER", act.getActiveDriver());
        addInfoRow(p, "TRANSMISSION", shiftModeName(act.getRtCfg("shift_mode", "2")));
        addInfoRow(p, "GAME LANGUAGE", LauncherI18n.gameLangDisplayName(act.getRtCfg("game_lang", "English")));

        if (!act.hasStoragePermission()) {
            addActionRow(p, "GRANT STORAGE ACCESS", true, v -> act.requestStoragePermission());
        }
        addActionRow(p, act.i18n().t("hint_launch"), true, v -> act.launchGame());
        addActionRow(p, act.i18n().t("hud_editor"), false, v -> act.openHudEditor());
    }

    private void buildGraphicsPanel(LinearLayout p) {
        LauncherI18n l = act.i18n();
        addSubHeader(p, l.t("drv_hdr"));
        String curDrv = act.getActiveDriver();
        List<String> drvs = act.listAvailableDrivers();
        for (String d : drvs) {
            String label = "system".equals(d) ? l.t("drv_sys")
                    : ("libvulkan_freedreno.so".equals(d) ? "TURNIP MESA 27 (ADRENO 6xx-7xx)"
                    : ("libvulkan_freedreno_gen8.so".equals(d) ? "TURNIP GEN8 V17 (ADRENO 8xx)" : d));
            addChoiceRow(p, label, d.equals(curDrv), v -> {
                act.setActiveDriver(d);
                reloadCurrentPanel();
            });
        }
        addActionRow(p, l.t("drv_import"), false, v -> act.pickCustomDriver());

        addSubHeader(p, "RESOLUTION (EXACT SCREEN AR)");
        int natW = 2400, natH = 1080;
        try {
            android.util.DisplayMetrics dm = new android.util.DisplayMetrics();
            if (android.os.Build.VERSION.SDK_INT >= android.os.Build.VERSION_CODES.R) {
                android.graphics.Rect b = act.getWindowManager().getMaximumWindowMetrics().getBounds();
                natW = b.width();
                natH = b.height();
            } else {
                act.getWindowManager().getDefaultDisplay().getRealMetrics(dm);
                natW = dm.widthPixels;
                natH = dm.heightPixels;
            }
            if (natH > natW) { int t = natW; natW = natH; natH = t; }
        } catch (Throwable ignored) {}
        String curRw = act.getRtCfg("render_w", "0");
        String curRh = act.getRtCfg("render_h", "0");
        boolean isAuto = "0".equals(curRw) || "0".equals(curRh) || curRw.isEmpty() || curRh.isEmpty();
        addChoiceRow(p, "AUTO (" + natW + "x" + natH + ")", isAuto, v -> {
            act.setRtCfg("render_w", "0");
            act.setRtCfg("render_h", "0");
            reloadCurrentPanel();
        });
        int[] refH = {480, 540, 600, 648, 720, 810, 960, 1080};
        double ar = (double) natW / (double) natH;
        double hs = (natH > 480) ? ((double) (natH - 480) / (1080.0 - 480.0)) : 0.0;
        int prevW = -1, prevH = -1;
        for (int i = 0; i < refH.length; i++) {
            int h = (i == refH.length - 1 || natH <= 480) ? natH
                    : (i == 0 ? 480 : (((int) Math.round(480.0 + (refH[i] - 480) * hs)) & ~1));
            int w = (i == refH.length - 1 || natH <= 480) ? natW
                    : (((int) Math.round(h * ar)) & ~1);
            if (w > natW) w = natW;
            if (h > natH) h = natH;
            if (w == prevW && h == prevH) continue;
            prevW = w; prevH = h;
            final String fw = String.valueOf(w), fh = String.valueOf(h);
            boolean sel = !isAuto && fw.equals(curRw) && fh.equals(curRh);
            addChoiceRow(p, w + "x" + h, sel, v -> {
                act.setRtCfg("render_w", fw);
                act.setRtCfg("render_h", fh);
                reloadCurrentPanel();
            });
        }

        addSubHeader(p, "FPS LIMIT");
        String curFps = act.getRtCfg("fps_limit", "0");
        int[] fpsVals = {0, 30, 45, 60, 90, 120};
        for (int fv : fpsVals) {
            final String fvs = String.valueOf(fv);
            String label = (fv == 0) ? "UNLIMITED" : (fv + " FPS");
            addChoiceRow(p, label, fvs.equals(curFps), v -> {
                act.setRtCfg("fps_limit", fvs);
                reloadCurrentPanel();
            });
        }

        addSubHeader(p, "RENDER / RT_CFG.TXT");
        addToggleRow(p, l.t("bindless"), "vk_bindless", "1");
        addToggleRow(p, l.t("fp16"), "vk_fp16", "1");
        addToggleRow(p, l.t("mblur"), "motion_blur", "1");
        addToggleRow(p, l.t("prepass"), "prepass_opt", "1");
        addToggleRow(p, l.t("fglive"), "fg_liveness", "1");
        addToggleRow(p, l.t("passts"), "pass_ts", "0");
        addToggleRow(p, "CMD QUEUE WORKER", "cmd_queue", "0");
    }

    private void buildControlsPanel(LinearLayout p) {
        LauncherI18n l = act.i18n();
        addActionRow(p, l.t("hud_edit_btn"), true, v -> act.openHudEditor());

        addSubHeader(p, l.t("gearbox_hdr"));
        String curShift = act.getRtCfg("shift_mode", "2");
        addChoiceRow(p, l.t("gear_h"), "1".equals(curShift), v -> {
            act.setRtCfg("shift_mode", "1");
            reloadCurrentPanel();
        });
        addChoiceRow(p, l.t("gear_seq_btn"), "2".equals(curShift), v -> {
            act.setRtCfg("shift_mode", "2");
            reloadCurrentPanel();
        });
        addChoiceRow(p, l.t("gear_seq_swipe"), "3".equals(curShift), v -> {
            act.setRtCfg("shift_mode", "3");
            reloadCurrentPanel();
        });
        addToggleRow(p, l.t("swipe_invert"), "shift_swipe_invert", "0");
        addChoiceRow(p, l.t("gear_auto"), "0".equals(curShift), v -> {
            act.setRtCfg("shift_mode", "0");
            reloadCurrentPanel();
        });

        addSubHeader(p, l.t("touch_hdr"));
        addToggleRow(p, l.t("fps_counter"), "show_fps", "1");
        addSliderRow(p, l.t("opacity"), "touch_opacity", 75, 20, 100, "%");
        addSliderRow(p, l.t("scale"), "touch_scale", 100, 60, 150, "%");
        addToggleRow(p, l.t("vibrate"), "touch_vibrate", "1");
    }

    private void buildLanguagePanel(LinearLayout p) {
        LauncherI18n l = act.i18n();
        addActionRow(p, l.t("loc_import") + " (.ZIP / .RAR / .7Z)", true, v -> act.pickLocalizationArchive());
        addActionRow(p, l.t("loc_download"), false, v -> act.openLocalizationDownload());

        addSubHeader(p, l.t("game_lang") + " (RT_CFG.TXT)");
        String curGameLang = act.getRtCfg("game_lang", "English");
        for (LauncherI18n.LangItem item : LauncherI18n.GAME_LANGS) {
            addChoiceRow(p, item.nativeName + " (" + item.code + ")", item.code.equalsIgnoreCase(curGameLang), v -> {
                act.setRtCfg("game_lang", item.code);
                reloadCurrentPanel();
            });
        }

        addSubHeader(p, l.t("ui_lang") + " (" + LauncherI18n.LANGUAGES.length + ")");
        String curUi = l.getLanguage();
        for (LauncherI18n.LangItem item : LauncherI18n.LANGUAGES) {
            addChoiceRow(p, item.nativeName + " [" + item.code + "]", item.code.equalsIgnoreCase(curUi), v -> {
                act.setUiVal("ui_lang", item.code);
                l.setLanguage(item.code);
                int sy = (currentScroll != null) ? currentScroll.getScrollY() : 0;
                renderMenuList();
                renderRightPanel(MENU_IDS[selectedIdx], sy);
            });
        }
    }

    private void buildAudioPanel(LinearLayout p) {
        LauncherI18n l = act.i18n();
        addSliderRow(p, l.t("volume"), "audio_vol", 100, 0, 100, "%");
        addInfoRow(p, "ENGINE", "FMOD / AAUDIO STEREO");
    }

    private void buildFilesPanel(LinearLayout p) {
        LauncherI18n l = act.i18n();
        addInfoRow(p, "GAME DIR", act.resolveGameDir().getAbsolutePath());
        addInfoRow(p, "RT CONFIG", MainActivity.RT_CFG_PATH);
        addInfoRow(p, "HUD LAYOUT", MainActivity.TOUCH_LAYOUT_PATH);
        addActionRow(p, l.t("arc_pick") + " (.TAR.ZST / .7Z / .RAR / .ZIP)", true, v -> act.pickGameArchive());
        addActionRow(p, l.t("save_import"), true, v -> act.pickSaveArchive());
        addActionRow(p, l.t("rescan"), false, v -> {
            act.loadConfigs();
            refreshStatus();
            reloadCurrentPanel();
            showBanner(act.isGameDataReady() ? l.t("data_ok_toast") : l.t("data_missing_toast"));
        });
        addActionRow(p, l.t("backup"), false, v -> showBanner(act.backupSaves()));
    }

    private boolean updateDownloading = false;
    private int updateDownloadPct = 0;

    private MainActivity.UpdateDownloadCb makeUpdateCb() {
        return new MainActivity.UpdateDownloadCb() {
            @Override public void onProgress(long got, long total) {
                updateDownloading = true;
                updateDownloadPct = (total > 0) ? (int) Math.min(100L, (got * 100L) / total) : 0;
                lastUpdateMsg = (total > 0)
                        ? ("Downloading: " + (got / (1024L * 1024L)) + " / " + (total / (1024L * 1024L)) + " MB (" + updateDownloadPct + "%)")
                        : ("Downloading: " + (got / (1024L * 1024L)) + " MB");
                if ("updates".equals(MENU_IDS[selectedIdx])) reloadCurrentPanel();
            }
            @Override public void onDone(boolean ok, String msg) {
                updateDownloading = false;
                lastUpdateMsg = msg;
                if ("updates".equals(MENU_IDS[selectedIdx])) reloadCurrentPanel();
            }
            @Override public void onInstallStatus(String kind, String msg) {
                updateDownloading = false;
                lastUpdateMsg = msg;
                if ("updates".equals(MENU_IDS[selectedIdx])) reloadCurrentPanel();
            }
        };
    }

    private void startInAppUpdateDownload() {
        String apkUrl = act.getLastUpdateApkUrl();
        if (apkUrl == null || apkUrl.isEmpty() || updateDownloading) return;
        updateDownloading = true;
        updateDownloadPct = 0;
        lastUpdateMsg = "Starting download...";
        if (!"updates".equals(MENU_IDS[selectedIdx])) {
            for (int i = 0; i < MENU_IDS.length; i++) {
                if ("updates".equals(MENU_IDS[i])) { selectedIdx = i; break; }
            }
            renderMenuList();
        }
        reloadCurrentPanel();
        act.downloadAndInstallUpdate(apkUrl, makeUpdateCb());
    }

    private void buildUpdatesPanel(LinearLayout p) {
        addInfoRow(p, "REPOSITORY", act.getGithubRepo());
        addInfoRow(p, "INSTALLED", act.getRealVersionName() + " (VC " + act.getRealVersionCode() + ")");
        addInfoRow(p, "STATUS", lastUpdateMsg != null ? lastUpdateMsg : act.i18n().t("upd_hint"));

        if (updateDownloading) {
            android.widget.ProgressBar pb = new android.widget.ProgressBar(act, null, android.R.attr.progressBarStyleHorizontal);
            pb.setMax(100);
            pb.setProgress(updateDownloadPct);
            pb.setProgressTintList(android.content.res.ColorStateList.valueOf(C_LIME));
            pb.setProgressBackgroundTintList(android.content.res.ColorStateList.valueOf(0xFF2B2E2B));
            LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, dp(10));
            lp.topMargin = dp(6);
            lp.bottomMargin = dp(10);
            p.addView(pb, lp);
        }

        if (!updateDownloading) {
            addActionRow(p, act.i18n().t("upd_check"), !updateAvailable, v -> {
                lastUpdateMsg = act.i18n().t("upd_checking");
                lastUpdateUrl = "";
                reloadCurrentPanel();
                act.checkForUpdate((url, info) -> {
                    if ("err".equals(url)) {
                        lastUpdateMsg = info;
                        lastUpdateUrl = "";
                        updateAvailable = false;
                    } else {
                        lastUpdateMsg = info;
                        lastUpdateUrl = url;
                        updateAvailable = isNewerReleaseInfo(info, act.getRealVersionName());
                        if (updateAvailable) {
                            showUpdateModal(info, url);
                        }
                    }
                    renderMenuList();
                    reloadCurrentPanel();
                });
            });

            String apkUrl = act.getLastUpdateApkUrl();
            if (apkUrl != null && !apkUrl.isEmpty() && updateAvailable) {
                addActionRow(p, "DOWNLOAD & INSTALL", true, v -> startInAppUpdateDownload());
            }

            String dlPath = act.getLastDownloadedApkPath();
            if (dlPath != null && !dlPath.isEmpty() && new java.io.File(dlPath).isFile()) {
                addActionRow(p, "INSTALL APK", !updateAvailable, v -> act.installDownloadedUpdate(makeUpdateCb()));
            }
        }

        if (lastUpdateUrl != null && !lastUpdateUrl.isEmpty()) {
            addActionRow(p, act.i18n().t("upd_open"), false, v -> act.openExternalUrl(lastUpdateUrl));
        }
    }

    private void buildFeedbackPanel(LinearLayout p) {
        addSubHeader(p, act.i18n().t("fb_hdr"));
        addInfoRow(p, "GITHUB", act.getGithubProfileUrl());
        addInfoRow(p, "TELEGRAM", act.getTelegramUrl());

        addActionRow(p, act.i18n().t("fb_github"), true, v -> act.openExternalUrl(act.getGithubProfileUrl()));
        addActionRow(p, act.i18n().t("fb_telegram"), false, v -> act.openExternalUrl(act.getTelegramUrl()));
        addActionRow(p, act.i18n().t("copy_log"), false, v -> {
            act.copyLogToClipboard();
            showBanner(act.i18n().t("log_copied"));
        });
    }

    private static String normVer(String s) {
        if (s == null) return "";
        String t = s.trim();
        if (t.startsWith("v") || t.startsWith("V")) t = t.substring(1);
        return t;
    }

    private boolean isNewerReleaseInfo(String info, String curVer) {
        if (info == null || !info.startsWith("Latest: ")) return false;
        int end = info.indexOf("  |");
        String tag = (end > 8 ? info.substring(8, end) : info.substring(8)).trim();
        if (tag.isEmpty()) return false;
        return !normVer(tag).equalsIgnoreCase(normVer(curVer));
    }

    private void checkUpdatesSilentlyOnce() {
        if (autoUpdateChecked) return;
        autoUpdateChecked = true;
        act.checkForUpdate((url, info) -> {
            if ("err".equals(url) || url == null || url.isEmpty()) return;
            lastUpdateMsg = info;
            lastUpdateUrl = url;
            if (isNewerReleaseInfo(info, act.getRealVersionName())) {
                updateAvailable = true;
                renderMenuList();
                showUpdateModal(info, url);
            }
        });
    }

    private void showUpdateModal(String info, String url) {
        crashModalOverlay.removeAllViews();

        LinearLayout card = new LinearLayout(act);
        card.setOrientation(LinearLayout.VERTICAL);
        card.setBackground(sharpBox(C_PAPER, C_INK, 3f));

        TextView t = new TextView(act);
        t.setText("★  " + act.i18n().t("updates") + " • NEW");
        t.setTextColor(C_INK);
        t.setTypeface(tfBold);
        t.setTextSize(TypedValue.COMPLEX_UNIT_SP, 15);
        t.setBackgroundColor(C_LIME);
        t.setPadding(dp(16), dp(8), dp(16), dp(8));
        card.addView(t);

        TextView d = new TextView(act);
        d.setText(info);
        d.setTextColor(C_TEXT);
        d.setTypeface(tfReg);
        d.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12);
        d.setPadding(dp(16), dp(12), dp(16), dp(14));
        card.addView(d);

        LinearLayout btns = new LinearLayout(act);
        btns.setOrientation(LinearLayout.HORIZONTAL);
        btns.setGravity(Gravity.END);
        btns.setPadding(dp(14), dp(8), dp(14), dp(12));
        btns.setBackgroundColor(C_PAPER_DK);

        String apkUrl = act.getLastUpdateApkUrl();
        if (apkUrl != null && !apkUrl.isEmpty()) {
            btns.addView(makeModalBtn("DOWNLOAD & INSTALL", true, v -> {
                crashModalOverlay.setVisibility(GONE);
                startInAppUpdateDownload();
            }));
        }
        btns.addView(makeModalBtn(act.i18n().t("upd_open"), apkUrl == null || apkUrl.isEmpty(), v -> {
            act.openExternalUrl(url);
            crashModalOverlay.setVisibility(GONE);
        }));
        btns.addView(makeModalBtn(act.i18n().t("close"), false, v -> crashModalOverlay.setVisibility(GONE)));
        card.addView(btns);

        crashModalOverlay.addView(card, new LayoutParams(dp(490), ViewGroup.LayoutParams.WRAP_CONTENT, Gravity.CENTER));
        crashModalOverlay.setVisibility(VISIBLE);
    }

    /** Custom ProStreet-styled crash / abnormal-exit modal (zero stock AlertDialog). */
    public void showCrashModal(String title, String details) {
        crashModalOverlay.removeAllViews();

        LinearLayout card = new LinearLayout(act);
        card.setOrientation(LinearLayout.VERTICAL);
        card.setBackground(sharpBox(C_PAPER, C_INK, 3f));

        TextView t = new TextView(act);
        t.setText("⚠  " + title);
        t.setTextColor(C_WHITE);
        t.setTypeface(tfBold);
        t.setTextSize(TypedValue.COMPLEX_UNIT_SP, 15);
        t.setBackgroundColor(C_RED);
        t.setPadding(dp(16), dp(8), dp(16), dp(8));
        card.addView(t);

        TextView d = new TextView(act);
        d.setText(details);
        d.setTextColor(C_TEXT);
        d.setTypeface(tfReg);
        d.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12);
        d.setPadding(dp(16), dp(12), dp(16), dp(14));
        card.addView(d);

        LinearLayout btns = new LinearLayout(act);
        btns.setOrientation(LinearLayout.HORIZONTAL);
        btns.setGravity(Gravity.END);
        btns.setPadding(dp(14), dp(8), dp(14), dp(12));
        btns.setBackgroundColor(C_PAPER_DK);

        btns.addView(makeModalBtn(act.i18n().t("copy_log"), false, v -> {
            act.copyLogToClipboard();
            showBanner(act.i18n().t("log_copied"));
        }));
        btns.addView(makeModalBtn("TELEGRAM", false, v -> act.openExternalUrl(act.getTelegramUrl())));
        btns.addView(makeModalBtn("GITHUB ISSUE", true, v -> {
            act.openFeedbackIssue(details);
            crashModalOverlay.setVisibility(GONE);
        }));
        btns.addView(makeModalBtn(act.i18n().t("close"), false, v -> crashModalOverlay.setVisibility(GONE)));
        card.addView(btns);

        crashModalOverlay.addView(card, new LayoutParams(dp(490), ViewGroup.LayoutParams.WRAP_CONTENT, Gravity.CENTER));
        crashModalOverlay.setVisibility(VISIBLE);
    }

    private View makeModalBtn(String label, boolean accent, OnClickListener clk) {
        TextView tv = new TextView(act);
        tv.setText(label);
        tv.setTextColor(accent ? C_INK : C_WHITE);
        tv.setTypeface(tfBold);
        tv.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11);
        tv.setBackground(sharpBox(accent ? C_LIME : C_INK, C_INK, 1.5f));
        tv.setPadding(dp(12), dp(6), dp(12), dp(6));
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.leftMargin = dp(8);
        tv.setLayoutParams(lp);
        tv.setOnClickListener(clk);
        return tv;
    }

    private String shiftModeName(String code) {
        if ("1".equals(code)) return "MANUAL H-PATTERN";
        if ("2".equals(code)) return "SEQ BUTTONS";
        if ("3".equals(code)) return "SEQ SWIPES";
        return "AUTOMATIC";
    }

    private void addSubHeader(LinearLayout p, String text) {
        TextView tv = new TextView(act);
        tv.setText(text);
        tv.setTextColor(C_WHITE);
        tv.setTypeface(tfBold);
        tv.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10);
        tv.setLetterSpacing(0.06f);
        tv.setBackgroundColor(C_INK);
        tv.setPadding(dp(8), dp(3), dp(8), dp(3));
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.topMargin = dp(10);
        lp.bottomMargin = dp(4);
        p.addView(tv, lp);
    }

    private void addHairline(LinearLayout p) {
        View line = new View(act);
        line.setBackgroundColor(C_LINE);
        p.addView(line, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, dp(1)));
    }

    private LinearLayout makeFlatRow(boolean lime) {
        LinearLayout row = new LinearLayout(act);
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.setGravity(Gravity.CENTER_VERTICAL);
        row.setBackgroundColor(lime ? C_LIME : C_PAPER);
        row.setPadding(dp(10), dp(8), dp(10), dp(8));
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        row.setLayoutParams(lp);
        return row;
    }

    private void addInfoRow(LinearLayout p, String k, String v) {
        LinearLayout row = makeFlatRow(false);
        TextView kt = new TextView(act);
        kt.setText(k);
        kt.setTextColor(C_DIM);
        kt.setTypeface(tfBold);
        kt.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11);
        row.addView(kt, new LinearLayout.LayoutParams(dp(122), ViewGroup.LayoutParams.WRAP_CONTENT));
        TextView vt = new TextView(act);
        vt.setText(v);
        vt.setTextColor(C_TEXT);
        vt.setTypeface(tfBold);
        vt.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12);
        row.addView(vt, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        p.addView(row);
        addHairline(p);
    }

    private void addActionRow(LinearLayout p, String label, boolean accent, OnClickListener clk) {
        LinearLayout row = makeFlatRow(accent);
        if (!accent) row.setBackground(sharpBox(C_PAPER_DK, C_INK, 1.5f));
        else row.setBackground(sharpBox(C_LIME, C_INK, 2f));
        LinearLayout.LayoutParams lp = (LinearLayout.LayoutParams) row.getLayoutParams();
        lp.topMargin = dp(4);
        lp.bottomMargin = dp(3);

        TextView tv = new TextView(act);
        tv.setText(label);
        tv.setTextColor(C_INK);
        tv.setTypeface(tfBold);
        tv.setTextSize(TypedValue.COMPLEX_UNIT_SP, 13);
        tv.setLetterSpacing(0.04f);
        row.addView(tv, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        TextView arrow = new TextView(act);
        arrow.setText("▸");
        arrow.setTextColor(C_INK);
        arrow.setTypeface(tfBold);
        arrow.setTextSize(TypedValue.COMPLEX_UNIT_SP, 14);
        row.addView(arrow);

        row.setOnClickListener(clk);
        p.addView(row);
    }

    private void addChoiceRow(LinearLayout p, String label, boolean selected, OnClickListener clk) {
        LinearLayout row = makeFlatRow(selected);
        TextView tv = new TextView(act);
        tv.setText(label);
        tv.setTextColor(selected ? C_INK : C_DIM);
        tv.setTypeface(tfBold);
        tv.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12);
        row.addView(tv, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        TextView dot = new TextView(act);
        dot.setText(selected ? ("▸ " + act.i18n().t("selected_mark")) : "");
        dot.setTextColor(C_INK);
        dot.setTypeface(tfBold);
        dot.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10);
        row.addView(dot);
        row.setOnClickListener(clk);
        p.addView(row);
        addHairline(p);
    }

    private void addToggleRow(LinearLayout p, String label, String key, String defVal) {
        boolean on = "1".equals(act.getRtCfg(key, defVal));
        LinearLayout row = makeFlatRow(false);
        TextView tv = new TextView(act);
        tv.setText(label);
        tv.setTextColor(on ? C_TEXT : C_DIM);
        tv.setTypeface(tfBold);
        tv.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12);
        row.addView(tv, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        TextView badge = new TextView(act);
        badge.setText(on ? "ON" : "OFF");
        badge.setTextColor(on ? C_INK : C_DIM);
        badge.setTypeface(tfBold);
        badge.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10);
        badge.setBackground(sharpBox(on ? C_LIME : C_PAPER_DK, C_INK, 1.5f));
        badge.setPadding(dp(12), dp(3), dp(12), dp(3));
        row.addView(badge);

        row.setOnClickListener(v -> {
            act.setRtCfg(key, on ? "0" : "1");
            reloadCurrentPanel();
        });
        p.addView(row);
        addHairline(p);
    }

    private void addSliderRow(LinearLayout p, String label, String key, int def, int min, int max, String unit) {
        int cur = def;
        try { cur = Integer.parseInt(act.getRtCfg(key, String.valueOf(def))); } catch (Throwable ignored) {}
        LinearLayout card = makeFlatRow(false);
        card.setOrientation(LinearLayout.VERTICAL);

        LinearLayout hdr = new LinearLayout(act);
        hdr.setOrientation(LinearLayout.HORIZONTAL);
        TextView lt = new TextView(act);
        lt.setText(label);
        lt.setTextColor(C_TEXT);
        lt.setTypeface(tfBold);
        lt.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12);
        hdr.addView(lt, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        TextView vt = new TextView(act);
        vt.setText(cur + unit);
        vt.setTextColor(C_INK);
        vt.setTypeface(tfBold);
        vt.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12);
        vt.setBackgroundColor(C_LIME);
        vt.setPadding(dp(6), dp(1), dp(6), dp(1));
        hdr.addView(vt);
        card.addView(hdr);

        ProStreetSlider slider = new ProStreetSlider(act, min, max, cur, val -> {
            vt.setText(val + unit);
            act.setRtCfg(key, String.valueOf(val));
        });
        LinearLayout.LayoutParams slp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, dp(26));
        slp.topMargin = dp(4);
        card.addView(slider, slp);
        p.addView(card);
        addHairline(p);
    }

    private int dp(float v) {
        return Math.round(TypedValue.applyDimension(
                TypedValue.COMPLEX_UNIT_DIP, v, getResources().getDisplayMetrics()));
    }

    /** Exact NFS ProStreet main menu row: sharp flat #E3E4E1 or #C2D100 + right-pointing black notch. */
    private final class MenuRowButton extends View {
        private final String label;
        private final boolean active;
        private final boolean showDivider;
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint txt = new Paint(Paint.ANTI_ALIAS_FLAG);

        MenuRowButton(Context c, String label, boolean active, boolean showDivider) {
            super(c);
            this.label = label;
            this.active = active;
            this.showDivider = showDivider;
            txt.setTypeface(tfBold);
            txt.setTextSize(TypedValue.applyDimension(
                    TypedValue.COMPLEX_UNIT_SP, 13.5f, getResources().getDisplayMetrics()));
            txt.setLetterSpacing(0.03f);
        }

        @Override protected void onDraw(Canvas c) {
            int w = getWidth(), h = getHeight();
            int bodyW = active ? (w - dp(6)) : w;
            p.setColor(active ? C_LIME : C_PAPER);
            c.drawRect(0, 0, bodyW, h, p);

            if (active) {
                // Sharp right-pointing black triangle notch like original ProStreet menu
                Path notch = new Path();
                notch.moveTo(bodyW, h * 0.24f);
                notch.lineTo(w, h * 0.50f);
                notch.lineTo(bodyW, h * 0.76f);
                notch.close();
                p.setColor(C_INK);
                c.drawPath(notch, p);
            } else if (showDivider) {
                p.setColor(C_LINE);
                c.drawRect(dp(6), h - dp(1), w - dp(6), h, p);
            }

            txt.setColor(active ? C_INK : C_DIM);
            Paint.FontMetrics fm = txt.getFontMetrics();
            float ty = h * 0.5f - (fm.ascent + fm.descent) * 0.5f;
            c.drawText(label, dp(10), ty, txt);
        }
    }

    /** Small black equalizer block matching the bottom-left track plaque in original ProStreet. */
    private final class EqIconView extends View {
        private final Paint p = new Paint();

        EqIconView(Context c) { super(c); }

        @Override protected void onDraw(Canvas c) {
            int w = getWidth(), h = getHeight();
            p.setColor(C_INK);
            c.drawRect(0, 0, w, h, p);
            p.setColor(C_WHITE);
            c.drawRect(dp(8),  h * 0.44f, dp(14), h - dp(8), p);
            c.drawRect(dp(18), h * 0.26f, dp(24), h - dp(8), p);
            c.drawRect(dp(28), h * 0.52f, dp(34), h - dp(8), p);
        }
    }

    private interface OnSliderChange { void onValue(int v); }

    /** Sharp rectangular ProStreet slider (zero stock Android SeekBar). */
    private final class ProStreetSlider extends View {
        private final int min, max;
        private int val;
        private final OnSliderChange cb;
        private final Paint track = new Paint();
        private final Paint fill  = new Paint();
        private final Paint thumb = new Paint();

        ProStreetSlider(Context c, int min, int max, int val, OnSliderChange cb) {
            super(c);
            this.min = min;
            this.max = max;
            this.val = val;
            this.cb = cb;
            track.setColor(C_INK);
            fill.setColor(C_LIME);
            thumb.setColor(C_INK);
        }

        @Override protected void onDraw(Canvas c) {
            int w = getWidth(), h = getHeight();
            float cy = h * 0.5f, pad = dp(6);
            float t = (val - min) / (float) Math.max(1, max - min);
            float x = pad + t * (w - pad * 2f);
            c.drawRect(pad, cy - dp(4), w - pad, cy + dp(4), track);
            c.drawRect(pad + dp(1), cy - dp(3), Math.max(pad + dp(1), x), cy + dp(3), fill);
            c.drawRect(x - dp(4), cy - dp(9), x + dp(4), cy + dp(9), thumb);
        }

        @Override public boolean onTouchEvent(MotionEvent ev) {
            if (ev.getActionMasked() == MotionEvent.ACTION_DOWN || ev.getActionMasked() == MotionEvent.ACTION_MOVE) {
                float pad = dp(6);
                float t = Math.max(0f, Math.min(1f, (ev.getX() - pad) / Math.max(1f, getWidth() - pad * 2f)));
                int nv = Math.round(min + t * (max - min));
                if (nv != val) {
                    val = nv;
                    if (cb != null) cb.onValue(val);
                    invalidate();
                }
                getParent().requestDisallowInterceptTouchEvent(true);
                return true;
            }
            return true;
        }
    }

    /** Full-bleed ProStreet background image renderer (bright, uncluttered, gentle parallax). */
    private final class BgView extends View {
        private Bitmap bgBmp;
        private final Paint bmpPaint = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
        private ValueAnimator anim;
        private float phase = 0f;

        BgView(Context c) {
            super(c);
            try (InputStream is = c.getAssets().open("bg_prostreet.jpg")) {
                bgBmp = BitmapFactory.decodeStream(is);
            } catch (Throwable ignored) {}
            anim = ValueAnimator.ofFloat(0f, 1f);
            anim.setDuration(14000);
            anim.setRepeatCount(ValueAnimator.INFINITE);
            anim.setRepeatMode(ValueAnimator.REVERSE);
            anim.addUpdateListener(a -> {
                phase = (float) a.getAnimatedValue();
                invalidate();
            });
            anim.start();
        }

        void setRunning(boolean running) {
            if (anim == null) return;
            if (running && !anim.isStarted()) anim.start();
            else if (!running && anim.isStarted()) anim.cancel();
        }

        @Override protected void onDraw(Canvas c) {
            int w = getWidth(), h = getHeight();
            if (w <= 0 || h <= 0) return;
            if (bgBmp != null) {
                float baseScale = Math.max((float) w / bgBmp.getWidth(), (float) h / bgBmp.getHeight());
                float zScale = baseScale * (1.03f + 0.02f * phase);
                int dw = Math.round(bgBmp.getWidth() * zScale);
                int dh = Math.round(bgBmp.getHeight() * zScale);
                int ox = (w - dw) / 2 - Math.round((phase - 0.5f) * dp(8));
                int oy = (h - dh) / 2;
                c.drawBitmap(bgBmp, null, new Rect(ox, oy, ox + dw, oy + dh), bmpPaint);
            } else {
                c.drawColor(Color.parseColor("#BFC3C6"));
            }
        }
    }
}
