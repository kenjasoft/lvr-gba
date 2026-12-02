/*
 * replay - run a GBA ROM headless in mGBA with a scripted input sequence and
 * write a per-frame trace of everything the player can see or hear.
 *
 * usage: replay ROM SCRIPT TRACE [--align REF] [--shots DIR F,F,...] [--dump DIR F,F,...]
 *                                [--busy FILE] [--sndlog FILE] [--log FILE]
 *
 * TRACE gets one line per emulated frame:
 *
 *   frame keys fb vram oam pal io snd
 *
 * Each field after "keys" is a 64-bit FNV-1a hash (hex). The hashes are taken
 * at the start of VBlank, when mGBA finishes a frame:
 *   fb    the rendered 240x160 picture
 *   vram  all 96 KiB of VRAM (tiles + maps), except parts no player can
 *         see: SBB30 (unused) and the style of blank text cells (hash_vram)
 *   oam   all 1 KiB of OAM
 *   pal   BG + OBJ palettes
 *   io    the video registers 0x000-0x05F (DISPCNT, BGxCNT, scroll, ...)
 *   snd   every CPU write to the sound registers (0x060-0x0AF) during the
 *         frame: address, size and value, in order. (Internal APU state such
 *         as the envelope volume is not used: it depends on sub-frame timing
 *         that no player can perceive.)
 *
 * --shots writes FRAME.ppm screenshots of the listed frames into DIR.
 * --dump  writes raw FRAME.vram/.oam/.pal/.io/.iwram/.ewram memory dumps of the listed
 *         frames into DIR (for investigating a divergence).
 * --busy  (plain mode) writes "frame busy late pc" to FILE for each frame
 *         where busy = 1 (the CPU was still running game code when VBlank
 *         began, instead of waiting in VBlankIntrWait: the frame overran)
 *         or late > 0 (CPU writes to palette/VRAM/OAM while the screen was
 *         being drawn: possible tearing). DMA writes are not counted.
 *         pc is the CPU's program counter at VBlank (look it up with
 *         arm-none-eabi-addr2line -f -e build/LvR.elf).
 * --sndlog writes every CPU write to the sound registers to FILE, one line
 *         each: "frame address value".
 * --log   writes the game's mGBA debug-print output (0x04FFF780) to FILE,
 *         one line per message, prefixed with the frame number.
 *
 * SCRIPT format (one command per line, '#' starts a comment):
 *   <n> <keys>                       hold <keys> for n frames ('-' = none)
 *   mash <n> <keys> <period>         tap <keys> for 1 frame every <period>
 *   rand <n> <seed> <keys> <min> <max>
 *                                    each key in <keys> independently toggles
 *                                    between held and released, staying in
 *                                    each state for min..max frames (seeded)
 * Keys: A B L R S(=START) E(=SELECT) U D < > (left/right).  e.g. "LR", "S".
 */

#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba/core/config.h>
#include <mgba/internal/gba/gba.h>
#include <mgba/internal/gba/io.h>
#include <mgba/internal/gba/input.h>
#include <mgba/internal/arm/arm.h>
#include <mgba-util/vfs.h>

#include <ctype.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 240
#define H 160

/* ---- hashing --------------------------------------------------------------- */

static uint64_t fnv(uint64_t h, const void *data, size_t len)
{
    const uint8_t *p = data;
    for (size_t i = 0; i < len; ++i) {
        h ^= p[i];
        h *= 0x100000001b3ULL;
    }
    return h;
}
#define FNV0 0xcbf29ce484222325ULL

/* ---- input script ------------------------------------------------------------ */

static uint32_t *g_keys;
static size_t g_nkeys, g_capkeys;

static void push_keys(uint32_t k)
{
    if (g_nkeys == g_capkeys) {
        g_capkeys = g_capkeys ? g_capkeys * 2 : 4096;
        g_keys = realloc(g_keys, g_capkeys * sizeof *g_keys);
    }
    g_keys[g_nkeys++] = k;
}

