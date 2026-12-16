/* 420.high - "New challenge" and "Settings" windows */
#include "app.h"
#include "theme.h"

/* ------------------------------------------------------------------ */
/* Shared helpers                                                      */
/* ------------------------------------------------------------------ */

GtkWidget *
ui_label(const char *text, const char *css_class, float xalign)
{
    GtkWidget *l = gtk_label_new(text);
    gtk_label_set_xalign(GTK_LABEL(l), xalign);
    if (css_class)
        gtk_widget_add_css_class(l, css_class);
    return l;
}

GtkWidget *
ui_segmented(const char *const *labels, int n, int active,
             GtkWidget **out_buttons, GCallback on_toggled, gpointer data)
{
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_box_set_homogeneous(GTK_BOX(box), TRUE);
    gtk_widget_add_css_class(box, "segmented");

    for (int i = 0; i < n; i++) {
        GtkWidget *b = gtk_toggle_button_new_with_label(labels[i]);
        if (i > 0)
            gtk_toggle_button_set_group(GTK_TOGGLE_BUTTON(b), GTK_TOGGLE_BUTTON(out_buttons[0]));
        if (i == active)
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(b), TRUE);
        out_buttons[i] = b;
        gtk_box_append(GTK_BOX(box), b);
    }
    /* Connect after setting the initial state so callbacks don't fire early. */
    if (on_toggled)
        for (int i = 0; i < n; i++)
            g_signal_connect(out_buttons[i], "toggled", on_toggled, data);
    return box;
}

int
ui_segmented_active(GtkWidget **buttons, int n)
{
    for (int i = 0; i < n; i++)
        if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(buttons[i])))
            return i;
    return 0;
}

void
ui_add_escape_closes(GtkWidget *window)
{
    GtkEventController *sc = gtk_shortcut_controller_new();
    gtk_shortcut_controller_add_shortcut(
        GTK_SHORTCUT_CONTROLLER(sc),
        gtk_shortcut_new(gtk_keyval_trigger_new(GDK_KEY_Escape, 0),
                         gtk_named_action_new("window.close")));
    gtk_widget_add_controller(window, sc);
}

static GtkWidget *
section(const char *text)
{
    GtkWidget *l = ui_label(text, "section-label", 0.0f);
    gtk_widget_set_margin_top(l, 6);
    return l;
}

static GtkWidget *
dialog_window(App *app, const char *title, GtkWidget **out_content)
{
    GtkWidget *win = gtk_window_new();
    gtk_window_set_title(GTK_WINDOW(win), title);
    gtk_window_set_transient_for(GTK_WINDOW(win), GTK_WINDOW(app->window));
    gtk_window_set_modal(GTK_WINDOW(win), TRUE);
    gtk_window_set_destroy_with_parent(GTK_WINDOW(win), TRUE);
    gtk_window_set_resizable(GTK_WINDOW(win), FALSE);
    gtk_window_set_default_size(GTK_WINDOW(win), 460, -1);
    gtk_window_set_icon_name(GTK_WINDOW(win), APP_ID);

    GtkWidget *hb = gtk_header_bar_new();
    gtk_header_bar_set_title_widget(GTK_HEADER_BAR(hb), ui_label("", NULL, 0.5f));
    gtk_window_set_titlebar(GTK_WINDOW(win), hb);

    GtkWidget *content = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_margin_top(content, 8);
    gtk_widget_set_margin_bottom(content, 22);
    gtk_widget_set_margin_start(content, 24);
    gtk_widget_set_margin_end(content, 24);
    gtk_box_append(GTK_BOX(content), ui_label(title, "dialog-title", 0.0f));
    gtk_window_set_child(GTK_WINDOW(win), content);

    ui_add_escape_closes(win);
    *out_content = content;
    return win;
}

/* ------------------------------------------------------------------ */
/* New challenge                                                       */
/* ------------------------------------------------------------------ */

typedef struct {
    App       *app;
    GtkWidget *win;
    GtkWidget *kind[KIND_COUNT];
    GtkWidget *bowl[BOWL_COUNT];
    GtkWidget *substance[SUBSTANCE_COUNT];
    GtkWidget *bowl_revealer;
    GtkWidget *spin;
    GtkWidget *unit_label;
    GtkWidget *name_entry;
    GtkWidget *people_entry;
    GtkWidget *preview;
} NewDialog;

