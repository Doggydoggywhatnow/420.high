/* 420.high - challenge data model and persistence */
#include "model.h"

#include <string.h>
#include <glib/gstdio.h>

#define APP_DIR_NAME "420high"

/* ------------------------------------------------------------------ */
/* Participants                                                        */
/* ------------------------------------------------------------------ */

Participant *
participant_new(const char *name, int count)
{
    Participant *p = g_new0(Participant, 1);
    p->name  = g_strdup(name ? name : "");
    p->count = MAX(count, 0);
    p->finish_ms = -1;
    return p;
}

void
participant_free(gpointer data)
{
    Participant *p = data;
    if (!p)
        return;
    g_free(p->name);
    g_free(p);
}

/* ------------------------------------------------------------------ */
/* Challenges                                                          */
/* ------------------------------------------------------------------ */

Challenge *
challenge_new(ChallengeKind kind, BowlType bowl, Substance sub, int goal)
{
    Challenge *c = g_new0(Challenge, 1);
    c->id        = g_uuid_string_random();
    c->kind      = CLAMP(kind, 0, KIND_COUNT - 1);
    c->bowl      = CLAMP(bowl, 0, BOWL_COUNT - 1);
    c->substance = CLAMP(sub, 0, SUBSTANCE_COUNT - 1);
    c->goal      = CLAMP(goal, 1, 999);
    c->created   = g_get_real_time() / G_USEC_PER_SEC;
    c->people    = g_ptr_array_new_with_free_func(participant_free);
    c->completed_ms = -1;
    return c;
}

void
challenge_free(gpointer data)
{
    Challenge *c = data;
    if (!c)
        return;
    g_free(c->id);
    g_free(c->title);
    g_ptr_array_unref(c->people);
    g_free(c);
}

void
challenge_add_person(Challenge *c, const char *name)
{
    g_autofree char *clean = g_strstrip(g_strdup(name ? name : ""));
    if (*clean == '\0')
        return;
    if (g_utf8_strlen(clean, -1) > 40) {
        char *end = g_utf8_offset_to_pointer(clean, 40);
        *end = '\0';
    }
    g_ptr_array_add(c->people, participant_new(clean, 0));
}

void
challenge_add_people_from_text(Challenge *c, const char *text)
{
    if (!text)
        return;
    g_auto(GStrv) parts = g_regex_split_simple("[,;\\n]+", text, 0, 0);
    for (int i = 0; parts && parts[i]; i++)
        challenge_add_person(c, parts[i]);
}

int
challenge_total(const Challenge *c)
{
    int total = 0;
    for (guint i = 0; i < c->people->len; i++)
        total += ((Participant *)g_ptr_array_index(c->people, i))->count;
    return total;
}

/* ------------------------------------------------------------------ */
/* Stopwatch                                                           */
/* ------------------------------------------------------------------ */

gboolean
challenge_is_running(const Challenge *c)
{
    return c->sw_started_us > 0;
}

gint64
challenge_elapsed_ms(const Challenge *c)
{
    gint64 ms = c->sw_accum_ms;
    if (challenge_is_running(c))
        ms += MAX(g_get_real_time() - c->sw_started_us, 0) / 1000;
    return MAX(ms, 0);
}

gboolean
challenge_is_complete(const Challenge *c)
{
    if (c->people->len == 0)
        return FALSE;
    for (guint i = 0; i < c->people->len; i++)
        if (((Participant *)g_ptr_array_index(c->people, i))->count < c->goal)
            return FALSE;
    return TRUE;
}

void
challenge_sw_start(Challenge *c)
{
    if (!challenge_is_running(c))
        c->sw_started_us = g_get_real_time();
}

void
challenge_sw_pause(Challenge *c)
{
    if (!challenge_is_running(c))
        return;
    c->sw_accum_ms = challenge_elapsed_ms(c);
    c->sw_started_us = 0;
}

void
challenge_sw_reset(Challenge *c)
{
    c->sw_accum_ms = 0;
    c->sw_started_us = 0;
    c->completed_ms = -1;
    for (guint i = 0; i < c->people->len; i++)
        ((Participant *)g_ptr_array_index(c->people, i))->finish_ms = -1;
}

