/* 420.high - theming (Black / White / Dark green)
 *
 * The whole look is driven by one CSS template plus a small palette per
 * theme, so every platform GTK runs on (Wayland, X11, macOS, Windows)
 * renders the same design.
 */
#include "theme.h"

#include <gtk/gtk.h>

typedef struct {
    const char *name;
    gboolean    dark;
    const char *bg, *surface, *surface2, *border, *fg, *muted;
    const char *accent, *accent_fg, *danger, *track, *tobacco;
} Palette;

static const Palette palettes[THEME_COUNT] = {
    [THEME_BLACK] = {
        "Black", TRUE,
        "#0a0a0b", "#151517", "#1f1f22", "#2b2b30", "#f3f3f5", "#9c9ca6",
        "#3ddc84", "#04210f", "#ff5f5f", "#2a2a2f", "#e3b261",
    },
    [THEME_WHITE] = {
        "White", FALSE,
        "#f3f4f6", "#ffffff", "#eef0f3", "#dde1e7", "#15171c", "#6b7280",
        "#16a34a", "#ffffff", "#dc2626", "#e4e7ec", "#b7791f",
    },
    [THEME_GREEN] = {
        "Dark green", TRUE,
        "#0b1a11", "#11261a", "#183322", "#24452f", "#e6f4ea", "#8db89a",
        "#86e3ad", "#072011", "#ff6b6b", "#1d3b28", "#e8bd6c",
    },
};

