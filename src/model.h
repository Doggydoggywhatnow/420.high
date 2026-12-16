/* 420.high - challenge data model and persistence */
#ifndef HIGH420_MODEL_H
#define HIGH420_MODEL_H

#include <glib.h>

typedef enum {
    KIND_BOWLS = 0,
    KIND_JOINTS,
    KIND_CIGARETTES,
    KIND_COUNT
} ChallengeKind;

typedef enum {
    BOWL_PIPE = 0,
    BOWL_BONG,
    BOWL_COUNT
} BowlType;

typedef enum {
    SUBSTANCE_WEED = 0,
    SUBSTANCE_TOBACCO,
    SUBSTANCE_COUNT
} Substance;

typedef enum {
    THEME_BLACK = 0,
    THEME_WHITE,
    THEME_GREEN,
    THEME_COUNT
} ThemeId;

typedef struct {
    char  *name;
    int    count;
    gint64 finish_ms;   /* stopwatch time when the goal was reached, -1 = not yet */
} Participant;

typedef struct {
    char         *id;
    char         *title;
    ChallengeKind kind;
    BowlType      bowl;       /* only meaningful for KIND_BOWLS */
    Substance     substance;  /* only meaningful for KIND_BOWLS */
    int           goal;       /* target per participant */
    gint64        created;    /* unix seconds */
    GPtrArray    *people;     /* Participant* (owned) */

    /* Stopwatch. Uses wall-clock time so it keeps running while the app is closed. */
    gint64        sw_accum_ms;    /* time collected before the current run */
    gint64        sw_started_us;  /* g_get_real_time() when started, 0 = not running */
    gint64        completed_ms;   /* time when everyone reached the goal, -1 = not yet */
} Challenge;

typedef struct {
    ThemeId  theme;
    gboolean confirm_delete;
    gboolean newest_first;
} Settings;

/* Participants */
Participant *participant_new(const char *name, int count);
void         participant_free(gpointer p);

/* Challenges */
Challenge *challenge_new(ChallengeKind kind, BowlType bowl, Substance sub, int goal);
void       challenge_free(gpointer c);
void       challenge_add_person(Challenge *c, const char *name);
void       challenge_add_people_from_text(Challenge *c, const char *text);
int        challenge_total(const Challenge *c);

/* Stopwatch */
gint64   challenge_elapsed_ms(const Challenge *c);
gboolean challenge_is_running(const Challenge *c);
gboolean challenge_is_complete(const Challenge *c);
void     challenge_sw_start(Challenge *c);
void     challenge_sw_pause(Challenge *c);
void     challenge_sw_reset(Challenge *c);   /* also clears recorded finish times */
/* Record/clear finish times after counts or people change; stops the
 * stopwatch once everyone has reached the goal. */
void     challenge_update_progress(Challenge *c);
char    *format_duration(gint64 ms);         /* "4:07" or "1:02:33" */

/* Human-readable text (caller frees results) */
char       *challenge_unit(const Challenge *c, int n);   /* "bong bowl" / "joints" ... */
char       *challenge_default_title(const Challenge *c); /* "5 Weed Bong Bowls" */
char       *challenge_status(const Challenge *c);        /* "Sam leads · 12 bowls total" */
const char *challenge_tag(const Challenge *c);           /* "WEED · BONG" */

/* Persistence */
const char *storage_dir(void);
GPtrArray  *storage_load_challenges(void);           /* Challenge* (owned) */
gboolean    storage_save_challenges(GPtrArray *list);
void        storage_load_settings(Settings *s);
gboolean    storage_save_settings(const Settings *s);

#endif
