package com.bernzy;

import android.animation.ValueAnimator;
import android.annotation.SuppressLint;
import android.app.Activity;
import android.content.Context;
import android.content.res.ColorStateList;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.PixelFormat;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.util.DisplayMetrics;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowManager;
import android.view.animation.DecelerateInterpolator;
import android.widget.FrameLayout;
import android.widget.HorizontalScrollView;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.SeekBar;
import android.widget.TextView;

import java.util.ArrayList;
import java.util.List;

public class Floater {

    public static native String getObfuscatedString(int id);
    public static native int getObfuscatedColor(int id);
    public static native void Functions();
    public static native void ChangesID(int ID, int Value);
    public static native void ChangesString(int ID, String text);
    public static native void approveLoginFromServer();
    public static native void ftKZXivSr(Context context);
    public static native String getBase64Icon();
    public static native void PxbftKZXivSr(ESPView espView, Canvas canvas, int width, int height);
    public static native boolean isConnectedNative();

    public static boolean serviceTestQueued = false;
    public static int PrimaryColor = 0xFF19C3E6;
    public static int SCREEN_WIDTH = 0;
    public static int SCREEN_HEIGHT = 0;

    public static Context context;
    private static WindowManager windowManager;
    private static WindowManager.LayoutParams drawParams;
    private static WindowManager.LayoutParams dockParams;
    private static WindowManager.LayoutParams panelParams;
    private static ESPView drawView;
    private static PreviewView previewView;
    private static boolean pvBox = true, pvSkeleton = true, pvLine = false;
    private static boolean pvName = true, pvHealth = true, pvDistance = true;
    private static int pvColor = 0xFF19C3E6;
    private static FrameLayout rootFrame;
    private static LinearLayout dockView;
    private static LinearLayout panelView;
    private static LinearLayout tabStrip;
    private static FrameLayout pagesContainer;
    private static TextView statusText;
    private static View statusDot;
    private static final List<String> tabNames = new ArrayList<>();
    private static final List<LinearLayout> tabPages = new ArrayList<>();
    private static final List<TextView> tabButtons = new ArrayList<>();
    private static int currentTab = 0;
    private static boolean panelExpanded = false;
    private static boolean functionsBuilt = false;
    private static boolean overlayReady = false;
    private static float density = 2.75f;

    private static final int COLOR_TEXT = 0xFFF4F5FA;
    private static final int COLOR_MUTED = 0xFF8B91A7;
    private static final int COLOR_CARD = 0x12FFFFFF;
    private static final int COLOR_CARD_STROKE = 0x1FFFFFFF;
    private static final int COLOR_ACCENT_2 = 0xFF2B7CF6;
    private static final Handler handler = new Handler(Looper.getMainLooper());

    public Floater(Context globContext) {
        context = globContext;
        PrimaryColor = 0xFF19C3E6;
        DisplayMetrics dm = context.getResources().getDisplayMetrics();
        density = dm.density;
        SCREEN_WIDTH = dm.widthPixels;
        SCREEN_HEIGHT = dm.heightPixels;

        windowManager = (WindowManager) context.getSystemService(Context.WINDOW_SERVICE);
        addDrawOverlay();
        addDock();
        addPanel();
        overlayReady = true;

        // Menu built from native once. Retry a few times in case login/native
        // unlock lands slightly after the floating icon.
        scheduleFunctionsBuild(700);
        startConnectionWatchdog();
    }

    private static int dp(float value) {
        return Math.round(value * density);
    }

    public static int Width() {
        DisplayMetrics dm = context != null
                ? context.getResources().getDisplayMetrics()
                : android.content.res.Resources.getSystem().getDisplayMetrics();
        return dm.widthPixels > 0 ? dm.widthPixels : SCREEN_WIDTH;
    }

    public static int Height() {
        DisplayMetrics dm = context != null
                ? context.getResources().getDisplayMetrics()
                : android.content.res.Resources.getSystem().getDisplayMetrics();
        return dm.heightPixels > 0 ? dm.heightPixels : SCREEN_HEIGHT;
    }

    // ------------------------------------------------------------------ overlay

    private void addDrawOverlay() {
        int flag = Build.VERSION.SDK_INT >= Build.VERSION_CODES.O
                ? WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY
                : WindowManager.LayoutParams.TYPE_PHONE;
        drawParams = new WindowManager.LayoutParams(
                WindowManager.LayoutParams.MATCH_PARENT,
                WindowManager.LayoutParams.MATCH_PARENT,
                flag,
                WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE
                        | WindowManager.LayoutParams.FLAG_NOT_TOUCHABLE
                        | WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN
                        | WindowManager.LayoutParams.FLAG_LAYOUT_NO_LIMITS,
                PixelFormat.TRANSLUCENT);
        drawParams.gravity = Gravity.TOP | Gravity.START;
        drawView = new ESPView(context);
        windowManager.addView(drawView, drawParams);
    }

    private static GradientDrawable rounded(int color, float radiusDp, int strokeColor) {
        GradientDrawable gd = new GradientDrawable();
        gd.setShape(GradientDrawable.RECTANGLE);
        gd.setColor(color);
        gd.setCornerRadius(dp(radiusDp));
        if (strokeColor != 0) gd.setStroke(Math.max(1, dp(1)), strokeColor);
        return gd;
    }

