/* 420.high - main window and challenge cards */
#include "app.h"

#include <string.h>

typedef struct {
    App       *app;
    Challenge *c;
    GtkWidget *root;
    GtkWidget *status;
    GtkWidget *rows;
    GtkWidget *entry;
    GtkWidget *confirm;   /* GtkRevealer with the delete confirmation */
    GtkWidget *sw_title;
    GtkWidget *sw_time;
    GtkWidget *sw_toggle;
    GtkWidget *sw_reset;
    guint      tick_id;
} Card;

typedef struct {
    Card        *card;
    Participant *p;
    GtkWidget   *row;
    GtkWidget   *bar;
    GtkWidget   *count;
    GtkWidget   *badge;
    GtkWidget   *minus;
} Row;

static gboolean
is_tobacco(const Challenge *c)
{
    return c->kind == KIND_CIGARETTES ||
           (c->kind == KIND_BOWLS && c->substance == SUBSTANCE_TOBACCO);
}

void
app_save(App *app)
{
    storage_save_challenges(app->challenges);
}

/* ------------------------------------------------------------------ */
/* Card refresh helpers                                                */
/* ------------------------------------------------------------------ */

static void
card_free(gpointer data)
{
    Card *card = data;
    if (card->tick_id)
        g_source_remove(card->tick_id);
    g_free(card);
}

static void card_update_stopwatch(Card *card);

static gboolean
on_tick(gpointer data)
{
    Card *card = data;
    g_autofree char *t = format_duration(challenge_elapsed_ms(card->c));
    gtk_label_set_text(GTK_LABEL(card->sw_time), t);
    return G_SOURCE_CONTINUE;
}

static void
card_update_stopwatch(Card *card)
{
    Challenge *c = card->c;
    gboolean complete = c->completed_ms >= 0;
    gboolean running  = challenge_is_running(c);
    gint64   elapsed  = challenge_elapsed_ms(c);
    g_autofree char *t = format_duration(complete ? c->completed_ms : elapsed);

    gtk_label_set_text(GTK_LABEL(card->sw_time), t);
    gtk_label_set_text(GTK_LABEL(card->sw_title), complete ? "COMPLETED IN" : "STOPWATCH");
    if (complete)
        gtk_widget_add_css_class(card->sw_time, "done");
    else
        gtk_widget_remove_css_class(card->sw_time, "done");

    gtk_widget_set_visible(card->sw_toggle, !complete);
    gtk_button_set_label(GTK_BUTTON(card->sw_toggle),
                         running ? "Pause" : (elapsed > 0 ? "Resume" : "Start"));
    if (running)
        gtk_widget_remove_css_class(card->sw_toggle, "accent");
    else
        gtk_widget_add_css_class(card->sw_toggle, "accent");

    gboolean any_finish = FALSE;
    for (guint i = 0; i < c->people->len; i++)
        if (((Participant *)g_ptr_array_index(c->people, i))->finish_ms >= 0)
            any_finish = TRUE;
    gtk_widget_set_sensitive(card->sw_reset, elapsed > 0 || running || complete || any_finish);

    if (running && !card->tick_id)
        card->tick_id = g_timeout_add(250, on_tick, card);
    else if (!running && card->tick_id) {
        g_source_remove(card->tick_id);
        card->tick_id = 0;
    }
}

static void
card_update_status(Card *card)
{
    Challenge *c = card->c;
    g_autofree char *status = challenge_status(c);
    gtk_label_set_text(GTK_LABEL(card->status), status);

    if (challenge_is_complete(c))
        gtk_widget_add_css_class(card->root, "complete");
    else
        gtk_widget_remove_css_class(card->root, "complete");
}

