package com.hackerworld.mods;

import android.animation.ValueAnimator;
import android.app.Activity;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.content.ContextWrapper;
import android.content.Intent;
import android.content.res.ColorStateList;
import android.graphics.BitmapFactory;
import android.graphics.Color;
import android.graphics.PorterDuff;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.InsetDrawable;
import android.graphics.drawable.RippleDrawable;
import android.net.Uri;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.text.Html;
import android.text.InputType;
import android.text.TextUtils;
import android.util.Base64;
import android.util.Log;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.animation.AlphaAnimation;
import android.view.animation.Animation;
import android.view.animation.AnimationSet;
import android.view.animation.DecelerateInterpolator;
import android.view.animation.OvershootInterpolator;
import android.view.animation.ScaleAnimation;
import android.view.animation.TranslateAnimation;
import android.widget.AdapterView;
import android.widget.ArrayAdapter;
import android.widget.Button;
import android.widget.EditText;
import android.widget.FrameLayout;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.RelativeLayout;
import android.widget.ScrollView;
import android.widget.SeekBar;
import android.widget.Spinner;
import android.widget.Switch;
import android.widget.TextView;
import android.widget.Toast;

import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Date;
import java.util.LinkedList;
import java.util.List;
import java.util.Locale;
import java.util.concurrent.Executors;
import java.util.concurrent.ScheduledExecutorService;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicLong;

/**
 * Activity-owned loader UI with exact same design, styling, and behavior
 * as the original Mine_Carrom_Game mod menu (Menu.java).
 */
public final class CrmExternalMenu {

    // ========== Visual Constants (Identical to Menu.java) ==========
    private static final int TEXT_COLOR = Color.parseColor("#ffffff");
    private static final int TEXT_COLOR_2 = Color.parseColor("#E8EDF5");
    private static final int BTN_COLOR = Color.parseColor("#64D8CB");
    private static final int SURFACE_COLOR = Color.parseColor("#19222F");
    private static final int BORDER_COLOR = Color.parseColor("#303D50");
    private static final int MUTED_COLOR = Color.parseColor("#A7B6C9");
    private static final int MENU_BG_COLOR = Color.parseColor("#101720");
    private static final int MENU_WIDTH = 460;
    private static final int MENU_HEIGHT = 310;
    private static final int ICON_SIZE = 45;
    private int logoOpacity = 75;
    private static final int ToggleON = Color.parseColor("#64D8CB");
    private static final int ToggleOFF = Color.parseColor("#64748B");
    private static final int SeekBarColor = Color.parseColor("#80CBC4");
    private static final int SeekBarProgressColor = Color.parseColor("#80CBC4");
    private static final String NumberTxtColor = "#64D8CB";

    // ========== Core Infrastructure ==========
    private final Context owner;
    private final Bridge bridge;
    private final Handler main = new Handler(Looper.getMainLooper());
    private final ScheduledExecutorService worker = Executors.newSingleThreadScheduledExecutor(task -> {
        Thread thread = new Thread(task, "crm-loader-session");
        thread.setDaemon(true);
        return thread;
    });
    private final AtomicLong authEpoch = new AtomicLong();
    private final List<Runnable> refreshers = new ArrayList<>();
    private final List<Button> tabButtons = new ArrayList<>();
    private final List<LinearLayout> categoryPages = new ArrayList<>();

    private volatile boolean closed;
    private volatile boolean loginPending;
    private volatile boolean renewEnabled;
    private volatile boolean foreground;
    private boolean syncing;
    private boolean featuresVisible;
    private boolean menuFailed;
    private boolean expanded = true;
    private int selectedTab = 0;
    private String message = "Enter your license key to authenticate.";

    // Active views
    private Activity activity;
    private FrameLayout root;
    private LinearLayout panel;
    private RelativeLayout bubble;
    private Button floatingQueue;
    private TextView menuExpiryText;
    private LinearLayout globalControls;
    private LinearLayout categoryTabs;
    private ScrollView scrollView;
    private LinearLayout patches;
    private LinearLayout settingsView;
    private LinearLayout loginContainer;
    private EditText keyInput;
    private Button pasteBtn;
    private Button loginBtn;
    private Button getKeyBtn;
    private Button joinTgBtn;
    private TextView statusText;
    private FrameLayout floatingHudFrame;
    private LinearLayout floatingHudContainer;
    private TextView hudCreditText;

    // Active running animators
    private ValueAnimator cardBorderAnim;
    private ValueAnimator titleGlowAnim;
    private ValueAnimator pulseAnim;

    // Native Bridge
    public static final class Bridge extends ContextWrapper {
        Bridge(Context context) { super(context); }
        private static void loadLibrary(String path) { System.load(path); }
        native void nativeStartGameEngine();
        native void setTitleText(TextView view);
        native void setHeadingText(TextView view);
        native String Icon();
        native String IconWebViewData();
        native String[] getFeatureList();
        native String[] settingsList();
        native String getFeatureStatus(int feature);
        native int getFeatureValue(int feature);
        native boolean isGameLibLoaded();
        native String nativeCheckKey(Context context, String key);
        native String nativeRenewKey(Context context);
        native boolean isKeyAuthenticated();
        native String getExpiryDate();
        native String getModStatus();
        native String getModCredit();
        native String getModName();
        native boolean nativeIsVpnActive();
        native void nativeSetFreeMode(boolean freeMode);
        native boolean nativeFetchRemoteConfig();
        native boolean nativeIsMaintenance();
        native boolean nativeIsLoginRequired();
        native boolean nativeShouldShowToast();
        native String nativeGetNotice();
        native void Changes(Context context, int id, String label, int value, boolean enabled, String text);
    }

    public static void loadNativeLibrary(String path) {
        Bridge.loadLibrary(path);
    }

    public CrmExternalMenu(Context loaderContext) {
        Context appCtx = loaderContext != null ? loaderContext.getApplicationContext() : null;
        owner = appCtx != null ? appCtx : loaderContext;
        String pkg = owner != null ? owner.getPackageName() : null;
        if (!"com.hwmods.loader".equals(pkg) && !"com.miniclip.carrom".equals(pkg)) {
            throw new IllegalArgumentException("Wrong loader context: " + pkg);
        }
        bridge = new Bridge(owner);
        logoOpacity = Math.max(10, Math.min(100,
                owner.getSharedPreferences("loader_appearance", Context.MODE_PRIVATE).getInt("logo_opacity", 75)));
        bridge.isKeyAuthenticated(); // Fail immediately if incompatible SO was supplied
        bridge.nativeStartGameEngine();

        // Periodic remote config fetch (every 25 seconds)
        worker.scheduleWithFixedDelay(() -> {
            if (closed || !foreground) return;
            try {
                bridge.nativeFetchRemoteConfig();
            } catch (RuntimeException | LinkageError failure) {
                postMessage("Configuration unavailable");
            }
        }, 0, 25, TimeUnit.SECONDS);

        // Periodic session renewal disabled for lifetime offline mode
    }

