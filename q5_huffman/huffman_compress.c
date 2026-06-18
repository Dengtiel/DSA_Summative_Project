/*
 * Q5: Telemetry Data Compression Utility
 * Full Huffman encode/decode with file I/O
 * Compress → telemetry.huff
 * Decompress → telemetry_restored.txt
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SYMBOLS 256

/* ─── Huffman tree node ──────────────────────────────────────────────────── */
typedef struct HNode {
    unsigned char ch;
    long          freq;
    struct HNode *left, *right;
} HNode;

/* ─── Min-heap ───────────────────────────────────────────────────────────── */
typedef struct {
    HNode **data;
    int     size;
    int     cap;
} MinHeap;

static MinHeap *heap_create(int cap)
{
    MinHeap *h = malloc(sizeof(MinHeap));
    h->data = malloc(cap * sizeof(HNode *));
    h->size = 0; h->cap = cap;
    return h;
}

static void heap_push(MinHeap *h, HNode *node)
{
    int i = h->size++;
    h->data[i] = node;
    while (i > 0) {
        int p = (i - 1) / 2;
        if (h->data[p]->freq > h->data[i]->freq) {
            HNode *tmp = h->data[p]; h->data[p] = h->data[i]; h->data[i] = tmp;
            i = p;
        } else break;
    }
}

static HNode *heap_pop(MinHeap *h)
{
    HNode *top = h->data[0];
    h->data[0] = h->data[--h->size];
    int i = 0;
    while (1) {
        int l = 2*i+1, r = 2*i+2, smallest = i;
        if (l < h->size && h->data[l]->freq < h->data[smallest]->freq) smallest = l;
        if (r < h->size && h->data[r]->freq < h->data[smallest]->freq) smallest = r;
        if (smallest == i) break;
        HNode *tmp = h->data[i]; h->data[i] = h->data[smallest]; h->data[smallest] = tmp;
        i = smallest;
    }
    return top;
}

/* ─── Build codes ────────────────────────────────────────────────────────── */
static char codes[SYMBOLS][SYMBOLS];
static int  code_lens[SYMBOLS];

static void build_codes(HNode *root, char *buf, int depth)
{
    if (!root->left && !root->right) {
        buf[depth] = '\0';
        strncpy(codes[root->ch], buf, SYMBOLS - 1);
        code_lens[root->ch] = depth;
        return;
    }
    if (root->left)  { buf[depth] = '0'; build_codes(root->left,  buf, depth+1); }
    if (root->right) { buf[depth] = '1'; build_codes(root->right, buf, depth+1); }
}

/* ─── Free tree ──────────────────────────────────────────────────────────── */
static void free_tree(HNode *n)
{
    if (!n) return;
    free_tree(n->left); free_tree(n->right); free(n);
}

/* ─── Bit writer ─────────────────────────────────────────────────────────── */
typedef struct { FILE *fp; unsigned char buf; int bit_pos; } BitWriter;

static void bw_init(BitWriter *bw, FILE *fp) { bw->fp = fp; bw->buf = 0; bw->bit_pos = 0; }
static void bw_write_bit(BitWriter *bw, int bit)
{
    if (bit) bw->buf |= (1 << (7 - bw->bit_pos));
    bw->bit_pos++;
    if (bw->bit_pos == 8) { fwrite(&bw->buf, 1, 1, bw->fp); bw->buf = 0; bw->bit_pos = 0; }
}
static void bw_flush(BitWriter *bw)
{
    if (bw->bit_pos > 0) { fwrite(&bw->buf, 1, 1, bw->fp); bw->buf = 0; bw->bit_pos = 0; }
}

/* ─── Bit reader ─────────────────────────────────────────────────────────── */
typedef struct { FILE *fp; unsigned char buf; int bit_pos; int eof; } BitReader;
static void br_init(BitReader *br, FILE *fp)
{ br->fp = fp; br->buf = 0; br->bit_pos = 0; br->eof = 0; }
static int br_read_bit(BitReader *br)
{
    if (br->eof) return -1;
    if (br->bit_pos == 0) {
        if (fread(&br->buf, 1, 1, br->fp) != 1) { br->eof = 1; return -1; }
    }
    int bit = (br->buf >> (7 - br->bit_pos)) & 1;
    br->bit_pos = (br->bit_pos + 1) % 8;
    return bit;
}