    private static GradientDrawable gradient(int start, int end, float radiusDp) {
        GradientDrawable gd = new GradientDrawable(
                GradientDrawable.Orientation.TL_BR, new int[]{start, end});
        gd.setShape(GradientDrawable.RECTANGLE);
        gd.setCornerRadius(dp(radiusDp));
        return gd;
    }

    @SuppressLint("ClickableViewAccessibility")
    private void addDock() {
        int flag = Build.VERSION.SDK_INT >= Build.VERSION_CODES.O
                ? WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY
                : WindowManager.LayoutParams.TYPE_PHONE;
        dockParams = new WindowManager.LayoutParams(
                WindowManager.LayoutParams.WRAP_CONTENT,
                WindowManager.LayoutParams.WRAP_CONTENT,
                flag,
                WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE,
                PixelFormat.TRANSLUCENT);
        dockParams.gravity = Gravity.TOP | Gravity.START;
        dockParams.x = dp(10);
        dockParams.y = dp(140);

        dockView = new LinearLayout(context);
        dockView.setOrientation(LinearLayout.HORIZONTAL);
        dockView.setGravity(Gravity.CENTER_VERTICAL);
        dockView.setPadding(dp(4), dp(4), dp(8), dp(4));
        dockView.setBackground(gradient(0xF213C2E8, 0xF22B7CF6, 26));
        dockView.setElevation(dp(8));

        TextView glyph = new TextView(context);
        glyph.setText("6");
        glyph.setTextColor(Color.WHITE);
        glyph.setTextSize(TypedValue.COMPLEX_UNIT_SP, 14);
        glyph.setTypeface(Typeface.create(Typeface.DEFAULT, Typeface.BOLD));
        glyph.setGravity(Gravity.CENTER);
        glyph.setBackground(rounded(0x33FFFFFF, 13, 0x40FFFFFF));
        dockView.addView(glyph, new LinearLayout.LayoutParams(dp(26), dp(26)));

        TextView label = new TextView(context);
        label.setText("SIXTH");
        label.setTextColor(Color.WHITE);
        label.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10);
        label.setTypeface(Typeface.create(Typeface.DEFAULT, Typeface.BOLD));
        label.setLetterSpacing(0.08f);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.leftMargin = dp(5);
        dockView.addView(label, lp);

        dockView.setOnTouchListener(new View.OnTouchListener() {
            private float downX, downY;
            private int startX, startY;
            private boolean moved;

            @Override
            public boolean onTouch(View v, MotionEvent event) {
                switch (event.getActionMasked()) {
                    case MotionEvent.ACTION_DOWN:
                        downX = event.getRawX();
                        downY = event.getRawY();
                        startX = dockParams.x;
                        startY = dockParams.y;
                        moved = false;
                        v.animate().scaleX(0.96f).scaleY(0.96f).setDuration(80).start();
                        return true;
                    case MotionEvent.ACTION_MOVE: {
                        float dx = event.getRawX() - downX;
                        float dy = event.getRawY() - downY;
                        if (Math.abs(dx) > dp(6) || Math.abs(dy) > dp(6)) moved = true;
                        dockParams.x = clamp(startX + (int) dx, -dp(20), Width() - dp(20));
                        dockParams.y = clamp(startY + (int) dy, 0, Height() - dp(20));
                        try { windowManager.updateViewLayout(dockView, dockParams); } catch (Exception ignored) {}
                        return true;
                    }
                    case MotionEvent.ACTION_UP:
                    case MotionEvent.ACTION_CANCEL:
                        v.animate().scaleX(1f).scaleY(1f).setDuration(90).start();
                        if (!moved) togglePanel();
                        return true;
                }
                return false;
            }
        });