    /** Attach to the resumed Carrom Activity */
    public void attach(Activity current) {
        requireMain();
        if (closed || current.isFinishing() || current.isDestroyed() ||
                !"com.miniclip.carrom".equals(current.getPackageName())) return;
        if (activity == current && root != null) return;
        detach(activity);
        activity = current;
        foreground = true;

        root = new FrameLayout(current);
        root.setClipChildren(false);
        root.setClickable(false);

        // Build Menu Window Panel
        buildMenuPanel(current);

        // Build Collapsed Floating Icon & Auto-Queue Button
        buildCollapsedBubble(current);

        // Build Floating HUD Glass Pill Capsule (Bottom-Left)
        buildFloatingHud(current);

        // Add root view to Activity decor view
        ((ViewGroup) current.getWindow().getDecorView()).addView(root,
                new ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        setExpanded(expanded);

        showFeaturesView();

        main.post(poll);
    }

    public void detach(Activity current) {
        requireMain();
        if (activity != current) return;
        foreground = false;
        main.removeCallbacks(poll);
        stopAnimators();
        if (root != null && root.getParent() instanceof ViewGroup) {
            ((ViewGroup) root.getParent()).removeView(root);
        }
        refreshers.clear();
        tabButtons.clear();
        categoryPages.clear();
        root = null;
        panel = null;
        bubble = null;
        floatingQueue = null;
        floatingHudFrame = null;
        floatingHudContainer = null;
        hudCreditText = null;
        menuExpiryText = null;
        globalControls = null;
        categoryTabs = null;
        scrollView = null;
        patches = null;
        settingsView = null;
        loginContainer = null;
        keyInput = null;
        pasteBtn = null;
        loginBtn = null;
        getKeyBtn = null;
        joinTgBtn = null;
        statusText = null;
        activity = null;
    }

    public void close() {
        requireMain();
        closed = true;
        renewEnabled = false;
        authEpoch.incrementAndGet();
        bridge.nativeSetFreeMode(false);
        worker.shutdownNow();
        detach(activity);
        main.removeCallbacksAndMessages(null);
    }

    // ============================================================
    //  UI CONSTRUCTION (Identical to Menu.java)
    // ============================================================

    private void buildMenuPanel(Activity current) {
        panel = column();
        panel.setOrientation(LinearLayout.VERTICAL);

        // Background: 14dp rounded rectangle, MENU_BG_COLOR, BORDER_COLOR stroke
        GradientDrawable gdMenuBody = new GradientDrawable();
        gdMenuBody.setCornerRadius(dp(14));
        gdMenuBody.setColor(MENU_BG_COLOR);
        gdMenuBody.setStroke(dp(1), BORDER_COLOR);
        panel.setBackground(gdMenuBody);
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP) {
            panel.setElevation(dp(12));
        }

        int availableWidth = current.getResources().getDisplayMetrics().widthPixels - dp(16);
        int menuWidth = Math.min(dp(MENU_WIDTH), availableWidth);
        FrameLayout.LayoutParams pp = new FrameLayout.LayoutParams(menuWidth, ViewGroup.LayoutParams.WRAP_CONTENT, Gravity.TOP | Gravity.START);
        pp.leftMargin = dp(12);
        pp.topMargin = dp(52);
        root.addView(panel, pp);

        // 1. Expiry Display Inside Menu (Centered Above "MAZ MODZ")
        menuExpiryText = new TextView(current);
        menuExpiryText.setText("\u23F3 EXP: ACTIVE");
        menuExpiryText.setTextColor(Color.parseColor("#00E676")); // Neon Green
        menuExpiryText.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10.0f);
        menuExpiryText.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        menuExpiryText.setGravity(Gravity.CENTER);
        menuExpiryText.setPadding(0, dp(6), 0, dp(2));
        menuExpiryText.setShadowLayer(4.0f, 0, 0, Color.parseColor("#00E676"));
        menuExpiryText.setVisibility(View.GONE);
        panel.addView(menuExpiryText);

        // 2. Title Text Row (RelativeLayout with Brand and Oval Settings Button)
        RelativeLayout titleText = new RelativeLayout(current);
        titleText.setPadding(dp(16), dp(8), dp(12), dp(8));
        titleText.setVerticalGravity(Gravity.CENTER_VERTICAL);

        TextView title = new TextView(current);
        bridge.setTitleText(title);
        title.setBackgroundColor(Color.TRANSPARENT);
        title.setTextSize(20.0f);
        title.setTextColor(TEXT_COLOR_2);
        title.setTypeface(Typeface.DEFAULT, Typeface.BOLD);
        title.setGravity(Gravity.CENTER_VERTICAL);
        title.setSingleLine(true);
        title.setEllipsize(TextUtils.TruncateAt.END);
        title.setContentDescription("Carrom menu. Drag to move.");
        RelativeLayout.LayoutParams rl = new RelativeLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        rl.addRule(RelativeLayout.ALIGN_PARENT_LEFT);
        rl.addRule(RelativeLayout.CENTER_VERTICAL);
        rl.rightMargin = dp(60);
        titleText.addView(title, rl);