static Challenge *
new_dialog_make(NewDialog *d)
{
    Challenge *c = challenge_new(ui_segmented_active(d->kind, KIND_COUNT),
                                 ui_segmented_active(d->bowl, BOWL_COUNT),
                                 ui_segmented_active(d->substance, SUBSTANCE_COUNT),
                                 gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(d->spin)));
    challenge_add_people_from_text(c, gtk_editable_get_text(GTK_EDITABLE(d->people_entry)));
    return c;
}

static void
new_dialog_refresh(NewDialog *d)
{
    g_autoptr(GString) preview = g_string_new(NULL);
    Challenge *c = new_dialog_make(d);
    g_autofree char *title = challenge_default_title(c);
    g_autofree char *unit = challenge_unit(c, c->goal);
    g_autofree char *each = g_strdup_printf("%s per person", unit);

    gtk_revealer_set_reveal_child(GTK_REVEALER(d->bowl_revealer), c->kind == KIND_BOWLS);
    gtk_label_set_text(GTK_LABEL(d->unit_label), each);
    gtk_entry_set_placeholder_text(GTK_ENTRY(d->name_entry), title);

    g_string_append_printf(preview, "%s · %s\n", challenge_tag(c), title);
    if (c->people->len == 0) {
        g_string_append(preview, "Just you for now — you can add people later.");
    } else {
        g_string_append_printf(preview, "%u %s: ", c->people->len,
                               c->people->len == 1 ? "person" : "people");
        for (guint i = 0; i < c->people->len; i++) {
            Participant *p = g_ptr_array_index(c->people, i);
            g_string_append_printf(preview, "%s%s", i ? ", " : "", p->name);
        }
    }
    gtk_label_set_text(GTK_LABEL(d->preview), preview->str);
    challenge_free(c);
}

static void
on_new_changed(GtkWidget *w, gpointer data)
{
    (void)w;
    new_dialog_refresh(data);
}

static void
on_new_cancel(GtkButton *btn, gpointer data)
{
    NewDialog *d = data;
    (void)btn;
    gtk_window_destroy(GTK_WINDOW(d->win));
}

static void
on_new_create(GtkWidget *w, gpointer data)
{
    NewDialog *d = data;
    App *app = d->app;
    (void)w;

    Challenge *c = new_dialog_make(d);
    if (c->people->len == 0)
        challenge_add_person(c, "You");

    g_autofree char *name = g_strstrip(g_strdup(gtk_editable_get_text(GTK_EDITABLE(d->name_entry))));
    c->title = *name ? g_strdup(name) : challenge_default_title(c);

    gtk_window_destroy(GTK_WINDOW(d->win));  /* frees d */
    app_add_challenge(app, c);
}

static void
on_new_destroy(GtkWidget *w, gpointer data)
{
    App *app = data;
    (void)w;
    app->new_window = NULL;
}