static const char *css_template =
    "window, window.background { background-color: @hi_bg; color: @hi_fg; }\n"
    "label { color: inherit; }\n"
    ".main-content { background-color: @hi_bg; }\n"

    /* Header bar */
    "headerbar { background: @hi_surface; color: @hi_fg; border-bottom: 1px solid @hi_border;"
    "  box-shadow: none; min-height: 50px; padding: 0 8px; }\n"
    "headerbar:backdrop { background: @hi_surface; }\n"
    ".app-title { font-weight: 900; font-size: 16px; letter-spacing: 1px; }\n"
    ".app-title-accent { color: @hi_accent; font-weight: 900; font-size: 16px; letter-spacing: 1px; }\n"
    "windowcontrols > button { background: transparent; border: none; box-shadow: none;"
    "  min-width: 24px; min-height: 24px; padding: 4px; color: @hi_muted; }\n"
    "windowcontrols > button:hover { background: alpha(@hi_fg, 0.08); color: @hi_fg; }\n"

    /* Buttons */
    "button { background: @hi_surface2; background-image: none; color: @hi_fg;"
    "  border: 1px solid @hi_border; border-radius: 10px; box-shadow: none; text-shadow: none;"
    "  -gtk-icon-shadow: none; padding: 6px 14px; font-weight: 600; outline-color: alpha(@hi_accent, 0.5); }\n"
    "button:hover { background: mix(@hi_surface2, @hi_fg, 0.07); }\n"
    "button:active { background: mix(@hi_surface2, @hi_fg, 0.14); }\n"
    "button:disabled { color: alpha(@hi_fg, 0.35); background: @hi_surface2; }\n"
    "button.accent { background: @hi_accent; color: @hi_accent_fg; border-color: @hi_accent; font-weight: 800; }\n"
    "button.accent:hover { background: mix(@hi_accent, @hi_fg, 0.12); }\n"
    "button.flat { background: transparent; border-color: transparent; }\n"
    "button.flat:hover { background: alpha(@hi_fg, 0.07); }\n"
    "button.danger { color: @hi_danger; }\n"
    "button.danger-fill { background: @hi_danger; color: #ffffff; border-color: @hi_danger; font-weight: 800; }\n"
    "button.round { min-width: 36px; min-height: 36px; padding: 0; border-radius: 999px;"
    "  font-size: 18px; font-weight: 800; }\n"
    "button.round.plus { background: @hi_accent; color: @hi_accent_fg; border-color: @hi_accent; }\n"
    "button.round.plus:hover { background: mix(@hi_accent, @hi_fg, 0.12); }\n"
    "button.tiny { min-width: 26px; min-height: 26px; padding: 0; border-radius: 999px; font-size: 13px; }\n"

    /* Segmented toggle groups */
    ".segmented > button { border-radius: 0; margin: 0; padding: 8px 14px; }\n"
    ".segmented > button:not(:first-child) { border-left-width: 0; }\n"
    ".segmented > button:first-child { border-radius: 10px 0 0 10px; }\n"
    ".segmented > button:last-child { border-radius: 0 10px 10px 0; }\n"
    ".segmented > button:checked { background: @hi_accent; color: @hi_accent_fg; border-color: @hi_accent; font-weight: 800; }\n"

    /* Text entry & spin button */
    "entry, spinbutton { background: @hi_surface2; color: @hi_fg; border: 1px solid @hi_border;"
    "  border-radius: 10px; box-shadow: none; min-height: 38px; outline: none; }\n"
    "entry { padding: 0 12px; }\n"
    "entry:focus-within, spinbutton:focus-within { border-color: @hi_accent;"
    "  box-shadow: 0 0 0 2px alpha(@hi_accent, 0.25); }\n"
    "spinbutton > text { background: transparent; color: @hi_fg; padding: 0 12px; font-weight: 800; }\n"
    "spinbutton > button { background: transparent; border: none; border-left: 1px solid @hi_border;"
    "  border-radius: 0; color: @hi_fg; padding: 0 12px; }\n"
    "spinbutton > button:last-child { border-radius: 0 10px 10px 0; }\n"
    "spinbutton > button:hover { background: alpha(@hi_fg, 0.07); }\n"
    "text placeholder { color: alpha(@hi_muted, 0.8); }\n"
    "text selection, label selection { background-color: alpha(@hi_accent, 0.35); color: @hi_fg; }\n"
    "text { caret-color: @hi_accent; }\n"

    /* Switches */
    "switch { background: @hi_track; border: none; border-radius: 999px; box-shadow: none; padding: 2px; }\n"
    "switch:checked { background: @hi_accent; }\n"
    "switch > slider { background: #ffffff; border: none; border-radius: 999px; box-shadow: 0 1px 2px alpha(black, 0.3);"
    "  min-width: 22px; min-height: 22px; }\n"
    "switch image { color: transparent; }\n"

    /* Progress */
    "progressbar > trough { background: @hi_track; border: none; border-radius: 999px; min-height: 8px; }\n"
    "progressbar > trough > progress { background: @hi_accent; border: none; border-radius: 999px; min-height: 8px; margin: 0; }\n"
    "progressbar.tobacco > trough > progress { background: @hi_tobacco; }\n"

    /* Scrollbars, popovers, tooltips */
    "scrolledwindow, viewport { background: transparent; }\n"
    "scrollbar { background: transparent; border: none; }\n"
    "scrollbar slider { background: alpha(@hi_fg, 0.25); border-radius: 999px; min-width: 6px; min-height: 6px; border: none; }\n"
    "popover > contents, popover > arrow { background: @hi_surface; color: @hi_fg; border: 1px solid @hi_border; }\n"
    "popover modelbutton:hover { background: alpha(@hi_fg, 0.08); }\n"
    "tooltip, tooltip.background { background: @hi_surface2; color: @hi_fg; border: 1px solid @hi_border; border-radius: 8px; }\n"
    "tooltip label { color: @hi_fg; }\n"

    /* Cards */
    ".card { background: @hi_surface; border: 1px solid @hi_border; border-radius: 18px; padding: 18px; }\n"
    ".card.complete { border-color: alpha(@hi_accent, 0.6); }\n"
    ".card-title { font-size: 19px; font-weight: 800; }\n"
    ".chip { background: alpha(@hi_accent, 0.16); color: @hi_accent; border-radius: 999px; padding: 3px 10px;"
    "  font-size: 10px; font-weight: 900; letter-spacing: 1px; }\n"
    ".chip.tobacco { background: alpha(@hi_tobacco, 0.18); color: @hi_tobacco; }\n"
    ".chip.goal { background: @hi_surface2; color: @hi_muted; }\n"
    ".person-row { padding: 6px 0; }\n"
    ".person-name { font-weight: 700; font-size: 15px; }\n"
    ".count { font-weight: 900; font-size: 15px; font-feature-settings: \"tnum\"; }\n"
    ".count-goal { color: @hi_muted; font-size: 12px; font-weight: 600; }\n"
    ".done-badge { color: @hi_accent; font-weight: 900; font-size: 10px; letter-spacing: 1px; }\n"
    ".status { color: @hi_muted; font-size: 13px; }\n"
    ".divider { background: @hi_border; min-height: 1px; }\n"
    ".stopwatch { background: @hi_surface2; border: 1px solid @hi_border; border-radius: 12px; padding: 8px 10px 8px 14px; }\n"
    ".timer { font-size: 26px; font-weight: 900; font-feature-settings: \"tnum\"; }\n"
    ".timer.done { color: @hi_accent; }\n"
    ".confirm-box { background: alpha(@hi_danger, 0.10); border: 1px solid alpha(@hi_danger, 0.35);"
    "  border-radius: 12px; padding: 10px 12px; }\n"

    /* General text styles */
    ".muted { color: @hi_muted; }\n"
    ".small { font-size: 12px; }\n"
    ".section-label { color: @hi_muted; font-size: 11px; font-weight: 900; letter-spacing: 1px; }\n"
    ".dialog-title { font-size: 22px; font-weight: 900; }\n"
    ".empty-title { font-size: 24px; font-weight: 900; }\n"
    ".empty-mark { font-size: 56px; font-weight: 900; color: @hi_accent; letter-spacing: 6px; }\n"
    ".preview { background: @hi_surface2; border: 1px solid @hi_border; border-radius: 12px; padding: 12px 14px; }\n"
    ".preview-text { font-weight: 700; }\n"
    ".settings-group { background: @hi_surface; border: 1px solid @hi_border; border-radius: 14px; padding: 4px 16px; }\n"
    ".settings-row { padding: 12px 0; }\n"
    ".settings-row-title { font-weight: 700; }\n"

    /* Theme swatches */
    ".swatch { min-width: 14px; min-height: 14px; border-radius: 999px; border: 1px solid alpha(#808080, 0.6); }\n"
    ".swatch-black { background: #0a0a0b; }\n"
    ".swatch-white { background: #ffffff; }\n"
    ".swatch-green { background: #1f5c36; }\n";

