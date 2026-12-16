/* 420.high - a simple, neutral tracker for smoking challenges.
 *
 * Built on GTK 4, so the same code runs on Linux (Wayland and X11),
 * macOS and Windows.
 */
#include "app.h"
#include "theme.h"

static void
action_new(GSimpleAction *a, GVariant *p, gpointer data)
{
    (void)a; (void)p;
    app_show_new_challenge(data);
}

static void
action_settings(GSimpleAction *a, GVariant *p, gpointer data)
{
    (void)a; (void)p;
    app_show_settings(data);
}

static void
action_quit(GSimpleAction *a, GVariant *p, gpointer data)
{
    App *app = data;
    (void)a; (void)p;
    app_save(app);
    g_application_quit(G_APPLICATION(app->gtk_app));
}

static void
on_activate(GtkApplication *gtk_app, gpointer data)
{
    App *app = data;

    if (app->window) {
        gtk_window_present(GTK_WINDOW(app->window));
        return;
    }

    theme_apply(app->settings.theme);
    gtk_window_set_default_icon_name(APP_ID);

    static const GActionEntry entries[] = {
        { .name = "new",      .activate = action_new },
        { .name = "settings", .activate = action_settings },
        { .name = "quit",     .activate = action_quit },
    };
    g_action_map_add_action_entries(G_ACTION_MAP(gtk_app), entries,
                                    G_N_ELEMENTS(entries), app);

    static const char *const accel_new[]      = { "<Primary>n", NULL };
    static const char *const accel_settings[] = { "<Primary>comma", NULL };
    static const char *const accel_quit[]     = { "<Primary>q", NULL };
    gtk_application_set_accels_for_action(gtk_app, "app.new", accel_new);
    gtk_application_set_accels_for_action(gtk_app, "app.settings", accel_settings);
    gtk_application_set_accels_for_action(gtk_app, "app.quit", accel_quit);

    gtk_window_present(GTK_WINDOW(app_build_main_window(app)));
}

int
main(int argc, char **argv)
{
    App app = { 0 };

    g_set_prgname(APP_ID);  /* matches the .desktop file (taskbar icon on X11/Wayland) */
    g_set_application_name(APP_NAME);
    storage_load_settings(&app.settings);
    app.challenges = storage_load_challenges();

#if GLIB_CHECK_VERSION(2, 74, 0)
    app.gtk_app = gtk_application_new(APP_ID, G_APPLICATION_DEFAULT_FLAGS);
#else
    app.gtk_app = gtk_application_new(APP_ID, G_APPLICATION_FLAGS_NONE);
#endif
    g_signal_connect(app.gtk_app, "activate", G_CALLBACK(on_activate), &app);

    int status = g_application_run(G_APPLICATION(app.gtk_app), argc, argv);

    storage_save_challenges(app.challenges);
    g_object_unref(app.gtk_app);
    g_ptr_array_unref(app.challenges);
    return status;
}