static uint32_t parse_keys(const char *s)
{
    uint32_t k = 0;
    if (strcmp(s, "-") == 0) return 0;
    for (; *s; ++s) {
        switch (*s) {
            case 'A': k |= 1 << GBA_KEY_A; break;
            case 'B': k |= 1 << GBA_KEY_B; break;
            case 'E': k |= 1 << GBA_KEY_SELECT; break;
            case 'S': k |= 1 << GBA_KEY_START; break;
            case '>': k |= 1 << GBA_KEY_RIGHT; break;
            case '<': k |= 1 << GBA_KEY_LEFT; break;
            case 'U': k |= 1 << GBA_KEY_UP; break;
            case 'D': k |= 1 << GBA_KEY_DOWN; break;
            case 'R': k |= 1 << GBA_KEY_R; break;
            case 'L': k |= 1 << GBA_KEY_L; break;
            default:
                fprintf(stderr, "bad key '%c'\n", *s);
                exit(2);
        }
    }
    return k;
}

static uint32_t rng_state;
static uint32_t rng(void)
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void load_script(const char *path)
{
    FILE *f = fopen(path, "r");
    char line[512];
    int lineno = 0;
    if (!f) {
        perror(path);
        exit(2);
    }
    while (fgets(line, sizeof line, f)) {
        char *hash = strchr(line, '#');
        char a[64], b[64], c[64], d[64], e[64], g[64];
        int n;
        ++lineno;
        if (hash) *hash = 0;
        n = sscanf(line, "%63s %63s %63s %63s %63s %63s", a, b, c, d, e, g);
        if (n <= 0) continue;
        if (strcmp(a, "mash") == 0 && n == 4) {
            int frames = atoi(b), period = atoi(d);
            uint32_t k = parse_keys(c);
            for (int i = 0; i < frames; ++i) push_keys(i % period == 0 ? k : 0);
        } else if (strcmp(a, "rand") == 0 && n == 6) {
            int frames = atoi(b), lo = atoi(e), hi = atoi(g);
            uint32_t keys = parse_keys(d), held = 0;
            int left[16] = {0};
            rng_state = (uint32_t)strtoul(c, NULL, 0) * 2654435761u + 1;
            for (int i = 0; i < frames; ++i) {
                for (int bit = 0; bit < 16; ++bit) {
                    if (!(keys & (1u << bit))) continue;
                    if (left[bit] <= 0) {
                        held ^= 1u << bit;
                        left[bit] = lo + (int)(rng() % (uint32_t)(hi - lo + 1));
                    }
                    --left[bit];
                }
                push_keys(held & keys);
            }
        } else if (isdigit((unsigned char)a[0]) && n == 2) {
            int frames = atoi(a);
            uint32_t k = parse_keys(b);
            for (int i = 0; i < frames; ++i) push_keys(k);
        } else {
            fprintf(stderr, "%s:%d: cannot parse '%s'\n", path, lineno, line);
            exit(2);
        }
    }
    fclose(f);
}

/* ---- logging (debug print) --------------------------------------------------- */

static FILE *g_log;
static uint32_t g_frame;

static void log_cb(struct mLogger *logger, int category, enum mLogLevel level, const char *format, va_list args)
{
    (void)logger;
    (void)level;
    if (!g_log) return;
    const char *name = mLogCategoryName(category);
    if (!name || strcmp(name, "GBA Debug") != 0) return;
    fprintf(g_log, "%u ", g_frame);
    vfprintf(g_log, format, args);
    fputc('\n', g_log);
}

/* ---- main -------------------------------------------------------------------- */

static int in_list(const char *list, size_t frame)
{
    char needle[32];
    snprintf(needle, sizeof needle, "%zu", frame);
    for (const char *tok = list; tok && *tok;) {
        const char *comma = strchr(tok, ',');
        size_t len = comma ? (size_t)(comma - tok) : strlen(tok);
        if (len == strlen(needle) && strncmp(tok, needle, len) == 0) return 1;
        tok = comma ? comma + 1 : NULL;
    }
    return 0;
}

static void write_raw(const char *dir, size_t frame, const char *ext, const void *data, size_t len)
{
    char path[1024];
    snprintf(path, sizeof path, "%s/%06zu.%s", dir, frame, ext);
    FILE *f = fopen(path, "wb");
    if (!f) {
        perror(path);
        return;
    }
    fwrite(data, 1, len, f);
    fclose(f);
}

static void write_ppm(const char *dir, uint32_t frame, const color_t *fb)
{
    char path[1024];
    snprintf(path, sizeof path, "%s/%06u.ppm", dir, frame);
    FILE *f = fopen(path, "wb");
    if (!f) {
        perror(path);
        return;
    }
    fprintf(f, "P6\n%d %d\n255\n", W, H);
    for (int i = 0; i < W * H; ++i) {
        uint32_t c = fb[i];   /* mGBA 32-bit color: 0xXXBBGGRR */
        uint8_t px[3] = {c & 0xFF, (c >> 8) & 0xFF, (c >> 16) & 0xFF};
        fwrite(px, 1, 3, f);
    }
    fclose(f);
}

