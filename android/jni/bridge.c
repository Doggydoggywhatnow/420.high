/* JNI bridge: the Android UI calls into the same model.c the desktop app uses.
 * Strings cross as UTF-8 byte arrays (JNI's own strings can't hold emoji). */
#include <jni.h>
#include <string.h>
#include "model.h"

static GPtrArray *list;
static Settings settings;

#define FN(ret, name) JNIEXPORT ret JNICALL Java_io_github_doggydoggywhatnow_high420_Core_##name

static char *
str(JNIEnv *env, jbyteArray a)
{
    jsize n = (*env)->GetArrayLength(env, a);
    char *s = g_malloc0(n + 1);
    (*env)->GetByteArrayRegion(env, a, 0, n, (jbyte *)s);
    return s;
}

static Challenge *
find(JNIEnv *env, jbyteArray id, guint *index)
{
    g_autofree char *s = str(env, id);
    for (guint i = 0; list && i < list->len; i++) {
        Challenge *c = g_ptr_array_index(list, i);
        if (strcmp(c->id, s) == 0) {
            if (index)
                *index = i;
            return c;
        }
    }
    return NULL;
}

static void save(void) { storage_save_challenges(list); }

FN(void, init)(JNIEnv *env, jclass cls, jbyteArray dir)
{
    (void)cls;
    if (list)
        return;
    g_autofree char *d = str(env, dir);
    g_setenv("XDG_DATA_HOME", d, TRUE);   /* must happen before GLib looks them up */
    g_setenv("XDG_CONFIG_HOME", d, TRUE);
    storage_load_settings(&settings);
    list = storage_load_challenges();
}

static void
json_string(GString *o, const char *s)
{
    g_string_append_c(o, '"');
    for (; s && *s; s++) {
        unsigned char ch = *s;
        if (ch == '"' || ch == '\\')
            g_string_append_printf(o, "\\%c", ch);
        else if (ch < 0x20)
            g_string_append_printf(o, "\\u%04x", ch);
        else
            g_string_append_c(o, ch);
    }
    g_string_append_c(o, '"');
}

FN(jbyteArray, snapshot)(JNIEnv *env, jclass cls)
{
    (void)cls;
    GString *o = g_string_new(NULL);
    g_string_append_printf(o, "{\"theme\":%d,\"confirmDelete\":%s,\"newestFirst\":%s,\"challenges\":[",
                           settings.theme, settings.confirm_delete ? "true" : "false",
                           settings.newest_first ? "true" : "false");
    for (guint i = 0; i < list->len; i++) {
        Challenge *c = g_ptr_array_index(list, i);
        g_autofree char *unit = challenge_unit(c, c->goal);
        g_autofree char *status = challenge_status(c);
        g_string_append(o, i ? ",{\"id\":" : "{\"id\":");
        json_string(o, c->id);
        g_string_append(o, ",\"title\":");
        json_string(o, c->title);
        g_string_append(o, ",\"tag\":");
        json_string(o, challenge_tag(c));
        g_string_append(o, ",\"unit\":");
        json_string(o, unit);
        g_string_append(o, ",\"status\":");
        json_string(o, status);
        g_string_append_printf(o, ",\"goal\":%d,\"running\":%s,\"elapsed\":%" G_GINT64_FORMAT
                               ",\"completed\":%" G_GINT64_FORMAT ",\"people\":[",
                               c->goal, challenge_is_running(c) ? "true" : "false",
                               challenge_elapsed_ms(c), c->completed_ms);
        for (guint k = 0; k < c->people->len; k++) {
            Participant *p = g_ptr_array_index(c->people, k);
            g_string_append(o, k ? ",{\"name\":" : "{\"name\":");
            json_string(o, p->name);
            g_string_append_printf(o, ",\"count\":%d,\"finish\":%" G_GINT64_FORMAT "}",
                                   p->count, p->finish_ms);
        }
        g_string_append(o, "]}");
    }
    g_string_append(o, "]}");

    jbyteArray out = (*env)->NewByteArray(env, o->len);
    (*env)->SetByteArrayRegion(env, out, 0, o->len, (const jbyte *)o->str);
    g_string_free(o, TRUE);
    return out;
}

FN(void, create)(JNIEnv *env, jclass cls, jint kind, jint bowl, jint substance, jint goal,
                 jbyteArray title, jbyteArray people)
{
    (void)cls;
    Challenge *c = challenge_new(kind, bowl, substance, goal);
    g_autofree char *names = str(env, people);
    g_autofree char *t = g_strstrip(str(env, title));
    challenge_add_people_from_text(c, names);
    if (c->people->len == 0)
        challenge_add_person(c, "You");
    c->title = *t ? g_strdup(t) : challenge_default_title(c);
    g_ptr_array_add(list, c);
    save();
}

FN(void, count)(JNIEnv *env, jclass cls, jbyteArray id, jint person, jint delta)
{
    (void)cls;
    Challenge *c = find(env, id, NULL);
    if (!c || person < 0 || person >= (jint)c->people->len)
        return;
    Participant *p = g_ptr_array_index(c->people, person);
    if (delta > 0 && !challenge_is_running(c) && challenge_elapsed_ms(c) == 0 && c->completed_ms < 0)
        challenge_sw_start(c);
    p->count = CLAMP(p->count + delta, 0, 9999);
    challenge_update_progress(c);
    save();
}

FN(void, addPeople)(JNIEnv *env, jclass cls, jbyteArray id, jbyteArray text)
{
    (void)cls;
    Challenge *c = find(env, id, NULL);
    if (!c)
        return;
    g_autofree char *names = str(env, text);
    challenge_add_people_from_text(c, names);
    challenge_update_progress(c);
    save();
}

FN(void, removePerson)(JNIEnv *env, jclass cls, jbyteArray id, jint person)
{
    (void)cls;
    Challenge *c = find(env, id, NULL);
    if (!c || person < 0 || person >= (jint)c->people->len)
        return;
    g_ptr_array_remove_index(c->people, person);
    challenge_update_progress(c);
    save();
}

FN(void, stopwatch)(JNIEnv *env, jclass cls, jbyteArray id, jboolean reset)
{
    (void)cls;
    Challenge *c = find(env, id, NULL);
    if (!c)
        return;
    if (reset)
        challenge_sw_reset(c);
    else if (challenge_is_running(c))
        challenge_sw_pause(c);
    else
        challenge_sw_start(c);
    save();
}

FN(void, delete)(JNIEnv *env, jclass cls, jbyteArray id)
{
    (void)cls;
    guint i = 0;
    if (find(env, id, &i)) {
        g_ptr_array_remove_index(list, i);
        save();
    }
}

FN(void, deleteAll)(JNIEnv *env, jclass cls)
{
    (void)env; (void)cls;
    g_ptr_array_set_size(list, 0);
    save();
}

FN(void, settings)(JNIEnv *env, jclass cls, jint theme, jboolean confirm, jboolean newest)
{
    (void)env; (void)cls;
    settings.theme = CLAMP(theme, 0, THEME_COUNT - 1);
    settings.confirm_delete = confirm;
    settings.newest_first = newest;
    storage_save_settings(&settings);
}