static void
row_update(Row *r)
{
    Challenge *c = r->card->c;
    double frac = (double)r->p->count / (double)MAX(c->goal, 1);
    g_autofree char *n = g_strdup_printf(
        "%d<span size=\"small\" weight=\"normal\" alpha=\"55%%\"> / %d</span>",
        r->p->count, c->goal);

    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(r->bar), CLAMP(frac, 0.0, 1.0));
    gtk_label_set_markup(GTK_LABEL(r->count), n);
    gtk_widget_set_visible(r->badge, r->p->count >= c->goal);
    if (r->p->finish_ms >= 0) {
        g_autofree char *t = format_duration(r->p->finish_ms);
        g_autofree char *badge = g_strdup_printf("DONE IN %s", t);
        gtk_label_set_text(GTK_LABEL(r->badge), badge);
    } else {
        gtk_label_set_text(GTK_LABEL(r->badge), "GOAL REACHED");
    }
    gtk_widget_set_sensitive(r->minus, r->p->count > 0);
}

/* ------------------------------------------------------------------ */
/* Participant rows                                                    */
/* ------------------------------------------------------------------ */

static void
on_plus(GtkButton *btn, gpointer data)
{
    Row *r = data;
    Challenge *c = r->card->c;
    (void)btn;
    /* The first count of a fresh challenge starts the stopwatch. */
    if (!challenge_is_running(c) && challenge_elapsed_ms(c) == 0 && c->completed_ms < 0)
        challenge_sw_start(c);
    if (r->p->count < 9999)
        r->p->count++;
    challenge_update_progress(c);
    row_update(r);
    card_update_status(r->card);
    card_update_stopwatch(r->card);
    app_save(r->card->app);
}

static void
on_minus(GtkButton *btn, gpointer data)
{
    Row *r = data;
    (void)btn;
    if (r->p->count > 0)
        r->p->count--;
    challenge_update_progress(r->card->c);
    row_update(r);
    card_update_status(r->card);
    card_update_stopwatch(r->card);
    app_save(r->card->app);
}

static void
on_remove_person(GtkButton *btn, gpointer data)
{
    Row *r = data;
    Card *card = r->card;
    Participant *p = r->p;
    (void)btn;

    /* Removing the row frees `r`; don't touch it afterwards. */
    gtk_box_remove(GTK_BOX(card->rows), r->row);
    g_ptr_array_remove(card->c->people, p);
    challenge_update_progress(card->c);
    card_update_status(card);
    card_update_stopwatch(card);
    app_save(card->app);
}

static GtkWidget *
build_row(Card *card, Participant *p)
{
    Row *r = g_new0(Row, 1);
    r->card = card;
    r->p = p;

    r->row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_widget_add_css_class(r->row, "person-row");
    g_object_set_data_full(G_OBJECT(r->row), "row", r, g_free);

    /* Name + progress */
    GtkWidget *info = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_widget_set_hexpand(info, TRUE);
    gtk_widget_set_valign(info, GTK_ALIGN_CENTER);

    GtkWidget *name_line = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *name = ui_label(p->name, "person-name", 0.0f);
    gtk_label_set_ellipsize(GTK_LABEL(name), PANGO_ELLIPSIZE_END);
    gtk_box_append(GTK_BOX(name_line), name);
    r->badge = ui_label("GOAL REACHED", "done-badge", 0.0f);
    gtk_widget_set_valign(r->badge, GTK_ALIGN_CENTER);
    gtk_box_append(GTK_BOX(name_line), r->badge);
    gtk_box_append(GTK_BOX(info), name_line);

    r->bar = gtk_progress_bar_new();
    if (is_tobacco(card->c))
        gtk_widget_add_css_class(r->bar, "tobacco");
    gtk_box_append(GTK_BOX(info), r->bar);
    gtk_box_append(GTK_BOX(r->row), info);

    /* Count "3 / 5" */
    r->count = ui_label("0", "count", 1.0f);
    gtk_widget_set_valign(r->count, GTK_ALIGN_CENTER);
    gtk_widget_set_size_request(r->count, 64, -1);
    gtk_box_append(GTK_BOX(r->row), r->count);

    /* Buttons */
    g_autofree char *unit = challenge_unit(card->c, 1);
    g_autofree char *tip_minus = g_strdup_printf("Remove one %s", unit);
    g_autofree char *tip_plus  = g_strdup_printf("Add one %s", unit);

    r->minus = gtk_button_new_with_label("−");
    gtk_widget_add_css_class(r->minus, "round");
    gtk_widget_set_valign(r->minus, GTK_ALIGN_CENTER);
    gtk_widget_set_tooltip_text(r->minus, tip_minus);
    g_signal_connect(r->minus, "clicked", G_CALLBACK(on_minus), r);
    gtk_box_append(GTK_BOX(r->row), r->minus);

    GtkWidget *plus = gtk_button_new_with_label("+");
    gtk_widget_add_css_class(plus, "round");
    gtk_widget_add_css_class(plus, "plus");
    gtk_widget_set_valign(plus, GTK_ALIGN_CENTER);
    gtk_widget_set_tooltip_text(plus, tip_plus);
    g_signal_connect(plus, "clicked", G_CALLBACK(on_plus), r);
    gtk_box_append(GTK_BOX(r->row), plus);

    GtkWidget *remove = gtk_button_new_with_label("✕");
    gtk_widget_add_css_class(remove, "flat");
    gtk_widget_add_css_class(remove, "tiny");
    gtk_widget_add_css_class(remove, "muted");
    gtk_widget_set_valign(remove, GTK_ALIGN_CENTER);
    g_autofree char *tip_remove = g_strdup_printf("Remove %s from this challenge", p->name);
    gtk_widget_set_tooltip_text(remove, tip_remove);
    g_signal_connect(remove, "clicked", G_CALLBACK(on_remove_person), r);
    gtk_box_append(GTK_BOX(r->row), remove);

    row_update(r);
    return r->row;
}

