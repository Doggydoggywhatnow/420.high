package io.github.doggydoggywhatnow.high420;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.DialogInterface;
import android.content.res.ColorStateList;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.os.Bundle;
import android.os.Handler;
import android.text.InputType;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.ScrollView;
import android.widget.TextView;

import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

import java.nio.charset.Charset;
import java.util.ArrayList;
import java.util.List;

public class MainActivity extends Activity {
    static { System.loadLibrary("high420"); }

    private static final Charset UTF8 = Charset.forName("UTF-8");
    private static final String[] THEMES = {"Black", "White", "Dark green"};
    /* bg, surface, surface2, fg, muted, accent, accentFg, danger, tobacco (same as desktop) */
    private static final String[][] PALETTES = {
        {"#0a0a0b", "#151517", "#1f1f22", "#f3f3f5", "#9c9ca6", "#3ddc84", "#04210f", "#ff5f5f", "#e3b261"},
        {"#f3f4f6", "#ffffff", "#eef0f3", "#15171c", "#6b7280", "#16a34a", "#ffffff", "#dc2626", "#b7791f"},
        {"#0b1a11", "#11261a", "#183322", "#e6f4ea", "#8db89a", "#86e3ad", "#072011", "#ff6b6b", "#e8bd6c"},
    };
    private static final int BG = 0, SURFACE = 1, SURFACE2 = 2, FG = 3, MUTED = 4,
            ACCENT = 5, ACCENT_FG = 6, DANGER = 7, TOBACCO = 8;

