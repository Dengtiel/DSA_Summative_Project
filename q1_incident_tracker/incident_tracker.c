/*
 * Q1: Emergency Dispatch Incident Tracker
 * Uses a doubly linked list (circular buffer of max 25 incidents)
 * Supports live monitoring with navigation
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>

#define MAX_INCIDENTS 25
#define MSG_LEN 128
#define TIME_LEN 20

/* ─── Node ─────────────────────────────────────────────────────────────── */
typedef struct Incident {
    int             id;
    char            timestamp[TIME_LEN];
    char            source[32];   /* AMBULANCE / POLICE / FIRE */
    char            message[MSG_LEN];
    struct Incident *prev;
    struct Incident *next;
} Incident;

/* ─── Tracker ───────────────────────────────────────────────────────────── */
typedef struct {
    Incident *head;      /* oldest */
    Incident *tail;      /* newest */
    Incident *current;   /* active pointer */
    int       count;
    int       next_id;
} Tracker;

/* ─── Live-monitoring globals ───────────────────────────────────────────── */
static Tracker         tracker;
static int             live_mode    = 0;
static int             quit_flag    = 0;
static pthread_mutex_t lock         = PTHREAD_MUTEX_INITIALIZER;
static pthread_t       live_thread;

/* ─── Helpers ────────────────────────────────────────────────────────────── */
static void get_timestamp(char *buf, size_t len)
{
    time_t     t  = time(NULL);
    struct tm *tm = localtime(&t);
    strftime(buf, len, "%Y-%m-%d %H:%M:%S", tm);
}

static const char *random_source(void)
{
    static const char *src[] = {"AMBULANCE", "POLICE", "FIRE"};
    return src[rand() % 3];
}

static const char *random_message(void)
{
    static const char *msgs[] = {
        "Road accident on Main St",
        "Structure fire at Warehouse 7",
        "Medical emergency - cardiac arrest",
        "Robbery in progress at Central Bank",
        "Chemical spill on Highway 4",
        "Missing person reported near River Park",
        "Explosion at industrial plant",
        "Flood alert - downtown area",
        "Power outage - 500 homes affected",
        "Multi-vehicle crash on Bypass Rd"
    };
    return msgs[rand() % 10];
}

/* ─── Core DLL operations ───────────────────────────────────────────────── */
static void tracker_init(Tracker *t)
{
    t->head    = NULL;
    t->tail    = NULL;
    t->current = NULL;
    t->count   = 0;
    t->next_id = 1;
}

static void add_incident(Tracker *t, const char *source, const char *message)
{
    /* If at capacity, drop oldest */
    if (t->count == MAX_INCIDENTS) {
        Incident *old = t->head;
        if (t->current == old)          /* advance current if pointing at old */
            t->current = old->next;
        t->head = old->next;
        if (t->head) t->head->prev = NULL;
        else         t->tail = NULL;
        free(old);
        t->count--;
    }

    Incident *node = malloc(sizeof(Incident));
    if (!node) { perror("malloc"); return; }

    node->id   = t->next_id++;
    node->prev = t->tail;
    node->next = NULL;
    get_timestamp(node->timestamp, TIME_LEN);
    strncpy(node->source,  source,  sizeof(node->source)  - 1);
    strncpy(node->message, message, sizeof(node->message) - 1);
    node->source[sizeof(node->source)   - 1] = '\0';
    node->message[sizeof(node->message) - 1] = '\0';

    if (t->tail) t->tail->next = node;
    t->tail = node;
    if (!t->head) t->head = node;

    /* If no current position yet, set to newest */
    if (!t->current) t->current = node;

    t->count++;
}

static void print_incident(const Incident *inc)
{
    printf("\n┌─────────────────────────────────────────────────────┐\n");
    printf("│ Incident #%-4d  [%s]                 │\n",
           inc->id, inc->timestamp);
    printf("│ Source  : %-42s │\n", inc->source);
    printf("│ Message : %-42s │\n", inc->message);
    printf("└─────────────────────────────────────────────────────┘\n");
}