/* ------------------------------------------------------------------ */
/* Cards                                                               */
/* ------------------------------------------------------------------ */

static void
on_add_person(GtkWidget *w, gpointer data)
{
    Card *card = data;
    (void)w;
    const char *text = gtk_editable_get_text(GTK_EDITABLE(card->entry));
    guint before = card->c->people->len;

    challenge_add_people_from_text(card->c, text);
    for (guint i = before; i < card->c->people->len; i++)
        gtk_box_append(GTK_BOX(card->rows),
                       build_row(card, g_ptr_array_index(card->c->people, i)));

    gtk_editable_set_text(GTK_EDITABLE(card->entry), "");
    if (card->c->people->len != before) {
        challenge_update_progress(card->c);
        card_update_status(card);
        card_update_stopwatch(card);
        app_save(card->app);
    }
}

static void
delete_card(Card *card)
{
    App *app = card->app;
    GtkWidget *root = card->root;

    g_ptr_array_remove(app->challenges, card->c);
    app_save(app);
    /* Frees `card` */
    gtk_box_remove(GTK_BOX(app->cards_box), root);

    if (app->challenges->len == 0)
        gtk_stack_set_visible_child_name(GTK_STACK(app->stack), "empty");
}

static void
on_delete_clicked(GtkButton *btn, gpointer data)
{
    Card *card = data;
    (void)btn;
    if (card->app->settings.confirm_delete)
        gtk_revealer_set_reveal_child(GTK_REVEALER(card->confirm),
                                      !gtk_revealer_get_reveal_child(GTK_REVEALER(card->confirm)));
    else
        delete_card(card);
}

static void
on_confirm_cancel(GtkButton *btn, gpointer data)
{
    Card *card = data;
    (void)btn;
    gtk_revealer_set_reveal_child(GTK_REVEALER(card->confirm), FALSE);
}

static void
on_confirm_delete(GtkButton *btn, gpointer data)
{
    (void)btn;
    delete_card(data);
}

static void
card_refresh_rows(Card *card)
{
    for (GtkWidget *w = gtk_widget_get_first_child(card->rows); w; w = gtk_widget_get_next_sibling(w)) {
        Row *r = g_object_get_data(G_OBJECT(w), "row");
        if (r)
            row_update(r);
    }
}

static void
on_sw_toggle(GtkButton *btn, gpointer data)
{
    Card *card = data;
    (void)btn;
    if (challenge_is_running(card->c))
        challenge_sw_pause(card->c);
    else
        challenge_sw_start(card->c);
    card_update_stopwatch(card);
    app_save(card->app);
}

