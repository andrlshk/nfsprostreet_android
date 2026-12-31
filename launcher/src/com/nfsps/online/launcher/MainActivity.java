package com.nfsps.online.launcher;

import android.app.Activity;
import android.content.Intent;
import android.content.res.Configuration;
import android.database.Cursor;
import android.graphics.Color;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.provider.OpenableColumns;
import android.provider.Settings;
import android.view.View;
import android.view.Window;
import android.view.WindowManager;
import android.widget.Toast;

import org.json.JSONObject;

import java.io.BufferedInputStream;
import java.io.BufferedReader;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.nio.charset.StandardCharsets;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Date;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

/**
 * NFS ProStreet Android Java Launcher Activity.
 * Pure native Android Views (no WebView), launches android.app.NativeActivity (:game).
 * Supports: 15 NFSHPR launcher languages, EA ProStreet in-game language, localization ZIP import,
 * and custom Vulkan driver selection / .so/.zip import via adrenotools.
 */
public final class MainActivity extends Activity {
    public static final String GAME_DIR = "/sdcard/nfsps";
    public static final String RT_CFG_PATH = GAME_DIR + "/rt_cfg.txt";
    public static final String UI_JSON_PATH = GAME_DIR + "/launcher_ui.json";
    public static final String TOUCH_LAYOUT_PATH = GAME_DIR + "/touch_layout.cfg";
    public static final String LOG_PATH = GAME_DIR + "/nfsps_on.log";
    public static final String SAVES_BACKUP_DIR = GAME_DIR + "/SaveBackups";
    public static final String DEFAULT_GITHUB_REPO = "andrlshk/nfsprostreet_android";
    public static final String DEFAULT_GITHUB_PROFILE = "https://github.com/andrlshk";
    public static final String DEFAULT_TELEGRAM_URL = "https://t.me/lshkports";
    public static final String LOCALIZATION_DOWNLOAD_URL = "https://mega.nz/folder/uohwFT6L#XH3yxcWT_8PZMka5z2ylQA";

    private static boolean sArchiveLibTried = false;
    private static boolean sArchiveLibOk = false;
    private boolean sGamePackRunning = false;
    private boolean sGamePackDone = false;
    private boolean sFirstRunShown = false;

    private static synchronized boolean ensureArchiveLib() {
        if (!sArchiveLibTried) {
            sArchiveLibTried = true;
            try {
                System.loadLibrary("nfsps_archive");
                sArchiveLibOk = true;
            } catch (Throwable t) {
                sArchiveLibOk = false;
            }
        }
        return sArchiveLibOk;
    }

    private static native int nativeExtractArchive(int fd, String destDir, boolean stripWrapper, String[] errOut);
    private static native int nativeExtractArchiveOffset(int fd, long offset, long length, String destDir, boolean stripWrapper, String[] errOut);
    private static native long nativeGetExtractBytes();
    private static native int nativeGetExtractFiles();

    public static final String APP_VERSION = "0.10.62-psvk-pslauncher-v2";
    public static final int APP_VERSION_CODE = 150;

    private static final int REQ_PICK_DRIVER = 4101;
    private static final int REQ_PICK_LOC_ZIP = 4102;
    private static final int REQ_PICK_SAVE_ZIP = 4103;
    private static final int REQ_PICK_GAME_ARCHIVE = 4104;
    private static final String ACTION_INSTALL_RESULT = "com.nfsps.online.launcher.INSTALL_RESULT";
    private Runnable sWizardRefreshCb = null;

    public interface UpdateDownloadCb {
        void onProgress(long got, long total);
        void onDone(boolean ok, String msg);
        void onInstallStatus(String kind, String msg);
    }

    private volatile String lastUpdateApkUrl = "";
    private volatile long lastUpdateApkSize = 0L;
    private volatile String lastDownloadedApkPath = "";
    private volatile UpdateDownloadCb activeUpdateCb = null;
    private boolean installReceiverRegistered = false;

    private final android.content.BroadcastReceiver installReceiver = new android.content.BroadcastReceiver() {
        @Override
        public void onReceive(android.content.Context context, Intent intent) {
            if (intent == null || !ACTION_INSTALL_RESULT.equals(intent.getAction())) return;
            int status = intent.getIntExtra(android.content.pm.PackageInstaller.EXTRA_STATUS,
                    android.content.pm.PackageInstaller.STATUS_FAILURE);
            String msg = intent.getStringExtra(android.content.pm.PackageInstaller.EXTRA_STATUS_MESSAGE);
            UpdateDownloadCb cb = activeUpdateCb;
            if (status == android.content.pm.PackageInstaller.STATUS_PENDING_USER_ACTION) {
                Intent confirm = intent.getParcelableExtra(Intent.EXTRA_INTENT);
                if (confirm != null) {
                    confirm.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
                    try {
                        startActivity(confirm);
                        if (cb != null) runOnUiThread(() -> cb.onInstallStatus("prompt", "Confirm install in system dialog..."));
                    } catch (Throwable t) {
                        String err = t.getMessage() != null ? t.getMessage() : "Failed to open installer";
                        if (cb != null) runOnUiThread(() -> cb.onInstallStatus("err", err));
                    }
                }
            } else if (status == android.content.pm.PackageInstaller.STATUS_SUCCESS) {
                if (cb != null) runOnUiThread(() -> cb.onInstallStatus("ok", "Installed"));
            } else if (status == android.content.pm.PackageInstaller.STATUS_FAILURE_ABORTED) {
                if (cb != null) runOnUiThread(() -> cb.onInstallStatus("aborted", "Install cancelled"));
            } else {
                String why;
                if (status == android.content.pm.PackageInstaller.STATUS_FAILURE_CONFLICT) {
                    why = "Signature conflict: uninstall old version and install new APK";
                } else if (status == android.content.pm.PackageInstaller.STATUS_FAILURE_STORAGE) {
                    why = "Not enough free storage";
                } else if (status == android.content.pm.PackageInstaller.STATUS_FAILURE_INVALID) {
                    why = "Invalid or incomplete APK — download again";
                } else if (status == android.content.pm.PackageInstaller.STATUS_FAILURE_INCOMPATIBLE) {
                    why = "APK incompatible with this device (ABI/Android)";
                } else if (status == android.content.pm.PackageInstaller.STATUS_FAILURE_BLOCKED) {
                    why = "Install blocked by system / Play Protect";
                } else {
                    why = "Install failed (code " + status + ")";
                }
                String detail = why + (msg != null && !msg.isEmpty() ? " (" + msg + ")" : "");
                if (cb != null) runOnUiThread(() -> cb.onInstallStatus("err", detail));
            }
        }
    };

    private ProStreetMenuView menuView;
    private TouchHudEditorView hudEditorView;
    private LauncherI18n i18n;
    private final Map<String, String> rtCfg = new LinkedHashMap<>();
    private JSONObject uiCfg = new JSONObject();

    public String getRealVersionName() {
        try {
            return getPackageManager().getPackageInfo(getPackageName(), 0).versionName;
        } catch (Throwable t) {
            return APP_VERSION;
        }
    }

