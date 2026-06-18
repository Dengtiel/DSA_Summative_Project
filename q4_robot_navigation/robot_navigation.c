/*
 * Q4: Campus Delivery Robot Navigation
 * Undirected weighted graph + Dijkstra's algorithm
 * Finds shortest path from any building to Dormitory
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#define MAX_NODES 20
#define NAME_LEN  32
#define INF       INT_MAX

/* ─── Graph ─────────────────────────────────────────────────────────────── */
typedef struct {
    char names[MAX_NODES][NAME_LEN];
    int  adj[MAX_NODES][MAX_NODES];   /* weight matrix, 0 = no edge */
    int  count;
} WGraph;

static int find_node(const WGraph *g, const char *name)
{
    for (int i = 0; i < g->count; i++)
        if (strcmp(g->names[i], name) == 0) return i;
    return -1;
}

static int add_node(WGraph *g, const char *name)
{
    int idx = find_node(g, name);
    if (idx >= 0) return idx;
    if (g->count >= MAX_NODES) { printf("[ERR] Max nodes.\n"); return -1; }
    strncpy(g->names[g->count], name, NAME_LEN - 1);
    g->names[g->count][NAME_LEN - 1] = '\0';
    return g->count++;
}

static void add_edge(WGraph *g, const char *u, const char *v, int w)
{
    int a = add_node(g, u);
    int b = add_node(g, v);
    if (a < 0 || b < 0) return;
    g->adj[a][b] = w;
    g->adj[b][a] = w;   /* undirected */
}

/* ─── Dijkstra ───────────────────────────────────────────────────────────── */
static void dijkstra(const WGraph *g, int src, int *dist, int *prev)
{
    int visited[MAX_NODES] = {0};

    for (int i = 0; i < g->count; i++) {
        dist[i] = INF;
        prev[i] = -1;
    }
    dist[src] = 0;

    for (int iter = 0; iter < g->count; iter++) {
        /* pick unvisited node with minimum distance */
        int u = -1;
        for (int i = 0; i < g->count; i++)
            if (!visited[i] && (u == -1 || dist[i] < dist[u])) u = i;
        if (u == -1 || dist[u] == INF) break;
        visited[u] = 1;

        for (int v = 0; v < g->count; v++) {
            int w = g->adj[u][v];
            if (w > 0 && !visited[v]) {
                long nd = (long)dist[u] + w;
                if (nd < dist[v]) {
                    dist[v] = (int)nd;
                    prev[v] = u;
                }
            }
        }
    }
}

static void print_path(const WGraph *g, int *prev, int dst)
{
    if (dst == -1) return;
    if (prev[dst] == -1) { printf("%s", g->names[dst]); return; }
    print_path(g, prev, prev[dst]);
    printf(" → %s", g->names[dst]);
}

/* ─── Main ──────────────────────────────────────────────────────────────── */
int main(void)
{
    WGraph g; memset(&g, 0, sizeof(g));

    /* Build campus network */
    add_edge(&g, "Library",          "Cafeteria",       6);
    add_edge(&g, "Library",          "Engineering",    15);
    add_edge(&g, "Cafeteria",        "Science Block",   4);
    add_edge(&g, "Science Block",    "Dormitory",       8);
    add_edge(&g, "Engineering",      "Administration",  5);
    add_edge(&g, "Administration",   "Dormitory",       3);
    add_edge(&g, "Cafeteria",        "Charging Station",2);
    add_edge(&g, "Charging Station", "Administration",  4);

    printf("=== Campus Delivery Robot Navigation ===\n");
    printf("Buildings:\n");
    for (int i = 0; i < g.count; i++)
        printf("  [%d] %s\n", i, g.names[i]);

    int dst_idx = find_node(&g, "Dormitory");
    if (dst_idx < 0) { printf("[ERR] Dormitory not in graph.\n"); return 1; }

    while (1) {
        printf("\nEnter starting building (or 'quit'): ");
        char input[NAME_LEN];
        if (!fgets(input, sizeof(input), stdin)) break;
        input[strcspn(input, "\r\n")] = '\0';
        if (strlen(input) == 0) continue;
        if (strcmp(input, "quit") == 0) break;

        int src = find_node(&g, input);
        if (src < 0) {
            printf("  [ERR] Building '%s' not found. Please check the list above.\n",
                   input);
            continue;
        }
        if (src == dst_idx) {
            printf("  Robot is already at Dormitory!\n");
            continue;
        }

        int dist[MAX_NODES], prev[MAX_NODES];
        dijkstra(&g, src, dist, prev);

        if (dist[dst_idx] == INF) {
            printf("  [INFO] No path from %s to Dormitory.\n", input);
        } else {
            printf("\n  Shortest path:  ");
            print_path(&g, prev, dst_idx);
            printf("\n  Total distance: %d units\n", dist[dst_idx]);
        }
    }

    printf("Goodbye.\n");
    return 0;
}