static void
on_sw_reset(GtkButton *btn, gpointer data)
{
    Card *card = data;
    (void)btn;
    challenge_sw_reset(card->c);
    card_refresh_rows(card);
    card_update_stopwatch(card);
    app_save(card->app);
}

static GtkWidget *
build_stopwatch(Card *card)
{
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_widget_add_css_class(box, "stopwatch");

    GtkWidget *text = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_hexpand(text, TRUE);
    gtk_widget_set_valign(text, GTK_ALIGN_CENTER);
    card->sw_title = ui_label("STOPWATCH", "section-label", 0.0f);
    gtk_box_append(GTK_BOX(text), card->sw_title);
    card->sw_time = ui_label("0:00", "timer", 0.0f);
    gtk_box_append(GTK_BOX(text), card->sw_time);
    gtk_box_append(GTK_BOX(box), text);

    card->sw_toggle = gtk_button_new_with_label("Start");
    gtk_widget_set_valign(card->sw_toggle, GTK_ALIGN_CENTER);
    gtk_widget_set_size_request(card->sw_toggle, 86, -1);
    g_signal_connect(card->sw_toggle, "clicked", G_CALLBACK(on_sw_toggle), card);
    gtk_box_append(GTK_BOX(box), card->sw_toggle);

    card->sw_reset = gtk_button_new_with_label("Reset");
    gtk_widget_add_css_class(card->sw_reset, "flat");
    gtk_widget_set_valign(card->sw_reset, GTK_ALIGN_CENTER);
    gtk_widget_set_tooltip_text(card->sw_reset, "Reset the stopwatch and recorded finish times");
    g_signal_connect(card->sw_reset, "clicked", G_CALLBACK(on_sw_reset), card);
    gtk_box_append(GTK_BOX(box), card->sw_reset);
    return box;
}