void
app_show_new_challenge(App *app)
{
    if (app->new_window) {
        gtk_window_present(GTK_WINDOW(app->new_window));
        return;
    }

    NewDialog *d = g_new0(NewDialog, 1);
    d->app = app;
    GtkWidget *content;
    d->win = dialog_window(app, "New challenge", &content);
    app->new_window = d->win;
    g_object_set_data_full(G_OBJECT(d->win), "dialog", d, g_free);
    g_signal_connect(d->win, "destroy", G_CALLBACK(on_new_destroy), app);

    /* What is counted */
    static const char *const kinds[] = { "Bowls", "Joints", "Cigarettes" };
    gtk_box_append(GTK_BOX(content), section("WHAT ARE YOU COUNTING?"));
    gtk_box_append(GTK_BOX(content),
                   ui_segmented(kinds, KIND_COUNT, KIND_BOWLS, d->kind,
                                G_CALLBACK(on_new_changed), d));

    /* Bowl details */
    static const char *const bowls[] = { "Pipe", "Bong" };
    static const char *const subs[]  = { "Weed", "Tobacco" };
    GtkWidget *bowl_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_box_append(GTK_BOX(bowl_box), section("PIPE OR BONG?"));
    gtk_box_append(GTK_BOX(bowl_box),
                   ui_segmented(bowls, BOWL_COUNT, BOWL_PIPE, d->bowl,
                                G_CALLBACK(on_new_changed), d));
    gtk_box_append(GTK_BOX(bowl_box), section("WHAT'S IN THE BOWL?"));
    gtk_box_append(GTK_BOX(bowl_box),
                   ui_segmented(subs, SUBSTANCE_COUNT, SUBSTANCE_WEED, d->substance,
                                G_CALLBACK(on_new_changed), d));
    d->bowl_revealer = gtk_revealer_new();
    gtk_revealer_set_transition_type(GTK_REVEALER(d->bowl_revealer),
                                     GTK_REVEALER_TRANSITION_TYPE_SLIDE_DOWN);
    gtk_revealer_set_reveal_child(GTK_REVEALER(d->bowl_revealer), TRUE);
    gtk_revealer_set_child(GTK_REVEALER(d->bowl_revealer), bowl_box);
    gtk_box_append(GTK_BOX(content), d->bowl_revealer);

    /* How many */
    gtk_box_append(GTK_BOX(content), section("HOW MANY?"));
    GtkWidget *count_line = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    d->spin = gtk_spin_button_new_with_range(1, 999, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(d->spin), 5);
    gtk_spin_button_set_numeric(GTK_SPIN_BUTTON(d->spin), TRUE);
    g_signal_connect(d->spin, "value-changed", G_CALLBACK(on_new_changed), d);
    gtk_box_append(GTK_BOX(count_line), d->spin);
    d->unit_label = ui_label("", "muted", 0.0f);
    gtk_box_append(GTK_BOX(count_line), d->unit_label);
    gtk_box_append(GTK_BOX(content), count_line);

    /* Name */
    gtk_box_append(GTK_BOX(content), section("CHALLENGE NAME (OPTIONAL)"));
    d->name_entry = gtk_entry_new();
    gtk_entry_set_max_length(GTK_ENTRY(d->name_entry), 60);
    g_signal_connect(d->name_entry, "activate", G_CALLBACK(on_new_create), d);
    gtk_box_append(GTK_BOX(content), d->name_entry);

    /* People */
    gtk_box_append(GTK_BOX(content), section("WHO'S COMPETING? (OPTIONAL)"));
    d->people_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(d->people_entry), "e.g. Alex, Sam, Jordan");
    gtk_entry_set_max_length(GTK_ENTRY(d->people_entry), 400);
    g_signal_connect(d->people_entry, "changed", G_CALLBACK(on_new_changed), d);
    g_signal_connect(d->people_entry, "activate", G_CALLBACK(on_new_create), d);
    gtk_box_append(GTK_BOX(content), d->people_entry);
    GtkWidget *hint = ui_label("Separate names with commas.", "muted", 0.0f);
    gtk_widget_add_css_class(hint, "small");
    gtk_box_append(GTK_BOX(content), hint);

    /* Preview */
    GtkWidget *pbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_add_css_class(pbox, "preview");
    gtk_widget_set_margin_top(pbox, 8);
    d->preview = ui_label("", "preview-text", 0.0f);
    gtk_label_set_wrap(GTK_LABEL(d->preview), TRUE);
    gtk_label_set_wrap_mode(GTK_LABEL(d->preview), PANGO_WRAP_WORD_CHAR);
    gtk_label_set_max_width_chars(GTK_LABEL(d->preview), 40);
    gtk_box_append(GTK_BOX(pbox), d->preview);
    gtk_box_append(GTK_BOX(content), pbox);

    /* Buttons */
    GtkWidget *buttons = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_widget_set_halign(buttons, GTK_ALIGN_END);
    gtk_widget_set_margin_top(buttons, 8);
    GtkWidget *cancel = gtk_button_new_with_label("Cancel");
    g_signal_connect(cancel, "clicked", G_CALLBACK(on_new_cancel), d);
    gtk_box_append(GTK_BOX(buttons), cancel);
    GtkWidget *create = gtk_button_new_with_label("Create challenge");
    gtk_widget_add_css_class(create, "accent");
    g_signal_connect(create, "clicked", G_CALLBACK(on_new_create), d);
    gtk_box_append(GTK_BOX(buttons), create);
    gtk_box_append(GTK_BOX(content), buttons);

    gtk_window_set_default_widget(GTK_WINDOW(d->win), create);
    new_dialog_refresh(d);
    gtk_window_present(GTK_WINDOW(d->win));
    gtk_widget_grab_focus(d->kind[KIND_BOWLS]);
}