static void delete_all(Tracker *t)
{
    Incident *cur = t->head;
    while (cur) {
        Incident *next = cur->next;
        free(cur);
        cur = next;
    }
    t->head = t->tail = t->current = NULL;
    t->count = 0;
}

/* ─── Live-monitoring thread ────────────────────────────────────────────── */
static void *live_worker(void *arg)
{
    (void)arg;
    while (!quit_flag) {
        sleep(3);   /* new incident every 3 seconds */
        pthread_mutex_lock(&lock);
        if (live_mode && !quit_flag) {
            add_incident(&tracker, random_source(), random_message());
            printf("\n[LIVE] New incident added (#%d). Press Enter to refresh.\n",
                   tracker.tail->id);
        }
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

/* ─── Save session ──────────────────────────────────────────────────────── */
static void save_session(const Tracker *t)
{
    FILE *fp = fopen("session.log", "w");
    if (!fp) { perror("fopen"); return; }
    fprintf(fp, "=== Emergency Dispatch Session Log ===\n");
    Incident *cur = t->head;
    while (cur) {
        fprintf(fp, "[#%d] %s | %s | %s\n",
                cur->id, cur->timestamp, cur->source, cur->message);
        cur = cur->next;
    }
    fclose(fp);
    printf("Session saved to session.log\n");
}

/* ─── Menu ──────────────────────────────────────────────────────────────── */
static void print_menu(void)
{
    printf("\n Commands: [f]orward  [b]ack  [l]ive-on  [s]top-live  [d]elete-all  [q]uit\n > ");
    fflush(stdout);
}

/* ─── Main ──────────────────────────────────────────────────────────────── */
int main(void)
{
    srand((unsigned)time(NULL));
    tracker_init(&tracker);

    /* Seed with initial incidents */
    const char *seeds[][2] = {
        {"AMBULANCE", "Cardiac arrest at Market Square"},
        {"POLICE",    "Armed robbery at City Mall"},
        {"FIRE",      "Kitchen fire at 14 Oak Avenue"},
        {"AMBULANCE", "Pedestrian hit by vehicle on Ring Rd"},
        {"POLICE",    "Domestic disturbance at Apt 3B"},
    };
    for (int i = 0; i < 5; i++)
        add_incident(&tracker, seeds[i][0], seeds[i][1]);

    /* Start live thread (idle until live_mode=1) */
    pthread_create(&live_thread, NULL, live_worker, NULL);

    printf("=== Emergency Dispatch Incident Tracker ===\n");
    printf("Loaded %d incidents. Active pointer at oldest.\n", tracker.count);
    tracker.current = tracker.head;     /* start at oldest */

    char cmd;
    while (1) {
        print_menu();
        if (scanf(" %c", &cmd) != 1) break;

        pthread_mutex_lock(&lock);
        switch (cmd) {
        case 'f':
            if (tracker.current && tracker.current->next) {
                tracker.current = tracker.current->next;
                print_incident(tracker.current);
            } else {
                printf("  [INFO] Already at newest incident.\n");
            }
            break;

        case 'b':
            if (tracker.current && tracker.current->prev) {
                tracker.current = tracker.current->prev;
                print_incident(tracker.current);
            } else {
                printf("  [INFO] Already at oldest incident.\n");
            }
            break;

        case 'l':
            live_mode = 1;
            printf("  [LIVE] Live monitoring ENABLED.\n");
            if (tracker.current)
                print_incident(tracker.current);
            break;

        case 's':
            live_mode = 0;
            printf("  [LIVE] Live monitoring STOPPED.\n");
            break;

        case 'd':
            delete_all(&tracker);
            printf("  [INFO] All incidents deleted.\n");
            break;

        case 'q':
            save_session(&tracker);
            quit_flag = 1;
            live_mode = 0;
            pthread_mutex_unlock(&lock);
            pthread_join(live_thread, NULL);
            delete_all(&tracker);
            printf("Goodbye.\n");
            return 0;

        default:
            printf("  Unknown command '%c'.\n", cmd);
        }
        pthread_mutex_unlock(&lock);
    }

    quit_flag = 1;
    pthread_join(live_thread, NULL);
    delete_all(&tracker);
    return 0;
}