/* ─── Compress ───────────────────────────────────────────────────────────── */
static void compress(const char *in_path, const char *out_path)
{
    /* 1. Read input */
    FILE *fp = fopen(in_path, "rb");
    if (!fp) { printf("[ERR] Cannot open %s\n", in_path); return; }
    fseek(fp, 0, SEEK_END); long fsize = ftell(fp); rewind(fp);
    unsigned char *data = malloc(fsize + 1);
    fread(data, 1, fsize, fp); fclose(fp);

    /* 2. Frequency table */
    long freq[SYMBOLS] = {0};
    for (long i = 0; i < fsize; i++) freq[data[i]]++;

    /* 3. Build min-heap */
    MinHeap *h = heap_create(SYMBOLS * 2);
    for (int i = 0; i < SYMBOLS; i++) {
        if (freq[i] > 0) {
            HNode *n = malloc(sizeof(HNode));
            n->ch = (unsigned char)i; n->freq = freq[i]; n->left = n->right = NULL;
            heap_push(h, n);
        }
    }
    int sym_count = h->size;

    /* Handle single-symbol edge case */
    if (h->size == 1) {
        HNode *only = heap_pop(h);
        HNode *root = malloc(sizeof(HNode));
        root->ch = 0; root->freq = only->freq; root->left = only; root->right = NULL;
        heap_push(h, root);
    }

    /* 4. Build Huffman tree */
    while (h->size > 1) {
        HNode *a = heap_pop(h);
        HNode *b = heap_pop(h);
        HNode *p = malloc(sizeof(HNode));
        p->ch = 0; p->freq = a->freq + b->freq; p->left = a; p->right = b;
        heap_push(h, p);
    }
    HNode *root = heap_pop(h);

    /* 5. Generate codes */
    memset(codes, 0, sizeof(codes));
    char buf[SYMBOLS];
    build_codes(root, buf, 0);

    /* 6. Write .huff file:
     *    [4 bytes: original size]
     *    [4 bytes: number of symbols]
     *    For each symbol: [1 byte symbol][4 bytes freq]
     *    [4 bytes: padding bits]
     *    [compressed bits]
     */
    FILE *out = fopen(out_path, "wb");
    if (!out) { printf("[ERR] Cannot create %s\n", out_path); free(data); return; }

    fwrite(&fsize, sizeof(long), 1, out);
    fwrite(&sym_count, sizeof(int), 1, out);
    for (int i = 0; i < SYMBOLS; i++) {
        if (freq[i] > 0) {
            unsigned char ch = (unsigned char)i;
            fwrite(&ch, 1, 1, out);
            fwrite(&freq[i], sizeof(long), 1, out);
        }
    }

    /* Calculate total bits to determine padding */
    long total_bits = 0;
    for (long i = 0; i < fsize; i++) total_bits += code_lens[data[i]];
    int padding = (8 - (int)(total_bits % 8)) % 8;
    fwrite(&padding, sizeof(int), 1, out);

    BitWriter bw; bw_init(&bw, out);
    for (long i = 0; i < fsize; i++)
        for (int j = 0; j < code_lens[data[i]]; j++)
            bw_write_bit(&bw, codes[data[i]][j] - '0');
    bw_flush(&bw);
    fclose(out);

    /* 7. Stats */
    FILE *tmp = fopen(out_path, "rb");
    fseek(tmp, 0, SEEK_END); long csize = ftell(tmp); fclose(tmp);
    printf("\n  Original size  : %ld bytes\n", fsize);
    printf("  Compressed size: %ld bytes\n", csize);
    printf("  Compression ratio: %.2f%%\n", 100.0 * (1.0 - (double)csize / fsize));
    printf("  Saved to %s\n", out_path);

    free(data); free(h->data); free(h);
    free_tree(root);
}

/* ─── Decompress ─────────────────────────────────────────────────────────── */
static void decompress(const char *in_path, const char *out_path)
{
    FILE *fp = fopen(in_path, "rb");
    if (!fp) { printf("[ERR] Cannot open %s\n", in_path); return; }

    /* Read header */
    long orig_size; int sym_count, padding;
    fread(&orig_size,  sizeof(long), 1, fp);
    fread(&sym_count,  sizeof(int),  1, fp);

    long freq[SYMBOLS] = {0};
    for (int i = 0; i < sym_count; i++) {
        unsigned char ch; long f;
        fread(&ch, 1, 1, fp);
        fread(&f, sizeof(long), 1, fp);
        freq[ch] = f;
    }
    fread(&padding, sizeof(int), 1, fp);

    /* Rebuild tree */
    MinHeap *h = heap_create(SYMBOLS * 2);
    for (int i = 0; i < SYMBOLS; i++) {
        if (freq[i] > 0) {
            HNode *n = malloc(sizeof(HNode));
            n->ch = (unsigned char)i; n->freq = freq[i]; n->left = n->right = NULL;
            heap_push(h, n);
        }
    }
    if (h->size == 1) {
        HNode *only = heap_pop(h);
        HNode *root2 = malloc(sizeof(HNode));
        root2->ch = 0; root2->freq = only->freq; root2->left = only; root2->right = NULL;
        heap_push(h, root2);
    }
    while (h->size > 1) {
        HNode *a = heap_pop(h); HNode *b = heap_pop(h);
        HNode *p = malloc(sizeof(HNode));
        p->ch = 0; p->freq = a->freq + b->freq; p->left = a; p->right = b;
        heap_push(h, p);
    }
    HNode *root = heap_pop(h);

    /* Decode bits */
    FILE *out = fopen(out_path, "wb");
    if (!out) { printf("[ERR] Cannot create %s\n", out_path); fclose(fp); return; }

    BitReader br; br_init(&br, fp);
    HNode *cur = root;
    long written = 0;
    while (written < orig_size) {
        int bit = br_read_bit(&br);
        if (bit < 0) break;
        cur = (bit == 0) ? cur->left : cur->right;
        if (!cur->left && !cur->right) {
            fwrite(&cur->ch, 1, 1, out);
            written++;
            cur = root;
        }
    }
    fclose(fp); fclose(out);
    printf("  Decompressed to %s (%ld bytes)\n", out_path, written);

    free(h->data); free(h);
    free_tree(root);
}