/* ------------------------------------------------------------------ */
/* Settings                                                            */
/* ------------------------------------------------------------------ */

typedef struct {
    App       *app;
    GtkWidget *theme[THEME_COUNT];
    GtkWidget *delete_all;
    gboolean   armed;
} SettingsDialog;

static void
on_theme_toggled(GtkToggleButton *btn, gpointer data)
{
    SettingsDialog *d = data;
    if (!gtk_toggle_button_get_active(btn))
        return;
    d->app->settings.theme = ui_segmented_active(d->theme, THEME_COUNT);
    theme_apply(d->app->settings.theme);
    storage_save_settings(&d->app->settings);
}

static void
on_confirm_switch(GObject *sw, GParamSpec *pspec, gpointer data)
{
    App *app = data;
    (void)pspec;
    app->settings.confirm_delete = gtk_switch_get_active(GTK_SWITCH(sw));
    storage_save_settings(&app->settings);
}

static void
on_order_switch(GObject *sw, GParamSpec *pspec, gpointer data)
{
    App *app = data;
    (void)pspec;
    app->settings.newest_first = gtk_switch_get_active(GTK_SWITCH(sw));
    storage_save_settings(&app->settings);
    app_rebuild(app);
}

static void
on_delete_all(GtkButton *btn, gpointer data)
{
    SettingsDialog *d = data;
    if (!d->armed) {
        d->armed = TRUE;
        gtk_button_set_label(btn, "Click again to confirm");
        gtk_widget_add_css_class(GTK_WIDGET(btn), "danger-fill");
        return;
    }
    app_delete_all(d->app);
    d->armed = FALSE;
    gtk_button_set_label(btn, "Deleted");
    gtk_widget_remove_css_class(GTK_WIDGET(btn), "danger-fill");
    gtk_widget_set_sensitive(GTK_WIDGET(btn), FALSE);
}

static GtkWidget *
settings_row(const char *title, const char *subtitle, GtkWidget *control)
{
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 16);
    gtk_widget_add_css_class(row, "settings-row");
    GtkWidget *text = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    gtk_widget_set_hexpand(text, TRUE);
    gtk_box_append(GTK_BOX(text), ui_label(title, "settings-row-title", 0.0f));
    if (subtitle) {
        GtkWidget *sub = ui_label(subtitle, "muted", 0.0f);
        gtk_widget_add_css_class(sub, "small");
        gtk_label_set_wrap(GTK_LABEL(sub), TRUE);
        gtk_label_set_wrap_mode(GTK_LABEL(sub), PANGO_WRAP_WORD_CHAR);
        gtk_label_set_max_width_chars(GTK_LABEL(sub), 34);
        gtk_label_set_selectable(GTK_LABEL(sub), g_str_has_prefix(subtitle, "/") ||
                                                 g_str_has_prefix(subtitle, "C:"));
        gtk_box_append(GTK_BOX(text), sub);
    }
    gtk_box_append(GTK_BOX(row), text);
    if (control) {
        gtk_widget_set_valign(control, GTK_ALIGN_CENTER);
        gtk_box_append(GTK_BOX(row), control);
    }
    return row;
}

static GtkWidget *
divider(void)
{
    GtkWidget *d = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_add_css_class(d, "divider");
    return d;
}

static void
on_settings_destroy(GtkWidget *w, gpointer data)
{
    App *app = data;
    (void)w;
    app->settings_window = NULL;
}

