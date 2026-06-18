/*
 * Q2: Secure Maintenance Procedure Validator
 * - Loads approved procedures from file into a BST
 * - Exact match → approve
 * - Similar match → suggest closest (edit-distance)
 * - Unknown → log to audit.log
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#define MAX_PROCEDURES 50
#define MAX_LEN        64

/* ─── BST Node ──────────────────────────────────────────────────────────── */
typedef struct BSTNode {
    char            procedure[MAX_LEN];
    struct BSTNode *left;
    struct BSTNode *right;
} BSTNode;

/* ─── BST operations ────────────────────────────────────────────────────── */
static BSTNode *new_node(const char *proc)
{
    BSTNode *n = malloc(sizeof(BSTNode));
    if (!n) { perror("malloc"); exit(1); }
    strncpy(n->procedure, proc, MAX_LEN - 1);
    n->procedure[MAX_LEN - 1] = '\0';
    n->left = n->right = NULL;
    return n;
}

static BSTNode *bst_insert(BSTNode *root, const char *proc)
{
    if (!root) return new_node(proc);
    int cmp = strcmp(proc, root->procedure);
    if      (cmp < 0) root->left  = bst_insert(root->left,  proc);
    else if (cmp > 0) root->right = bst_insert(root->right, proc);
    /* duplicate: ignore */
    return root;
}

static int bst_search(BSTNode *root, const char *proc)
{
    if (!root) return 0;
    int cmp = strcmp(proc, root->procedure);
    if      (cmp == 0) return 1;
    else if (cmp < 0)  return bst_search(root->left,  proc);
    else               return bst_search(root->right, proc);
}

static void bst_free(BSTNode *root)
{
    if (!root) return;
    bst_free(root->left);
    bst_free(root->right);
    free(root);
}

/* Collect all BST values into an array (in-order) */
static void bst_collect(BSTNode *root, char arr[][MAX_LEN], int *idx)
{
    if (!root || *idx >= MAX_PROCEDURES) return;
    bst_collect(root->left,  arr, idx);
    strncpy(arr[(*idx)++], root->procedure, MAX_LEN - 1);
    bst_collect(root->right, arr, idx);
}

/* ─── Edit distance (Levenshtein) ────────────────────────────────────────── */
static int min3(int a, int b, int c)
{
    int m = a < b ? a : b;
    return m < c ? m : c;
}

static int edit_distance(const char *s, const char *t)
{
    int ls = (int)strlen(s), lt = (int)strlen(t);
    /* simple 2-row DP */
    int *prev = calloc(lt + 1, sizeof(int));
    int *curr = calloc(lt + 1, sizeof(int));
    for (int j = 0; j <= lt; j++) prev[j] = j;
    for (int i = 1; i <= ls; i++) {
        curr[0] = i;
        for (int j = 1; j <= lt; j++) {
            int cost = (s[i-1] == t[j-1]) ? 0 : 1;
            curr[j] = min3(curr[j-1] + 1, prev[j] + 1, prev[j-1] + cost);
        }
        int *tmp = prev; prev = curr; curr = tmp;
    }
    int result = prev[lt];
    free(prev); free(curr);
    return result;
}

/* ─── Audit log ─────────────────────────────────────────────────────────── */
static void log_audit(const char *proc)
{
    FILE *fp = fopen("audit.log", "a");
    if (!fp) { perror("fopen audit.log"); return; }
    time_t t   = time(NULL);
    struct tm *tm = localtime(&t);
    char ts[32];
    strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", tm);
    fprintf(fp, "[%s] REJECTED: %s\n", ts, proc);
    fclose(fp);
    printf("  [AUDIT] Attempt logged to audit.log\n");
}

/* ─── Load procedures ───────────────────────────────────────────────────── */
static BSTNode *load_procedures(const char *filename, int *count)
{
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        /* Create default file if missing */
        fp = fopen(filename, "w");
        if (!fp) { perror("fopen"); exit(1); }
        fprintf(fp, "LOCK_PANEL\nRESET_SENSOR\nCALIBRATE_ARM\nRESTART_LINE\n"
                    "SHUTDOWN_VALVE\nACTIVATE_COOLANT\nPURGE_BUFFER\n"
                    "TEST_CIRCUIT\nINITIALIZE_MOTOR\nVERIFY_PRESSURE\n");
        fclose(fp);
        printf("  [INFO] Created default procedures.txt\n");
        fp = fopen(filename, "r");
        if (!fp) { perror("fopen"); exit(1); }
    }

    BSTNode *root = NULL;
    char line[MAX_LEN];
    *count = 0;
    while (fgets(line, sizeof(line), fp) && *count < MAX_PROCEDURES) {
        /* strip newline / spaces */
        line[strcspn(line, "\r\n")] = '\0';
        if (strlen(line) == 0) continue;
        /* uppercase */
        for (int i = 0; line[i]; i++) line[i] = toupper((unsigned char)line[i]);
        root = bst_insert(root, line);
        (*count)++;
    }
    fclose(fp);
    return root;
}

/* ─── Main ──────────────────────────────────────────────────────────────── */
int main(void)
{
    int proc_count = 0;
    BSTNode *root = load_procedures("procedures.txt", &proc_count);
    printf("=== Secure Maintenance Procedure Validator ===\n");
    printf("Loaded %d approved procedures.\n\n", proc_count);

    /* Collect all for similarity search */
    char all[MAX_PROCEDURES][MAX_LEN];
    int  total = 0;
    bst_collect(root, all, &total);

    char input[MAX_LEN];
    while (1) {
        printf("Enter procedure (or 'quit'): ");
        if (!fgets(input, sizeof(input), stdin)) break;
        input[strcspn(input, "\r\n")] = '\0';
        if (strlen(input) == 0) continue;

        /* Uppercase */
        for (int i = 0; input[i]; i++) input[i] = toupper((unsigned char)input[i]);

        if (strcmp(input, "QUIT") == 0) break;

        if (bst_search(root, input)) {
            printf("  ✔  APPROVED: %s\n", input);
        } else {
            /* Find closest */
            int  best_dist = 9999;
            char best[MAX_LEN] = "";
            for (int i = 0; i < total; i++) {
                int d = edit_distance(input, all[i]);
                if (d < best_dist) {
                    best_dist = d;
                    strncpy(best, all[i], MAX_LEN - 1);
                }
            }

            if (best_dist <= 3) {
                printf("  ⚠  UNKNOWN procedure. Did you mean: %s ?\n", best);
            } else {
                printf("  ✘  REJECTED: '%s' — not an approved procedure.\n", input);
                log_audit(input);
            }
        }
    }

    bst_free(root);
    printf("Goodbye.\n");
    return 0;
}