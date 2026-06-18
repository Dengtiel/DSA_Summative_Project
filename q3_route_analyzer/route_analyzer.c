/*
 * Q3: Airline Route Relationship Analyzer
 * Directed graph with adjacency list + adjacency matrix display
 * Dynamic: add/remove airports & routes
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_AIRPORTS 20
#define CODE_LEN      8

/* ─── Adjacency list edge ───────────────────────────────────────────────── */
typedef struct Edge {
    int          dest;
    struct Edge *next;
} Edge;

/* ─── Graph ─────────────────────────────────────────────────────────────── */
typedef struct {
    char  codes[MAX_AIRPORTS][CODE_LEN];   /* airport codes */
    Edge *adj[MAX_AIRPORTS];               /* outgoing edges */
    int   count;
} Graph;

/* ─── Helpers ────────────────────────────────────────────────────────────── */
static int find_airport(const Graph *g, const char *code)
{
    for (int i = 0; i < g->count; i++)
        if (strcmp(g->codes[i], code) == 0) return i;
    return -1;
}

static int add_airport(Graph *g, const char *code)
{
    if (g->count >= MAX_AIRPORTS) {
        printf("  [ERR] Max airports reached.\n");
        return -1;
    }
    int idx = find_airport(g, code);
    if (idx >= 0) return idx;          /* already exists */
    strncpy(g->codes[g->count], code, CODE_LEN - 1);
    g->adj[g->count] = NULL;
    return g->count++;
}

static void add_route(Graph *g, const char *from, const char *to)
{
    int src = add_airport(g, from);
    int dst = add_airport(g, to);
    if (src < 0 || dst < 0) return;
    /* check duplicate */
    for (Edge *e = g->adj[src]; e; e = e->next)
        if (e->dest == dst) return;
    Edge *ne = malloc(sizeof(Edge));
    ne->dest = dst; ne->next = g->adj[src];
    g->adj[src] = ne;
    printf("  Route %s → %s added.\n", from, to);
}

static void remove_route(Graph *g, const char *from, const char *to)
{
    int src = find_airport(g, from);
    int dst = find_airport(g, to);
    if (src < 0 || dst < 0) { printf("  [ERR] Airport not found.\n"); return; }
    Edge **pp = &g->adj[src];
    while (*pp) {
        if ((*pp)->dest == dst) {
            Edge *del = *pp;
            *pp = del->next;
            free(del);
            printf("  Route %s → %s removed.\n", from, to);
            return;
        }
        pp = &(*pp)->next;
    }
    printf("  [INFO] Route not found.\n");
}

static void remove_airport(Graph *g, const char *code)
{
    int idx = find_airport(g, code);
    if (idx < 0) { printf("  [ERR] Airport %s not found.\n", code); return; }
    /* free its outgoing edges */
    Edge *e = g->adj[idx]; while (e) { Edge *nx = e->next; free(e); e = nx; }
    /* remove incoming edges from all others */
    for (int i = 0; i < g->count; i++) {
        if (i == idx) continue;
        Edge **pp = &g->adj[i];
        while (*pp) {
            if ((*pp)->dest == idx) {
                Edge *del = *pp; *pp = del->next; free(del);
            } else {
                /* fix index references above idx */
                if ((*pp)->dest > idx) (*pp)->dest--;
                pp = &(*pp)->next;
            }
        }
    }
    /* shift arrays */
    for (int i = idx; i < g->count - 1; i++) {
        strncpy(g->codes[i], g->codes[i+1], CODE_LEN);
        g->adj[i] = g->adj[i+1];
    }
    g->count--;
    printf("  Airport %s removed.\n", code);
}

static void query_airport(const Graph *g, const char *code)
{
    int idx = find_airport(g, code);
    if (idx < 0) { printf("  [ERR] Airport %s not found.\n", code); return; }

    printf("\n  Airport: %s\n", code);
    printf("  Outgoing (reachable directly):\n");
    int found = 0;
    for (Edge *e = g->adj[idx]; e; e = e->next) {
        printf("    → %s\n", g->codes[e->dest]);
        found = 1;
    }
    if (!found) printf("    (none)\n");

    printf("  Incoming (direct flights into %s):\n", code);
    found = 0;
    for (int i = 0; i < g->count; i++) {
        for (Edge *e = g->adj[i]; e; e = e->next) {
            if (e->dest == idx) { printf("    ← %s\n", g->codes[i]); found = 1; }
        }
    }
    if (!found) printf("    (none)\n");
}

static void print_matrix(const Graph *g)
{
    printf("\n  Adjacency Matrix (%d airports):\n\n       ", g->count);
    for (int j = 0; j < g->count; j++) printf("%-5s", g->codes[j]);
    printf("\n");
    for (int i = 0; i < g->count; i++) {
        printf("  %-5s", g->codes[i]);
        for (int j = 0; j < g->count; j++) {
            int has = 0;
            for (Edge *e = g->adj[i]; e; e = e->next)
                if (e->dest == j) { has = 1; break; }
            printf("%-5d", has);
        }
        printf("\n");
    }
}

static void list_airports(const Graph *g)
{
    printf("\n  Registered airports (%d):\n", g->count);
    for (int i = 0; i < g->count; i++) printf("    [%d] %s\n", i, g->codes[i]);
}

static void graph_free(Graph *g)
{
    for (int i = 0; i < g->count; i++) {
        Edge *e = g->adj[i];
        while (e) { Edge *nx = e->next; free(e); e = nx; }
        g->adj[i] = NULL;
    }
}

/* ─── Main ──────────────────────────────────────────────────────────────── */
int main(void)
{
    Graph g; memset(&g, 0, sizeof(g));

    /* Seed sample routes */
    add_route(&g, "KGL", "NBO");
    add_route(&g, "KGL", "EBB");
    add_route(&g, "NBO", "JNB");
    add_route(&g, "EBB", "ADD");
    add_route(&g, "ADD", "CAI");
    add_route(&g, "JNB", "CPT");

    printf("\n=== Airline Route Relationship Analyzer ===\n");

    int choice;
    char a1[CODE_LEN], a2[CODE_LEN];
    while (1) {
        printf("\n  1. Query airport\n"
               "  2. Add airport\n"
               "  3. Remove airport\n"
               "  4. Add route\n"
               "  5. Remove route\n"
               "  6. Show adjacency matrix\n"
               "  7. List all airports\n"
               "  0. Exit\n"
               "  Choice: ");
        if (scanf("%d", &choice) != 1) break;

        switch (choice) {
        case 1:
            printf("  Airport code: "); scanf("%7s", a1);
            query_airport(&g, a1);
            break;
        case 2:
            printf("  Airport code: "); scanf("%7s", a1);
            add_airport(&g, a1);
            printf("  Airport %s registered.\n", a1);
            break;
        case 3:
            printf("  Airport code: "); scanf("%7s", a1);
            remove_airport(&g, a1);
            break;
        case 4:
            printf("  From: "); scanf("%7s", a1);
            printf("  To:   "); scanf("%7s", a2);
            add_route(&g, a1, a2);
            break;
        case 5:
            printf("  From: "); scanf("%7s", a1);
            printf("  To:   "); scanf("%7s", a2);
            remove_route(&g, a1, a2);
            break;
        case 6:
            print_matrix(&g);
            break;
        case 7:
            list_airports(&g);
            break;
        case 0:
            graph_free(&g);
            printf("Goodbye.\n");
            return 0;
        default:
            printf("  Invalid choice.\n");
        }
    }
    graph_free(&g);
    return 0;
}