        windowManager.addView(dockView, dockParams);
    }

    private static int clamp(int v, int lo, int hi) {
        if (hi < lo) return lo;
        return Math.max(lo, Math.min(hi, v));
    }

    @SuppressLint("ClickableViewAccessibility")
    private void addPanel() {
        int flag = Build.VERSION.SDK_INT >= Build.VERSION_CODES.O
                ? WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY
                : WindowManager.LayoutParams.TYPE_PHONE;
        panelParams = new WindowManager.LayoutParams(
                WindowManager.LayoutParams.WRAP_CONTENT,
                WindowManager.LayoutParams.WRAP_CONTENT,
                flag,
                WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE
                        | WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN,
                PixelFormat.TRANSLUCENT);
        panelParams.gravity = Gravity.TOP | Gravity.START;
        panelParams.x = dp(10);
        panelParams.y = dp(72);

        rootFrame = new FrameLayout(context);
        int screenShort = Math.min(SCREEN_WIDTH, SCREEN_HEIGHT);
        int panelWidth = Math.min(dp(316), (int) (Math.max(SCREEN_WIDTH, SCREEN_HEIGHT) * 0.44f));

        panelView = new LinearLayout(context);
        panelView.setOrientation(LinearLayout.VERTICAL);
        panelView.setBackground(gradient(0xF70A0B10, 0xF7121622, 24));
        GradientDrawable bg = gradient(0xF70A0B10, 0xF7121622, 24);
        bg.setStroke(Math.max(1, dp(1)), 0x26FFFFFF);
        panelView.setBackground(bg);
        panelView.setElevation(dp(16));
        panelView.setPadding(dp(14), dp(12), dp(14), dp(10));

        // ---- header
        LinearLayout header = new LinearLayout(context);
        header.setOrientation(LinearLayout.HORIZONTAL);
        header.setGravity(Gravity.CENTER_VERTICAL);

        TextView logo = new TextView(context);
        logo.setText("6");
        logo.setTextColor(Color.WHITE);
        logo.setTextSize(TypedValue.COMPLEX_UNIT_SP, 15);
        logo.setTypeface(Typeface.create(Typeface.DEFAULT, Typeface.BOLD));
        logo.setGravity(Gravity.CENTER);
        logo.setBackground(gradient(0xFF19C3E6, 0xFF2B7CF6, 14));
        header.addView(logo, new LinearLayout.LayoutParams(dp(36), dp(36)));

        LinearLayout titleBox = new LinearLayout(context);
        titleBox.setOrientation(LinearLayout.VERTICAL);
        LinearLayout.LayoutParams tlp = new LinearLayout.LayoutParams(0,
                ViewGroup.LayoutParams.WRAP_CONTENT, 1f);
        tlp.leftMargin = dp(10);
        header.addView(titleBox, tlp);

        TextView title = new TextView(context);
        title.setText("SIXTH SENSE");
        title.setTextColor(COLOR_TEXT);
        title.setTextSize(TypedValue.COMPLEX_UNIT_SP, 15);
        title.setTypeface(Typeface.create(Typeface.DEFAULT, Typeface.BOLD));
        title.setLetterSpacing(0.06f);
        titleBox.addView(title);

        TextView subtitle = new TextView(context);
        subtitle.setText("Free Fire 1.135.1  ·  precision overlay");
        subtitle.setTextColor(COLOR_MUTED);
        subtitle.setTextSize(TypedValue.COMPLEX_UNIT_SP, 9.5f);
        titleBox.addView(subtitle);

        LinearLayout statusBox = new LinearLayout(context);
        statusBox.setOrientation(LinearLayout.HORIZONTAL);
        statusBox.setGravity(Gravity.CENTER_VERTICAL);
        statusBox.setPadding(dp(8), dp(4), dp(8), dp(4));
        statusBox.setBackground(rounded(0x14FFFFFF, 12, 0x22FFFFFF));
        statusDot = new View(context);
        GradientDrawable dotBg = new GradientDrawable();
        dotBg.setShape(GradientDrawable.OVAL);
        dotBg.setColor(0xFFFFB020);
        statusDot.setBackground(dotBg);
        statusBox.addView(statusDot, new LinearLayout.LayoutParams(dp(6), dp(6)));
        statusText = new TextView(context);
        statusText.setText("...");
        statusText.setTextColor(COLOR_TEXT);
        statusText.setTextSize(TypedValue.COMPLEX_UNIT_SP, 8.5f);
        statusText.setTypeface(Typeface.create(Typeface.DEFAULT, Typeface.BOLD));
        LinearLayout.LayoutParams stlp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        stlp.leftMargin = dp(5);
        statusBox.addView(statusText, stlp);
        LinearLayout.LayoutParams sblp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        sblp.rightMargin = dp(8);
        header.addView(statusBox, sblp);

        TextView close = new TextView(context);
        close.setText("✕");
        close.setTextColor(0xFFC9CEDD);
        close.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12);
        close.setGravity(Gravity.CENTER);
        close.setBackground(rounded(0x16FFFFFF, 15, 0x22FFFFFF));
        close.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) { togglePanel(); }
        });
        header.addView(close, new LinearLayout.LayoutParams(dp(30), dp(30)));

        header.setOnTouchListener(new View.OnTouchListener() {
            private float downX, downY;
            private int startX, startY;

            @Override
            public boolean onTouch(View v, MotionEvent event) {
                switch (event.getActionMasked()) {
                    case MotionEvent.ACTION_DOWN:
                        downX = event.getRawX();
                        downY = event.getRawY();
                        startX = panelParams.x;
                        startY = panelParams.y;
                        return true;
                    case MotionEvent.ACTION_MOVE:
                        panelParams.x = clamp(startX + (int) (event.getRawX() - downX),
                                -dp(40), Math.max(0, Width() - dp(120)));
                        panelParams.y = clamp(startY + (int) (event.getRawY() - downY),
                                -dp(20), Math.max(0, Height() - dp(80)));
                        try { windowManager.updateViewLayout(rootFrame, panelParams); } catch (Exception ignored) {}
                        return true;
                }
                return false;
            }
        });
        panelView.addView(header);

        // ---- tabs
        HorizontalScrollView hsv = new HorizontalScrollView(context);
        hsv.setHorizontalScrollBarEnabled(false);
        hsv.setOverScrollMode(View.OVER_SCROLL_NEVER);
        LinearLayout.LayoutParams hlp = new LinearLayout.LayoutParams(panelWidth, dp(42));
        hlp.topMargin = dp(8);
        hsv.setLayoutParams(hlp);
        tabStrip = new LinearLayout(context);
        tabStrip.setOrientation(LinearLayout.HORIZONTAL);
        tabStrip.setGravity(Gravity.CENTER_VERTICAL);
        hsv.addView(tabStrip, new ViewGroup.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.MATCH_PARENT));
        panelView.addView(hsv);

        // ---- pages
        pagesContainer = new FrameLayout(context);
        int contentHeight = Math.max(dp(118),
                (int) (Math.min(SCREEN_WIDTH, SCREEN_HEIGHT) * 0.46f));
        LinearLayout.LayoutParams plp = new LinearLayout.LayoutParams(panelWidth, contentHeight);
        plp.topMargin = dp(6);
        pagesContainer.setLayoutParams(plp);
        panelView.addView(pagesContainer);

        // ---- footer
        TextView footer = new TextView(context);
        footer.setText("SOMENTE LEITURA  ·  SEM ESCRITA NA MEMORIA  ·  ESP ONLY");
        footer.setTextColor(0xFF6E7488);
        footer.setTextSize(TypedValue.COMPLEX_UNIT_SP, 8);
        footer.setLetterSpacing(0.08f);
        footer.setGravity(Gravity.CENTER);
        LinearLayout.LayoutParams flp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        flp.topMargin = dp(6);
        footer.setLayoutParams(flp);
        panelView.addView(footer);

        rootFrame.addView(panelView, new FrameLayout.LayoutParams(panelWidth,
                ViewGroup.LayoutParams.WRAP_CONTENT));
        rootFrame.setVisibility(View.GONE);
        rootFrame.setAlpha(0f);
        rootFrame.setScaleX(0.92f);
        rootFrame.setScaleY(0.92f);

        windowManager.addView(rootFrame, panelParams);
    }

    private static void togglePanel() {
        if (rootFrame == null) return;
        panelExpanded = !panelExpanded;
        if (panelExpanded) {
            rootFrame.setVisibility(View.VISIBLE);
            rootFrame.animate().alpha(1f).scaleX(1f).scaleY(1f)
                    .setDuration(190).setInterpolator(new DecelerateInterpolator()).start();
            if (!functionsBuilt) buildFunctionsNow();
            updateStatus();
        } else {
            rootFrame.animate().alpha(0f).scaleX(0.92f).scaleY(0.92f)
                    .setDuration(140).withEndAction(new Runnable() {
                        @Override public void run() {
                            if (!panelExpanded) rootFrame.setVisibility(View.GONE);
                        }
                    }).start();
        }
    }

    private static void scheduleFunctionsBuild(final long delay) {
        handler.postDelayed(new Runnable() {
            @Override public void run() {
                if (!functionsBuilt) {
                    buildFunctionsNow();
                    if (!functionsBuilt) scheduleFunctionsBuild(1200);
                }
            }
        }, delay);
    }

    private static void buildFunctionsNow() {
        if (functionsBuilt) return;
        tabNames.clear();
        tabPages.clear();
        tabButtons.clear();
        tabStrip.removeAllViews();
        pagesContainer.removeAllViews();
        currentTab = 0;
        Functions();
        if (!tabPages.isEmpty()) {
            functionsBuilt = true;
            selectTab(0);
        } else {
            // native not unlocked yet: leave a placeholder page
            if (tabNames.isEmpty()) {
                // nothing to show; retry later
            }
        }
    }

    private static void startConnectionWatchdog() {
        handler.postDelayed(new Runnable() {
            @Override public void run() {
                try {
                    if (!isConnectedNative()) {
                        ftKZXivSr(context);
                    }
                } catch (Throwable ignored) {}
                updateStatus();
                handler.postDelayed(this, 2000);
            }
        }, 1500);
    }

    private static void updateStatus() {
        if (statusText == null || statusDot == null) return;
        boolean connected = false;
        try { connected = isConnectedNative(); } catch (Throwable ignored) {}
        statusText.setText(connected ? "ONLINE" : "OFFLINE");
        GradientDrawable gd = new GradientDrawable();
        gd.setShape(GradientDrawable.OVAL);
        gd.setColor(connected ? 0xFF2CE08A : 0xFFFFB020);
        statusDot.setBackground(gd);
    }

    public static void manageShortcutButton(final int id, final String name, final int state) {
        // shortcuts were part of the old hack suite; ESP-only build has none.
    }

    public static void loginSuccessFromNative() {}
    public static void loginFailedFromNative(final String msg) {}

    public static class MSGConnection implements android.content.ServiceConnection {
        @Override public void onServiceConnected(android.content.ComponentName name,
                                                 android.os.IBinder service) {}
        @Override public void onServiceDisconnected(android.content.ComponentName name) {}
    }

    // ------------------------------------------------------------ native menu API

    public static void useSettingsColumn() {}

    public static void addTab(final String name) {
        if (context == null) return;
        tabNames.add(name);

        LinearLayout page = new LinearLayout(context);
        page.setOrientation(LinearLayout.VERTICAL);
        page.setPadding(0, dp(2), dp(4), dp(8));
        ScrollView scroll = new ScrollView(context);
        scroll.setVerticalScrollBarEnabled(false);
        scroll.setOverScrollMode(View.OVER_SCROLL_NEVER);
        scroll.setFillViewport(true);
        scroll.addView(page, new ViewGroup.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));
        pagesContainer.addView(scroll, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        scroll.setVisibility(View.GONE);
        tabPages.add(page);

        if ("Visual".equalsIgnoreCase(name)) {
            PreviewView preview = new PreviewView(context);
            previewView = preview;
            LinearLayout.LayoutParams plp = new LinearLayout.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT, dp(190));
            plp.bottomMargin = dp(10);
            page.addView(preview, plp);
        }

        TextView btn = new TextView(context);
        btn.setText(name);
        btn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11);
        btn.setTypeface(Typeface.create(Typeface.DEFAULT, Typeface.BOLD));
        btn.setGravity(Gravity.CENTER);
        btn.setPadding(dp(14), dp(7), dp(14), dp(7));
        btn.setLetterSpacing(0.04f);
        LinearLayout.LayoutParams blp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        blp.rightMargin = dp(6);
        btn.setLayoutParams(blp);
        final int index = tabButtons.size();
        btn.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) { selectTab(index); }
        });
        tabStrip.addView(btn);
        tabButtons.add(btn);

        if (tabPages.size() == 1) selectTab(0);
    }

    private static void selectTab(int index) {
        if (index < 0 || index >= tabPages.size()) return;
        currentTab = index;
        for (int i = 0; i < pagesContainer.getChildCount(); i++) {
            pagesContainer.getChildAt(i).setVisibility(i == index ? View.VISIBLE : View.GONE);
        }
        for (int i = 0; i < tabButtons.size(); i++) {
            TextView b = tabButtons.get(i);
            boolean active = i == index;
            if (active) {
                b.setBackground(gradient(0xFF19C3E6, 0xFF2B7CF6, 14));
                b.setTextColor(Color.WHITE);
            } else {
                b.setBackground(rounded(0x0FFFFFFF, 14, 0x16FFFFFF));
                b.setTextColor(0xFFA7ADC2);
            }
        }
    }

    private static LinearLayout currentPage() {
        if (tabPages.isEmpty()) return null;
        return tabPages.get(Math.max(0, Math.min(currentTab, tabPages.size() - 1)));
    }

    public static void addCategory(String name) { addCategory(name, 22); }

    public static void addCategory(String name, int heightDp) {
        if (context == null) return;
        LinearLayout page = currentPage();
        if (page == null) return;
        TextView tv = new TextView(context);
        tv.setText(name.toUpperCase());
        tv.setTextColor(0xFFFF8A6B);
        tv.setTextSize(TypedValue.COMPLEX_UNIT_SP, 9);
        tv.setTypeface(Typeface.create(Typeface.DEFAULT, Typeface.BOLD));
        tv.setLetterSpacing(0.14f);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.topMargin = dp(page.getChildCount() == 0 ? 2 : 12);
        lp.bottomMargin = dp(6);
        lp.leftMargin = dp(4);
        page.addView(tv, lp);
    }

    public static void addSwitch(final String name, final int ID) { addSwitch(name, ID, 32); }

    public static void addSwitch(final String name, final int ID, int rowHeightDp) {
        if (context == null) return;
        LinearLayout page = currentPage();
        if (page == null) return;

        final LinearLayout card = new LinearLayout(context);
        card.setOrientation(LinearLayout.HORIZONTAL);
        card.setGravity(Gravity.CENTER_VERTICAL);
        card.setPadding(dp(12), dp(8), dp(10), dp(8));
        card.setBackground(rounded(COLOR_CARD, 13, COLOR_CARD_STROKE));
        LinearLayout.LayoutParams clp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, dp(Math.max(34, rowHeightDp + 8)));
        clp.bottomMargin = dp(6);
        card.setLayoutParams(clp);

        TextView label = new TextView(context);
        label.setText(name);
        label.setTextColor(COLOR_TEXT);
        label.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12.5f);
        label.setTypeface(Typeface.create(Typeface.DEFAULT, Typeface.NORMAL));
        card.addView(label, new LinearLayout.LayoutParams(0,
                ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        final ToggleView toggle = new ToggleView(context);
        toggle.setChecked(false, false);
        card.addView(toggle, new LinearLayout.LayoutParams(dp(44), dp(24)));

        card.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) {
                boolean next = !toggle.isChecked();
                toggle.setChecked(next, true);
                ChangesID(ID, next ? 1 : 0);
            }
        });
        toggle.setOnChangeListener(new ToggleView.OnChangeListener() {
            @Override public void onChange(boolean checked) {
                updatePreviewToggle(ID, checked);
                ChangesID(ID, checked ? 1 : 0);
            }
        });
        page.addView(card);
    }

    public static void addButton(final String name, final int ID) {
        if (context == null) return;
        LinearLayout page = currentPage();
        if (page == null) return;
        TextView btn = new TextView(context);
        btn.setText(name);
        btn.setTextColor(Color.WHITE);
        btn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12);
        btn.setTypeface(Typeface.create(Typeface.DEFAULT, Typeface.BOLD));
        btn.setGravity(Gravity.CENTER);
        btn.setPadding(dp(10), dp(9), dp(10), dp(9));
        btn.setBackground(gradient(0xFF19C3E6, 0xFF2B7CF6, 13));
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.bottomMargin = dp(6);
        btn.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) {
                if (ID == 99) { togglePanel(); return; }
                if (ID == 96) { DeviceSpoof.activate(context); return; }
                if (ID == 97) { DeviceSpoof.restore(context); return; }
                ChangesID(ID, 1);
            }
        });
        page.addView(btn, lp);
    }

    public static void addTextBox(final String hint, final int ID) {
        if (context == null) return;
        LinearLayout page = currentPage();
        if (page == null) return;
        android.widget.EditText edit = new android.widget.EditText(context);
        edit.setHint(hint);
        edit.setHintTextColor(COLOR_MUTED);
        edit.setTextColor(COLOR_TEXT);
        edit.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12);
        edit.setBackground(rounded(COLOR_CARD, 12, COLOR_CARD_STROKE));
        edit.setPadding(dp(12), dp(8), dp(12), dp(8));
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, dp(40));
        lp.bottomMargin = dp(6);
        page.addView(edit, lp);
    }

    public static void addSeekBar(final String name, int value, int max, final String type,
                                  final int ID) {
        if (context == null) return;
        LinearLayout page = currentPage();
        if (page == null) return;

        int realMax = max;
        if ("Color".equals(type) || "BoxType".equals(type)) realMax = Math.min(max, 9);
        if ("LineType".equals(type)) realMax = Math.min(max, 2);
        if ("BoxType".equals(type)) realMax = 2;
        if (realMax < 1) realMax = 1;
        final int finalMax = realMax;

        LinearLayout card = new LinearLayout(context);
        card.setOrientation(LinearLayout.VERTICAL);
        card.setPadding(dp(12), dp(8), dp(12), dp(6));
        card.setBackground(rounded(COLOR_CARD, 13, COLOR_CARD_STROKE));
        LinearLayout.LayoutParams clp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        clp.bottomMargin = dp(6);

        LinearLayout top = new LinearLayout(context);
        top.setOrientation(LinearLayout.HORIZONTAL);
        top.setGravity(Gravity.CENTER_VERTICAL);
        TextView label = new TextView(context);
        label.setText(name);
        label.setTextColor(COLOR_TEXT);
        label.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12.5f);
        top.addView(label, new LinearLayout.LayoutParams(0,
                ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        final TextView valueText = new TextView(context);
        valueText.setTextColor(0xFFFF8A6B);
        valueText.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10.5f);
        valueText.setTypeface(Typeface.create(Typeface.DEFAULT, Typeface.BOLD));
        top.addView(valueText);
        card.addView(top);

        SeekBar seekBar = new SeekBar(context);
        seekBar.setMax(finalMax);
        seekBar.setProgress(Math.max(0, Math.min(finalMax, value)));
        if (ID == 27) ESPView.targetFps = Math.max(30, Math.min(120, value));
        if (ID == 28 && drawView != null) drawView.setAlpha(Math.max(0.05f, Math.min(1f, value / 100f)));
        seekBar.setProgressTintList(ColorStateList.valueOf(0xFF19C3E6));
        seekBar.setThumbTintList(ColorStateList.valueOf(0xFFFFFFFF));
        seekBar.setProgressBackgroundTintList(ColorStateList.valueOf(0xFF2A2E3C));
        seekBar.setSplitTrack(false);
        seekBar.setPadding(0, dp(2), 0, dp(2));
        LinearLayout.LayoutParams slp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, dp(30));
        card.addView(seekBar, slp);

        final String sliderType = type == null ? "" : type;
        updateSliderLabel(valueText, value, sliderType);
        seekBar.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            @Override public void onProgressChanged(SeekBar sb, int progress, boolean fromUser) {
                updateSliderLabel(valueText, progress, sliderType);
            }
            @Override public void onStartTrackingTouch(SeekBar sb) {}
            @Override public void onStopTrackingTouch(SeekBar sb) {
                int progress = sb.getProgress();
                ChangesID(ID, progress);
                if (ID == 27) ESPView.targetFps = Math.max(30, Math.min(120, progress));
                if (ID == 28 && drawView != null) drawView.setAlpha(Math.max(0.05f, Math.min(1f, progress / 100f)));
                if (ID == 20) { pvColor = previewColor(progress); if (previewView != null) previewView.invalidate(); }
            }
        });
        page.addView(card, clp);
    }

    private static void updatePreviewToggle(int id, boolean on) {
        switch (id) {
            case 2: pvBox = on; break;
            case 3: pvLine = on; break;
            case 4: pvName = on; break;
            case 5: pvHealth = on; break;
            case 6: pvDistance = on; break;
            case 7: pvSkeleton = on; break;
        }
        if (previewView != null) previewView.invalidate();
    }

    private static int previewColor(int idx) {
        switch (idx) {
            case 0: return 0xFFFFFFFF;
            case 1: return 0xFF3CE07A;
            case 2: return 0xFFFF5A5A;
            case 3: return 0xFF4AA3FF;
            case 4: return 0xFFFFD24A;
            case 5: return 0xFFFF8A3D;
            case 6: return 0xFF19C3E6;
            case 7: return 0xFFA45BFF;
            case 8: return 0xFFFF6BD1;
            default: return 0xFF9BE85C;
        }
    }

    private static void updateSliderLabel(TextView valueText, int value, String type) {
        switch (type) {
            case "Color":
                valueText.setText(getObfuscatedString(120 + Math.min(9, Math.max(0, value))));
                break;
            case "BoxType":
                valueText.setText(getObfuscatedString(140 + Math.min(2, Math.max(0, value))));
                break;
            case "LineType": {
                int id = value == 0 ? 150 : (value == 1 ? 151 : 152);
                valueText.setText(getObfuscatedString(id));
                break;
            }
            case "px":
                valueText.setText(value + "px");
                break;
            case "m":
                valueText.setText(value + "m");
                break;
            case "fps":
                valueText.setText(value + "fps");
                break;
            case "%":
                valueText.setText(value + "%");
                break;
            default:
                valueText.setText(String.valueOf(value));
                break;
        }
    }

    // ------------------------------------------------------------- custom toggle

    public static class ToggleView extends View {
        public interface OnChangeListener { void onChange(boolean checked); }

        private boolean checked = false;
        private float progress = 0f;
        private ValueAnimator animator;
        private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final RectF rect = new RectF();
        private OnChangeListener listener;
        private float dpScale;

        public ToggleView(Context c) {
            super(c);
            dpScale = c.getResources().getDisplayMetrics().density;
            setClickable(true);
            setFocusable(true);
        }

        public boolean isChecked() { return checked; }

        public void setOnChangeListener(OnChangeListener l) { this.listener = l; }

        public void setChecked(boolean value, boolean animate) {
            checked = value;
            float target = value ? 1f : 0f;
            if (!animate) {
                progress = target;
                invalidate();
                return;
            }
            if (animator != null) animator.cancel();
            animator = ValueAnimator.ofFloat(progress, target);
            animator.setDuration(170);
            animator.setInterpolator(new DecelerateInterpolator());
            animator.addUpdateListener(new ValueAnimator.AnimatorUpdateListener() {
                @Override public void onAnimationUpdate(ValueAnimator a) {
                    progress = (float) a.getAnimatedValue();
                    invalidate();
                }
            });
            animator.start();
        }

        @Override protected void onDraw(Canvas canvas) {
            float w = getWidth(), h = getHeight();
            float r = h / 2f;
            int offColor = 0xFF242838;
            int onStart = 0xFF19C3E6, onEnd = 0xFF2B7CF6;
            int r1 = (int) ((offColor >> 16 & 0xFF) + ((onStart >> 16 & 0xFF) - (offColor >> 16 & 0xFF)) * progress);
            int g1 = (int) ((offColor >> 8 & 0xFF) + ((onStart >> 8 & 0xFF) - (offColor >> 8 & 0xFF)) * progress);
            int b1 = (int) ((offColor & 0xFF) + ((onStart & 0xFF) - (offColor & 0xFF)) * progress);
            int r2 = (int) ((offColor >> 16 & 0xFF) + ((onEnd >> 16 & 0xFF) - (offColor >> 16 & 0xFF)) * progress);
            int g2 = (int) ((offColor >> 8 & 0xFF) + ((onEnd >> 8 & 0xFF) - (offColor >> 8 & 0xFF)) * progress);
            int b2 = (int) ((offColor & 0xFF) + ((onEnd & 0xFF) - (offColor & 0xFF)) * progress);
            paint.setShader(new android.graphics.LinearGradient(0, 0, w, h,
                    Color.rgb(r1, g1, b1), Color.rgb(r2, g2, b2),
                    android.graphics.Shader.TileMode.CLAMP));
            rect.set(0, 0, w, h);
            canvas.drawRoundRect(rect, r, r, paint);
            paint.setShader(null);

            float margin = (h - dp(16)) / 2f;
            float cx = margin + dp(8) + (w - h) * progress;
            float cy = h / 2f;
            paint.setColor(0x33000000);
            canvas.drawCircle(cx, cy + dp(1), dp(7.4f), paint);
            paint.setColor(0xFFFFFFFF);
            canvas.drawCircle(cx, cy, dp(7), paint);
        }

        @Override public boolean onTouchEvent(MotionEvent event) {
            if (!isEnabled()) return false;
            switch (event.getActionMasked()) {
                case MotionEvent.ACTION_DOWN:
                    animate().scaleX(0.94f).scaleY(0.94f).setDuration(70).start();
                    return true;
                case MotionEvent.ACTION_UP:
                case MotionEvent.ACTION_CANCEL:
                    animate().scaleX(1f).scaleY(1f).setDuration(90).start();
                    if (event.getActionMasked() == MotionEvent.ACTION_UP) {
                        setChecked(!checked, true);
                        if (listener != null) listener.onChange(checked);
                        performClick();
                    }
                    return true;
            }
            return super.onTouchEvent(event);
        }

        @Override public boolean performClick() { return super.performClick(); }
    }

    private static class PreviewView extends View {
        private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint text = new Paint(Paint.ANTI_ALIAS_FLAG);

        public PreviewView(Context c) { super(c); }

        @Override protected void onDraw(Canvas canvas) {
            float w = getWidth(), h = getHeight();
            float r = dp(16);
            paint.setStyle(Paint.Style.FILL);
            paint.setColor(0xFF0B1018);
            canvas.drawRoundRect(new RectF(0, 0, w, h), r, r, paint);

            paint.setStyle(Paint.Style.STROKE);
            paint.setStrokeWidth(dp(1));
            paint.setColor(0x2238D6F5);
            canvas.drawRoundRect(new RectF(0.5f, 0.5f, w - 0.5f, h - 0.5f), r, r, paint);

            paint.setColor(0x10FFFFFF);
            for (float x = dp(20); x < w; x += dp(22))
                canvas.drawLine(x, dp(34), x, h - dp(10), paint);
            for (float y = dp(34); y < h; y += dp(22))
                canvas.drawLine(dp(10), y, w - dp(10), y, paint);

            text.setColor(0xFFE9EEF9);
            text.setTextSize(dp(11));
            text.setTypeface(Typeface.create(Typeface.DEFAULT, Typeface.BOLD));
            canvas.drawText("PRÉVIA", dp(14), dp(23), text);

            float cx = w * 0.5f;
            float top = dp(38);
            float headCy = top + dp(10);
            float headR = dp(8.5f);
            float shoulderY = headCy + dp(18);
            float chestY = shoulderY + dp(23);
            float hipY = chestY + dp(29);
            float kneeY = hipY + dp(35);
            float footY = Math.min(h - dp(14), kneeY + dp(35));

            // silhueta
            paint.setStyle(Paint.Style.FILL);
            paint.setColor(0xFF4A5364);
            canvas.drawRoundRect(new RectF(cx - dp(18), shoulderY, cx + dp(18), hipY),
                    dp(10), dp(10), paint);
            canvas.drawCircle(cx, headCy, headR, paint);

            paint.setStyle(Paint.Style.STROKE);
            paint.setStrokeWidth(dp(5));
            paint.setStrokeCap(Paint.Cap.ROUND);
            canvas.drawLine(cx - dp(15), shoulderY + dp(5), cx - dp(29), hipY + dp(2), paint);
            canvas.drawLine(cx + dp(15), shoulderY + dp(5), cx + dp(29), hipY + dp(2), paint);
            canvas.drawLine(cx - dp(7), hipY, cx - dp(11), kneeY, paint);
            canvas.drawLine(cx + dp(7), hipY, cx + dp(11), kneeY, paint);
            canvas.drawLine(cx - dp(11), kneeY, cx - dp(12), footY, paint);
            canvas.drawLine(cx + dp(11), kneeY, cx + dp(12), footY, paint);

            float bx1 = cx - dp(34), bx2 = cx + dp(34);
            float by1 = headCy - headR - dp(5), by2 = footY + dp(4);

            if (pvLine) {
                paint.setColor(pvColor);
                paint.setStrokeWidth(dp(1.7f));
                canvas.drawLine(w * 0.5f, dp(34), cx, by1, paint);
            }

            if (pvSkeleton) {
                paint.setColor(pvColor);
                paint.setStrokeWidth(dp(1.6f));
                canvas.drawLine(cx, headCy + headR, cx, hipY, paint);
                canvas.drawLine(cx - dp(14), shoulderY + dp(4), cx + dp(14), shoulderY + dp(4), paint);
                canvas.drawLine(cx - dp(14), shoulderY + dp(4), cx - dp(29), hipY + dp(2), paint);
                canvas.drawLine(cx + dp(14), shoulderY + dp(4), cx + dp(29), hipY + dp(2), paint);
                canvas.drawLine(cx - dp(7), hipY, cx - dp(11), kneeY, paint);
                canvas.drawLine(cx + dp(7), hipY, cx + dp(11), kneeY, paint);
                canvas.drawLine(cx - dp(11), kneeY, cx - dp(12), footY, paint);
                canvas.drawLine(cx + dp(11), kneeY, cx + dp(12), footY, paint);
                paint.setColor(0xFFF0F8FF);
                paint.setStyle(Paint.Style.FILL);
                canvas.drawCircle(cx, headCy, dp(3.2f), paint);
                canvas.drawCircle(cx, shoulderY + dp(4), dp(2.2f), paint);
                canvas.drawCircle(cx - dp(14), shoulderY + dp(4), dp(2.0f), paint);
                canvas.drawCircle(cx + dp(14), shoulderY + dp(4), dp(2.0f), paint);
                canvas.drawCircle(cx, hipY, dp(2.2f), paint);
                canvas.drawCircle(cx - dp(11), kneeY, dp(2.0f), paint);
                canvas.drawCircle(cx + dp(11), kneeY, dp(2.0f), paint);
                paint.setStyle(Paint.Style.STROKE);
            }

            if (pvBox) {
                paint.setColor(0x99000000);
                paint.setStrokeWidth(dp(1));
                canvas.drawRect(bx1, by1, bx2, by2, paint);
                paint.setColor(pvColor);
                paint.setStrokeWidth(dp(1.8f));
                float c = dp(11);
                canvas.drawLine(bx1, by1, bx1 + c, by1, paint);
                canvas.drawLine(bx1, by1, bx1, by1 + c, paint);
                canvas.drawLine(bx2, by1, bx2 - c, by1, paint);
                canvas.drawLine(bx2, by1, bx2, by1 + c, paint);
                canvas.drawLine(bx1, by2, bx1 + c, by2, paint);
                canvas.drawLine(bx1, by2, bx1, by2 - c, paint);
                canvas.drawLine(bx2, by2, bx2 - c, by2, paint);
                canvas.drawLine(bx2, by2, bx2, by2 - c, paint);
            }

            if (pvHealth) {
                paint.setStyle(Paint.Style.FILL);
                paint.setColor(0xFF0A0E16);
                canvas.drawRect(bx1, by2 + dp(3), bx2, by2 + dp(10), paint);
                paint.setColor(0xFF39D867);
                canvas.drawRect(bx1, by2 + dp(3), bx1 + (bx2 - bx1) * 0.8f, by2 + dp(10), paint);
                text.setColor(Color.WHITE);
                text.setTextSize(dp(8));
                text.setTextAlign(Paint.Align.CENTER);
                canvas.drawText("160 HP", cx, by2 + dp(9), text);
            }

            if (pvName || pvDistance) {
                String label = "Hayato";
                if (pvDistance) label += " [12m]";
                text.setColor(0xFFF5F8FF);
                text.setTextSize(dp(10));
                text.setTextAlign(Paint.Align.CENTER);
                canvas.drawText(label, cx, by1 - dp(5), text);
            }
            text.setTextAlign(Paint.Align.LEFT);
        }
    }
}