/* ---- sound register write log ------------------------------------------------- */

static void (*orig_store32)(struct ARMCore *, uint32_t, int32_t, int *);
static void (*orig_store16)(struct ARMCore *, uint32_t, int16_t, int *);
static void (*orig_store8)(struct ARMCore *, uint32_t, int8_t, int *);
static uint32_t (*orig_storeMultiple)(struct ARMCore *, uint32_t, int, enum LSMDirection, int *);
static uint64_t g_snd_hash;
static FILE *g_sndlog;
static struct GBA *g_gba;
static uint32_t g_late;   /* display memory writes this frame made while lines were drawn */

static void note_display_write(uint32_t address)
{
    if (address >= 0x05000000 && address < 0x08000000 && g_gba->video.vcount < 160) ++g_late;
}

static void note_write(uint32_t address, uint32_t value, uint32_t size)
{
    note_display_write(address);
    if (address + size <= 0x04000060 || address >= 0x040000B0) return;
    if (g_sndlog) fprintf(g_sndlog, "%u %08x %0*x\n", g_frame, address, (int)size * 2, value);
    uint32_t ev[3] = {address, value, size};
    g_snd_hash = fnv(g_snd_hash, ev, sizeof ev);
}

static void hook_store32(struct ARMCore *cpu, uint32_t a, int32_t v, int *c)
{
    note_write(a & ~3u, (uint32_t)v, 4);
    orig_store32(cpu, a, v, c);
}

static void hook_store16(struct ARMCore *cpu, uint32_t a, int16_t v, int *c)
{
    note_write(a & ~1u, (uint16_t)v, 2);
    orig_store16(cpu, a, v, c);
}

static void hook_store8(struct ARMCore *cpu, uint32_t a, int8_t v, int *c)
{
    note_write(a, (uint8_t)v, 1);
    orig_store8(cpu, a, v, c);
}

static uint32_t hook_storeMultiple(struct ARMCore *cpu, uint32_t a, int mask, enum LSMDirection d, int *c)
{
    note_display_write(a);
    return orig_storeMultiple(cpu, a, mask, d, c);
}

static void install_hooks(struct GBA *gba)
{
    struct ARMMemory *m = &gba->cpu->memory;
    g_gba = gba;
    if (m->store16 == hook_store16) return;
    orig_storeMultiple = m->storeMultiple;
    m->storeMultiple = hook_storeMultiple;
    orig_store32 = m->store32;
    orig_store16 = m->store16;
    orig_store8 = m->store8;
    m->store32 = hook_store32;
    m->store16 = hook_store16;
    m->store8 = hook_store8;
}

/* ---- per-frame state ---------------------------------------------------------- */

struct rec {
    uint32_t keys;
    uint64_t h[6];   /* fb vram oam pal io snd */
};

/*
 * VRAM as the player can see it. Two parts are normalized:
 *   - SBB30 (0x0F000-0x0F7FF) is skipped: no layer of the game displays it.
 *   - In the text map (SBB31, 0x0F800-0x0FFFF), an entry for tile 0 (the space
 *     glyph, fully transparent) counts as 0 whatever its palette bank or flip
 *     bits are: a blank cell looks the same in any style.
 */
static uint64_t hash_vram(const uint16_t *vram)
{
    static uint16_t v[0x18000 / 2];
    memcpy(v, vram, sizeof v);
    memset(&v[0xF000 / 2], 0, 0x800);
    for (size_t i = 0xF800 / 2; i < 0x10000 / 2; ++i)
        if ((v[i] & 0x3FF) == 0) v[i] = 0;
    return fnv(FNV0, v, sizeof v);
}

static void hash_frame(struct GBA *gba, const color_t *fb, struct rec *r)
{
    r->h[0] = fnv(FNV0, fb, W * H * sizeof *fb);
    r->h[1] = hash_vram(gba->video.vram);
    r->h[2] = fnv(FNV0, gba->video.oam.raw, sizeof gba->video.oam.raw);
    r->h[3] = fnv(FNV0, gba->video.palette, sizeof gba->video.palette);
    r->h[4] = fnv(FNV0, gba->memory.io, 0x60);
    r->h[5] = g_snd_hash;
}