static GtkCssProvider *provider = NULL;

const char *
theme_name(ThemeId id)
{
    if (id < 0 || id >= THEME_COUNT)
        id = THEME_BLACK;
    return palettes[id].name;
}

void
theme_apply(ThemeId id)
{
    if (id < 0 || id >= THEME_COUNT)
        id = THEME_BLACK;
    const Palette *p = &palettes[id];
    GdkDisplay *display = gdk_display_get_default();

    if (!display)
        return;

    if (!provider) {
        provider = gtk_css_provider_new();
        gtk_style_context_add_provider_for_display(display, GTK_STYLE_PROVIDER(provider),
                                                   GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    }

    /* Make GTK's own built-in widgets (menus, dialogs) follow light/dark too. */
    g_object_set(gtk_settings_get_for_display(display),
                 "gtk-application-prefer-dark-theme", p->dark, NULL);

    g_autofree char *css = g_strdup_printf(
        "@define-color hi_bg %s;\n"
        "@define-color hi_surface %s;\n"
        "@define-color hi_surface2 %s;\n"
        "@define-color hi_border %s;\n"
        "@define-color hi_fg %s;\n"
        "@define-color hi_muted %s;\n"
        "@define-color hi_accent %s;\n"
        "@define-color hi_accent_fg %s;\n"
        "@define-color hi_danger %s;\n"
        "@define-color hi_track %s;\n"
        "@define-color hi_tobacco %s;\n"
        "%s",
        p->bg, p->surface, p->surface2, p->border, p->fg, p->muted,
        p->accent, p->accent_fg, p->danger, p->track, p->tobacco, css_template);

#if GTK_CHECK_VERSION(4, 12, 0)
    gtk_css_provider_load_from_string(provider, css);
#else
    gtk_css_provider_load_from_data(provider, css, -1);
#endif
}