    private int theme;
    private boolean confirmDelete, newestFirst;
    private LinearLayout cards;
    private ScrollView scroll;
    private final Handler handler = new Handler();
    private final List<Runnable> clocks = new ArrayList<Runnable>();
    private final Runnable tick = new Runnable() {
        public void run() {
            for (Runnable r : clocks) r.run();
            handler.postDelayed(this, 250);
        }
    };

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        Core.init(bytes(getFilesDir().getAbsolutePath()));
        render();
    }

    @Override protected void onResume() { super.onResume(); handler.post(tick); }
    @Override protected void onPause() { super.onPause(); handler.removeCallbacks(tick); }

    private static byte[] bytes(String s) { return s.getBytes(UTF8); }
    private int color(int i) { return Color.parseColor(PALETTES[theme][i]); }
    private int dp(int v) { return Math.round(v * getResources().getDisplayMetrics().density); }

    private static String time(long ms) {
        long s = ms / 1000;
        return s >= 3600 ? String.format("%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60)
                         : String.format("%d:%02d", s / 60, s % 60);
    }

    private GradientDrawable round(int fill, int radius) {
        GradientDrawable d = new GradientDrawable();
        d.setColor(fill);
        d.setCornerRadius(dp(radius));
        return d;
    }

    private TextView text(String s, int sp, int color, boolean bold) {
        TextView t = new TextView(this);
        t.setText(s);
        t.setTextSize(sp);
        t.setTextColor(color(color));
        if (bold) t.setTypeface(Typeface.DEFAULT_BOLD);
        return t;
    }

    private TextView button(String label, boolean accent, View.OnClickListener l) {
        TextView b = text(label, 15, accent ? ACCENT_FG : FG, true);
        b.setGravity(Gravity.CENTER);
        b.setMinWidth(dp(44));
        b.setMinHeight(dp(44));
        b.setPadding(dp(12), 0, dp(12), 0);
        b.setBackground(round(color(accent ? ACCENT : SURFACE2), 12));
        b.setOnClickListener(l);
        return b;
    }

    private LinearLayout column() {
        LinearLayout l = new LinearLayout(this);
        l.setOrientation(LinearLayout.VERTICAL);
        return l;
    }

    private LinearLayout row(View... views) {
        LinearLayout l = new LinearLayout(this);
        l.setGravity(Gravity.CENTER_VERTICAL);
        for (View v : views) {
            LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(-2, -2);
            p.setMargins(0, 0, dp(6), 0);
            l.addView(v, p);
        }
        return l;
    }

    /** Puts a view in a column with space above it. */
    private void add(LinearLayout parent, View v, int top) {
        LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(-1, -2);
        p.setMargins(0, dp(top), 0, 0);
        parent.addView(v, p);
    }

    private static void grow(View v) {
        v.setLayoutParams(new LinearLayout.LayoutParams(0, -2, 1));
    }

    private EditText input(String hint) {
        EditText e = new EditText(this);
        e.setHint(hint);
        e.setSingleLine(true);
        e.setTextColor(color(FG));
        e.setHintTextColor(color(MUTED));
        e.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_CAP_WORDS);
        e.setBackground(round(color(SURFACE2), 12));
        e.setPadding(dp(12), dp(10), dp(12), dp(10));
        return e;
    }

    private void render() {
        final int y = scroll == null ? 0 : scroll.getScrollY();
        clocks.clear();
        JSONObject state;
        try {
            state = new JSONObject(new String(Core.snapshot(), UTF8));
            theme = state.getInt("theme");
            confirmDelete = state.getBoolean("confirmDelete");
            newestFirst = state.getBoolean("newestFirst");

            LinearLayout root = column();
            root.setBackgroundColor(color(BG));
            root.setFitsSystemWindows(true);

            TextView title = text("420.high", 20, FG, true);
            LinearLayout bar = row(button("+ New", true, new View.OnClickListener() {
                public void onClick(View v) { newChallenge(); }
            }), title, button("Settings", false, new View.OnClickListener() {
                public void onClick(View v) { showSettings(); }
            }));
            title.setGravity(Gravity.CENTER);
            grow(title);
            bar.setPadding(dp(12), dp(10), dp(6), dp(10));
            bar.setBackgroundColor(color(SURFACE));
            add(root, bar, 0);

            scroll = new ScrollView(this);
            cards = column();
            cards.setPadding(dp(12), 0, dp(12), dp(24));
            scroll.addView(cards);
            add(root, scroll, 0);

            JSONArray all = state.getJSONArray("challenges");
            for (int i = 0; i < all.length(); i++)
                add(cards, card(all.getJSONObject(newestFirst ? all.length() - 1 - i : i)), 14);
            if (all.length() == 0) {
                TextView empty = text("No challenges yet.\nTap + New to start one.", 16, MUTED, false);
                empty.setGravity(Gravity.CENTER);
                add(cards, empty, 160);
            }
            setContentView(root);
            scroll.post(new Runnable() { public void run() { scroll.scrollTo(0, y); } });
        } catch (JSONException e) {
            throw new IllegalStateException(e);
        }
    }

    private View card(JSONObject c) throws JSONException {
        final byte[] id = bytes(c.getString("id"));
        final int goal = c.getInt("goal");
        boolean tobacco = c.getString("tag").startsWith("TOBACCO") || c.getString("tag").equals("CIGARETTES");
        int tint = tobacco ? TOBACCO : ACCENT;

        LinearLayout card = column();
        card.setBackground(round(color(SURFACE), 18));
        card.setPadding(dp(16), dp(16), dp(16), dp(16));

        TextView title = text(c.getString("title"), 19, FG, true);
        LinearLayout head = row(title, button("Delete", false, new View.OnClickListener() {
            public void onClick(View v) {
                if (!confirmDelete) { Core.delete(id); render(); return; }
                confirm("Delete this challenge and all its counts?", new Runnable() {
                    public void run() { Core.delete(id); render(); }
                });
            }
        }));
        grow(title);
        add(card, head, 0);
        add(card, text(c.getString("tag") + "  \u00B7  GOAL " + goal + " " + c.getString("unit").toUpperCase()
                + " EACH", 11, tint, true), 6);
        add(card, text(c.getString("status"), 13, MUTED, false), 8);

        /* Stopwatch */
        final long completed = c.getLong("completed"), elapsed = c.getLong("elapsed");
        final boolean running = c.getBoolean("running");
        final long read = android.os.SystemClock.elapsedRealtime();
        final TextView clock = text(time(completed >= 0 ? completed : elapsed), 26,
                completed >= 0 ? ACCENT : FG, true);
        if (running) clocks.add(new Runnable() {
            public void run() {
                clock.setText(time(elapsed + android.os.SystemClock.elapsedRealtime() - read));
            }
        });
        LinearLayout watch = column();
        add(watch, text(completed >= 0 ? "COMPLETED IN" : "STOPWATCH", 11, MUTED, true), 0);
        add(watch, clock, 0);
        TextView toggle = button(running ? "Pause" : elapsed > 0 ? "Resume" : "Start", !running,
                new View.OnClickListener() {
                    public void onClick(View v) { Core.stopwatch(id, false); render(); }
                });
        if (completed >= 0) toggle.setVisibility(View.GONE);
        LinearLayout sw = row(watch, toggle, button("Reset", false, new View.OnClickListener() {
            public void onClick(View v) {
                confirm("Reset the stopwatch and finish times?", new Runnable() {
                    public void run() { Core.stopwatch(id, true); render(); }
                });
            }
        }));
        grow(watch);
        add(card, sw, 10);

        JSONArray people = c.getJSONArray("people");
        for (int i = 0; i < people.length(); i++) {
            JSONObject p = people.getJSONObject(i);
            final int index = i;
            final String name = p.getString("name");
            int count = p.getInt("count");
            long finish = p.getLong("finish");

            LinearLayout info = column();
            TextView who = text(name, 16, FG, true);
            who.setOnLongClickListener(new View.OnLongClickListener() {
                public boolean onLongClick(View v) {
                    confirm("Remove " + name + " from this challenge?", new Runnable() {
                        public void run() { Core.removePerson(id, index); render(); }
                    });
                    return true;
                }
            });
            add(info, who, 0);
            if (count >= goal)
                add(info, text(finish >= 0 ? "DONE IN " + time(finish) : "GOAL REACHED", 11, ACCENT, true), 0);
            ProgressBar progress = new ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal);
            progress.setMax(goal);
            progress.setProgress(Math.min(count, goal));
            progress.setProgressTintList(ColorStateList.valueOf(color(tint)));
            add(info, progress, 2);

            LinearLayout line = row(info, text(count + " / " + goal, 15, FG, true),
                    button("\u2212", false, new View.OnClickListener() {
                        public void onClick(View v) { Core.count(id, index, -1); render(); }
                    }),
                    button("+", true, new View.OnClickListener() {
                        public void onClick(View v) { Core.count(id, index, 1); render(); }
                    }));
            grow(info);
            add(card, line, 10);
        }

        final EditText who = input("Add someone\u2026");
        LinearLayout adder = row(who, button("Add", false, new View.OnClickListener() {
            public void onClick(View v) { Core.addPeople(id, bytes(who.getText().toString())); render(); }
        }));
        grow(who);
        add(card, adder, 12);
        if (people.length() > 0)
            add(card, text("Hold a name to remove that person.", 11, MUTED, false), 6);
        return card;
    }

    private void confirm(String message, final Runnable yes) {
        new AlertDialog.Builder(this).setMessage(message)
                .setNegativeButton("Cancel", null)
                .setPositiveButton("OK", new DialogInterface.OnClickListener() {
                    public void onClick(DialogInterface d, int w) { yes.run(); }
                }).show();
    }

    /** A row of buttons where one is selected; value[0] holds the choice. */
    private LinearLayout choice(final String[] labels, final int[] value) {
        final LinearLayout l = new LinearLayout(this);
        final TextView[] items = new TextView[labels.length];
        for (int i = 0; i < labels.length; i++) {
            final int n = i;
            items[i] = button(labels[i], i == value[0], new View.OnClickListener() {
                public void onClick(View v) {
                    value[0] = n;
                    for (int k = 0; k < items.length; k++) {
                        items[k].setTextColor(color(k == n ? ACCENT_FG : FG));
                        items[k].setBackground(round(color(k == n ? ACCENT : SURFACE2), 12));
                    }
                }
            });
            LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(0, -2, 1);
            p.setMargins(dp(2), 0, dp(2), 0);
            l.addView(items[i], p);
        }
        return l;
    }

    private AlertDialog.Builder panel(String title, LinearLayout body) {
        body.setPadding(dp(16), dp(16), dp(16), dp(8));
        body.setBackgroundColor(color(BG));
        add(body, text(title, 22, FG, true), 0);
        ScrollView s = new ScrollView(this);
        s.addView(body, new ViewGroup.LayoutParams(-1, -2));
        return new AlertDialog.Builder(this).setView(s);
    }

    private void newChallenge() {
        final int[] kind = {0}, bowl = {0}, substance = {0};
        LinearLayout body = column();
        AlertDialog.Builder b = panel("New challenge", body);
        add(body, choice(new String[]{"Bowls", "Joints", "Cigarettes"}, kind), 12);
        add(body, text("Bowls only:", 12, MUTED, false), 10);
        add(body, choice(new String[]{"Pipe", "Bong"}, bowl), 4);
        add(body, choice(new String[]{"Weed", "Tobacco"}, substance), 8);
        final EditText goal = input("How many each?");
        goal.setInputType(InputType.TYPE_CLASS_NUMBER);
        goal.setText("5");
        final EditText name = input("Challenge name (optional)");
        final EditText people = input("Who's competing? e.g. Alex, Sam");
        add(body, text("HOW MANY EACH?", 11, MUTED, true), 12);
        add(body, goal, 4);
        add(body, name, 8);
        add(body, people, 8);
        b.setNegativeButton("Cancel", null)
         .setPositiveButton("Create", new DialogInterface.OnClickListener() {
             public void onClick(DialogInterface d, int w) {
                 int n = 5;
                 try {
                     n = Integer.parseInt(goal.getText().toString().trim());
                 } catch (NumberFormatException ignored) {
                     /* keep the default */
                 }
                 Core.create(kind[0], bowl[0], substance[0], n,
                         bytes(name.getText().toString()), bytes(people.getText().toString()));
                 render();
             }
         }).show();
    }

    private void showSettings() {
        final int[] t = {theme}, ask = {confirmDelete ? 0 : 1}, order = {newestFirst ? 0 : 1};
        LinearLayout body = column();
        AlertDialog.Builder b = panel("Settings", body);
        add(body, text("THEME", 11, MUTED, true), 12);
        add(body, choice(THEMES, t), 4);
        add(body, text("ASK BEFORE DELETING", 11, MUTED, true), 12);
        add(body, choice(new String[]{"Yes", "No"}, ask), 4);
        add(body, text("NEWEST CHALLENGES FIRST", 11, MUTED, true), 12);
        add(body, choice(new String[]{"Yes", "No"}, order), 4);
        b.setNegativeButton("Cancel", null)
         .setPositiveButton("Save", new DialogInterface.OnClickListener() {
             public void onClick(DialogInterface d, int w) {
                 Core.settings(t[0], ask[0] == 0, order[0] == 0);
                 render();
             }
         })
         .setNeutralButton("Delete all", new DialogInterface.OnClickListener() {
             public void onClick(DialogInterface d, int w) {
                 confirm("Delete all challenges? This can't be undone.", new Runnable() {
                     public void run() { Core.deleteAll(); render(); }
                 });
             }
         }).show();
    }
}