static int same_state(const struct rec *a, const struct rec *b)
{
    return memcmp(&a->h[1], &b->h[1], 5 * sizeof a->h[0]) == 0;
}

static void print_rec(FILE *out, size_t idx, const struct rec *r)
{
    fprintf(out, "%zu %03x %016llx %016llx %016llx %016llx %016llx %016llx", idx, r->keys,
            (unsigned long long)r->h[0], (unsigned long long)r->h[1], (unsigned long long)r->h[2],
            (unsigned long long)r->h[3], (unsigned long long)r->h[4], (unsigned long long)r->h[5]);
}

static struct rec *load_trace(const char *path, size_t *n)
{
    FILE *f = fopen(path, "r");
    struct rec *v = NULL;
    size_t cap = 0;
    char line[512];
    if (!f) {
        perror(path);
        exit(2);
    }
    *n = 0;
    while (fgets(line, sizeof line, f)) {
        unsigned long long h[6];
        unsigned keys;
        size_t idx;
        if (sscanf(line, "%zu %x %llx %llx %llx %llx %llx %llx", &idx, &keys, &h[0], &h[1], &h[2], &h[3], &h[4],
                   &h[5]) != 8)
            continue;
        if (*n == cap) {
            cap = cap ? cap * 2 : 4096;
            v = realloc(v, cap * sizeof *v);
        }
        v[*n].keys = keys;
        for (int i = 0; i < 6; ++i) v[*n].h[i] = h[i];
        ++*n;
    }
    fclose(f);
    return v;
}