void
challenge_update_progress(Challenge *c)
{
    gint64 now = challenge_elapsed_ms(c);

    for (guint i = 0; i < c->people->len; i++) {
        Participant *p = g_ptr_array_index(c->people, i);
        if (p->count >= c->goal && p->finish_ms < 0)
            p->finish_ms = now;
        else if (p->count < c->goal)
            p->finish_ms = -1;
    }

    if (challenge_is_complete(c)) {
        if (c->completed_ms < 0) {
            /* The challenge ends when the last person finishes. */
            gint64 last = 0;
            for (guint i = 0; i < c->people->len; i++)
                last = MAX(last, ((Participant *)g_ptr_array_index(c->people, i))->finish_ms);
            c->completed_ms = last;
            challenge_sw_pause(c);
        }
    } else {
        c->completed_ms = -1;
    }
}

char *
format_duration(gint64 ms)
{
    gint64 s = MAX(ms, 0) / 1000;
    if (s >= 3600)
        return g_strdup_printf("%d:%02d:%02d", (int)(s / 3600), (int)(s / 60 % 60), (int)(s % 60));
    return g_strdup_printf("%d:%02d", (int)(s / 60), (int)(s % 60));
}

/* ------------------------------------------------------------------ */
/* Text helpers                                                        */
/* ------------------------------------------------------------------ */

char *
challenge_unit(const Challenge *c, int n)
{
    const char *s = (n == 1) ? "" : "s";
    switch (c->kind) {
    case KIND_JOINTS:
        return g_strdup_printf("joint%s", s);
    case KIND_CIGARETTES:
        return g_strdup_printf("cigarette%s", s);
    case KIND_BOWLS:
    default:
        return g_strdup_printf("%s bowl%s", c->bowl == BOWL_BONG ? "bong" : "pipe", s);
    }
}

char *
challenge_default_title(const Challenge *c)
{
    const char *s = (c->goal == 1) ? "" : "s";
    switch (c->kind) {
    case KIND_JOINTS:
        return g_strdup_printf("%d Joint%s", c->goal, s);
    case KIND_CIGARETTES:
        return g_strdup_printf("%d Cigarette%s", c->goal, s);
    case KIND_BOWLS:
    default:
        return g_strdup_printf("%d %s %s Bowl%s", c->goal,
                               c->substance == SUBSTANCE_TOBACCO ? "Tobacco" : "Weed",
                               c->bowl == BOWL_BONG ? "Bong" : "Pipe", s);
    }
}

const char *
challenge_tag(const Challenge *c)
{
    switch (c->kind) {
    case KIND_JOINTS:     return "JOINTS";
    case KIND_CIGARETTES: return "CIGARETTES";
    case KIND_BOWLS:
    default:
        if (c->substance == SUBSTANCE_TOBACCO)
            return c->bowl == BOWL_BONG ? "TOBACCO · BONG" : "TOBACCO · PIPE";
        return c->bowl == BOWL_BONG ? "WEED · BONG" : "WEED · PIPE";
    }
}

char *
challenge_status(const Challenge *c)
{
    int total = challenge_total(c);
    g_autofree char *unit_total = challenge_unit(c, total);

    if (c->people->len == 0)
        return g_strdup("Add someone to start counting");

    if (total == 0)
        return g_strdup_printf("No %s logged yet", unit_total);

    /* Who has reached the goal? */
    GString *done = g_string_new(NULL);
    int n_done = 0;
    for (guint i = 0; i < c->people->len; i++) {
        Participant *p = g_ptr_array_index(c->people, i);
        if (p->count >= c->goal) {
            if (n_done++)
                g_string_append(done, ", ");
            g_string_append(done, p->name);
        }
    }

    char *result;
    if (n_done > 0 && n_done == (int)c->people->len && c->people->len > 1) {
        result = g_strdup_printf("Everyone reached the goal · %d %s total", total, unit_total);
    } else if (n_done > 0) {
        result = g_strdup_printf("Goal reached: %s · %d %s total", done->str, total, unit_total);
    } else if (c->people->len == 1) {
        Participant *p = g_ptr_array_index(c->people, 0);
        int left = c->goal - p->count;
        g_autofree char *unit_left = challenge_unit(c, left);
        result = g_strdup_printf("%d %s to go", left, unit_left);
    } else {
        int best = -1, n_best = 0;
        const char *leader = NULL;
        for (guint i = 0; i < c->people->len; i++) {
            Participant *p = g_ptr_array_index(c->people, i);
            if (p->count > best) {
                best = p->count; n_best = 1; leader = p->name;
            } else if (p->count == best) {
                n_best++;
            }
        }
        if (n_best == 1)
            result = g_strdup_printf("%s leads · %d %s total", leader, total, unit_total);
        else
            result = g_strdup_printf("%d-way tie · %d %s total", n_best, total, unit_total);
    }
    g_string_free(done, TRUE);
    return result;
}

