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
    char *name;
    int   count;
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