    public long getRealVersionCode() {
        try {
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.P) {
                return getPackageManager().getPackageInfo(getPackageName(), 0).getLongVersionCode();
            }
            return getPackageManager().getPackageInfo(getPackageName(), 0).versionCode;
        } catch (Throwable t) {
            return APP_VERSION_CODE;
        }
    }

    public LauncherI18n i18n() {
        return i18n;
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        requestWindowFeature(Window.FEATURE_NO_TITLE);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.P) {
            WindowManager.LayoutParams lp = getWindow().getAttributes();
            lp.layoutInDisplayCutoutMode =
                    WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
            getWindow().setAttributes(lp);
        }
        applyImmersive();
        if (!installReceiverRegistered) {
            android.content.IntentFilter f = new android.content.IntentFilter(ACTION_INSTALL_RESULT);
            if (Build.VERSION.SDK_INT >= 33) {
                registerReceiver(installReceiver, f, android.content.Context.RECEIVER_NOT_EXPORTED);
            } else {
                registerReceiver(installReceiver, f);
            }
            installReceiverRegistered = true;
        }
        loadConfigs();
        i18n = new LauncherI18n(getUiStr("ui_lang", ""));
        menuView = new ProStreetMenuView(this, this);
        setContentView(menuView);
        applyImmersive();
    }

    @Override
    protected void onDestroy() {
        if (installReceiverRegistered) {
            try { unregisterReceiver(installReceiver); } catch (Throwable ignored) {}
            installReceiverRegistered = false;
        }
        super.onDestroy();
    }

    @Override
    protected void onResume() {
        super.onResume();
        applyImmersive();
        if (menuView != null) {
            menuView.refreshStatus();
            menuView.setAnimRunning(true);
            checkLastGameCrash();
        }
        if (!maybeShowFirstRunWizard()) {
            maybeExtractBundledGamePack();
        } else if (sWizardRefreshCb != null) {
            sWizardRefreshCb.run();
        }
    }

    private static boolean hasFileIgnoreCase(File dir, String targetName) {
        if (dir == null || !dir.isDirectory()) return false;
        File[] files = dir.listFiles();
        if (files == null) return false;
        for (File f : files) {
            if (f.getName().equalsIgnoreCase(targetName) && f.length() > 0) return true;
        }
        return false;
    }

    private static File findDirIgnoreCase(File parent, String targetName) {
        if (parent == null || !parent.isDirectory()) return null;
        File[] files = parent.listFiles();
        if (files == null) return null;
        for (File f : files) {
            if (f.isDirectory() && f.getName().equalsIgnoreCase(targetName)) return f;
        }
        return null;
    }

    /** Resolves the actual game root containing nfs.exe (supports nested folders up to depth 3). */
    public File resolveGameDir() {
        File base = new File(GAME_DIR);
        File rootExe = new File(base, "nfs.exe");
        if (rootExe.isFile() && rootExe.length() > 10_000_000L) {
            writeGameDirMarker(base);
            return base;
        }
        File found = findGameDirBfs(base, 3);
        if (found != null) {
            writeGameDirMarker(found);
            return found;
        }
        return base;
    }

    private File findGameDirBfs(File root, int maxDepth) {
        if (root == null || !root.isDirectory()) return null;
        java.util.ArrayDeque<File> q = new java.util.ArrayDeque<>();
        java.util.ArrayDeque<Integer> d = new java.util.ArrayDeque<>();
        q.add(root);
        d.add(0);
        while (!q.isEmpty()) {
            File cur = q.poll();
            int depth = d.poll();
            if (depth > 0) {
                File exe = new File(cur, "nfs.exe");
                if (exe.isFile() && exe.length() > 10_000_000L) return cur;
            }
            if (depth >= maxDepth) continue;
            File[] kids = cur.listFiles();
            if (kids == null) continue;
            for (File k : kids) {
                if (!k.isDirectory()) continue;
                String name = k.getName();
                if (name.startsWith(".") || "SaveBackups".equalsIgnoreCase(name)
                        || "Save".equalsIgnoreCase(name) || "SHADER_CACHE".equalsIgnoreCase(name)) {
                    continue;
                }
                q.add(k);
                d.add(depth + 1);
            }
        }
        return null;
    }

    private void writeGameDirMarker(File dir) {
        try {
            File base = new File(GAME_DIR);
            if (!base.exists()) base.mkdirs();
            File marker = new File(base, "game_dir.txt");
            String path = dir.getAbsolutePath();
            if (marker.isFile()) {
                try (java.io.BufferedReader br = new java.io.BufferedReader(new java.io.FileReader(marker))) {
                    String cur = br.readLine();
                    if (cur != null && cur.trim().equals(path)) return;
                }
            }
            try (java.io.FileOutputStream fos = new java.io.FileOutputStream(marker)) {
                fos.write((path + "\n").getBytes(java.nio.charset.StandardCharsets.UTF_8));
            }
        } catch (Throwable ignored) {}
    }

    private static void styleExtractProgressBar(android.widget.ProgressBar pb) {
        android.content.res.ColorStateList lime = android.content.res.ColorStateList.valueOf(0xFFC2D100);
        android.content.res.ColorStateList track = android.content.res.ColorStateList.valueOf(0xFF2B2E2B);
        pb.setProgressTintList(lime);
        pb.setIndeterminateTintList(lime);
        pb.setSecondaryProgressTintList(lime);
        pb.setProgressBackgroundTintList(track);
        android.graphics.drawable.GradientDrawable bg = new android.graphics.drawable.GradientDrawable();
        bg.setColor(0xFF2B2E2B);
        android.graphics.drawable.GradientDrawable fill = new android.graphics.drawable.GradientDrawable();
        fill.setColor(0xFFC2D100);
        android.graphics.drawable.ClipDrawable clip = new android.graphics.drawable.ClipDrawable(
                fill, android.view.Gravity.LEFT, android.graphics.drawable.ClipDrawable.HORIZONTAL);
        android.graphics.drawable.LayerDrawable layers = new android.graphics.drawable.LayerDrawable(
                new android.graphics.drawable.Drawable[] { bg, clip });
        layers.setId(0, android.R.id.background);
        layers.setId(1, android.R.id.progress);
        pb.setProgressDrawable(layers);
    }

    public boolean hasGameLocalization(String gameLang) {
        if (gameLang == null || gameLang.isEmpty()) gameLang = "English";
        File root = resolveGameDir();
        File langDir = findDirIgnoreCase(root, "LANGUAGES");
        if (!hasFileIgnoreCase(langDir, gameLang + "_Global.bin")) {
            return false;
        }
        if ("English".equalsIgnoreCase(gameLang)) {
            return true; /* Base English text + voiceover ships with the game. */
        }
        String sfx = "";
        if ("Russian".equalsIgnoreCase(gameLang)) sfx = "ru";
        else if ("German".equalsIgnoreCase(gameLang)) sfx = "ge";
        else if ("French".equalsIgnoreCase(gameLang)) sfx = "fr";
        else if ("Spanish".equalsIgnoreCase(gameLang)) sfx = "sp";
        else if ("Italian".equalsIgnoreCase(gameLang)) sfx = "it";
        else if ("Polish".equalsIgnoreCase(gameLang)) sfx = "pl";
        else if ("Dutch".equalsIgnoreCase(gameLang)) sfx = "nl";
        else if ("Swedish".equalsIgnoreCase(gameLang)) sfx = "sw";
        else if ("Danish".equalsIgnoreCase(gameLang)) sfx = "da";
        else if ("Finnish".equalsIgnoreCase(gameLang)) sfx = "fi";
        else if ("Czech".equalsIgnoreCase(gameLang)) sfx = "cz";
        else if ("Hungarian".equalsIgnoreCase(gameLang)) sfx = "hu";
        else if ("Mexican".equalsIgnoreCase(gameLang)) sfx = "mx";
        if (sfx.isEmpty()) return true;

        File soundDir = findDirIgnoreCase(root, "SOUND");
        File speechDir = findDirIgnoreCase(soundDir, "SPEECH");
        return hasFileIgnoreCase(speechDir, "paspeechdat_" + sfx + ".big");
    }

    private boolean maybeShowFirstRunWizard() {
        if (sFirstRunShown || uiCfg.optBoolean("first_run_done", false)) return false;
        sFirstRunShown = true;

        float d = getResources().getDisplayMetrics().density;
        final android.widget.FrameLayout overlay = new android.widget.FrameLayout(this);
        overlay.setBackgroundColor(0xDC080A0C);
        overlay.setClickable(true);

        final android.widget.LinearLayout card = new android.widget.LinearLayout(this);
        card.setOrientation(android.widget.LinearLayout.VERTICAL);
        android.graphics.drawable.GradientDrawable bg = new android.graphics.drawable.GradientDrawable();
        bg.setColor(0xFFE3E4E1);
        bg.setStroke(Math.round(3 * d), 0xFF0A0A0A);
        card.setBackground(bg);

        android.graphics.Typeface tfBold = android.graphics.Typeface.create("sans-serif-condensed", android.graphics.Typeface.BOLD);

        // Black header bar
        final android.widget.TextView hdr = new android.widget.TextView(this);
        hdr.setBackgroundColor(0xFF0A0A0A);
        hdr.setTextColor(0xFFFFFFFF);
        hdr.setTextSize(android.util.TypedValue.COMPLEX_UNIT_SP, 15);
        hdr.setTypeface(tfBold);
        hdr.setPadding(Math.round(16 * d), Math.round(10 * d), Math.round(16 * d), Math.round(10 * d));
        card.addView(hdr, new android.widget.LinearLayout.LayoutParams(
                android.view.ViewGroup.LayoutParams.MATCH_PARENT, android.view.ViewGroup.LayoutParams.WRAP_CONTENT));

        android.widget.ScrollView sv = new android.widget.ScrollView(this);
        sv.setVerticalScrollBarEnabled(false);
        final android.widget.LinearLayout body = new android.widget.LinearLayout(this);
        body.setOrientation(android.widget.LinearLayout.VERTICAL);
        int pad = Math.round(14 * d);
        body.setPadding(pad, pad, pad, pad);
        sv.addView(body);
        card.addView(sv, new android.widget.LinearLayout.LayoutParams(
                Math.round(460 * d), Math.round(280 * d)));

        final android.widget.LinearLayout footer = new android.widget.LinearLayout(this);
        footer.setOrientation(android.widget.LinearLayout.HORIZONTAL);
        android.widget.LinearLayout.LayoutParams flp = new android.widget.LinearLayout.LayoutParams(
                android.view.ViewGroup.LayoutParams.MATCH_PARENT, android.view.ViewGroup.LayoutParams.WRAP_CONTENT);
        flp.setMargins(pad, 0, pad, pad);

        final android.widget.TextView backBtn = new android.widget.TextView(this);
        backBtn.setGravity(android.view.Gravity.CENTER);
        backBtn.setBackgroundColor(0xFF222222);
        backBtn.setTextColor(0xFFFFFFFF);
        backBtn.setTextSize(android.util.TypedValue.COMPLEX_UNIT_SP, 13);
        backBtn.setTypeface(tfBold);
        backBtn.setPadding(Math.round(14 * d), Math.round(11 * d), Math.round(14 * d), Math.round(11 * d));
        android.widget.LinearLayout.LayoutParams blp = new android.widget.LinearLayout.LayoutParams(
                android.view.ViewGroup.LayoutParams.WRAP_CONTENT, android.view.ViewGroup.LayoutParams.WRAP_CONTENT);
        blp.rightMargin = Math.round(8 * d);
        footer.addView(backBtn, blp);

        final android.widget.TextView nextBtn = new android.widget.TextView(this);
        nextBtn.setGravity(android.view.Gravity.CENTER);
        nextBtn.setBackgroundColor(0xFFC2D100);
        nextBtn.setTextColor(0xFF0A0A0A);
        nextBtn.setTextSize(android.util.TypedValue.COMPLEX_UNIT_SP, 14);
        nextBtn.setTypeface(tfBold);
        nextBtn.setPadding(pad, Math.round(11 * d), pad, Math.round(11 * d));
        footer.addView(nextBtn, new android.widget.LinearLayout.LayoutParams(
                0, android.view.ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        card.addView(footer, flp);

        final int[] step = {0}; /* 0 = launcher lang, 1 = game lang, 2 = localization */
        final Runnable[] rebuild = new Runnable[1];
        rebuild[0] = () -> {
            body.removeAllViews();
            sv.scrollTo(0, 0);
            backBtn.setVisibility(step[0] > 0 ? android.view.View.VISIBLE : android.view.View.GONE);
            backBtn.setText("◂ " + i18n.t("back"));

            if (step[0] == 0) {
                hdr.setText("1/3  •  " + i18n.t("ui_lang"));
                nextBtn.setText(i18n.t("continue_btn") + "  ▸");
                String curUi = i18n.getLanguage();
                for (LauncherI18n.LangItem item : LauncherI18n.LANGUAGES) {
                    boolean sel = item.code.equalsIgnoreCase(curUi);
                    android.widget.TextView row = new android.widget.TextView(this);
                    row.setText(item.nativeName + " [" + item.code + "]" + (sel ? "  ✓" : ""));
                    row.setTextColor(0xFF0A0A0A);
                    row.setBackgroundColor(sel ? 0xFFC2D100 : 0xFFEEEEEC);
                    row.setTextSize(android.util.TypedValue.COMPLEX_UNIT_SP, 12);
                    row.setTypeface(tfBold);
                    row.setPadding(Math.round(10 * d), Math.round(8 * d), Math.round(10 * d), Math.round(8 * d));
                    android.widget.LinearLayout.LayoutParams rlp = new android.widget.LinearLayout.LayoutParams(
                            android.view.ViewGroup.LayoutParams.MATCH_PARENT, android.view.ViewGroup.LayoutParams.WRAP_CONTENT);
                    rlp.topMargin = Math.round(2 * d);
                    row.setOnClickListener(v -> {
                        setUiVal("ui_lang", item.code);
                        i18n.setLanguage(item.code);
                        rebuild[0].run();
                    });
                    body.addView(row, rlp);
                }
            } else if (step[0] == 1) {
                String curGl = getRtCfg("game_lang", "English");
                boolean locReady = hasGameLocalization(curGl);
                hdr.setText((locReady ? "3/3  •  " : "2/4  •  ") + i18n.t("game_lang"));
                nextBtn.setText(i18n.t("continue_btn") + "  ▸");
                for (LauncherI18n.LangItem item : LauncherI18n.GAME_LANGS) {
                    boolean sel = item.code.equalsIgnoreCase(curGl);
                    android.widget.TextView row = new android.widget.TextView(this);
                    row.setText(item.nativeName + " (" + item.code + ")" + (sel ? "  ✓" : ""));
                    row.setTextColor(0xFF0A0A0A);
                    row.setBackgroundColor(sel ? 0xFFC2D100 : 0xFFEEEEEC);
                    row.setTextSize(android.util.TypedValue.COMPLEX_UNIT_SP, 12);
                    row.setTypeface(tfBold);
                    row.setPadding(Math.round(10 * d), Math.round(8 * d), Math.round(10 * d), Math.round(8 * d));
                    android.widget.LinearLayout.LayoutParams rlp = new android.widget.LinearLayout.LayoutParams(
                            android.view.ViewGroup.LayoutParams.MATCH_PARENT, android.view.ViewGroup.LayoutParams.WRAP_CONTENT);
                    rlp.topMargin = Math.round(2 * d);
                    row.setOnClickListener(v -> {
                        setRtCfg("game_lang", item.code);
                        rebuild[0].run();
                    });
                    body.addView(row, rlp);
                }
            } else if (step[0] == 2) {
                boolean hasPerm = hasStoragePermission();
                boolean dataOk = isGameDataReady();
                boolean locReady = hasGameLocalization(getRtCfg("game_lang", "English"));
                hdr.setText((locReady ? "3/3  •  " : "3/4  •  ") + i18n.t("arc_title"));
                nextBtn.setText((locReady ? i18n.t("finish_btn") : i18n.t("skip_btn")) + "  ▸");

                android.widget.TextView note = new android.widget.TextView(this);
                note.setText(i18n.t("arc_note"));
                note.setTextColor(0xFF222222);
                note.setTextSize(android.util.TypedValue.COMPLEX_UNIT_SP, 12);
                note.setPadding(0, Math.round(4 * d), 0, Math.round(10 * d));
                body.addView(note);

                android.widget.TextView permBtn = new android.widget.TextView(this);
                permBtn.setText(hasPerm ? ("✓ " + i18n.t("perm_ok")) : (i18n.t("grant") + "  ▸"));
                permBtn.setTextColor(hasPerm ? 0xFF0A0A0A : 0xFF0A0A0A);
                permBtn.setBackgroundColor(hasPerm ? 0xFFD2DF9A : 0xFFC2D100);
                permBtn.setTextSize(android.util.TypedValue.COMPLEX_UNIT_SP, 13);
                permBtn.setTypeface(tfBold);
                permBtn.setPadding(Math.round(12 * d), Math.round(10 * d), Math.round(12 * d), Math.round(10 * d));
                android.widget.LinearLayout.LayoutParams plp = new android.widget.LinearLayout.LayoutParams(
                        android.view.ViewGroup.LayoutParams.MATCH_PARENT, android.view.ViewGroup.LayoutParams.WRAP_CONTENT);
                plp.topMargin = Math.round(2 * d);
                if (!hasPerm) permBtn.setOnClickListener(v -> requestStoragePermission());
                body.addView(permBtn, plp);

                android.widget.TextView arcBtn = new android.widget.TextView(this);
                arcBtn.setText((dataOk ? "✓ " : "") + i18n.t("arc_pick") + "  ▸");
                arcBtn.setTextColor(0xFFFFFFFF);
                arcBtn.setBackgroundColor(0xFF1A1D1A);
                arcBtn.setTextSize(android.util.TypedValue.COMPLEX_UNIT_SP, 13);
                arcBtn.setTypeface(tfBold);
                arcBtn.setPadding(Math.round(12 * d), Math.round(11 * d), Math.round(12 * d), Math.round(11 * d));
                android.widget.LinearLayout.LayoutParams alp = new android.widget.LinearLayout.LayoutParams(
                        android.view.ViewGroup.LayoutParams.MATCH_PARENT, android.view.ViewGroup.LayoutParams.WRAP_CONTENT);
                alp.topMargin = Math.round(8 * d);
                arcBtn.setOnClickListener(v -> pickGameArchive());
                body.addView(arcBtn, alp);
            } else {
                hdr.setText("4/4  •  " + i18n.t("loc_title"));
                nextBtn.setText(i18n.t("finish_btn") + "  ▸");

                android.widget.TextView note = new android.widget.TextView(this);
                note.setText(i18n.t("loc_note"));
                note.setTextColor(0xFF222222);
                note.setTextSize(android.util.TypedValue.COMPLEX_UNIT_SP, 12);
                note.setPadding(0, Math.round(4 * d), 0, Math.round(12 * d));
                body.addView(note);

                android.widget.TextView dlBtn = new android.widget.TextView(this);
                dlBtn.setText(i18n.t("loc_download") + "  ▸");
                dlBtn.setTextColor(0xFF0A0A0A);
                dlBtn.setBackgroundColor(0xFFC2D100);
                dlBtn.setTextSize(android.util.TypedValue.COMPLEX_UNIT_SP, 13);
                dlBtn.setTypeface(tfBold);
                dlBtn.setPadding(Math.round(12 * d), Math.round(11 * d), Math.round(12 * d), Math.round(11 * d));
                android.widget.LinearLayout.LayoutParams b1lp = new android.widget.LinearLayout.LayoutParams(
                        android.view.ViewGroup.LayoutParams.MATCH_PARENT, android.view.ViewGroup.LayoutParams.WRAP_CONTENT);
                b1lp.topMargin = Math.round(4 * d);
                dlBtn.setOnClickListener(v -> openLocalizationDownload());
                body.addView(dlBtn, b1lp);

                android.widget.TextView impBtn = new android.widget.TextView(this);
                impBtn.setText(i18n.t("loc_import") + " (.ZIP / .RAR / .7Z)  ▸");
                impBtn.setTextColor(0xFFFFFFFF);
                impBtn.setBackgroundColor(0xFF222222);
                impBtn.setTextSize(android.util.TypedValue.COMPLEX_UNIT_SP, 13);
                impBtn.setTypeface(tfBold);
                impBtn.setPadding(Math.round(12 * d), Math.round(11 * d), Math.round(12 * d), Math.round(11 * d));
                android.widget.LinearLayout.LayoutParams b2lp = new android.widget.LinearLayout.LayoutParams(
                        android.view.ViewGroup.LayoutParams.MATCH_PARENT, android.view.ViewGroup.LayoutParams.WRAP_CONTENT);
                b2lp.topMargin = Math.round(8 * d);
                impBtn.setOnClickListener(v -> pickLocalizationArchive());
                body.addView(impBtn, b2lp);
            }
        };
        sWizardRefreshCb = rebuild[0];
        rebuild[0].run();

        backBtn.setOnClickListener(v -> {
            if (step[0] > 0) {
                step[0]--;
                rebuild[0].run();
            }
        });

        nextBtn.setOnClickListener(v -> {
            if (step[0] == 0) {
                step[0] = 1;
                rebuild[0].run();
                return;
            }
            if (step[0] == 1) {
                step[0] = 2;
                rebuild[0].run();
                return;
            }
            if (step[0] == 2 && !hasGameLocalization(getRtCfg("game_lang", "English"))) {
                step[0] = 3;
                rebuild[0].run();
                return;
            }
            sWizardRefreshCb = null;
            setUiVal("first_run_done", true);
            if (overlay.getParent() instanceof android.view.ViewGroup) {
                ((android.view.ViewGroup) overlay.getParent()).removeView(overlay);
            }
            recreate();
        });

        overlay.addView(card, new android.widget.FrameLayout.LayoutParams(
                android.view.ViewGroup.LayoutParams.WRAP_CONTENT,
                android.view.ViewGroup.LayoutParams.WRAP_CONTENT,
                android.view.Gravity.CENTER));
        ((android.view.ViewGroup) getWindow().getDecorView()).addView(overlay);
        return true;
    }

    private void maybeExtractBundledGamePack() {
        if (sGamePackRunning || sGamePackDone || isGameDataReady()) return;
        if (!hasStoragePermission()) return;

        final long totalLen;
        final long startOff;
        final android.content.res.AssetFileDescriptor afd;
        try {
            afd = getAssets().openFd("game_pack.bin");
            startOff = afd.getStartOffset();
            totalLen = afd.getLength();
        } catch (Throwable ignored) {
            return; /* Clean launcher APK without bundled game pack */
        }

        if (!ensureArchiveLib()) {
            try { afd.close(); } catch (Throwable ignored) {}
            Toast.makeText(this, "libnfsps_archive.so unavailable", Toast.LENGTH_LONG).show();
            return;
        }

        sGamePackRunning = true;
        android.widget.FrameLayout overlay = new android.widget.FrameLayout(this);
        overlay.setBackgroundColor(0xE6080A0C);
        overlay.setClickable(true);

        android.widget.LinearLayout card = new android.widget.LinearLayout(this);
        card.setOrientation(android.widget.LinearLayout.VERTICAL);
        android.graphics.drawable.GradientDrawable bg = new android.graphics.drawable.GradientDrawable();
        bg.setColor(0xFFE3E4E1);
        bg.setStroke(Math.round(3 * getResources().getDisplayMetrics().density), 0xFF0A0A0A);
        card.setBackground(bg);
        int pad = Math.round(20 * getResources().getDisplayMetrics().density);
        card.setPadding(pad, pad, pad, pad);

        android.widget.TextView title = new android.widget.TextView(this);
        title.setText(i18n.t("extract_title"));
        title.setTextColor(0xFF0A0A0A);
        title.setTextSize(android.util.TypedValue.COMPLEX_UNIT_SP, 16);
        title.setTypeface(android.graphics.Typeface.create("sans-serif-condensed", android.graphics.Typeface.BOLD));
        card.addView(title);

        final android.widget.TextView status = new android.widget.TextView(this);
        status.setText(i18n.t("extract_prep"));
        status.setTextColor(0xFF222222);
        status.setTextSize(android.util.TypedValue.COMPLEX_UNIT_SP, 12);
        status.setPadding(0, Math.round(8 * getResources().getDisplayMetrics().density), 0, Math.round(10 * getResources().getDisplayMetrics().density));
        card.addView(status);

        final android.widget.ProgressBar pb = new android.widget.ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal);
        styleExtractProgressBar(pb);
        pb.setMax(1000);
        pb.setProgress(0);
        card.addView(pb, new android.widget.LinearLayout.LayoutParams(
                Math.round(320 * getResources().getDisplayMetrics().density),
                Math.round(18 * getResources().getDisplayMetrics().density)));

        overlay.addView(card, new android.widget.FrameLayout.LayoutParams(
                android.view.ViewGroup.LayoutParams.WRAP_CONTENT,
                android.view.ViewGroup.LayoutParams.WRAP_CONTENT,
                android.view.Gravity.CENTER));
        ((android.view.ViewGroup) getWindow().getDecorView()).addView(overlay);

        final android.os.Handler ui = new android.os.Handler(android.os.Looper.getMainLooper());
        final Runnable poll = new Runnable() {
            @Override public void run() {
                if (!sGamePackRunning) return;
                long done = nativeGetExtractBytes();
                int files = nativeGetExtractFiles();
                long mbDone = done / (1024L * 1024L);
                long mbTotal = Math.max(1L, totalLen / (1024L * 1024L));
                status.setText(String.format(java.util.Locale.US, i18n.t("extract_prog"), files, mbDone, mbTotal));
                int frac = (int) Math.min(990L, (done * 1000L) / Math.max(1L, totalLen));
                pb.setProgress(frac);
                ui.postDelayed(this, 250);
            }
        };
        ui.postDelayed(poll, 200);

        new Thread(() -> {
            String err = null;
            int extracted = -1;
            try {
                File targetRoot = new File(GAME_DIR).getCanonicalFile();
                if (!targetRoot.exists()) targetRoot.mkdirs();
                String[] errOut = new String[1];
                extracted = nativeExtractArchiveOffset(
                        afd.getParcelFileDescriptor().getFd(), startOff, totalLen,
                        targetRoot.getPath(), false, errOut);
                if (extracted >= 0) {
                    try {
                        File nm = new File(targetRoot, ".nomedia");
                        if (!nm.exists()) nm.createNewFile();
                    } catch (Throwable ignored) {}
                } else {
                    err = errOut[0] != null ? errOut[0] : ("error " + extracted);
                }
            } catch (Throwable t) {
                err = t.getMessage();
            } finally {
                try { afd.close(); } catch (Throwable ignored) {}
            }
            final int fCount = extracted;
            final String fErr = err;
            ui.post(() -> {
                sGamePackRunning = false;
                ui.removeCallbacks(poll);
                if (overlay.getParent() instanceof android.view.ViewGroup) {
                    ((android.view.ViewGroup) overlay.getParent()).removeView(overlay);
                }
                if (fCount >= 0) {
                    sGamePackDone = true;
                    Toast.makeText(this, "Game data extracted (" + fCount + " files)", Toast.LENGTH_LONG).show();
                    if (menuView != null) menuView.refreshStatus();
                } else {
                    Toast.makeText(this, "Game pack extract failed: " + fErr, Toast.LENGTH_LONG).show();
                }
            });
        }).start();
    }

    @Override
    protected void onPause() {
        if (menuView != null) {
            menuView.setAnimRunning(false);
        }
        super.onPause();
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) applyImmersive();
    }

    @Override
    public void onConfigurationChanged(Configuration newConfig) {
        super.onConfigurationChanged(newConfig);
        applyImmersive();
    }

    @Override
    public void onBackPressed() {
        if (hudEditorView != null) {
            closeHudEditor();
            return;
        }
        if (menuView != null && menuView.handleBack()) {
            return;
        }
        super.onBackPressed();
    }

    public String getGithubRepo() {
        String r = getUiStr("github_repo", "");
        return (r != null && !r.isEmpty()) ? r : DEFAULT_GITHUB_REPO;
    }

    public String getGithubProfileUrl() {
        String u = getUiStr("github_url", "");
        return (u != null && !u.trim().isEmpty()) ? u.trim() : DEFAULT_GITHUB_PROFILE;
    }

    public String loadTouchLayout() {
        File f = new File(TOUCH_LAYOUT_PATH);
        if (!f.isFile()) return "";
        try {
            return new String(readAllBytes(f), StandardCharsets.UTF_8);
        } catch (Throwable ignored) {
            return "";
        }
    }

    public void saveTouchLayout(String content) {
        try {
            File dir = new File(GAME_DIR);
            if (!dir.exists()) dir.mkdirs();
            try (FileOutputStream fos = new FileOutputStream(TOUCH_LAYOUT_PATH)) {
                fos.write((content != null ? content : "").getBytes(StandardCharsets.UTF_8));
            }
        } catch (Throwable t) {
            Toast.makeText(this, "Layout save err: " + t.getMessage(), Toast.LENGTH_SHORT).show();
        }
    }

    public void openHudEditor() {
        int mode = 2;
        try { mode = Integer.parseInt(getRtCfg("shift_mode", "2")); } catch (Throwable ignored) {}
        final int fm = mode;
        runOnUiThread(() -> {
            hudEditorView = new TouchHudEditorView(this, this, fm, this::closeHudEditor);
            setContentView(hudEditorView);
            applyImmersive();
        });
    }

    public void closeHudEditor() {
        runOnUiThread(() -> {
            hudEditorView = null;
            if (menuView != null) {
                setContentView(menuView);
                menuView.setAnimRunning(true);
            }
            applyImmersive();
        });
    }

    public void checkForUpdate(java.util.function.BiConsumer<String, String> cb) {
        final String repo = getGithubRepo();
        final String curVer = getRealVersionName();
        new Thread(() -> {
            try {
                java.net.URL u = new java.net.URL("https://api.github.com/repos/" + repo + "/releases/latest");
                java.net.HttpURLConnection c = (java.net.HttpURLConnection) u.openConnection();
                c.setRequestProperty("Accept", "application/vnd.github+json");
                c.setRequestProperty("User-Agent", "NFSPS-Android-Launcher");
                c.setConnectTimeout(10000);
                c.setReadTimeout(12000);
                int code = c.getResponseCode();
                if (code != 200) {
                    final String msg = "GitHub HTTP " + code + " (" + repo + ")";
                    runOnUiThread(() -> cb.accept("err", msg));
                    return;
                }
                StringBuilder sb = new StringBuilder();
                try (BufferedReader br = new BufferedReader(new InputStreamReader(c.getInputStream(), StandardCharsets.UTF_8))) {
                    String ln;
                    while ((ln = br.readLine()) != null) sb.append(ln);
                }
                JSONObject rel = new JSONObject(sb.toString());
                String tag = rel.optString("tag_name", "");
                String html = rel.optString("html_url", "https://github.com/" + repo + "/releases");
                String notes = rel.optString("body", "");
                if (notes.length() > 240) notes = notes.substring(0, 240) + "...";
                String apkUrl = "";
                long apkSize = 0L;
                org.json.JSONArray assets = rel.optJSONArray("assets");
                if (assets != null) {
                    for (int i = 0; i < assets.length(); i++) {
                        JSONObject a = assets.optJSONObject(i);
                        if (a == null) continue;
                        String name = a.optString("name", "").toLowerCase(Locale.US);
                        if (name.endsWith(".apk")) {
                            apkUrl = a.optString("browser_download_url", "");
                            apkSize = a.optLong("size", 0L);
                            if (!apkUrl.isEmpty()) break;
                        }
                    }
                }
                lastUpdateApkUrl = apkUrl;
                lastUpdateApkSize = apkSize;
                final String info = tag.isEmpty()
                        ? "No releases found"
                        : ("Latest: " + tag + "  |  Installed: " + curVer
                                + (apkSize > 0 ? ("  |  " + (apkSize / (1024L * 1024L)) + " MB") : "")
                                + (notes.isEmpty() ? "" : ("\n\n" + notes)));
                final String outUrl = html;
                runOnUiThread(() -> cb.accept(outUrl, info));
            } catch (Throwable t) {
                final String err = "Check failed: " + t.getMessage();
                runOnUiThread(() -> cb.accept("err", err));
            }
        }).start();
    }

    public String getLastUpdateApkUrl() { return lastUpdateApkUrl; }
    public long getLastUpdateApkSize() { return lastUpdateApkSize; }
    public String getLastDownloadedApkPath() { return lastDownloadedApkPath; }

    private void installApkWithPackageInstaller(File apkFile) throws Exception {
        if (Build.VERSION.SDK_INT >= 26 && !getPackageManager().canRequestPackageInstalls()) {
            Intent perm = new Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES, Uri.parse("package:" + getPackageName()));
            perm.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            startActivity(perm);
            throw new IllegalStateException("NEED_INSTALL_PERMISSION");
        }
        android.content.pm.PackageInstaller pi = getPackageManager().getPackageInstaller();
        android.content.pm.PackageInstaller.SessionParams params =
                new android.content.pm.PackageInstaller.SessionParams(
                        android.content.pm.PackageInstaller.SessionParams.MODE_FULL_INSTALL);
        params.setSize(apkFile.length());
        int sessionId = pi.createSession(params);
        try (android.content.pm.PackageInstaller.Session session = pi.openSession(sessionId)) {
            try (java.io.OutputStream out = session.openWrite("nfsps_update.apk", 0, apkFile.length());
                 FileInputStream in = new FileInputStream(apkFile)) {
                byte[] buf = new byte[65536];
                int n;
                while ((n = in.read(buf)) > 0) out.write(buf, 0, n);
                session.fsync(out);
            }
            Intent intent = new Intent(ACTION_INSTALL_RESULT);
            intent.setPackage(getPackageName());
            int flags = android.app.PendingIntent.FLAG_UPDATE_CURRENT;
            if (Build.VERSION.SDK_INT >= 31) flags |= android.app.PendingIntent.FLAG_MUTABLE;
            android.app.PendingIntent statusIntent = android.app.PendingIntent.getBroadcast(this, sessionId, intent, flags);
            session.commit(statusIntent.getIntentSender());
        }
    }

    public void installDownloadedUpdate(UpdateDownloadCb cb) {
        activeUpdateCb = cb;
        final String path = lastDownloadedApkPath;
        if (path == null || path.isEmpty()) {
            if (cb != null) cb.onInstallStatus("err", "No downloaded APK found");
            return;
        }
        new Thread(() -> {
            try {
                File f = new File(path);
                if (!f.isFile() || f.length() < 1024L) {
                    if (cb != null) runOnUiThread(() -> cb.onInstallStatus("err", "Downloaded APK missing or invalid"));
                    return;
                }
                installApkWithPackageInstaller(f);
            } catch (IllegalStateException permEx) {
                if ("NEED_INSTALL_PERMISSION".equals(permEx.getMessage())) {
                    if (cb != null) runOnUiThread(() -> cb.onInstallStatus("perm", "Allow 'Install unknown apps' and tap INSTALL APK again"));
                } else {
                    String m = permEx.getMessage();
                    if (cb != null) runOnUiThread(() -> cb.onInstallStatus("err", m != null ? m : "Install error"));
                }
            } catch (Throwable t) {
                String m = t.getMessage();
                if (cb != null) runOnUiThread(() -> cb.onInstallStatus("err", m != null ? m : "Install error"));
            }
        }).start();
    }

    public void downloadAndInstallUpdate(String apkUrl, UpdateDownloadCb cb) {
        activeUpdateCb = cb;
        if (apkUrl == null || apkUrl.trim().isEmpty()) {
            if (cb != null) cb.onDone(false, "No APK asset URL in latest release");
            return;
        }
        final long expectedHint = lastUpdateApkSize;
        new Thread(() -> {
            File tmp = null;
            try {
                File cacheDir = getExternalCacheDir();
                if (cacheDir == null) cacheDir = getCacheDir();
                if (!cacheDir.exists()) cacheDir.mkdirs();
                tmp = new File(cacheDir, "nfsps_update.apk.part");
                File outApk = new File(cacheDir, "nfsps_update.apk");

                String curUrl = apkUrl.trim();
                java.net.HttpURLConnection conn = null;
                for (int hop = 0; hop < 8; hop++) {
                    java.net.URL u = new java.net.URL(curUrl);
                    conn = (java.net.HttpURLConnection) u.openConnection();
                    conn.setInstanceFollowRedirects(false);
                    conn.setRequestProperty("User-Agent", "NFSPS-Android-Launcher");
                    conn.setConnectTimeout(15000);
                    conn.setReadTimeout(30000);
                    int code = conn.getResponseCode();
                    if (code == 301 || code == 302 || code == 303 || code == 307 || code == 308) {
                        String loc = conn.getHeaderField("Location");
                        conn.disconnect();
                        if (loc == null || loc.isEmpty()) throw new java.io.IOException("Redirect without Location");
                        curUrl = new java.net.URL(u, loc).toString();
                        continue;
                    }
                    if (code != 200) {
                        conn.disconnect();
                        throw new java.io.IOException("HTTP " + code);
                    }
                    break;
                }
                if (conn == null) throw new java.io.IOException("Too many redirects");
                long total = conn.getContentLengthLong();
                if (total <= 0) total = expectedHint;
                long got = 0L;
                long lastUi = 0L;
                try (InputStream in = new BufferedInputStream(conn.getInputStream());
                     FileOutputStream out = new FileOutputStream(tmp)) {
                    byte[] buf = new byte[65536];
                    int n;
                    while ((n = in.read(buf)) > 0) {
                        out.write(buf, 0, n);
                        got += n;
                        if (cb != null && (got - lastUi >= 131072L || (total > 0 && got == total))) {
                            lastUi = got;
                            final long fg = got, ft = total;
                            runOnUiThread(() -> cb.onProgress(fg, ft));
                        }
                    }
                    out.flush();
                } finally {
                    conn.disconnect();
                }
                if (tmp.length() < 1024L * 100L) {
                    throw new java.io.IOException("Downloaded file too small (" + tmp.length() + " B)");
                }
                byte[] magic = new byte[4];
                try (FileInputStream fi = new FileInputStream(tmp)) {
                    if (fi.read(magic) != 4 || magic[0] != 'P' || magic[1] != 'K' || magic[2] != 3 || magic[3] != 4) {
                        throw new java.io.IOException("Downloaded file is not a valid APK");
                    }
                }
                if (outApk.exists()) outApk.delete();
                if (!tmp.renameTo(outApk)) {
                    try (FileInputStream fi = new FileInputStream(tmp);
                         FileOutputStream fo = new FileOutputStream(outApk)) {
                        byte[] buf = new byte[65536];
                        int n;
                        while ((n = fi.read(buf)) > 0) fo.write(buf, 0, n);
                    }
                    tmp.delete();
                }
                lastDownloadedApkPath = outApk.getAbsolutePath();
                if (cb != null) runOnUiThread(() -> cb.onDone(true, "Downloaded (" + (outApk.length() / (1024L * 1024L)) + " MB). Opening installer..."));
                try {
                    installApkWithPackageInstaller(outApk);
                } catch (IllegalStateException permEx) {
                    if ("NEED_INSTALL_PERMISSION".equals(permEx.getMessage())) {
                        if (cb != null) runOnUiThread(() -> cb.onInstallStatus("perm", "Allow 'Install unknown apps' and tap INSTALL APK again"));
                    } else {
                        throw permEx;
                    }
                }
            } catch (Throwable t) {
                if (tmp != null && tmp.exists()) tmp.delete();
                final String err = "Download failed: " + (t.getMessage() != null ? t.getMessage() : t.getClass().getSimpleName());
                if (cb != null) runOnUiThread(() -> cb.onDone(false, err));
            }
        }).start();
    }

    public String getTelegramUrl() {
        String s = getUiStr("telegram_url", DEFAULT_TELEGRAM_URL);
        return (s == null || s.trim().isEmpty()) ? DEFAULT_TELEGRAM_URL : s.trim();
    }

    public void copyLogToClipboard() {
        try {
            android.content.ClipboardManager cm =
                    (android.content.ClipboardManager) getSystemService(android.content.Context.CLIPBOARD_SERVICE);
            if (cm != null) {
                String txt = "Device: " + Build.MANUFACTURER + " " + Build.MODEL
                        + " | Android " + Build.VERSION.RELEASE + " (SDK " + Build.VERSION.SDK_INT + ")\n"
                        + "Build: " + getRealVersionName() + " (VC " + getRealVersionCode() + ")"
                        + " | Driver: " + getActiveDriver() + "\n\n" + readLogTail(80);
                cm.setPrimaryClip(android.content.ClipData.newPlainText("NFSPS log", txt));
            }
        } catch (Throwable ignored) {}
    }

    /** NFSHPR-style abnormal exit detector using ApplicationExitInfo (Android 11+). */
    private void checkLastGameCrash() {
        if (Build.VERSION.SDK_INT < 30 || menuView == null) return;
        try {
            android.app.ActivityManager am =
                    (android.app.ActivityManager) getSystemService(android.content.Context.ACTIVITY_SERVICE);
            if (am == null) return;
            List<android.app.ApplicationExitInfo> list = am.getHistoricalProcessExitReasons(getPackageName(), 0, 8);
            if (list == null) return;
            long lastSeen = 0;
            try { lastSeen = uiCfg.optLong("last_crash_ts", 0); } catch (Throwable ignored) {}
            for (android.app.ApplicationExitInfo info : list) {
                String pname = info.getProcessName();
                if (pname == null || !pname.endsWith(":game")) continue;
                long ts = info.getTimestamp();
                if (ts <= lastSeen) continue;
                int r = info.getReason();
                String kind = null;
                if (r == 4) kind = "CRASH (JAVA)";
                else if (r == 5) kind = "NATIVE CRASH (SIGSEGV / ABORT)";
                else if (r == 6) kind = "ANR (FREEZE)";
                else if (r == 3) kind = "LOW MEMORY (OOM)";
                if (kind == null) continue;
                setUiVal("last_crash_ts", String.valueOf(ts));
                String desc = info.getDescription();
                String detail = "Process: " + pname
                        + "\nReason: " + kind
                        + (desc != null && !desc.isEmpty() ? ("\nDetail: " + desc) : "")
                        + "\nBuild: " + getRealVersionName() + " (VC " + getRealVersionCode() + ")"
                        + "\nDriver: " + getActiveDriver();
                final String fk = kind, fd = detail;
                runOnUiThread(() -> menuView.showCrashModal(fk, fd));
                break;
            }
        } catch (Throwable ignored) {}
    }

    public void openExternalUrl(String url) {
        try {
            Intent i = new Intent(Intent.ACTION_VIEW, Uri.parse(url));
            i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            startActivity(i);
        } catch (Throwable t) {
            Toast.makeText(this, "Cannot open URL: " + t.getMessage(), Toast.LENGTH_SHORT).show();
        }
    }

    /* Exact same GitHub Issues feedback flow as NFSHPR MainActivity.openGitHubIssue */
    public void openFeedbackIssue(String extraNotes) {
        try {
            String repo = getGithubRepo();
            String title = "[NFSPS Android] Bug Report " + getRealVersionName();
            String body = "## Device\n"
                    + "- Model: " + Build.MANUFACTURER + " " + Build.MODEL + "\n"
                    + "- Android: " + Build.VERSION.RELEASE + " (SDK " + Build.VERSION.SDK_INT + ")\n"
                    + "- Build: " + getRealVersionName() + " (VC " + getRealVersionCode() + ")\n"
                    + "- Driver: " + getActiveDriver() + "\n"
                    + "- Shift mode: " + getRtCfg("shift_mode", "2") + "\n\n"
                    + "## Description\n" + (extraNotes != null ? extraNotes : "") + "\n\n"
                    + "## Log tail\n```\n" + readLogTail(30) + "\n```\n";
            String tEnc = java.net.URLEncoder.encode(title, "UTF-8");
            String bEnc = java.net.URLEncoder.encode(body, "UTF-8");
            openExternalUrl(getGithubProfileUrl());
        } catch (Throwable t) {
            Toast.makeText(this, "Feedback error: " + t.getMessage(), Toast.LENGTH_SHORT).show();
        }
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (resultCode != RESULT_OK || data == null || data.getData() == null) return;
        Uri uri = data.getData();
        if (requestCode == REQ_PICK_DRIVER) {
            Toast.makeText(this, "Importing driver...", Toast.LENGTH_SHORT).show();
            new Thread(() -> importCustomDriverFromUri(uri)).start();
        } else if (requestCode == REQ_PICK_LOC_ZIP) {
            Toast.makeText(this, "Installing localization archive...", Toast.LENGTH_SHORT).show();
            new Thread(() -> importLocalizationZipFromUri(uri)).start();
        } else if (requestCode == REQ_PICK_SAVE_ZIP) {
            Toast.makeText(this, "Importing save archive safely...", Toast.LENGTH_SHORT).show();
            new Thread(() -> importSaveZipFromUri(uri)).start();
        } else if (requestCode == REQ_PICK_GAME_ARCHIVE) {
            extractGameArchiveFromUri(uri);
        }
    }

    public void pickGameArchive() {
        if (!hasStoragePermission()) {
            Toast.makeText(this, i18n.t("grant"), Toast.LENGTH_LONG).show();
            requestStoragePermission();
            return;
        }
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType("*/*");
        startActivityForResult(i, REQ_PICK_GAME_ARCHIVE);
    }

    private void extractGameArchiveFromUri(Uri uri) {
        if (sGamePackRunning) return;
        if (!ensureArchiveLib()) {
            Toast.makeText(this, "libnfsps_archive.so unavailable", Toast.LENGTH_LONG).show();
            return;
        }
        final android.os.ParcelFileDescriptor pfd;
        final long totalLen;
        try {
            pfd = getContentResolver().openFileDescriptor(uri, "r");
            if (pfd == null) {
                Toast.makeText(this, "Cannot open archive", Toast.LENGTH_LONG).show();
                return;
            }
            long sz = pfd.getStatSize();
            totalLen = sz > 0 ? sz : 1L;
        } catch (Throwable t) {
            Toast.makeText(this, "Open error: " + t.getMessage(), Toast.LENGTH_LONG).show();
            return;
        }

        sGamePackRunning = true;
        float d = getResources().getDisplayMetrics().density;
        final android.widget.FrameLayout overlay = new android.widget.FrameLayout(this);
        overlay.setBackgroundColor(0xE6080A0C);
        overlay.setClickable(true);

        android.widget.LinearLayout card = new android.widget.LinearLayout(this);
        card.setOrientation(android.widget.LinearLayout.VERTICAL);
        android.graphics.drawable.GradientDrawable bg = new android.graphics.drawable.GradientDrawable();
        bg.setColor(0xFFE3E4E1);
        bg.setStroke(Math.round(3 * d), 0xFF0A0A0A);
        card.setBackground(bg);
        int pad = Math.round(20 * d);
        card.setPadding(pad, pad, pad, pad);

        android.widget.TextView title = new android.widget.TextView(this);
        title.setText(i18n.t("extract_title"));
        title.setTextColor(0xFF0A0A0A);
        title.setTextSize(android.util.TypedValue.COMPLEX_UNIT_SP, 16);
        title.setTypeface(android.graphics.Typeface.create("sans-serif-condensed", android.graphics.Typeface.BOLD));
        card.addView(title);

        final android.widget.TextView status = new android.widget.TextView(this);
        status.setText(i18n.t("extract_prep"));
        status.setTextColor(0xFF222222);
        status.setTextSize(android.util.TypedValue.COMPLEX_UNIT_SP, 12);
        status.setPadding(0, Math.round(8 * d), 0, Math.round(10 * d));
        card.addView(status);

        final android.widget.ProgressBar pb = new android.widget.ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal);
        styleExtractProgressBar(pb);
        pb.setMax(1000);
        pb.setProgress(0);
        card.addView(pb, new android.widget.LinearLayout.LayoutParams(Math.round(320 * d), Math.round(18 * d)));

        overlay.addView(card, new android.widget.FrameLayout.LayoutParams(
                android.view.ViewGroup.LayoutParams.WRAP_CONTENT,
                android.view.ViewGroup.LayoutParams.WRAP_CONTENT,
                android.view.Gravity.CENTER));
        ((android.view.ViewGroup) getWindow().getDecorView()).addView(overlay);

        final android.os.Handler ui = new android.os.Handler(android.os.Looper.getMainLooper());
        final Runnable poll = new Runnable() {
            @Override public void run() {
                if (!sGamePackRunning) return;
                long done = nativeGetExtractBytes();
                int files = nativeGetExtractFiles();
                long mbDone = done / (1024L * 1024L);
                long mbTotal = Math.max(1L, totalLen / (1024L * 1024L));
                status.setText(String.format(java.util.Locale.US, i18n.t("extract_prog"), files, mbDone, mbTotal));
                int frac = (int) Math.min(990L, (done * 1000L) / Math.max(1L, totalLen));
                pb.setProgress(frac);
                ui.postDelayed(this, 250);
            }
        };
        ui.postDelayed(poll, 200);

        new Thread(() -> {
            String err = null;
            int extracted = -1;
            try {
                File targetRoot = new File(GAME_DIR).getCanonicalFile();
                if (!targetRoot.exists()) targetRoot.mkdirs();
                String[] errOut = new String[1];
                extracted = nativeExtractArchiveOffset(
                        pfd.getFd(), 0L, totalLen,
                        targetRoot.getPath(), false, errOut);
                if (extracted >= 0) {
                    try {
                        File nm = new File(targetRoot, ".nomedia");
                        if (!nm.exists()) nm.createNewFile();
                    } catch (Throwable ignored) {}
                } else {
                    err = errOut[0] != null ? errOut[0] : ("error " + extracted);
                }
            } catch (Throwable t) {
                err = t.getMessage();
            } finally {
                try { pfd.close(); } catch (Throwable ignored) {}
            }
            final int fCount = extracted;
            final String fErr = err;
            ui.post(() -> {
                sGamePackRunning = false;
                ui.removeCallbacks(poll);
                if (overlay.getParent() instanceof android.view.ViewGroup) {
                    ((android.view.ViewGroup) overlay.getParent()).removeView(overlay);
                }
                if (fCount >= 0) {
                    Toast.makeText(this, "Game data extracted (" + fCount + " files)", Toast.LENGTH_LONG).show();
                    if (sWizardRefreshCb != null) sWizardRefreshCb.run();
                    if (menuView != null) menuView.refreshStatus();
                } else {
                    Toast.makeText(this, "Extract failed: " + fErr, Toast.LENGTH_LONG).show();
                }
            });
        }).start();
    }

    @SuppressWarnings("deprecation")
    private void applyImmersive() {
        Window w = getWindow();
        if (w == null) return;
        View decor = w.peekDecorView();
        if (decor == null) return;
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            w.setDecorFitsSystemWindows(false);
            android.view.WindowInsetsController c = decor.getWindowInsetsController();
            if (c != null) {
                c.hide(android.view.WindowInsets.Type.statusBars() | android.view.WindowInsets.Type.navigationBars());
                c.setSystemBarsBehavior(
                        android.view.WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
            }
        }
        decor.setSystemUiVisibility(
                View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                        | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                        | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                        | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                        | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                        | View.SYSTEM_UI_FLAG_FULLSCREEN
        );
        w.setStatusBarColor(Color.BLACK);
        w.setNavigationBarColor(Color.BLACK);
    }

    public boolean hasStoragePermission() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            return Environment.isExternalStorageManager();
        }
        return true;
    }

    public void requestStoragePermission() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            try {
                Intent i = new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION,
                        Uri.parse("package:" + getPackageName()));
                startActivity(i);
            } catch (Throwable t) {
                try {
                    startActivity(new Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION));
                } catch (Throwable ignored) {}
            }
        }
    }

    public boolean isGameDataReady() {
        File exe = new File(resolveGameDir(), "nfs.exe");
        return exe.isFile() && exe.length() > 10_000_000L;
    }

    public long getGameExeSizeMb() {
        File exe = new File(resolveGameDir(), "nfs.exe");
        return exe.isFile() ? (exe.length() / (1024L * 1024L)) : 0L;
    }

    public File getDriverCacheDir() {
        File d = new File(getFilesDir(), "drivers");
        if (!d.exists()) d.mkdirs();
        return d;
    }

    public List<String> listAvailableDrivers() {
        List<String> out = new ArrayList<>();
        out.add("system");
        out.add("libvulkan_freedreno.so");
        out.add("libvulkan_freedreno_gen8.so");
        File[] files = getDriverCacheDir().listFiles();
        if (files != null) {
            for (File f : files) {
                if (f.isFile() && f.getName().toLowerCase(Locale.US).endsWith(".so")) {
                    String n = f.getName();
                    if (!out.contains(n)) out.add(n);
                }
            }
        }
        return out;
    }

    public String getActiveDriver() {
        String d = getRtCfg("vk_driver", "");
        if (!d.isEmpty()) return d;
        return "1".equals(getRtCfg("turnip", "0")) ? "libvulkan_freedreno.so" : "system";
    }

    public void setActiveDriver(String name) {
        rtCfg.put("vk_driver", name);
        rtCfg.put("turnip", "system".equals(name) ? "0" : "1");
        saveConfigs();
    }

    public void pickCustomDriver() {
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType("*/*");
        startActivityForResult(i, REQ_PICK_DRIVER);
    }

    public void pickLocalizationArchive() {
        if (!hasStoragePermission()) {
            Toast.makeText(this, "Grant All Files Access first", Toast.LENGTH_LONG).show();
            requestStoragePermission();
            return;
        }
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType("*/*");
        startActivityForResult(i, REQ_PICK_LOC_ZIP);
    }

    public void openLocalizationDownload() {
        openUrl(LOCALIZATION_DOWNLOAD_URL);
    }

    public void openUrl(String url) {
        try {
            startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse(url)));
        } catch (Throwable t) {
            Toast.makeText(this, "Cannot open URL: " + t.getMessage(), Toast.LENGTH_SHORT).show();
        }
    }

    private String queryDisplayName(Uri uri) {
        try (Cursor c = getContentResolver().query(uri, new String[]{OpenableColumns.DISPLAY_NAME}, null, null, null)) {
            if (c != null && c.moveToFirst()) return c.getString(0);
        } catch (Throwable ignored) {}
        String seg = uri.getLastPathSegment();
        return seg != null ? new File(seg).getName() : "driver.so";
    }

    private static String sanitizeDriverName(String raw) {
        String base = new File(raw != null ? raw : "driver.so").getName().replaceAll("[^A-Za-z0-9._-]", "_");
        if (!base.toLowerCase(Locale.US).endsWith(".so")) base = base + ".so";
        return base;
    }

    private void importCustomDriverFromUri(Uri uri) {
        try {
            File cacheDir = getDriverCacheDir();
            String origName = queryDisplayName(uri);
            String savedName = null;
            byte[] buf = new byte[65536];

            try (InputStream raw = getContentResolver().openInputStream(uri);
                 BufferedInputStream bis = new BufferedInputStream(raw)) {
                bis.mark(8);
                byte[] magic = new byte[4];
                int mr = bis.read(magic, 0, 4);
                bis.reset();
                boolean isZip = (mr >= 2 && magic[0] == 'P' && magic[1] == 'K');
                boolean isElf = (mr >= 4 && magic[0] == 0x7F && magic[1] == 'E' && magic[2] == 'L' && magic[3] == 'F');
                if (isZip) {
                    try (ZipInputStream zis = new ZipInputStream(bis)) {
                        ZipEntry ze;
                        while ((ze = zis.getNextEntry()) != null) {
                            if (ze.isDirectory()) continue;
                            String zn = new File(ze.getName()).getName();
                            if (zn.toLowerCase(Locale.US).endsWith(".so")) {
                                savedName = sanitizeDriverName(zn);
                                File dst = new File(cacheDir, savedName);
                                try (FileOutputStream fos = new FileOutputStream(dst)) {
                                    int n;
                                    while ((n = zis.read(buf)) > 0) fos.write(buf, 0, n);
                                }
                                break;
                            }
                        }
                    }
                    if (savedName == null) throw new IllegalStateException("No .so found in ZIP");
                } else if (isElf) {
                    savedName = sanitizeDriverName(origName);
                    File dst = new File(cacheDir, savedName);
                    try (FileOutputStream fos = new FileOutputStream(dst)) {
                        int n;
                        while ((n = bis.read(buf)) > 0) fos.write(buf, 0, n);
                    }
                } else {
                    throw new IllegalStateException("Select a valid Vulkan driver .so or .zip");
                }
            }
            final String finalName = savedName;
            runOnUiThread(() -> {
                setActiveDriver(finalName);
                Toast.makeText(this, "Driver imported & active: " + finalName, Toast.LENGTH_LONG).show();
                if (menuView != null) menuView.reloadCurrentPanel();
            });
        } catch (Throwable t) {
            final String err = t.getMessage();
            runOnUiThread(() -> Toast.makeText(this, "Driver import failed: " + err, Toast.LENGTH_LONG).show());
        }
    }

    public void pickSaveArchive() {
        try {
            Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
            i.addCategory(Intent.CATEGORY_OPENABLE);
            i.setType("*/*");
            startActivityForResult(i, REQ_PICK_SAVE_ZIP);
        } catch (Throwable t) {
            Toast.makeText(this, "Picker err: " + t.getMessage(), Toast.LENGTH_SHORT).show();
        }
    }

    private void importSaveZipFromUri(Uri uri) {
        try {
            // Mandatory backup before touching any existing save files.
            backupSaves();

            File saveRoot = new File(GAME_DIR + "/Save").getCanonicalFile();
            if (!saveRoot.exists()) saveRoot.mkdirs();
            String rootPrefix = saveRoot.getPath() + File.separator;
            int extracted = 0;
            byte[] buf = new byte[65536];

            try (InputStream raw = getContentResolver().openInputStream(uri);
                 BufferedInputStream bis = new BufferedInputStream(raw);
                 ZipInputStream zis = new ZipInputStream(bis)) {
                ZipEntry ze;
                while ((ze = zis.getNextEntry()) != null) {
                    String name = ze.getName().replace('\\', '/');
                    while (name.startsWith("/")) name = name.substring(1);
                    if (name.isEmpty()) continue;
                    String low = name.toLowerCase(Locale.US);
                    if (low.startsWith("save/")) name = name.substring(5);
                    else if (low.startsWith("nfs prostreet/")) name = name.substring(14);
                    if (name.isEmpty()) continue;

                    File out = new File(saveRoot, name).getCanonicalFile();
                    if (!out.getPath().startsWith(rootPrefix)) {
                        throw new SecurityException("Blocked zip-slip entry: " + name);
                    }
                    if (ze.isDirectory()) {
                        out.mkdirs();
                        continue;
                    }
                    File parent = out.getParentFile();
                    if (parent != null && !parent.exists()) parent.mkdirs();
                    File tmp = new File(out.getPath() + ".tmp");
                    long written = 0;
                    try (FileOutputStream fos = new FileOutputStream(tmp)) {
                        int n;
                        while ((n = zis.read(buf)) > 0) {
                            fos.write(buf, 0, n);
                            written += n;
                        }
                        fos.getFD().sync();
                    }
                    if (written == 0) {
                        tmp.delete();
                        continue; // Never overwrite an existing save with an empty/corrupt file.
                    }
                    if (out.exists()) {
                        File bak = new File(out.getPath() + ".bak");
                        if (bak.exists()) bak.delete();
                        out.renameTo(bak);
                    }
                    if (!tmp.renameTo(out)) {
                        throw new java.io.IOException("Failed atomic move for " + name);
                    }
                    extracted++;
                }
            }
            final int count = extracted;
            runOnUiThread(() -> Toast.makeText(this,
                    count > 0 ? ("Save imported safely (" + count + " files, backup created)")
                              : "No valid save files found in archive",
                    Toast.LENGTH_LONG).show());
        } catch (Throwable t) {
            final String err = t.getMessage();
            runOnUiThread(() -> Toast.makeText(this, "Save import failed: " + err, Toast.LENGTH_LONG).show());
        }
    }

    private void importLocalizationZipFromUri(Uri uri) {
        try {
            File targetRoot = resolveGameDir().getCanonicalFile();
            if (!targetRoot.exists()) targetRoot.mkdirs();

            if (ensureArchiveLib()) {
                try (android.os.ParcelFileDescriptor pfd = getContentResolver().openFileDescriptor(uri, "r")) {
                    if (pfd != null) {
                        String[] errOut = new String[1];
                        int res = nativeExtractArchive(pfd.getFd(), targetRoot.getPath(), true, errOut);
                        if (res >= 0) {
                            final int count = res;
                            runOnUiThread(() -> {
                                Toast.makeText(this, "Localization installed (" + count + " files)", Toast.LENGTH_LONG).show();
                                if (menuView != null) menuView.refreshStatus();
                            });
                            return;
                        }
                        throw new IllegalStateException(
                                (errOut[0] != null && !errOut[0].isEmpty()) ? errOut[0] : ("archive error " + res));
                    }
                }
            }

            /* Fallback: Java ZipInputStream (ZIP only) if native library is unavailable */
            String rootPrefix = targetRoot.getPath() + File.separator;
            int extracted = 0;
            byte[] buf = new byte[65536];

            try (InputStream raw = getContentResolver().openInputStream(uri);
                 BufferedInputStream bis = new BufferedInputStream(raw);
                 ZipInputStream zis = new ZipInputStream(bis)) {
                ZipEntry ze;
                while ((ze = zis.getNextEntry()) != null) {
                    String name = ze.getName().replace('\\', '/');
                    if (name.startsWith("/")) name = name.substring(1);
                    if (name.isEmpty()) continue;
                    File out = new File(targetRoot, name).getCanonicalFile();
                    if (!out.getPath().startsWith(rootPrefix)) {
                        throw new SecurityException("Blocked zip-slip entry: " + name);
                    }
                    if (ze.isDirectory()) {
                        out.mkdirs();
                        continue;
                    }
                    File parent = out.getParentFile();
                    if (parent != null && !parent.exists()) parent.mkdirs();
                    try (FileOutputStream fos = new FileOutputStream(out)) {
                        int n;
                        while ((n = zis.read(buf)) > 0) fos.write(buf, 0, n);
                    }
                    extracted++;
                }
            }
            final int count = extracted;
            runOnUiThread(() -> {
                Toast.makeText(this, "Localization installed (" + count + " files)", Toast.LENGTH_LONG).show();
                if (menuView != null) menuView.refreshStatus();
            });
        } catch (Throwable t) {
            final String err = t.getMessage();
            runOnUiThread(() -> Toast.makeText(this, "Localization error: " + err, Toast.LENGTH_LONG).show());
        }
    }

    public String getRtCfg(String key, String defVal) {
        String v = rtCfg.get(key);
        return (v != null && !v.isEmpty()) ? v : defVal;
    }

    public void setRtCfg(String key, String val) {
        rtCfg.put(key, val);
        saveConfigs();
    }

    public int getUiInt(String key, int defVal) {
        return uiCfg.optInt(key, defVal);
    }

    public String getUiStr(String key, String defVal) {
        return uiCfg.optString(key, defVal);
    }

    public void setUiVal(String key, Object val) {
        try {
            uiCfg.put(key, val);
        } catch (Throwable ignored) {}
        saveConfigs();
    }

    public void loadConfigs() {
        rtCfg.clear();
        File f = new File(RT_CFG_PATH);
        if (f.isFile()) {
            try (BufferedReader br = new BufferedReader(
                    new InputStreamReader(new FileInputStream(f), StandardCharsets.UTF_8))) {
                String line;
                while ((line = br.readLine()) != null) {
                    String s = line.trim();
                    if (s.isEmpty() || s.startsWith("#")) continue;
                    int eq = s.indexOf('=');
                    if (eq > 0) {
                        rtCfg.put(s.substring(0, eq).trim(), s.substring(eq + 1).trim());
                    }
                }
            } catch (Throwable ignored) {}
        }
        File uf = new File(UI_JSON_PATH);
        if (uf.isFile()) {
            try {
                byte[] b = readAllBytes(uf);
                uiCfg = new JSONObject(new String(b, StandardCharsets.UTF_8));
            } catch (Throwable ignored) {
                uiCfg = new JSONObject();
            }
        }
    }

    public void saveConfigs() {
        try {
            File dir = new File(GAME_DIR);
            if (!dir.exists()) dir.mkdirs();
            StringBuilder sb = new StringBuilder();
            for (Map.Entry<String, String> e : rtCfg.entrySet()) {
                sb.append(e.getKey()).append('=').append(e.getValue()).append('\n');
            }
            try (FileOutputStream fos = new FileOutputStream(RT_CFG_PATH)) {
                fos.write(sb.toString().getBytes(StandardCharsets.UTF_8));
            }
            try (FileOutputStream fos = new FileOutputStream(UI_JSON_PATH)) {
                fos.write(uiCfg.toString(2).getBytes(StandardCharsets.UTF_8));
            }
        } catch (Throwable t) {
            Toast.makeText(this, "Save err: " + t.getMessage(), Toast.LENGTH_SHORT).show();
        }
    }

    public void launchGame() {
        if (!hasStoragePermission()) {
            Toast.makeText(this, "Grant All Files Access first", Toast.LENGTH_LONG).show();
            requestStoragePermission();
            return;
        }
        if (!isGameDataReady()) {
            Toast.makeText(this, "Missing /sdcard/nfsps/nfs.exe", Toast.LENGTH_LONG).show();
            return;
        }
        saveConfigs();
        restoreOriginalEnglishIfNeeded();
        Intent i = new Intent(this, GameActivity.class);
        i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_CLEAR_TOP);
        startActivity(i);
    }

    /**
     * Some Russian PC repacks overwrite English_*.bin with Russian_*.bin while leaving
     * untouched originals in English_ficken.bin / ficken_Frontend.bin / ficken_InGame.bin.
     * Restore English_*.bin strictly when English_Global.bin is byte-identical to
     * Russian_Global.bin and the backup files exist beside it.
     */
    private static File findFileIgnoreCase(File dir, String name) {
        if (dir == null || !dir.isDirectory()) return null;
        File[] list = dir.listFiles();
        if (list == null) return null;
        for (File f : list) {
            if (f.isFile() && f.getName().equalsIgnoreCase(name)) return f;
        }
        return null;
    }

    private void restoreOriginalEnglishIfNeeded() {
        try {
            File root = resolveGameDir();
            if (root == null) return;
            File langDir = findDirIgnoreCase(root, "LANGUAGES");
            if (langDir == null || !langDir.isDirectory()) return;
            File engG = findFileIgnoreCase(langDir, "English_Global.bin");
            File rusG = findFileIgnoreCase(langDir, "Russian_Global.bin");
            File bakG = findFileIgnoreCase(langDir, "English_ficken.bin");
            if (engG == null || rusG == null || bakG == null) return;
            if (engG.length() != rusG.length() || bakG.length() == rusG.length()) return;
            if (!filesEqualBytes(engG, rusG)) return;
            copyFileOverwrite(bakG, engG);
            File bakF = findFileIgnoreCase(langDir, "ficken_Frontend.bin");
            File engF = findFileIgnoreCase(langDir, "English_Frontend.bin");
            if (bakF != null && engF != null) copyFileOverwrite(bakF, engF);
            File bakI = findFileIgnoreCase(langDir, "ficken_InGame.bin");
            File engI = findFileIgnoreCase(langDir, "English_InGame.bin");
            if (bakI != null && engI != null) copyFileOverwrite(bakI, engI);
        } catch (Throwable ignored) {}
    }

    private static boolean filesEqualBytes(File a, File b) {
        if (a.length() != b.length()) return false;
        try (InputStream ia = new FileInputStream(a); InputStream ib = new FileInputStream(b)) {
            byte[] ba = new byte[8192], bb = new byte[8192];
            int na;
            while ((na = ia.read(ba)) > 0) {
                int nb = 0;
                while (nb < na) {
                    int r = ib.read(bb, nb, na - nb);
                    if (r < 0) return false;
                    nb += r;
                }
                for (int i = 0; i < na; i++) if (ba[i] != bb[i]) return false;
            }
            return true;
        } catch (Throwable t) {
            return false;
        }
    }

    private static void copyFileOverwrite(File src, File dst) throws java.io.IOException {
        try (InputStream in = new FileInputStream(src); java.io.OutputStream out = new FileOutputStream(dst, false)) {
            byte[] buf = new byte[32768];
            int n;
            while ((n = in.read(buf)) > 0) out.write(buf, 0, n);
        }
    }

    public String readLogTail(int maxLines) {
        File f = new File(LOG_PATH);
        if (!f.isFile()) return "Log not found: " + LOG_PATH;
        try {
            java.util.ArrayDeque<String> q = new java.util.ArrayDeque<>();
            try (BufferedReader br = new BufferedReader(
                    new InputStreamReader(new FileInputStream(f), StandardCharsets.UTF_8))) {
                String line;
                while ((line = br.readLine()) != null) {
                    if (q.size() >= maxLines) q.removeFirst();
                    q.addLast(line);
                }
            }
            StringBuilder sb = new StringBuilder();
            for (String s : q) sb.append(s).append('\n');
            return sb.length() == 0 ? "(empty log)" : sb.toString();
        } catch (Throwable t) {
            return "Read error: " + t.getMessage();
        }
    }

    public String backupSaves() {
        String ts = new SimpleDateFormat("yyyyMMdd_HHmmss", Locale.US).format(new Date());
        File dst = new File(SAVES_BACKUP_DIR, "backup_" + ts);
        try {
            if (!dst.exists() && !dst.mkdirs()) return "Failed to create backup dir";
            int copied = 0;
            String[] cands = {RT_CFG_PATH, UI_JSON_PATH, TOUCH_LAYOUT_PATH, LOG_PATH};
            for (String p : cands) {
                File src = new File(p);
                if (src.isFile()) {
                    try (FileOutputStream fos = new FileOutputStream(new File(dst, src.getName()))) {
                        fos.write(readAllBytes(src));
                        copied++;
                    }
                }
            }
            copied += backupDirRecursive(new File(GAME_DIR + "/Save"), new File(dst, "Save"));
            return "Backup OK (" + copied + " files) -> " + dst.getName();
        } catch (Throwable t) {
            return "Backup failed: " + t.getMessage();
        }
    }

    private int backupDirRecursive(File src, File dst) {
        if (src == null || !src.exists()) return 0;
        if (src.isFile()) {
            try {
                File parent = dst.getParentFile();
                if (parent != null && !parent.exists()) parent.mkdirs();
                try (FileOutputStream fos = new FileOutputStream(dst)) {
                    fos.write(readAllBytes(src));
                }
                return 1;
            } catch (Throwable ignored) {
                return 0;
            }
        }
        File[] kids = src.listFiles();
        if (kids == null) return 0;
        int n = 0;
        for (File k : kids) n += backupDirRecursive(k, new File(dst, k.getName()));
        return n;
    }

    private static byte[] readAllBytes(File f) throws Exception {
        byte[] buf = new byte[(int) Math.min(f.length(), 8 * 1024 * 1024)];
        try (FileInputStream fis = new FileInputStream(f)) {
            int off = 0;
            while (off < buf.length) {
                int r = fis.read(buf, off, buf.length - off);
                if (r <= 0) break;
                off += r;
            }
            if (off == buf.length) return buf;
            byte[] out = new byte[off];
            System.arraycopy(buf, 0, out, 0, off);
            return out;
        }
    }
}