static GtkWidget *
build_card(App *app, Challenge *c)
{
    Card *card = g_new0(Card, 1);
    card->app = app;
    card->c = c;

    card->root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_add_css_class(card->root, "card");
    g_object_set_data_full(G_OBJECT(card->root), "card", card, card_free);

    /* Header: title, chips, delete */
    GtkWidget *header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *titles = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_set_hexpand(titles, TRUE);

    GtkWidget *title = ui_label(c->title, "card-title", 0.0f);
    gtk_label_set_wrap(GTK_LABEL(title), TRUE);
    gtk_label_set_wrap_mode(GTK_LABEL(title), PANGO_WRAP_WORD_CHAR);
    gtk_box_append(GTK_BOX(titles), title);

    GtkWidget *chips = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *tag = ui_label(challenge_tag(c), "chip", 0.5f);
    if (is_tobacco(c))
        gtk_widget_add_css_class(tag, "tobacco");
    gtk_box_append(GTK_BOX(chips), tag);
    g_autofree char *unit = challenge_unit(c, c->goal);
    g_autofree char *unit_up = g_ascii_strup(unit, -1);
    g_autofree char *goal_text = g_strdup_printf("GOAL %d %s EACH", c->goal, unit_up);
    GtkWidget *goal = ui_label(goal_text, "chip", 0.5f);
    gtk_widget_add_css_class(goal, "goal");
    gtk_box_append(GTK_BOX(chips), goal);
    gtk_box_append(GTK_BOX(titles), chips);
    gtk_box_append(GTK_BOX(header), titles);

    GtkWidget *del = gtk_button_new_with_label("Delete");
    gtk_widget_add_css_class(del, "flat");
    gtk_widget_add_css_class(del, "danger");
    gtk_widget_set_valign(del, GTK_ALIGN_START);
    gtk_widget_set_tooltip_text(del, "Delete this challenge");
    g_signal_connect(del, "clicked", G_CALLBACK(on_delete_clicked), card);
    gtk_box_append(GTK_BOX(header), del);

    /* Header and delete confirmation share a box without spacing so the
     * hidden confirmation doesn't leave a gap. */
    GtkWidget *top = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_box_append(GTK_BOX(top), header);
    gtk_box_append(GTK_BOX(card->root), top);

    /* Delete confirmation */
    card->confirm = gtk_revealer_new();
    gtk_revealer_set_transition_type(GTK_REVEALER(card->confirm),
                                     GTK_REVEALER_TRANSITION_TYPE_SLIDE_DOWN);
    GtkWidget *cbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_widget_add_css_class(cbox, "confirm-box");
    gtk_widget_set_margin_top(cbox, 12);
    GtkWidget *clabel = ui_label("Delete this challenge and all its counts?", NULL, 0.0f);
    gtk_label_set_wrap(GTK_LABEL(clabel), TRUE);
    gtk_widget_set_hexpand(clabel, TRUE);
    gtk_box_append(GTK_BOX(cbox), clabel);
    GtkWidget *cancel = gtk_button_new_with_label("Cancel");
    g_signal_connect(cancel, "clicked", G_CALLBACK(on_confirm_cancel), card);
    gtk_box_append(GTK_BOX(cbox), cancel);
    GtkWidget *really = gtk_button_new_with_label("Delete");
    gtk_widget_add_css_class(really, "danger-fill");
    g_signal_connect(really, "clicked", G_CALLBACK(on_confirm_delete), card);
    gtk_box_append(GTK_BOX(cbox), really);
    gtk_revealer_set_child(GTK_REVEALER(card->confirm), cbox);
    gtk_box_append(GTK_BOX(top), card->confirm);

    /* Status line */
    card->status = ui_label("", "status", 0.0f);
    gtk_label_set_wrap(GTK_LABEL(card->status), TRUE);
    gtk_box_append(GTK_BOX(card->root), card->status);

    /* Stopwatch */
    gtk_box_append(GTK_BOX(card->root), build_stopwatch(card));

    GtkWidget *divider = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_add_css_class(divider, "divider");
    gtk_box_append(GTK_BOX(card->root), divider);

    /* Participants */
    card->rows = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    for (guint i = 0; i < c->people->len; i++)
        gtk_box_append(GTK_BOX(card->rows), build_row(card, g_ptr_array_index(c->people, i)));
    gtk_box_append(GTK_BOX(card->root), card->rows);

    /* Add person */
    GtkWidget *add_line = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    card->entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(card->entry), "Add someone…");
    gtk_entry_set_max_length(GTK_ENTRY(card->entry), 200);
    gtk_widget_set_hexpand(card->entry, TRUE);
    g_signal_connect(card->entry, "activate", G_CALLBACK(on_add_person), card);
    gtk_box_append(GTK_BOX(add_line), card->entry);
    GtkWidget *add = gtk_button_new_with_label("Add");
    g_signal_connect(add, "clicked", G_CALLBACK(on_add_person), card);
    gtk_box_append(GTK_BOX(add_line), add);
    gtk_box_append(GTK_BOX(card->root), add_line);

    card_update_status(card);
    card_update_stopwatch(card);
    return card->root;
}

/* ------------------------------------------------------------------ */
/* Main window                                                         */
/* ------------------------------------------------------------------ */

void
app_rebuild(App *app)
{
    GtkWidget *child;
    while ((child = gtk_widget_get_first_child(app->cards_box)))
        gtk_box_remove(GTK_BOX(app->cards_box), child);

    guint n = app->challenges->len;
    for (guint i = 0; i < n; i++) {
        guint idx = app->settings.newest_first ? n - 1 - i : i;
        gtk_box_append(GTK_BOX(app->cards_box),
                       build_card(app, g_ptr_array_index(app->challenges, idx)));
    }
    gtk_stack_set_visible_child_name(GTK_STACK(app->stack), n ? "list" : "empty");
}

void
app_add_challenge(App *app, Challenge *c)
{
    g_ptr_array_add(app->challenges, c);
    app_save(app);
    app_rebuild(app);
}

void
app_delete_all(App *app)
{
    g_ptr_array_set_size(app->challenges, 0);
    app_save(app);
    app_rebuild(app);
}

static void
on_new_clicked(GtkButton *btn, gpointer data)
{
    (void)btn;
    app_show_new_challenge(data);
}

static void
on_settings_clicked(GtkButton *btn, gpointer data)
{
    (void)btn;
    app_show_settings(data);
}