/* ------------------------------------------------------------------ */
/* Persistence (GKeyFile based, works on Linux, macOS and Windows)     */
/* ------------------------------------------------------------------ */

const char *
storage_dir(void)
{
    static char *dir = NULL;
    if (!dir)
        dir = g_build_filename(g_get_user_data_dir(), APP_DIR_NAME, NULL);
    return dir;
}

static char *
challenges_path(void)
{
    return g_build_filename(storage_dir(), "challenges.ini", NULL);
}

static char *
settings_path(void)
{
    return g_build_filename(g_get_user_config_dir(), APP_DIR_NAME, "settings.ini", NULL);
}

static gboolean
save_keyfile(GKeyFile *kf, const char *path)
{
    g_autofree char *dir = g_path_get_dirname(path);
    g_autoptr(GError) err = NULL;

    if (g_mkdir_with_parents(dir, 0700) != 0) {
        g_warning("Could not create %s", dir);
        return FALSE;
    }
    if (!g_key_file_save_to_file(kf, path, &err)) {
        g_warning("Could not save %s: %s", path, err->message);
        return FALSE;
    }
    return TRUE;
}

static int
get_int(GKeyFile *kf, const char *group, const char *key, int fallback)
{
    g_autoptr(GError) err = NULL;
    int v = g_key_file_get_integer(kf, group, key, &err);
    return err ? fallback : v;
}

static gint64
get_int64(GKeyFile *kf, const char *group, const char *key, gint64 fallback)
{
    g_autoptr(GError) err = NULL;
    gint64 v = g_key_file_get_int64(kf, group, key, &err);
    return err ? fallback : v;
}

GPtrArray *
storage_load_challenges(void)
{
    GPtrArray *list = g_ptr_array_new_with_free_func(challenge_free);
    g_autofree char *path = challenges_path();
    g_autoptr(GKeyFile) kf = g_key_file_new();

    if (!g_key_file_load_from_file(kf, path, G_KEY_FILE_NONE, NULL))
        return list;

    gsize n_groups = 0;
    g_auto(GStrv) groups = g_key_file_get_groups(kf, &n_groups);
    for (gsize i = 0; i < n_groups; i++) {
        const char *g = groups[i];
        if (!g_str_has_prefix(g, "challenge:"))
            continue;

        Challenge *c = challenge_new(get_int(kf, g, "kind", KIND_BOWLS),
                                     get_int(kf, g, "bowl", BOWL_PIPE),
                                     get_int(kf, g, "substance", SUBSTANCE_WEED),
                                     get_int(kf, g, "goal", 5));
        g_free(c->id);
        c->id = g_strdup(g + strlen("challenge:"));
        c->title = g_key_file_get_string(kf, g, "title", NULL);
        if (!c->title || !*c->title) {
            g_free(c->title);
            c->title = challenge_default_title(c);
        }
        {
            g_autoptr(GError) err = NULL;
            gint64 created = g_key_file_get_int64(kf, g, "created", &err);
            if (!err)
                c->created = created;
        }

        c->sw_accum_ms   = MAX(get_int64(kf, g, "stopwatch_ms", 0), 0);
        c->sw_started_us = MAX(get_int64(kf, g, "stopwatch_started_us", 0), 0);
        c->completed_ms  = get_int64(kf, g, "completed_ms", -1);

        gsize n_names = 0, n_counts = 0, n_finish = 0;
        g_auto(GStrv) names = g_key_file_get_string_list(kf, g, "names", &n_names, NULL);
        g_autofree int *counts = g_key_file_get_integer_list(kf, g, "counts", &n_counts, NULL);
        g_auto(GStrv) finish = g_key_file_get_string_list(kf, g, "finish_ms", &n_finish, NULL);
        for (gsize k = 0; k < n_names; k++) {
            int count = (counts && k < n_counts) ? counts[k] : 0;
            Participant *p = participant_new(names[k], count);
            if (finish && k < n_finish)
                p->finish_ms = g_ascii_strtoll(finish[k], NULL, 10);
            g_ptr_array_add(c->people, p);
        }
        g_ptr_array_add(list, c);
    }
    return list;
}