/* ─── Verify ─────────────────────────────────────────────────────────────── */
static void verify(const char *orig, const char *restored)
{
    FILE *a = fopen(orig,     "rb");
    FILE *b = fopen(restored, "rb");
    if (!a || !b) { printf("[ERR] Cannot open files for verification.\n"); return; }
    fseek(a, 0, SEEK_END); long sa = ftell(a); rewind(a);
    fseek(b, 0, SEEK_END); long sb = ftell(b); rewind(b);
    if (sa != sb) { printf("  [FAIL] Sizes differ: %ld vs %ld\n", sa, sb); fclose(a); fclose(b); return; }
    int ok = 1;
    int c1, c2;
    while ((c1 = fgetc(a)) != EOF) {
        c2 = fgetc(b);
        if (c1 != c2) { ok = 0; break; }
    }
    fclose(a); fclose(b);
    if (ok) printf("  ✔  Verification PASSED: restored file is identical to original.\n");
    else    printf("  ✘  Verification FAILED: files differ.\n");
}

/* ─── Create sample telemetry file ─────────────────────────────────────── */
static void create_sample(const char *path)
{
    FILE *fp = fopen(path, "w");
    if (!fp) return;
    fprintf(fp,
        "TIMESTAMP=2024-06-17T08:00:00Z TEMP=23.4C HUMIDITY=61%% BATTERY=87%%\n"
        "TIMESTAMP=2024-06-17T08:05:00Z TEMP=23.6C HUMIDITY=62%% BATTERY=86%%\n"
        "TIMESTAMP=2024-06-17T08:10:00Z TEMP=24.0C HUMIDITY=60%% BATTERY=85%%\n"
        "ALERT: TEMPERATURE_RISING\n"
        "TIMESTAMP=2024-06-17T08:15:00Z TEMP=25.1C HUMIDITY=59%% BATTERY=84%%\n"
        "TIMESTAMP=2024-06-17T08:20:00Z TEMP=25.8C HUMIDITY=58%% BATTERY=83%%\n"
        "ALERT: HUMIDITY_LOW\n"
        "TIMESTAMP=2024-06-17T08:25:00Z TEMP=26.2C HUMIDITY=57%% BATTERY=82%%\n"
        "TIMESTAMP=2024-06-17T08:30:00Z TEMP=26.5C HUMIDITY=57%% BATTERY=81%%\n"
        "STATUS: NOMINAL\n"
        "TIMESTAMP=2024-06-17T08:35:00Z TEMP=26.3C HUMIDITY=58%% BATTERY=80%%\n"
        "TIMESTAMP=2024-06-17T08:40:00Z TEMP=25.9C HUMIDITY=59%% BATTERY=79%%\n"
    );
    fclose(fp);
    printf("  Created sample telemetry file: %s\n", path);
}

/* ─── Main ──────────────────────────────────────────────────────────────── */
int main(int argc, char *argv[])
{
    printf("=== Telemetry Data Compression Utility ===\n");

    const char *input_file = "telemetry.txt";

    /* Allow custom input file via arg */
    if (argc >= 2) input_file = argv[1];

    /* Create sample if needed */
    FILE *test = fopen(input_file, "r");
    if (!test) { create_sample(input_file); }
    else fclose(test);

    int choice;
    while (1) {
        printf("\n  1. Compress  (%s → telemetry.huff)\n", input_file);
        printf("  2. Decompress (telemetry.huff → telemetry_restored.txt)\n");
        printf("  3. Verify restoration\n");
        printf("  0. Exit\n");
        printf("  Choice: ");
        if (scanf("%d", &choice) != 1) break;
        switch (choice) {
        case 1:  compress(input_file, "telemetry.huff"); break;
        case 2:  decompress("telemetry.huff", "telemetry_restored.txt"); break;
        case 3:  verify(input_file, "telemetry_restored.txt"); break;
        case 0:  printf("Goodbye.\n"); return 0;
        default: printf("  Invalid choice.\n");
        }
    }
    return 0;
}