void
app_show_settings(App *app)
{
    if (app->settings_window) {
        gtk_window_present(GTK_WINDOW(app->settings_window));
        return;
    }

    SettingsDialog *d = g_new0(SettingsDialog, 1);
    d->app = app;
    GtkWidget *content;
    GtkWidget *win = dialog_window(app, "Settings", &content);
    app->settings_window = win;
    g_object_set_data_full(G_OBJECT(win), "dialog", d, g_free);
    g_signal_connect(win, "destroy", G_CALLBACK(on_settings_destroy), app);

    /* Appearance */
    gtk_box_append(GTK_BOX(content), section("THEME"));
    GtkWidget *seg = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_box_set_homogeneous(GTK_BOX(seg), TRUE);
    gtk_widget_add_css_class(seg, "segmented");
    static const char *const swatch_class[THEME_COUNT] = {
        "swatch-black", "swatch-white", "swatch-green"
    };
    for (int i = 0; i < THEME_COUNT; i++) {
        GtkWidget *b = gtk_toggle_button_new();
        GtkWidget *inner = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
        gtk_widget_set_halign(inner, GTK_ALIGN_CENTER);
        GtkWidget *sw = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
        gtk_widget_add_css_class(sw, "swatch");
        gtk_widget_add_css_class(sw, swatch_class[i]);
        gtk_widget_set_valign(sw, GTK_ALIGN_CENTER);
        gtk_box_append(GTK_BOX(inner), sw);
        gtk_box_append(GTK_BOX(inner), gtk_label_new(theme_name(i)));
        gtk_button_set_child(GTK_BUTTON(b), inner);
        if (i > 0)
            gtk_toggle_button_set_group(GTK_TOGGLE_BUTTON(b), GTK_TOGGLE_BUTTON(d->theme[0]));
        if ((ThemeId)i == app->settings.theme)
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(b), TRUE);
        d->theme[i] = b;
        gtk_box_append(GTK_BOX(seg), b);
    }
    for (int i = 0; i < THEME_COUNT; i++)
        g_signal_connect(d->theme[i], "toggled", G_CALLBACK(on_theme_toggled), d);
    gtk_box_append(GTK_BOX(content), seg);

    /* Behaviour */
    gtk_box_append(GTK_BOX(content), section("BEHAVIOR"));
    GtkWidget *group = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_add_css_class(group, "settings-group");

    GtkWidget *confirm = gtk_switch_new();
    gtk_switch_set_active(GTK_SWITCH(confirm), app->settings.confirm_delete);
    g_signal_connect(confirm, "notify::active", G_CALLBACK(on_confirm_switch), app);
    gtk_box_append(GTK_BOX(group), settings_row("Ask before deleting",
                                                "Confirm before a challenge is removed", confirm));
    gtk_box_append(GTK_BOX(group), divider());

    GtkWidget *order = gtk_switch_new();
    gtk_switch_set_active(GTK_SWITCH(order), app->settings.newest_first);
    g_signal_connect(order, "notify::active", G_CALLBACK(on_order_switch), app);
    gtk_box_append(GTK_BOX(group), settings_row("Newest challenges first",
                                                "Show recently created challenges at the top", order));
    gtk_box_append(GTK_BOX(content), group);

    /* Data */
    gtk_box_append(GTK_BOX(content), section("DATA"));
    GtkWidget *data = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_add_css_class(data, "settings-group");
    gtk_box_append(GTK_BOX(data), settings_row("Stored only on this device", storage_dir(), NULL));
    gtk_box_append(GTK_BOX(data), divider());
    d->delete_all = gtk_button_new_with_label("Delete all");
    gtk_widget_add_css_class(d->delete_all, "danger");
    gtk_widget_set_sensitive(d->delete_all, app->challenges->len > 0);
    g_signal_connect(d->delete_all, "clicked", G_CALLBACK(on_delete_all), d);
    gtk_box_append(GTK_BOX(data), settings_row("Delete all challenges",
                                               "This can't be undone", d->delete_all));
    gtk_box_append(GTK_BOX(content), data);

    GtkWidget *about = ui_label(APP_NAME " " APP_VERSION "\n"
                                "A neutral tracker for group challenges.\n"
                                "Know your limits and follow your local laws.",
                                "muted", 0.5f);
    gtk_widget_add_css_class(about, "small");
    gtk_label_set_justify(GTK_LABEL(about), GTK_JUSTIFY_CENTER);
    gtk_widget_set_margin_top(about, 10);
    gtk_box_append(GTK_BOX(content), about);

    gtk_window_present(GTK_WINDOW(win));
}