gboolean
storage_save_challenges(GPtrArray *list)
{
    g_autofree char *path = challenges_path();
    g_autoptr(GKeyFile) kf = g_key_file_new();

    g_key_file_set_integer(kf, "meta", "version", 1);
    for (guint i = 0; i < list->len; i++) {
        Challenge *c = g_ptr_array_index(list, i);
        g_autofree char *g = g_strconcat("challenge:", c->id, NULL);

        g_key_file_set_string(kf, g, "title", c->title ? c->title : "");
        g_key_file_set_integer(kf, g, "kind", c->kind);
        g_key_file_set_integer(kf, g, "bowl", c->bowl);
        g_key_file_set_integer(kf, g, "substance", c->substance);
        g_key_file_set_integer(kf, g, "goal", c->goal);
        g_key_file_set_int64(kf, g, "created", c->created);
        g_key_file_set_int64(kf, g, "stopwatch_ms", c->sw_accum_ms);
        g_key_file_set_int64(kf, g, "stopwatch_started_us", c->sw_started_us);
        g_key_file_set_int64(kf, g, "completed_ms", c->completed_ms);

        guint n = c->people->len;
        const char **names = g_new0(const char *, n + 1);
        int *counts = g_new0(int, n + 1);
        char **finish = g_new0(char *, n + 1);
        for (guint k = 0; k < n; k++) {
            Participant *p = g_ptr_array_index(c->people, k);
            names[k]  = p->name;
            counts[k] = p->count;
            finish[k] = g_strdup_printf("%" G_GINT64_FORMAT, p->finish_ms);
        }
        g_key_file_set_string_list(kf, g, "names", names, n);
        g_key_file_set_integer_list(kf, g, "counts", counts, n);
        g_key_file_set_string_list(kf, g, "finish_ms", (const char *const *)finish, n);
        g_free(names);
        g_free(counts);
        g_strfreev(finish);
    }
    return save_keyfile(kf, path);
}

void
storage_load_settings(Settings *s)
{
    g_autofree char *path = settings_path();
    g_autoptr(GKeyFile) kf = g_key_file_new();

    s->theme          = THEME_BLACK;
    s->confirm_delete = TRUE;
    s->newest_first   = TRUE;

    if (!g_key_file_load_from_file(kf, path, G_KEY_FILE_NONE, NULL))
        return;

    s->theme          = CLAMP(get_int(kf, "settings", "theme", THEME_BLACK), 0, THEME_COUNT - 1);
    s->confirm_delete = get_int(kf, "settings", "confirm_delete", 1) != 0;
    s->newest_first   = get_int(kf, "settings", "newest_first", 1) != 0;
}

gboolean
storage_save_settings(const Settings *s)
{
    g_autofree char *path = settings_path();
    g_autoptr(GKeyFile) kf = g_key_file_new();

    g_key_file_set_integer(kf, "settings", "theme", s->theme);
    g_key_file_set_integer(kf, "settings", "confirm_delete", s->confirm_delete ? 1 : 0);
    g_key_file_set_integer(kf, "settings", "newest_first", s->newest_first ? 1 : 0);
    return save_keyfile(kf, path);
}