int main(int argc, char **argv)
{
    const char *shot_dir = NULL;
    char *shot_list = NULL;
    const char *dump_dir = NULL;
    char *dump_list = NULL;
    const char *align_path = NULL;
    FILE *busy_out = NULL;
    static color_t fb[W * H];

    if (argc < 4) {
        fprintf(stderr, "usage: %s ROM SCRIPT TRACE [--align REF_TRACE] [--shots DIR F1,F2,...] "
                        "[--dump DIR F1,...] [--busy FILE] [--sndlog FILE] [--log FILE]\n", argv[0]);
        return 2;
    }
    for (int i = 4; i < argc; ++i) {
        if (strcmp(argv[i], "--shots") == 0 && i + 2 < argc) {
            shot_dir = argv[++i];
            shot_list = argv[++i];
        } else if (strcmp(argv[i], "--dump") == 0 && i + 2 < argc) {
            dump_dir = argv[++i];
            dump_list = argv[++i];
        } else if (strcmp(argv[i], "--align") == 0 && i + 1 < argc) {
            align_path = argv[++i];
        } else if (strcmp(argv[i], "--busy") == 0 && i + 1 < argc) {
            busy_out = fopen(argv[++i], "w");
        } else if (strcmp(argv[i], "--sndlog") == 0 && i + 1 < argc) {
            g_sndlog = fopen(argv[++i], "w");
        } else if (strcmp(argv[i], "--log") == 0 && i + 1 < argc) {
            g_log = fopen(argv[++i], "w");
        } else {
            fprintf(stderr, "unknown option %s\n", argv[i]);
            return 2;
        }
    }

    static struct mLogger logger = {.log = log_cb};
    mLogSetDefaultLogger(&logger);

    struct mCore *core = mCoreFind(argv[1]);
    if (!core || !core->init(core)) {
        fprintf(stderr, "cannot create core for %s\n", argv[1]);
        return 1;
    }
    mCoreInitConfig(core, NULL);
    core->setVideoBuffer(core, fb, W);
    if (!mCoreLoadFile(core, argv[1])) {
        fprintf(stderr, "cannot load %s\n", argv[1]);
        return 1;
    }
    core->reset(core);
    struct GBA *gba = core->board;
    install_hooks(gba);

    FILE *out = fopen(argv[3], "w");
    if (!out) {
        perror(argv[3]);
        return 1;
    }

    if (!align_path) {
        /* Plain mode: run the script frame by frame. */
        load_script(argv[2]);
        for (size_t i = 0; i < g_nkeys; ++i) {
            struct rec r = {.keys = g_keys[i]};
            g_frame = (uint32_t)i;
            core->setKeys(core, g_keys[i]);
            g_snd_hash = FNV0;
            g_late = 0;
            core->runFrame(core);
            hash_frame(gba, fb, &r);
            if (busy_out && (!gba->cpu->halted || g_late))
                fprintf(busy_out, "%zu %d %u %08x\n", i, !gba->cpu->halted, g_late, (unsigned)gba->cpu->gprs[15]);
            print_rec(out, i, &r);
            fputc('\n', out);
            if (shot_dir && in_list(shot_list, i)) write_ppm(shot_dir, (uint32_t)i, fb);
            if (dump_dir && in_list(dump_list, i)) {
                write_raw(dump_dir, i, "vram", gba->video.vram, 0x18000);
                write_raw(dump_dir, i, "oam", gba->video.oam.raw, sizeof gba->video.oam.raw);
                write_raw(dump_dir, i, "pal", gba->video.palette, sizeof gba->video.palette);
                write_raw(dump_dir, i, "io", gba->memory.io, sizeof gba->memory.io);
                write_raw(dump_dir, i, "iwram", gba->memory.iwram, 0x8000);
                write_raw(dump_dir, i, "ewram", gba->memory.wram, 0x40000);
            }
        }
    } else {
        /*
         * Align mode: follow a reference trace. The candidate may finish a
         * load in fewer (or more) frames than the reference, which shifts
         * every later frame. Candidate frame j is fed the keys of reference
         * frame j + k, where k is the current offset. When the candidate's
         * state stops matching reference frame j + k, look for another k'
         * that matches; if found, roll back to the frame after the last
         * match and replay from there with k'. Each offset change is
         * written to TRACE.align for review.
         *
         * Output lines: REFIDX keys hashes... CANDFRAME
         */
        size_t nref;
        struct rec *ref = load_trace(align_path, &nref);
        struct rec *cand = calloc(nref * 2 + 16, sizeof *cand);
        size_t *cref = calloc(nref * 2 + 16, sizeof *cref);
        size_t state_size = core->stateSize(core);
        void *snap = malloc(state_size);
        long k = 0;
        size_t j = 0, last_match = (size_t)-1;
        size_t snap_frame = 0;   /* snapshot = state before frame snap_frame */
        char align_path_out[1024];
        FILE *af;
        int changes = 0;

        snprintf(align_path_out, sizeof align_path_out, "%s.align", argv[3]);
        af = fopen(align_path_out, "w");
        core->saveState(core, snap);

        while ((long)j + k < (long)nref && (long)j + k >= 0) {
            size_t r = (size_t)((long)j + k);
            g_frame = (uint32_t)j;
            cand[j].keys = ref[r].keys;
            core->setKeys(core, ref[r].keys);
            g_snd_hash = FNV0;
            core->runFrame(core);
            hash_frame(gba, fb, &cand[j]);
            cref[j] = r;
            if (same_state(&cand[j], &ref[r])) {
                last_match = j;
                core->saveState(core, snap);
                snap_frame = j + 1;
                ++j;
                continue;
            }
            /* Mismatch: is the candidate simply ahead or behind? */
            long best = 0;
            int found = 0;
            for (long d = 1; d <= 60 && !found; ++d) {
                long cands[2] = {k + d, k - d};
                for (int c = 0; c < 2 && !found; ++c) {
                    long rr = (long)j + cands[c];
                    if (d > 8 && c == 1) continue;   /* allow at most 8 frames of slowdown */
                    if (rr < 0 || rr >= (long)nref) continue;
                    if (same_state(&cand[j], &ref[rr])) {
                        best = cands[c];
                        found = 1;
                    }
                }
            }
            if (found && changes < 1000) {
                ++changes;
                /* Did skipping reference frames drop a key change? */
                int lost = 0;
                for (long rr = (long)snap_frame + k; rr < (long)snap_frame + best; ++rr)
                    if (rr >= 0 && ref[rr].keys != ref[snap_frame + best].keys) lost = 1;
                fprintf(af, "%zu %ld %ld %zu %d\n", snap_frame, k, best, j, lost);
                k = best;
                core->loadState(core, snap);
                install_hooks(gba);
                j = snap_frame;
                continue;
            }
            ++j;
        }
        (void)last_match;
        for (size_t i = 0; i < j; ++i) {
            print_rec(out, cref[i], &cand[i]);
            fprintf(out, " %zu\n", i);
        }
        fclose(af);
        free(snap);
    }

    fclose(out);
    if (g_log) fclose(g_log);
    if (busy_out) fclose(busy_out);
    core->deinit(core);
    return 0;
}
