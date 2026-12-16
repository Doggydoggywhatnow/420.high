/* 420.high - shared application state */
#ifndef HIGH420_APP_H
#define HIGH420_APP_H

#include <gtk/gtk.h>
#include "model.h"

#define APP_ID      "io.github.doggydoggywhatnow.High420"
#define APP_NAME    "420.high"
#ifndef APP_VERSION
#define APP_VERSION "0.1.0"
#endif

typedef struct {
    GtkApplication *gtk_app;
    GtkWidget      *window;
    GtkWidget      *stack;       /* "empty" / "list" */
    GtkWidget      *cards_box;
    GtkWidget      *new_window;  /* open "New challenge" window, if any */
    GtkWidget      *settings_window;
    GPtrArray      *challenges;  /* Challenge*, in creation order */
    Settings        settings;
} App;

/* ui_main.c */
GtkWidget *app_build_main_window(App *app);
void       app_rebuild(App *app);
void       app_save(App *app);
void       app_add_challenge(App *app, Challenge *c);
void       app_delete_all(App *app);

/* ui_dialogs.c */
void       app_show_new_challenge(App *app);
void       app_show_settings(App *app);

/* Small shared widget helpers (ui_dialogs.c) */
GtkWidget *ui_label(const char *text, const char *css_class, float xalign);
GtkWidget *ui_segmented(const char *const *labels, int n, int active,
                        GtkWidget **out_buttons, GCallback on_toggled, gpointer data);
int        ui_segmented_active(GtkWidget **buttons, int n);
void       ui_add_escape_closes(GtkWidget *window);

#endif