        // Settings Icon Button in top-right corner
        TextView settingsBtn = new TextView(current);
        settingsBtn.setText("\u2699");
        settingsBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 18.0f);
        settingsBtn.setTextColor(Color.WHITE);
        settingsBtn.setGravity(Gravity.CENTER);
        settingsBtn.setContentDescription("Menu settings");

        GradientDrawable settingsBg = new GradientDrawable();
        settingsBg.setShape(GradientDrawable.OVAL);
        settingsBg.setColor(SURFACE_COLOR);
        settingsBg.setStroke(dp(1), BORDER_COLOR);
        settingsBtn.setBackground(settingsBg);

        RelativeLayout.LayoutParams settingsParams = new RelativeLayout.LayoutParams(dp(48), dp(48));
        settingsParams.addRule(RelativeLayout.ALIGN_PARENT_RIGHT);
        settingsParams.addRule(RelativeLayout.CENTER_VERTICAL);
        settingsParams.rightMargin = dp(8);
        settingsBtn.setLayoutParams(settingsParams);
        settingsBtn.setOnClickListener(v -> showSettingsView());
        titleText.addView(settingsBtn);

        panel.addView(titleText);
        enableDrag(title, panel);

        // 3. Heading Marquee Text
        TextView heading = new TextView(current);
        heading.setLayoutParams(new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));
        heading.setEllipsize(TextUtils.TruncateAt.MARQUEE);
        heading.setSingleLine(true);
        heading.setHorizontallyScrolling(true);
        heading.setMarqueeRepeatLimit(-1);
        heading.setTextColor(MUTED_COLOR);
        heading.setTextSize(11.0f);
        heading.setGravity(Gravity.START);
        heading.setPadding(dp(16), 0, dp(16), dp(8));
        bridge.setHeadingText(heading);
        heading.setSelected(true);
        panel.addView(heading);

        // 4. Global Controls Container
        globalControls = new LinearLayout(current);
        globalControls.setOrientation(LinearLayout.VERTICAL);
        globalControls.setPadding(dp(12), 0, dp(12), dp(4));
        globalControls.setVisibility(View.GONE);
        panel.addView(globalControls);

        // 5. Category Tabs Bar
        categoryTabs = new LinearLayout(current);
        categoryTabs.setOrientation(LinearLayout.HORIZONTAL);
        categoryTabs.setPadding(dp(4), dp(4), dp(4), dp(4));
        categoryTabs.setVisibility(View.GONE);
        panel.addView(categoryTabs);

        // 6. ScrollView with Dynamic Height
        scrollView = new ScrollView(current);
        int usableBody = Math.max(dp(96), current.getResources().getDisplayMetrics().heightPixels - dp(300));
        LinearLayout.LayoutParams scrlParams = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, Math.min(dp(MENU_HEIGHT), usableBody));
        scrollView.setLayoutParams(scrlParams);
        scrollView.setBackgroundColor(Color.TRANSPARENT);
        scrollView.setFillViewport(true);
        scrollView.setVerticalScrollBarEnabled(false);
        scrollView.setClipToPadding(false);
        scrollView.setPadding(dp(4), 0, dp(4), dp(4));

        patches = new LinearLayout(current);
        patches.setOrientation(LinearLayout.VERTICAL);
        panel.addView(scrollView);

        // 7. Footer RelativeLayout for Buttons (Hide icon & Minimize)
        RelativeLayout relativeLayout = new RelativeLayout(current);
        relativeLayout.setPadding(dp(10), dp(3), dp(10), dp(3));
        relativeLayout.setVerticalGravity(Gravity.CENTER_VERTICAL);

        Button hideBtn = new Button(current);
        RelativeLayout.LayoutParams lParamsHideBtn = new RelativeLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lParamsHideBtn.addRule(RelativeLayout.ALIGN_PARENT_LEFT);
        hideBtn.setLayoutParams(lParamsHideBtn);
        hideBtn.setBackgroundColor(Color.TRANSPARENT);
        hideBtn.setText("Hide icon");
        hideBtn.setAllCaps(false);
        hideBtn.setTextColor(MUTED_COLOR);
        hideBtn.setMinHeight(dp(48));
        hideBtn.setContentDescription("Hide icon. Hold to stop menu.");
        hideBtn.setOnClickListener(v -> {
            setExpanded(false);
            bubble.setAlpha(0f);
            Toast.makeText(v.getContext(), "Icon hidden. Remember the hidden icon position", Toast.LENGTH_LONG).show();
        });
        hideBtn.setOnLongClickListener(v -> {
            Toast.makeText(v.getContext(), "Menu closed", Toast.LENGTH_LONG).show();
            setExpanded(false);
            bubble.setVisibility(View.GONE);
            return true;
        });
        relativeLayout.addView(hideBtn);

        Button closeBtn = new Button(current);
        RelativeLayout.LayoutParams lParamsCloseBtn = new RelativeLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lParamsCloseBtn.addRule(RelativeLayout.ALIGN_PARENT_RIGHT);
        closeBtn.setLayoutParams(lParamsCloseBtn);
        closeBtn.setBackgroundColor(Color.TRANSPARENT);
        closeBtn.setText("Minimize");
        closeBtn.setAllCaps(false);
        closeBtn.setTextColor(BTN_COLOR);
        closeBtn.setMinHeight(dp(48));
        closeBtn.setOnClickListener(v -> setExpanded(false));
        relativeLayout.addView(closeBtn);

        panel.addView(relativeLayout);
    }

    private void buildCollapsedBubble(Activity current) {
        bubble = new RelativeLayout(current);
        bubble.setClipChildren(false);

        ImageView startimage = new ImageView(current);
        startimage.setId(View.generateViewId());
        int iconSizePx = dp(ICON_SIZE);
        RelativeLayout.LayoutParams logoParams = new RelativeLayout.LayoutParams(iconSizePx, iconSizePx);
        logoParams.addRule(RelativeLayout.CENTER_HORIZONTAL);
        startimage.setLayoutParams(logoParams);
        startimage.setScaleType(ImageView.ScaleType.FIT_XY);
        // Alpha is applied to the parent bubble once, as in the original menu.
        try {
            byte[] decode = Base64.decode(bridge.Icon(), Base64.DEFAULT);
            startimage.setImageBitmap(BitmapFactory.decodeByteArray(decode, 0, decode.length));
        } catch (Exception ignored) {
            startimage.setImageResource(android.R.drawable.ic_menu_view);
        }
        startimage.setContentDescription("Open Carrom mod menu. Drag to move.");
        startimage.setOnClickListener(v -> {
            if (bridge.nativeIsMaintenance()) {
                Toast.makeText(activity, "Mod Under Maintenance: " + bridge.nativeGetNotice(), Toast.LENGTH_LONG).show();
                return;
            }
            setExpanded(true);
        });
        bubble.addView(startimage);

        // Floating Auto-Queue Button directly below icon
        floatingQueue = new Button(current);
        floatingQueue.setAllCaps(false);
        floatingQueue.setTextSize(11);
        floatingQueue.setTypeface(Typeface.DEFAULT_BOLD);
        floatingQueue.setPadding(0, 0, 0, 0);
        floatingQueue.setMinWidth(0);
        floatingQueue.setMinimumWidth(0);
        RelativeLayout.LayoutParams queueParams = new RelativeLayout.LayoutParams(dp(48), dp(48));
        queueParams.addRule(RelativeLayout.BELOW, startimage.getId());
        queueParams.addRule(RelativeLayout.CENTER_HORIZONTAL);
        floatingQueue.setLayoutParams(queueParams);

        refreshQueueControls();

        floatingQueue.setOnClickListener(v -> {
            if (!bridge.isKeyAuthenticated()) {
                setExpanded(true);
                return;
            }
            boolean enable = bridge.getFeatureValue(19) == 0;
            change(CrmFeatureSpec.parse("19_Toggle_Auto Queue"), enable ? 1 : 0, enable);
            refreshQueueControls();
            if (enable) {
                Toast.makeText(activity, "Auto Queue on - uses your selected mode and price", Toast.LENGTH_SHORT).show();
            }
        });
        bubble.addView(floatingQueue);

        FrameLayout.LayoutParams bp = new FrameLayout.LayoutParams(dp(ICON_SIZE + 10), dp(100), Gravity.TOP | Gravity.START);
        bp.leftMargin = dp(12);
        bp.topMargin = dp(52);
        root.addView(bubble, bp);

        enableDrag(startimage, bubble);
    }

    private void refreshQueueControls() {
        if (floatingQueue == null) return;
        boolean authenticated = bridge.isKeyAuthenticated();
        final boolean on = bridge.getFeatureValue(19) != 0;
        floatingQueue.setVisibility(authenticated ? View.VISIBLE : View.GONE);
        floatingQueue.setText(on ? "\u25A0 OFF" : "\u25B6 PLAY");
        floatingQueue.setTextColor(on ? MENU_BG_COLOR : BTN_COLOR);
        floatingQueue.setBackground(new InsetDrawable(
                cardBackground(on ? BTN_COLOR : MENU_BG_COLOR, BTN_COLOR), 0, dp(10), 0, dp(10)));
        floatingQueue.setContentDescription(on ? "Stop Auto Queue" : "Start Auto Queue with selected mode and price");
    }

    private void buildFloatingHud(Activity current) {
        if (floatingHudFrame != null || root == null) return;

        floatingHudFrame = new FrameLayout(current);
        floatingHudFrame.setClickable(false);
        floatingHudFrame.setFocusable(false);

        floatingHudContainer = new LinearLayout(current);
        floatingHudContainer.setOrientation(LinearLayout.HORIZONTAL);
        floatingHudContainer.setGravity(Gravity.CENTER_VERTICAL);
        floatingHudContainer.setPadding(dp(8), dp(4), dp(8), dp(4));

        final GradientDrawable hudBg = new GradientDrawable();
        hudBg.setShape(GradientDrawable.RECTANGLE);
        hudBg.setCornerRadius(dp(14));
        hudBg.setColor(Color.parseColor("#40000000")); // ~75% transparent black glass
        hudBg.setStroke(dp(1), Color.parseColor("#4D00E5FF")); // soft neon cyan outline
        floatingHudContainer.setBackground(hudBg);

        hudCreditText = new TextView(current);
        hudCreditText.setText(Html.fromHtml("<b><font color='#00E5FF'>👑</font> <font color='#FFFFFF'>MAZ MODZ</font> <font color='#38BDF8'>| @mazmodz</font></b>"));
        hudCreditText.setTextColor(Color.WHITE);
        hudCreditText.setTextSize(TypedValue.COMPLEX_UNIT_SP, 8.5f);
        hudCreditText.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        hudCreditText.setShadowLayer(4.0f, 0, 1, Color.BLACK);
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP) {
            hudCreditText.setLetterSpacing(0.04f);
        }
        floatingHudContainer.addView(hudCreditText);
        floatingHudFrame.addView(floatingHudContainer);

        FrameLayout.LayoutParams hudLp = new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT,
                ViewGroup.LayoutParams.WRAP_CONTENT,
                Gravity.BOTTOM | Gravity.START
        );
        hudLp.leftMargin = dp(12);
        hudLp.bottomMargin = dp(12);
        root.addView(floatingHudFrame, hudLp);

        updateHudTexts();
        floatingHudFrame.setVisibility(bridge.isKeyAuthenticated() ? View.VISIBLE : View.GONE);
    }

    private void updateHudTexts() {
        if (hudCreditText != null) {
            String credit = bridge.getModCredit();
            if (credit != null && !credit.trim().isEmpty() && !credit.equalsIgnoreCase("off") && !credit.equalsIgnoreCase("none")) {
                hudCreditText.setText(Html.fromHtml("<b><font color='#00E5FF'>👑</font> <font color='#FFFFFF'>" + credit.trim() + "</font></b>"));
            } else {
                hudCreditText.setText(Html.fromHtml("<b><font color='#00E5FF'>👑</font> <font color='#FFFFFF'>MAZ MODZ</font> <font color='#38BDF8'>| @mazmodz</font></b>"));
            }
        }
        updateMenuExpiryText();
    }

    // ============================================================
    //  LOGIN VIEW (EXACT SAME AS Menu.java)
    // ============================================================

    private void showLoginView() {
        showFeaturesView();
    }

    private void initLoginView() {
        loginContainer = new LinearLayout(activity);
        loginContainer.setOrientation(LinearLayout.VERTICAL);
        loginContainer.setPadding(dp(10), dp(8), dp(10), dp(8));

        // Match the original menu palette; no continuous login animations.
        stopAnimators();
        final GradientDrawable cardBg = new GradientDrawable();
        cardBg.setCornerRadius(dp(10));
        cardBg.setColor(MENU_BG_COLOR);
        cardBg.setStroke(dp(1), BORDER_COLOR);
        loginContainer.setBackground(cardBg);

        // 0. Live Server Status Pill
        TextView serverPill = new TextView(activity);
        serverPill.setText("BLACKBOX LICENSE");
        serverPill.setText("Modded By @mazmodz");
        serverPill.setTextColor(BTN_COLOR);
        serverPill.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.0f);
        serverPill.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP) {
            serverPill.setLetterSpacing(0.06f);
        }
        serverPill.setGravity(Gravity.CENTER);
        serverPill.setPadding(dp(8), dp(2), dp(8), dp(2));
        GradientDrawable pillBg = new GradientDrawable();
        pillBg.setCornerRadius(dp(8));
        pillBg.setColor(Color.parseColor("#1A00E676"));
        pillBg.setStroke(dp(1), Color.parseColor("#4D00E676"));
        serverPill.setBackground(pillBg);
        LinearLayout.LayoutParams pillParams = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        pillParams.gravity = Gravity.CENTER_HORIZONTAL;
        pillParams.bottomMargin = dp(4);
        serverPill.setLayoutParams(pillParams);
        loginContainer.addView(serverPill);

        // 1. Animated Auth Header
        TextView authHeader = new TextView(activity);
        authHeader.setText("MAZ MODZ");
        authHeader.setTextColor(TEXT_COLOR_2);
        authHeader.setTextSize(TypedValue.COMPLEX_UNIT_SP, 20.0f);
        authHeader.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP) {
            authHeader.setLetterSpacing(0.10f);
        }
        authHeader.setGravity(Gravity.CENTER);
        authHeader.setPadding(0, 0, 0, dp(1));
        loginContainer.addView(authHeader);

        // 2. Tagline
        TextView subTitle = new TextView(activity);
        subTitle.setText("Sign in with your BLACKBOX key");
        subTitle.setTextColor(MUTED_COLOR);
        subTitle.setTextSize(TypedValue.COMPLEX_UNIT_SP, 13.0f);
        subTitle.setTypeface(Typeface.DEFAULT_BOLD);
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP) {
            subTitle.setLetterSpacing(0.06f);
        }
        subTitle.setGravity(Gravity.CENTER);
        subTitle.setPadding(0, 0, 0, dp(6));
        loginContainer.addView(subTitle);

        // 3. Key Input Field
        keyInput = new EditText(activity);
        keyInput.setHint("BLACKBOX license key");
        keyInput.setInputType(android.text.InputType.TYPE_CLASS_TEXT | android.text.InputType.TYPE_TEXT_VARIATION_PASSWORD);
        keyInput.setFilters(new android.text.InputFilter[]{new android.text.InputFilter.LengthFilter(32)});
        keyInput.setMinHeight(dp(48));
        keyInput.setHintTextColor(MUTED_COLOR);
        keyInput.setTextColor(Color.WHITE);
        keyInput.setTextSize(TypedValue.COMPLEX_UNIT_SP, 14.0f);
        keyInput.setSingleLine(true);
        keyInput.setTypeface(Typeface.DEFAULT);
        keyInput.setPadding(dp(12), dp(8), dp(12), dp(8));

        final GradientDrawable inputBg = new GradientDrawable();
        inputBg.setShape(GradientDrawable.RECTANGLE);
        inputBg.setCornerRadius(dp(8));
        inputBg.setColor(Color.parseColor("#111827"));
        inputBg.setStroke(dp(1), Color.parseColor("#00E5FF"));
        keyInput.setBackground(inputBg);

        keyInput.setOnFocusChangeListener((v, hasFocus) -> {
            if (hasFocus) {
                inputBg.setStroke(dp(1), Color.parseColor("#00E5FF"));
                inputBg.setColor(Color.parseColor("#172033"));
            } else {
                inputBg.setStroke(dp(1), Color.parseColor("#334155"));
                inputBg.setColor(Color.parseColor("#111827"));
            }
        });

        LinearLayout.LayoutParams inputParams = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        inputParams.bottomMargin = dp(8);
        keyInput.setLayoutParams(inputParams);
        loginContainer.addView(keyInput);

        // Keystore work must not stall the game's UI thread or replace typed input.
        final EditText field = keyInput;
        worker.execute(() -> {
            String savedKey = CrmKeyStore.read(owner);
            main.post(() -> {
                if (!closed && keyInput == field && field.length() == 0 && savedKey != null)
                    field.setText(savedKey);
            });
        });

        // 4. Buttons Row (Horizontal LinearLayout: PASTE & LOGIN)
        LinearLayout btnRow = new LinearLayout(activity);
        btnRow.setOrientation(LinearLayout.HORIZONTAL);
        btnRow.setGravity(Gravity.CENTER);

        pasteBtn = new Button(activity);
        pasteBtn.setText("PASTE");
        pasteBtn.setTextColor(Color.WHITE);
        pasteBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 14.0f);
        pasteBtn.setTypeface(Typeface.DEFAULT_BOLD);
        GradientDrawable pasteBg = new GradientDrawable();
        pasteBg.setCornerRadius(dp(6));
        pasteBg.setColor(Color.parseColor("#1E293B")); // Dark Slate
        pasteBg.setStroke(dp(1), Color.parseColor("#475569"));
        pasteBtn.setBackground(pasteBg);

        LinearLayout.LayoutParams pasteParams = new LinearLayout.LayoutParams(0, dp(48), 1.0f);
        pasteParams.rightMargin = dp(4);
        pasteBtn.setLayoutParams(pasteParams);
        applyButtonTouchEffect(pasteBtn);
        pasteBtn.setOnClickListener(v -> {
            try {
                ClipboardManager clipboard = (ClipboardManager) activity.getSystemService(Context.CLIPBOARD_SERVICE);
                if (clipboard != null && clipboard.hasPrimaryClip() && clipboard.getPrimaryClip().getItemCount() > 0) {
                    CharSequence pasteData = clipboard.getPrimaryClip().getItemAt(0).getText();
                    if (pasteData != null) {
                        keyInput.setText(pasteData.toString().trim());
                        Toast.makeText(activity, "Key pasted from clipboard", Toast.LENGTH_SHORT).show();
                    }
                } else {
                    Toast.makeText(activity, "Clipboard is empty", Toast.LENGTH_SHORT).show();
                }
            } catch (Exception e) {
                Toast.makeText(activity, "Could not access clipboard", Toast.LENGTH_SHORT).show();
            }
        });
        btnRow.addView(pasteBtn);

        loginBtn = new Button(activity);
        loginBtn.setText("LOGIN");
        loginBtn.setTextColor(MENU_BG_COLOR);
        loginBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 14.0f);
        loginBtn.setTypeface(Typeface.DEFAULT_BOLD);
        GradientDrawable loginBg = new GradientDrawable();
        loginBg.setCornerRadius(dp(6));
        loginBg.setColor(BTN_COLOR);
        loginBg.setStroke(dp(1), Color.parseColor("#00E5FF"));
        loginBtn.setBackground(loginBg);

        LinearLayout.LayoutParams loginParams = new LinearLayout.LayoutParams(0, dp(48), 1.0f);
        loginParams.leftMargin = dp(4);
        loginBtn.setLayoutParams(loginParams);
        applyButtonTouchEffect(loginBtn);
        loginBtn.setOnClickListener(v -> performKeyLogin(false));
        btnRow.addView(loginBtn);
        loginContainer.addView(btnRow);

        // 5. Get License Key Button (@mazmodz)
        getKeyBtn = new Button(activity);
        getKeyBtn.setText("Buy key · @mazmodz");
        getKeyBtn.setTextColor(BTN_COLOR);
        getKeyBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 13.0f);
        getKeyBtn.setTypeface(Typeface.DEFAULT_BOLD);
        GradientDrawable getKeyBg = new GradientDrawable();
        getKeyBg.setCornerRadius(dp(6));
        getKeyBg.setColor(SURFACE_COLOR);
        getKeyBg.setStroke(dp(1), BORDER_COLOR);
        getKeyBtn.setBackground(getKeyBg);

        LinearLayout.LayoutParams getKeyParams = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, dp(48));
        getKeyParams.topMargin = dp(6);
        getKeyBtn.setLayoutParams(getKeyParams);
        applyButtonTouchEffect(getKeyBtn);
        getKeyBtn.setOnClickListener(v -> openTelegram("mazmodz"));
        loginContainer.addView(getKeyBtn);

        // 6. Join Telegram Button (@mazmodz)
        joinTgBtn = new Button(activity);
        joinTgBtn.setText("Join Telegram · @mazmodz");
        joinTgBtn.setTextColor(BTN_COLOR);
        joinTgBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 13.0f);
        joinTgBtn.setTypeface(Typeface.DEFAULT_BOLD);
        GradientDrawable joinTgBg = new GradientDrawable();
        joinTgBg.setCornerRadius(dp(6));
        joinTgBg.setColor(SURFACE_COLOR);
        joinTgBg.setStroke(dp(1), BORDER_COLOR);
        joinTgBtn.setBackground(joinTgBg);

        LinearLayout.LayoutParams joinTgParams = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, dp(48));
        joinTgParams.topMargin = dp(4);
        joinTgBtn.setLayoutParams(joinTgParams);
        applyButtonTouchEffect(joinTgBtn);
        joinTgBtn.setOnClickListener(v -> openTelegram("mazmodz"));
        loginContainer.addView(joinTgBtn);

        // 7. Status & Result Badge
        statusText = new TextView(activity);
        statusText.setText(bridge.nativeIsMaintenance() ? "Maintenance: " + bridge.nativeGetNotice() : message);
        statusText.setTextColor(Color.parseColor("#94A3B8"));
        statusText.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12.0f);
        statusText.setTypeface(Typeface.MONOSPACE);
        statusText.setGravity(Gravity.CENTER);
        statusText.setPadding(0, dp(4), 0, 0);
        loginContainer.addView(statusText);
    }

    private void performKeyLogin(final boolean isAutoLogin) {
        if (closed || menuFailed || loginPending || bridge.nativeIsMaintenance()) return;
        final String key = keyInput != null ? keyInput.getText().toString().trim() : CrmKeyStore.read(owner);
        if (key == null || key.isEmpty()) {
            playShakeAnimation(loginContainer);
            if (statusText != null) {
                statusText.setTextColor(Color.parseColor("#FF5252"));
                statusText.setText("Please enter a valid license key.");
            }
            if (!isAutoLogin) {
                Toast.makeText(activity, "Please enter a license key", Toast.LENGTH_SHORT).show();
            }
            return;
        }


        loginPending = true;
        renewEnabled = false;
        final long loginEpoch = authEpoch.incrementAndGet();
        bridge.nativeSetFreeMode(false);

        if (statusText != null) {
            statusText.setTextColor(Color.parseColor("#00E5FF"));
            statusText.setText("Connecting to server...");
        }
        if (loginBtn != null) {
            loginBtn.setEnabled(false);
            loginBtn.setText("VERIFYING...");
            loginBtn.setAlpha(0.7f);
        }

        worker.execute(() -> {
            if (closed || loginEpoch != authEpoch.get()) return;
            String result;
            try {
                result = bridge.nativeCheckKey(owner, key);
                if (!closed && loginEpoch == authEpoch.get() && result != null &&
                        result.startsWith("OK|") && bridge.isKeyAuthenticated())
                    CrmKeyStore.write(owner, key);
            } catch (RuntimeException | LinkageError failure) {
                result = "ERR|Login unavailable";
            }
            final String res = result;

            main.post(() -> {
                loginPending = false;
                if (closed || loginEpoch != authEpoch.get() || activity == null) return;

                if (loginBtn != null) {
                    loginBtn.setEnabled(true);
                    loginBtn.setText("LOGIN");
                    loginBtn.setAlpha(1.0f);
                }

                if (res != null && res.startsWith("OK|") && bridge.isKeyAuthenticated()) {
                    renewEnabled = true;
                    String exp = bridge.getExpiryDate();
                    if (statusText != null) {
                        statusText.setTextColor(Color.parseColor("#00E676"));
                        statusText.setText("Signed in · Expires: " + exp);
                    }
                    Toast.makeText(activity, "Welcome! Carrom Pool Mod Unlocked (Exp: " + exp + ")", Toast.LENGTH_LONG).show();
                    animateAuthenticatedFeatures();
                } else {
                    playShakeAnimation(loginContainer);
                    String reason = res != null ? (res.startsWith("ERR|") ? res.substring(4) : res) : "Unknown Error";
                    if (statusText != null) {
                        statusText.setTextColor(Color.parseColor("#FF5252"));
                        statusText.setText("AUTHENTICATION FAILED: " + reason);
                    }
                    if (!isAutoLogin) {
                        Toast.makeText(activity, "Auth Failed: " + reason, Toast.LENGTH_LONG).show();
                    }
                }
            });
        });
    }

    private void animateAuthenticatedFeatures() {
        updateMenuExpiryText();
        refreshQueueControls();
        if (floatingHudFrame != null) {
            updateHudTexts();
            floatingHudFrame.setVisibility(View.VISIBLE);
        }
        if (loginContainer == null) {
            showFeaturesView();
            return;
        }

        AnimationSet fadeOut = new AnimationSet(true);
        fadeOut.addAnimation(new AlphaAnimation(1.0f, 0.0f));
        fadeOut.addAnimation(new ScaleAnimation(1.0f, 0.95f, 1.0f, 0.95f, Animation.RELATIVE_TO_SELF, 0.5f, Animation.RELATIVE_TO_SELF, 0.5f));
        fadeOut.setDuration(400);

        final long uiEpoch = authEpoch.get();
        fadeOut.setAnimationListener(new Animation.AnimationListener() {
            @Override
            public void onAnimationEnd(Animation animation) {
                if (closed || uiEpoch != authEpoch.get() || !bridge.isKeyAuthenticated()) return;
                showFeaturesView();
                if (patches != null) {
                    AnimationSet fadeIn = new AnimationSet(true);
                    fadeIn.addAnimation(new AlphaAnimation(0.0f, 1.0f));
                    fadeIn.addAnimation(new TranslateAnimation(0, 0, dp(15), 0));
                    fadeIn.setDuration(350);
                    fadeIn.setInterpolator(new DecelerateInterpolator());
                    patches.startAnimation(fadeIn);
                }
            }
            @Override public void onAnimationStart(Animation a) {}
            @Override public void onAnimationRepeat(Animation a) {}
        });
        loginContainer.startAnimation(fadeOut);
    }

    // ============================================================
    //  FEATURES VIEW & TABS (Identical to Menu.java)
    // ============================================================

    private void showFeaturesView() {
        if (activity == null || closed) return;
        if (!bridge.isKeyAuthenticated() || bridge.nativeIsMaintenance()) {
            showLoginView();
            return;
        }

        featuresVisible = true;
        updateMenuExpiryText();
        refreshQueueControls();
        if (floatingHudFrame != null) {
            updateHudTexts();
            floatingHudFrame.setVisibility(View.VISIBLE);
        }

        if (scrollView == null) return;
        scrollView.removeAllViews();
        refreshers.clear();
        tabButtons.clear();
        categoryPages.clear();

        if (globalControls != null) {
            globalControls.removeAllViews();
            globalControls.setVisibility(View.VISIBLE);
        }
        if (categoryTabs != null) {
            categoryTabs.removeAllViews();
            categoryTabs.setVisibility(View.VISIBLE);
        }

        patches = column();
        patches.setOrientation(LinearLayout.VERTICAL);

        LinearLayout pageHolder = column();
        patches.addView(pageHolder);

        LinearLayout page = null;
        for (String raw : bridge.getFeatureList()) {
            CrmFeatureSpec spec = CrmFeatureSpec.parse(raw);
            if ("Tab".equals(spec.type)) {
                page = addCategory(spec.label, pageHolder);
            } else if (spec.global && globalControls != null) {
                control(globalControls, spec);
            } else if (page != null) {
                control(page, spec);
            }
        }

        // Build settings view cache
        buildSettingsView();

        scrollView.addView(patches);
        selectCategory(Math.min(selectedTab, Math.max(0, categoryPages.size() - 1)));
    }

    private LinearLayout addCategory(String title, LinearLayout parent) {
        final int index = categoryPages.size();
        LinearLayout page = new LinearLayout(activity);
        page.setOrientation(LinearLayout.VERTICAL);
        page.setPadding(dp(8), dp(4), dp(8), dp(8));
        parent.addView(page);
        categoryPages.add(page);

        Button tab = new Button(activity);
        tab.setText(title);
        tab.setContentDescription(title + " features");
        tab.setTextSize(12);
        tab.setAllCaps(false);
        tab.setMinWidth(0);
        tab.setMinimumWidth(0);
        tab.setPadding(dp(3), 0, dp(3), 0);
        LinearLayout.LayoutParams tabParams = new LinearLayout.LayoutParams(0, dp(48), 1);
        tabParams.setMargins(dp(3), 0, dp(3), 0);
        tab.setLayoutParams(tabParams);
        tab.setOnClickListener(v -> selectCategory(index));

        if (categoryTabs != null) {
            categoryTabs.addView(tab);
        }
        tabButtons.add(tab);
        page.setVisibility(index == selectedTab ? View.VISIBLE : View.GONE);
        return page;
    }

    private void selectCategory(int index) {
        if (index < 0 || index >= categoryPages.size()) return;
        selectedTab = index;
        for (int i = 0; i < categoryPages.size(); ++i) {
            categoryPages.get(i).setVisibility(i == index ? View.VISIBLE : View.GONE);
            Button tab = tabButtons.get(i);
            tab.setTextColor(i == index ? BTN_COLOR : MUTED_COLOR);
            tab.setTypeface(Typeface.DEFAULT, i == index ? Typeface.BOLD : Typeface.NORMAL);
            tab.setBackground(cardBackground(i == index ? SURFACE_COLOR : MENU_BG_COLOR,
                    i == index ? BTN_COLOR : MENU_BG_COLOR));
            tab.setSelected(i == index);
        }
        if (scrollView != null) scrollView.scrollTo(0, 0);
    }

    private void showSettingsView() {
        if (scrollView == null) return;
        if (settingsView == null) buildSettingsView();
        scrollView.removeAllViews();
        scrollView.addView(settingsView);
        if (categoryTabs != null) categoryTabs.setVisibility(View.GONE);
        if (globalControls != null) globalControls.setVisibility(View.GONE);
        scrollView.scrollTo(0, 0);
    }

    private void buildSettingsView() {
        settingsView = column();
        settingsView.setOrientation(LinearLayout.VERTICAL);
        settingsView.setPadding(dp(8), dp(4), dp(8), dp(8));

        LinearLayout opacityCard = column();
        featureCard(opacityCard);
        TextView opacityLabel = new TextView(activity);
        opacityLabel.setTextColor(TEXT_COLOR_2);
        opacityLabel.setTextSize(14);
        opacityLabel.setText("Logo opacity: " + logoOpacity + "%");
        opacityCard.addView(opacityLabel);
        SeekBar opacity = new SeekBar(activity);
        opacity.setMax(90);
        opacity.setProgress(logoOpacity - 10);
        opacity.setMinimumHeight(dp(48));
        opacity.setContentDescription("Floating logo opacity");
        opacity.setProgressTintList(ColorStateList.valueOf(BTN_COLOR));
        opacity.setThumbTintList(ColorStateList.valueOf(BTN_COLOR));
        opacity.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            @Override public void onProgressChanged(SeekBar bar, int value, boolean fromUser) {
                if (!fromUser) return;
                logoOpacity = value + 10;
                opacityLabel.setText("Logo opacity: " + logoOpacity + "%");
                if (bubble != null) bubble.setAlpha(logoAlpha());
            }
            @Override public void onStartTrackingTouch(SeekBar bar) { }
            @Override public void onStopTrackingTouch(SeekBar bar) {
                owner.getSharedPreferences("loader_appearance", Context.MODE_PRIVATE)
                        .edit().putInt("logo_opacity", logoOpacity).apply();
            }
        });
        opacityCard.addView(opacity);
        settingsView.addView(opacityCard);

        // Settings items
        for (String raw : bridge.settingsList()) {
            CrmFeatureSpec spec = CrmFeatureSpec.parse(raw);
            if (spec.id >= 0 || !"Button".equals(spec.type)) {
                control(settingsView, spec);
            }
        }

        // Back to Features Button
        Button backBtn = new Button(activity);
        featureCard(backBtn);
        backBtn.setText("\u2190 Back to Menu");
        backBtn.setAllCaps(false);
        backBtn.setTextColor(BTN_COLOR);
        backBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 13.0f);
        backBtn.setBackground(cardBackground(SURFACE_COLOR, BTN_COLOR));
        backBtn.setOnClickListener(v -> {
            if (bridge.isKeyAuthenticated()) {
                showFeaturesView();
            } else {
                showLoginView();
            }
        });
        settingsView.addView(backBtn);

        // Log out Button
        Button logoutBtn = new Button(activity);
        featureCard(logoutBtn);
        logoutBtn.setText("Log out");
        logoutBtn.setAllCaps(false);
        logoutBtn.setTextColor(Color.parseColor("#FF5252"));
        logoutBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 13.0f);
        logoutBtn.setBackground(cardBackground(SURFACE_COLOR, Color.parseColor("#FF5252")));
        logoutBtn.setOnClickListener(v -> {
            renewEnabled = false;
            authEpoch.incrementAndGet();
            bridge.nativeSetFreeMode(false);
            message = "Enter your license key to authenticate.";
            showLoginView();
        });
        settingsView.addView(logoutBtn);
    }

    // ============================================================
    //  FEATURE CONTROLS BUILDER (Identical to Menu.java)
    // ============================================================

    private void control(LinearLayout parent, CrmFeatureSpec s) {
        switch (s.type) {
            case "Toggle": {
                Switch toggle = new Switch(activity);
                featureCard(toggle);
                toggle.setText(s.label);
                toggle.setTextColor(TEXT_COLOR_2);
                toggle.setTextSize(14);
                toggle.setSwitchPadding(dp(12));
                toggle.setContentDescription(s.label);
                ColorStateList buttonStates = new ColorStateList(
                        new int[][]{
                                new int[]{-android.R.attr.state_enabled},
                                new int[]{android.R.attr.state_checked},
                                new int[]{}
                        },
                        new int[]{
                                ToggleOFF,
                                ToggleON,
                                ToggleOFF
                        }
                );
                toggle.setThumbTintList(buttonStates);
                toggle.setTrackTintList(new ColorStateList(new int[][]{{}}, new int[]{BORDER_COLOR}));
                toggle.setChecked(bridge.getFeatureValue(s.id) != 0);
                parent.addView(toggle);

                toggle.setOnCheckedChangeListener((btn, value) -> {
                    if (!syncing) {
                        change(s, value ? 1 : 0, value);
                        if (s.id == 19) refreshQueueControls();
                    }
                });
                refreshers.add(() -> {
                    boolean val = bridge.getFeatureValue(s.id) != 0;
                    if (toggle.isChecked() != val) toggle.setChecked(val);
                });
                break;
            }

            case "ChoiceGrid":
            case "ColorGrid": {
                LinearLayout card = new LinearLayout(activity);
                card.setOrientation(LinearLayout.VERTICAL);
                featureCard(card);

                TextView label = new TextView(activity);
                label.setTextColor(MUTED_COLOR);
                label.setTextSize(12);
                label.setPadding(0, 0, 0, dp(6));
                label.setText(s.label);
                card.addView(label);

                String[] items = s.args[0].split(",");
                Button[] buttons = new Button[items.length];
                int columns = items.length == 3 || items.length == 5 ? 2 : 3;

                LinearLayout row = null;
                for (int i = 1; i < items.length; ++i) {
                    if ((i - 1) % columns == 0) {
                        row = new LinearLayout(activity);
                        row.setOrientation(LinearLayout.HORIZONTAL);
                        card.addView(row);
                    }
                    final int index = i;
                    Button button = new Button(activity);
                    buttons[i] = button;
                    button.setAllCaps(false);
                    button.setTextSize(13);
                    button.setTypeface(Typeface.DEFAULT_BOLD);
                    button.setMinWidth(0);
                    button.setMinimumWidth(0);
                    button.setPadding(dp(4), dp(8), dp(4), dp(8));
                    button.setMinHeight(dp(48));
                    LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1);
                    lp.setMargins(dp(3), dp(3), dp(3), dp(3));
                    if (row != null) row.addView(button, lp);

                    button.setOnClickListener(v -> change(s, index, false));
                }

                Runnable refresh = () -> {
                    int val = bridge.getFeatureValue(s.id);
                    for (int i = 1; i < items.length; ++i) {
                        if (buttons[i] == null) continue;
                        boolean active = i == val;
                        int accent = BTN_COLOR;
                        buttons[i].setSelected(active);
                        buttons[i].setText((active ? "\u2713  " : "") + items[i]);
                        buttons[i].setTextColor(active ? MENU_BG_COLOR : TEXT_COLOR_2);
                        buttons[i].setBackground(cardBackground(active ? accent : MENU_BG_COLOR,
                                active ? accent : BORDER_COLOR));
                        buttons[i].setContentDescription(s.label + ": " + items[i] + (active ? ", selected" : ", not selected"));
                    }
                };
                refresh.run();
                refreshers.add(refresh);
                parent.addView(card);
                break;
            }

            case "Spinner":
            case "NativeSpinner": {
                LinearLayout linearLayout = new LinearLayout(activity);
                linearLayout.setOrientation(LinearLayout.VERTICAL);
                featureCard(linearLayout);

                TextView label = new TextView(activity);
                label.setText(s.label);
                label.setTextColor(MUTED_COLOR);
                label.setTextSize(12);
                linearLayout.addView(label);

                Spinner spinner = new Spinner(activity, Spinner.MODE_DROPDOWN);
                spinner.setMinimumHeight(dp(48));
                spinner.setContentDescription(s.label);
                spinner.setLayoutParams(new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));
                if (spinner.getBackground() != null) spinner.getBackground().setColorFilter(MUTED_COLOR, PorterDuff.Mode.SRC_ATOP);
                spinner.setPopupBackgroundDrawable(cardBackground(SURFACE_COLOR, BORDER_COLOR));

                String[] items = s.args[0].split(",");
                List<String> list = new LinkedList<>(Arrays.asList(items));
                ArrayAdapter<String> adapter = new ArrayAdapter<String>(activity, android.R.layout.simple_spinner_item, list) {
                    private View style(View view) {
                        TextView text = (TextView) view;
                        text.setTextColor(TEXT_COLOR_2);
                        text.setTextSize(13);
                        text.setGravity(Gravity.CENTER_VERTICAL);
                        text.setMinHeight(dp(48));
                        text.setPadding(dp(10), 0, dp(10), 0);
                        text.setBackgroundColor(SURFACE_COLOR);
                        return view;
                    }
                    @Override public View getView(int p, View v, ViewGroup prt) { return style(super.getView(p, v, prt)); }
                    @Override public View getDropDownView(int p, View v, ViewGroup prt) { return style(super.getDropDownView(p, v, prt)); }
                };
                spinner.setAdapter(adapter);
                linearLayout.addView(spinner);

                int initial = bridge.getFeatureValue(s.id);
                spinner.setSelection(Math.max(0, Math.min(initial, items.length - 1)), false);
                linearLayout.setVisibility(initial < 0 ? View.GONE : View.VISIBLE);

                spinner.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener() {
                    @Override
                    public void onItemSelected(AdapterView<?> p, View v, int position, long id) {
                        int current = bridge.getFeatureValue(s.id);
                        if (!syncing && current >= 0 && position != current) change(s, position, false);
                    }
                    @Override public void onNothingSelected(AdapterView<?> p) {}
                });

                refreshers.add(() -> {
                    int value = bridge.getFeatureValue(s.id);
                    linearLayout.setVisibility(value < 0 ? View.GONE : View.VISIBLE);
                    if (value >= 0 && value < items.length && spinner.getSelectedItemPosition() != value) {
                        spinner.setSelection(value, false);
                    }
                });
                parent.addView(linearLayout);
                break;
            }

            case "SeekBar": {
                int min = Integer.parseInt(s.args[0]);
                int max = Integer.parseInt(s.args[1]);

                LinearLayout linearLayout = new LinearLayout(activity);
                featureCard(linearLayout);
                linearLayout.setOrientation(LinearLayout.VERTICAL);
                linearLayout.setGravity(Gravity.START);

                final TextView textView = new TextView(activity);
                int currentVal = Math.max(min, Math.min(max, bridge.getFeatureValue(s.id)));
                String displayTxt = s.label + ": <font color='" + NumberTxtColor + "'>" + currentVal + "</font>";
                textView.setText(Html.fromHtml(displayTxt));
                textView.setTextColor(TEXT_COLOR_2);

                SeekBar seekBar = new SeekBar(activity);
                seekBar.setMinimumHeight(dp(48));
                seekBar.setPadding(dp(8), dp(8), dp(8), dp(8));
                seekBar.setContentDescription(s.label);
                seekBar.setMax(max - min);
                seekBar.setProgress(currentVal - min);
                if (seekBar.getThumb() != null) seekBar.getThumb().setColorFilter(SeekBarColor, PorterDuff.Mode.SRC_ATOP);
                if (seekBar.getProgressDrawable() != null) seekBar.getProgressDrawable().setColorFilter(SeekBarProgressColor, PorterDuff.Mode.SRC_ATOP);

                seekBar.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
                    @Override
                    public void onProgressChanged(SeekBar bar, int i, boolean fromUser) {
                        int val = i + min;
                        if (fromUser) change(s, val, false);
                        String txt = s.label + ": <font color='" + NumberTxtColor + "'>" + val + "</font>";
                        textView.setText(Html.fromHtml(txt));
                    }
                    @Override public void onStartTrackingTouch(SeekBar bar) {}
                    @Override public void onStopTrackingTouch(SeekBar bar) {}
                });

                linearLayout.addView(textView);
                linearLayout.addView(seekBar);

                refreshers.add(() -> {
                    int val = Math.max(min, Math.min(max, bridge.getFeatureValue(s.id)));
                    if (!seekBar.isPressed() && seekBar.getProgress() != val - min) {
                        seekBar.setProgress(val - min);
                    }
                });
                parent.addView(linearLayout);
                break;
            }

            case "Button": {
                Button button = new Button(activity);
                featureCard(button);
                button.setTextColor(TEXT_COLOR_2);
                button.setAllCaps(false);
                button.setText(Html.fromHtml("<b>" + s.label + "</b>"));
                button.setTextSize(TypedValue.COMPLEX_UNIT_SP, 13.0f);
                button.setBackground(cardBackground(SURFACE_COLOR, BTN_COLOR));
                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP) {
                    button.setElevation(dp(3));
                }
                button.setOnClickListener(v -> change(s, 0, false));
                parent.addView(button);
                break;
            }

            case "ButtonLink": {
                Button button = new Button(activity);
                LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
                lp.setMargins(dp(6), dp(5), dp(6), dp(5));
                button.setLayoutParams(lp);
                button.setAllCaps(false);
                button.setTextColor(Color.WHITE);
                button.setText(Html.fromHtml("<b><font color='#FFFFFF'>\u2708 " + s.label + "</font></b>"));
                button.setTextSize(TypedValue.COMPLEX_UNIT_SP, 13.0f);

                GradientDrawable tgBg = new GradientDrawable(
                        GradientDrawable.Orientation.TL_BR,
                        new int[]{Color.parseColor("#0088CC"), Color.parseColor("#005580")}
                );
                tgBg.setCornerRadius(dp(8));
                tgBg.setStroke(dp(1), Color.parseColor("#29B6F6"));
                button.setBackground(tgBg);
                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP) {
                    button.setElevation(dp(3));
                }
                button.setOnClickListener(v -> {
                    try {
                        activity.startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse(s.args[0])));
                    } catch (Exception ignored) {
                        postMessage("Cannot open link");
                    }
                });
                parent.addView(button);
                break;
            }

            case "Status": {
                TextView status = new TextView(activity);
                status.setTextColor(MUTED_COLOR);
                status.setTextSize(12);
                status.setPadding(dp(12), dp(12), dp(12), dp(12));
                status.setBackground(cardBackground(SURFACE_COLOR, BORDER_COLOR));
                status.setText(s.label + ": " + bridge.getFeatureStatus(s.id));
                parent.addView(status);
                refreshers.add(() -> status.setText(s.label + ": " + bridge.getFeatureStatus(s.id)));
                break;
            }

            case "Category":
            case "RichTextView": {
                TextView label = new TextView(activity);
                label.setText(Html.fromHtml(s.label));
                label.setTextColor(TEXT_COLOR_2);
                label.setTextSize(13);
                label.setPadding(dp(6), dp(4), dp(6), dp(4));
                parent.addView(label);
                break;
            }

            default:
                break;
        }
    }

    private void featureCard(View view) {
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.setMargins(0, dp(4), 0, dp(4));
        view.setLayoutParams(lp);
        view.setPadding(dp(12), dp(10), dp(12), dp(10));
        view.setBackground(cardBackground(SURFACE_COLOR, BORDER_COLOR));
        view.setMinimumHeight(dp(52));
    }

    // ============================================================
    //  CORE STATE & ANIMATIONS
    // ============================================================

    private final Runnable poll = new Runnable() {
        @Override
        public void run() {
            if (closed || menuFailed || activity == null) return;
            try {
                boolean valid = bridge.isKeyAuthenticated() && !bridge.nativeIsMaintenance();
                if (valid != featuresVisible) {
                    if (valid) showFeaturesView();
                    else showLoginView();
                }
                syncing = true;
                try {
                    for (Runnable refresh : refreshers) refresh.run();
                } finally {
                    syncing = false;
                }
                updateMenuExpiryText();
            } catch (RuntimeException | LinkageError failure) {
                failMenu(failure);
                return;
            }
            if (!menuFailed) main.postDelayed(this, 1000);
        }
    };

    private void failMenu(Throwable failure) {
        Log.e("CrmExternalMenu", "Menu library error", failure);
        menuFailed = true;
        renewEnabled = false;
        authEpoch.incrementAndGet();
        try { bridge.nativeSetFreeMode(false); } catch (Exception ignored) {}
        refreshers.clear();
        main.removeCallbacks(poll);
        if (scrollView != null) {
            scrollView.removeAllViews();
            TextView err = new TextView(activity);
            err.setTextColor(Color.parseColor("#FF5252"));
            err.setTextSize(14);
            err.setPadding(dp(16), dp(16), dp(16), dp(16));
            err.setText("Menu unavailable. Please reinstall the matching loader release.");
            scrollView.addView(err);
        }
    }

    private void change(CrmFeatureSpec s, int value, boolean enabled) {
        if (closed || menuFailed || !bridge.isKeyAuthenticated() || bridge.nativeIsMaintenance()) return;
        bridge.Changes(owner, s.id, s.label, value, enabled, "");
        syncing = true;
        try {
            for (Runnable refresh : refreshers) refresh.run();
        } finally {
            syncing = false;
        }
    }

    private void postMessage(String value) {
        main.post(() -> {
            if (!closed) {
                message = value;
                if (statusText != null) statusText.setText(value);
            }
        });
    }

    private void updateMenuExpiryText() {
        if (menuExpiryText == null) return;
        if (!bridge.isKeyAuthenticated()) {
            menuExpiryText.setText("Login required");
            menuExpiryText.setVisibility(View.GONE);
            return;
        }

        String exp = bridge.getExpiryDate();
        if (exp == null || exp.trim().isEmpty() || exp.equalsIgnoreCase("Lifetime") || exp.equalsIgnoreCase("Active")) {
            menuExpiryText.setText("\u23F3 EXP: LIFETIME ACTIVE");
            menuExpiryText.setTextColor(Color.parseColor("#00E676"));
            menuExpiryText.setShadowLayer(4.0f, 0, 0, Color.parseColor("#00E676"));
            menuExpiryText.setVisibility(View.VISIBLE);
            return;
        }

        try {
            SimpleDateFormat sdf = new SimpleDateFormat("yyyy-MM-dd HH:mm:ss", Locale.getDefault());
            Date targetDate = sdf.parse(exp.trim());
            if (targetDate != null) {
                long diff = targetDate.getTime() - System.currentTimeMillis();
                if (diff > 0) {
                    long sec = (diff / 1000) % 60;
                    long min = (diff / (1000 * 60)) % 60;
                    long hrs = (diff / (1000 * 60 * 60)) % 24;
                    long days = diff / (1000 * 60 * 60 * 24);

                    String countdown;
                    if (days > 0) {
                        countdown = String.format(Locale.getDefault(), "\u23F3 EXP: %dd %02dh %02dm %02ds", days, hrs, min, sec);
                    } else {
                        countdown = String.format(Locale.getDefault(), "\u23F3 EXP: %02dh %02dm %02ds", hrs, min, sec);
                    }
                    menuExpiryText.setText(countdown);

                    if (diff < 3600000) {
                        menuExpiryText.setTextColor(Color.parseColor("#FF5252"));
                        menuExpiryText.setShadowLayer(4.0f, 0, 0, Color.parseColor("#FF5252"));
                    } else if (diff < 86400000) {
                        menuExpiryText.setTextColor(Color.parseColor("#FFD600"));
                        menuExpiryText.setShadowLayer(4.0f, 0, 0, Color.parseColor("#FFD600"));
                    } else {
                        menuExpiryText.setTextColor(Color.parseColor("#00E676"));
                        menuExpiryText.setShadowLayer(4.0f, 0, 0, Color.parseColor("#00E676"));
                    }
                } else {
                    menuExpiryText.setText("\u274C KEY EXPIRED");
                    menuExpiryText.setTextColor(Color.parseColor("#FF1744"));
                    menuExpiryText.setShadowLayer(4.0f, 0, 0, Color.parseColor("#FF1744"));
                }
            } else {
                menuExpiryText.setText("\u23F3 EXP: " + exp.trim());
                menuExpiryText.setTextColor(Color.parseColor("#00E676"));
            }
        } catch (Exception e) {
            menuExpiryText.setText("\u23F3 EXP: " + exp.trim());
            menuExpiryText.setTextColor(Color.parseColor("#00E676"));
        }
        menuExpiryText.setVisibility(View.VISIBLE);
    }

    private void openTelegram(String name) {
        try {
            activity.startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse("https://t.me/" + name)));
        } catch (Exception e) {
            postMessage("Cannot open Telegram link");
        }
    }

    private void setExpanded(boolean value) {
        expanded = value;
        if (panel != null) panel.setVisibility(value ? View.VISIBLE : View.GONE);
        if (bubble != null) {
            bubble.setVisibility(value ? View.GONE : View.VISIBLE);
            bubble.setAlpha(logoAlpha());
        }
    }

    private float logoAlpha() {
        return Math.max(0.10f, Math.min(1.0f, logoOpacity / 100.0f));
    }

    private void enableDrag(View handle, View target) {
        handle.setOnTouchListener(new View.OnTouchListener() {
            float x, y, startX, startY;
            boolean moved;

            @Override
            public boolean onTouch(View view, MotionEvent event) {
                if (event.getActionMasked() == MotionEvent.ACTION_DOWN) {
                    x = event.getRawX();
                    y = event.getRawY();
                    startX = target.getX();
                    startY = target.getY();
                    moved = false;
                    return true;
                }
                if (event.getActionMasked() == MotionEvent.ACTION_MOVE) {
                    float dx = event.getRawX() - x;
                    float dy = event.getRawY() - y;
                    moved |= Math.abs(dx) + Math.abs(dy) > dp(8);
                    if (moved && root != null) {
                        target.setX(Math.max(0, Math.min(root.getWidth() - target.getWidth(), startX + dx)));
                        target.setY(Math.max(0, Math.min(root.getHeight() - target.getHeight(), startY + dy)));
                    }
                    return true;
                }
                if (event.getActionMasked() == MotionEvent.ACTION_UP) {
                    if (!moved) view.performClick();
                    return true;
                }
                return event.getActionMasked() == MotionEvent.ACTION_CANCEL;
            }
        });
    }

    private void applyButtonTouchEffect(final View view) {
        if (view == null) return;
        view.setOnTouchListener((v, event) -> {
            if (event.getAction() == MotionEvent.ACTION_DOWN) {
                v.animate().scaleX(0.92f).scaleY(0.92f).setDuration(80).start();
            } else if (event.getAction() == MotionEvent.ACTION_UP || event.getAction() == MotionEvent.ACTION_CANCEL) {
                v.animate().scaleX(1.0f).scaleY(1.0f).setDuration(160).setInterpolator(new OvershootInterpolator(2.2f)).start();
            }
            return false;
        });
    }

    private void playShakeAnimation(View view) {
        if (view == null) return;
        TranslateAnimation shake = new TranslateAnimation(0, dp(8), 0, 0);
        shake.setDuration(45);
        shake.setRepeatCount(5);
        shake.setRepeatMode(Animation.REVERSE);
        view.startAnimation(shake);
    }

    private void startTitleGlowAnimation(final TextView title) {
        if (title == null) return;
        titleGlowAnim = ValueAnimator.ofArgb(
                Color.parseColor("#00E5FF"), // Neon Cyan
                Color.parseColor("#A855F7"), // Purple Glow
                Color.parseColor("#EC4899"), // Hot Pink Glow
                Color.parseColor("#FACC15"), // Gold Glow
                Color.parseColor("#10B981"), // Emerald Glow
                Color.parseColor("#00E5FF")  // Loop
        );
        titleGlowAnim.setDuration(4500);
        titleGlowAnim.setRepeatCount(ValueAnimator.INFINITE);
        titleGlowAnim.addUpdateListener(animator -> {
            int col = (int) animator.getAnimatedValue();
            title.setTextColor(col);
            title.setShadowLayer(10.0f, 0, 0, col);
        });
        titleGlowAnim.start();
    }

    private void startPulseAnimation(final TextView serverStatus) {
        if (serverStatus == null) return;
        pulseAnim = ValueAnimator.ofFloat(0.5f, 1.0f);
        pulseAnim.setDuration(1000);
        pulseAnim.setRepeatCount(ValueAnimator.INFINITE);
        pulseAnim.setRepeatMode(ValueAnimator.REVERSE);
        pulseAnim.addUpdateListener(animation -> {
            float alpha = (float) animation.getAnimatedValue();
            serverStatus.setAlpha(alpha);
        });
        pulseAnim.start();
    }

    private void stopAnimators() {
        if (cardBorderAnim != null) {
            cardBorderAnim.cancel();
            cardBorderAnim = null;
        }
        if (titleGlowAnim != null) {
            titleGlowAnim.cancel();
            titleGlowAnim = null;
        }
        if (pulseAnim != null) {
            pulseAnim.cancel();
            pulseAnim = null;
        }
    }

    private int dp(int value) {
        return Math.round(value * (activity != null ? activity : owner).getResources().getDisplayMetrics().density);
    }

    private GradientDrawable cardBackground(int fill, int border) {
        GradientDrawable drawable = new GradientDrawable();
        drawable.setColor(fill);
        drawable.setCornerRadius(dp(10));
        drawable.setStroke(dp(1), border);
        return drawable;
    }

    private LinearLayout column() {
        LinearLayout v = new LinearLayout(activity);
        v.setOrientation(LinearLayout.VERTICAL);
        return v;
    }

    private static void requireMain() {
        if (Looper.myLooper() != Looper.getMainLooper()) {
            throw new IllegalStateException("Menu lifecycle must run on main thread");
        }
    }
}