static GtkWidget *
build_empty_page(App *app)
{
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_valign(box, GTK_ALIGN_CENTER);
    gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
    gtk_widget_set_margin_start(box, 32);
    gtk_widget_set_margin_end(box, 32);

    gtk_box_append(GTK_BOX(box), ui_label("||||", "empty-mark", 0.5f));
    gtk_box_append(GTK_BOX(box), ui_label("No challenges yet", "empty-title", 0.5f));
    GtkWidget *sub = ui_label("Create a challenge to keep count of bowls, joints or "
                              "cigarettes for you and your friends.", "muted", 0.5f);
    gtk_label_set_wrap(GTK_LABEL(sub), TRUE);
    gtk_label_set_justify(GTK_LABEL(sub), GTK_JUSTIFY_CENTER);
    gtk_label_set_max_width_chars(GTK_LABEL(sub), 36);
    gtk_box_append(GTK_BOX(box), sub);

    GtkWidget *btn = gtk_button_new_with_label("New challenge");
    gtk_widget_add_css_class(btn, "accent");
    gtk_widget_set_halign(btn, GTK_ALIGN_CENTER);
    gtk_widget_set_margin_top(btn, 8);
    g_signal_connect(btn, "clicked", G_CALLBACK(on_new_clicked), app);
    gtk_box_append(GTK_BOX(box), btn);
    return box;
}

GtkWidget *
app_build_main_window(App *app)
{
    GtkWidget *win = gtk_application_window_new(app->gtk_app);
    app->window = win;
    gtk_window_set_title(GTK_WINDOW(win), APP_NAME);
    gtk_window_set_default_size(GTK_WINDOW(win), 560, 780);
    gtk_window_set_icon_name(GTK_WINDOW(win), APP_ID);

    /* Header bar */
    GtkWidget *hb = gtk_header_bar_new();
    GtkWidget *title = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_box_append(GTK_BOX(title), ui_label("420", "app-title-accent", 0.5f));
    gtk_box_append(GTK_BOX(title), ui_label(".high", "app-title", 0.5f));
    gtk_header_bar_set_title_widget(GTK_HEADER_BAR(hb), title);

    GtkWidget *new_btn = gtk_button_new_with_label("+  New challenge");
    gtk_widget_add_css_class(new_btn, "accent");
    gtk_widget_set_tooltip_text(new_btn, "New challenge (Ctrl+N)");
    g_signal_connect(new_btn, "clicked", G_CALLBACK(on_new_clicked), app);
    gtk_header_bar_pack_start(GTK_HEADER_BAR(hb), new_btn);

    GtkWidget *settings_btn = gtk_button_new_with_label("Settings");
    gtk_widget_set_tooltip_text(settings_btn, "Settings (Ctrl+,)");
    g_signal_connect(settings_btn, "clicked", G_CALLBACK(on_settings_clicked), app);
    gtk_header_bar_pack_end(GTK_HEADER_BAR(hb), settings_btn);
    gtk_window_set_titlebar(GTK_WINDOW(win), hb);

    /* Content */
    app->stack = gtk_stack_new();
    gtk_widget_add_css_class(app->stack, "main-content");
    gtk_stack_set_transition_type(GTK_STACK(app->stack), GTK_STACK_TRANSITION_TYPE_CROSSFADE);
    gtk_stack_add_named(GTK_STACK(app->stack), build_empty_page(app), "empty");

    GtkWidget *scroll = gtk_scrolled_window_new();
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll), GTK_POLICY_NEVER,
                                   GTK_POLICY_AUTOMATIC);
    app->cards_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 16);
    gtk_widget_set_margin_top(app->cards_box, 20);
    gtk_widget_set_margin_bottom(app->cards_box, 24);
    gtk_widget_set_margin_start(app->cards_box, 20);
    gtk_widget_set_margin_end(app->cards_box, 20);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), app->cards_box);
    gtk_stack_add_named(GTK_STACK(app->stack), scroll, "list");

    gtk_window_set_child(GTK_WINDOW(win), app->stack);
    app_rebuild(app);
    return win;
}
