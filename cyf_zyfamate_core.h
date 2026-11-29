#pragma once





#include <atomic>
#include <mutex>
#include <vector>
#include <utility>
#include <algorithm>
#include <cstring>
#include <cstdlib>
#include <string>
#include <unordered_set>
#include <unordered_map>
#ifndef CYF_ZYF_TEST_STAGE
#define CYF_ZYF_TEST_STAGE(n) ((void) 0)
#endif
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <assert.h>
#include <setjmp.h>
#include <pthread.h>
#pragma push_macro("SQ")
#undef SQ

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif
namespace Zyfamate {
struct _CMul {
    size_t s;
    template<class T>
    operator T*() const { return (T*) std::malloc(s); }
};
struct _CCal {
    size_t n, s;
    template<class T>
    operator T*() const { return (T*) std::calloc(n, s); }
};
static inline _CMul _zmalloc(size_t s) { return {s}; }
static inline _CCal _zcalloc(size_t n, size_t s) { return {n, s}; }
#define malloc(s) Zyfamate::_zmalloc(s)
#define calloc(n, s) Zyfamate::_zcalloc(n, s)
// Credit: df-pn: A. Nagai, "Df-pn Algorithm for Searching AND/OR Trees and Its Applications", PhD thesis, University of Tokyo, 2002.



#define MAXMOVES 1024

enum {
    EMPTY = 0,
    PAWN = 1,
    LANCE,
    KNIGHT,
    SILVER,
    GOLD,
    BISHOP,
    ROOK,
    KING,
    PPAWN,
    PLANCE,
    PKNIGHT,
    PSILVER,
    HORSE,
    DRAGON
};
#define WOFF 16
#define BLACK 0
#define WHITE 1
static inline int pcolor(int pc) { return pc >= WOFF ? WHITE : BLACK; }
static inline int ptype(int pc) { return pc >= WOFF ? pc - WOFF : pc; }
static inline int mkpc(int pt, int col) { return pt + (col == WHITE ? WOFF : 0); }

static int PROMO[15];   
static int DEMO[15];    
static int IS_PROMOTABLE[15];


#define MV(from, to, promo, drop) ((from) | ((to) << 7) | ((promo) << 14) | ((drop) << 15))
#define M_FROM(m) ((m) & 0x7F)
#define M_TO(m) (((m) >> 7) & 0x7F)
#define M_PROMO(m) (((m) >> 14) & 1)
#define M_DROP(m) (((m) >> 15) & 0xF)
#define DROP_FROM 0x7F
#define IS_DROP(m) (M_FROM(m) == DROP_FROM)


static inline int SQ(int r, int c) { return r * 9 + c; }
static inline int RNK(int s) { return s / 9; }
static inline int COL(int s) { return s % 9; }
static inline int inb(int r, int c) { return r >= 0 && r < 9 && c >= 0 && c < 9; }


static const int PAWN_D[1][2] = {{-1, 0}};
static const int KNIGHT_D[2][2] = {{-2, -1}, {-2, 1}};
static const int SILVER_D[5][2] = {{-1, -1}, {-1, 0}, {-1, 1}, {1, -1}, {1, 1}};
static const int GOLD_D[6][2] = {{-1, -1}, {-1, 0}, {-1, 1}, {0, -1}, {0, 1}, {1, 0}};
static const int KING_D[8][2] = {{-1, -1}, {-1, 0}, {-1, 1}, {0, -1}, {0, 1}, {1, -1}, {1, 0}, {1, 1}};
static const int BISHOP_D[4][2] = {{-1, -1}, {-1, 1}, {1, -1}, {1, 1}};
static const int ROOK_D[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};

typedef struct {
    int q;
    uint64_t mask;
} StepAtk;
static StepAtk STEP_ATK[2][81][16];
static int STEP_ATK_N[2][81];
static int RAY[81][8][9];
static int RAYN[81][8];
static int LANCE_INDIR[2];

typedef unsigned __int128 ZBB;
static ZBB SQBB[81];
static ZBB RAYBB[81][8];
static ZBB STEPBB[2][81];
static ZBB MVSTBB[2][15][81];
static ZBB MVREACH[2][15][81];
static const int RAY_UP[8] = {0, 1, 0, 1, 0, 0, 1, 1};
static inline int bb_lsb(ZBB m) {
    uint64_t lo = (uint64_t) m;
    return lo ? __builtin_ctzll(lo) : 64 + __builtin_ctzll((uint64_t) (m >> 64));
}
static inline int bb_msb(ZBB m) {
    uint64_t hi = (uint64_t) (m >> 64);
    return hi ? 127 - __builtin_clzll(hi) : 63 - __builtin_clzll((uint64_t) m);
}
static inline int bb_first(ZBB m, int d) { return RAY_UP[d] ? bb_lsb(m) : bb_msb(m); }

static ZBB SLOM[32], SLDM[32];
static ZBB ORTHBB[81], DIAGBB[81];

static uint64_t STEP_REL[2][39];
static ZBB KLZONE[2][81];   
static int MV_ST[2][15][81][8];
static int MV_STN[2][15][81];
static int MV_SDIR[2][15][4];
static int MV_SDN[2][15];
static ZBB M1N_NEAR[2][81];   
static void build_attack_tables(void);


static uint64_t Z_PIECE[31][81], Z_HAND[2][8][40], Z_SIDE;
// Credit: splitmix64 (Sebastiano Vigna, public domain).
static uint64_t sm_state;
static uint64_t sm_next() {
    uint64_t z = (sm_state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}


typedef struct {
    int b[81];
    int hand[2][8];
    int side;
    int ksq[2];
    uint64_t key;
    uint64_t bkey;
    uint64_t ybk, yhk;
    ZBB occc[2];
    ZBB slo[2], sld[2];
} Pos;

typedef struct {
    int move;
    int captured;
    uint64_t prevkey;
    uint64_t prev_bkey;
    uint64_t prev_ybk, prev_yhk;
} Undo;


static uint64_t Y_PSQ[31][81], Y_HAND[2][8], Y_SIDE;
static std::atomic<int> g_y_ready {0};
static void yo_tables_init() {
    static std::mutex mx;
    std::lock_guard<std::mutex> lk(mx);
    if (g_y_ready.load(std::memory_order_relaxed))
        return;
#if !defined(ZYFAMATE_HOST_YANEURAOU)
    g_y_ready.store(1, std::memory_order_release);
    return;   
#else
    static_assert(sizeof(YaneuraOu::Zobrist::side) == sizeof(uint64_t), "64-bit YaneuraOu keys");
    if (!YaneuraOu::Zobrist::side)
        return;            
  
    static const int YT[15] = {0, 1, 2, 3, 4, 7, 5, 6, 8, 9, 10, 11, 12, 13, 14};
    for (int pc = 0; pc < 31; pc++)
        for (int s = 0; s < 81; s++) {
            Y_PSQ[pc][s] = 0;
            int t = pc >= 16 ? pc - 16 : pc;
            if (t < 1 || t > 14)
                continue;
            int ypc = YT[t] + (pc >= 16 ? 16 : 0), ysq = (8 - s % 9) * 9 + s / 9;
            Y_PSQ[pc][s] = (uint64_t) YaneuraOu::Zobrist::psq[ypc][ysq];
        }
    for (int c = 0; c < 2; c++)
        for (int t = 0; t < 8; t++)
            Y_HAND[c][t] = (t >= 1 && t <= 7) ? (uint64_t) YaneuraOu::Zobrist::hand[c][YT[t]] : 0;
    Y_SIDE = (uint64_t) YaneuraOu::Zobrist::side;
    g_y_ready.store(1, std::memory_order_release);
#endif
}
static void ykey_refresh(Pos* p) {
    if (!g_y_ready.load(std::memory_order_acquire))
        yo_tables_init();
    uint64_t b = 0, h = 0;
    for (int s = 0; s < 81; s++)
        if (p->b[s])
            b ^= Y_PSQ[p->b[s]][s];
    for (int c = 0; c < 2; c++)
        for (int t = 1; t <= 7; t++)
            h += Y_HAND[c][t] * (uint64_t) p->hand[c][t];
    if (p->side == WHITE)
        b ^= Y_SIDE;
    p->ybk = b;
    p->yhk = h;
}
static inline uint64_t yo_key(const Pos* p) { return p->ybk ^ p->yhk; }

static void init_tables() {
    for (int i = 0; i < 15; i++) {
        PROMO[i] = 0;
        DEMO[i] = i;
        IS_PROMOTABLE[i] = 0;
    }
    PROMO[PAWN] = PPAWN;
    PROMO[LANCE] = PLANCE;
    PROMO[KNIGHT] = PKNIGHT;
    PROMO[SILVER] = PSILVER;
    PROMO[BISHOP] = HORSE;
    PROMO[ROOK] = DRAGON;
    IS_PROMOTABLE[PAWN] = IS_PROMOTABLE[LANCE] = IS_PROMOTABLE[KNIGHT] = IS_PROMOTABLE[SILVER] =
        IS_PROMOTABLE[BISHOP] = IS_PROMOTABLE[ROOK] = 1;
    DEMO[PPAWN] = PAWN;
    DEMO[PLANCE] = LANCE;
    DEMO[PKNIGHT] = KNIGHT;
    DEMO[PSILVER] = SILVER;
    DEMO[HORSE] = BISHOP;
    DEMO[DRAGON] = ROOK;
    sm_state = 0x1234567890ABCDEFULL;
    for (int p = 0; p < 31; p++)
        for (int s = 0; s < 81; s++)
            Z_PIECE[p][s] = sm_next();
    for (int c = 0; c < 2; c++)
        for (int t = 0; t < 8; t++)
            for (int n = 0; n < 40; n++)
                Z_HAND[c][t][n] = sm_next();
    Z_SIDE = sm_next();
    build_attack_tables();
}

static uint64_t compute_key(Pos* p) {
    uint64_t k = 0;
    for (int s = 0; s < 81; s++)
        if (p->b[s])
            k ^= Z_PIECE[p->b[s]][s];
    for (int c = 0; c < 2; c++)
        for (int t = 1; t <= 7; t++)
            for (int n = 1; n <= p->hand[c][t]; n++)
                k ^= Z_HAND[c][t][n];
    if (p->side == WHITE)
        k ^= Z_SIDE;
    return k;
}

static uint64_t compute_bkey(Pos* p) {
    uint64_t k = 0;
    for (int s = 0; s < 81; s++)
        if (p->b[s])
            k ^= Z_PIECE[p->b[s]][s];
    if (p->side == WHITE)
        k ^= Z_SIDE;
    return k;
}
static void refresh_kings(Pos* p) {   
    p->occc[0] = p->occc[1] = p->slo[0] = p->slo[1] = p->sld[0] = p->sld[1] = 0;
    for (int s = 0; s < 81; s++) {
        int pc = p->b[s];
        if (!pc)
            continue;
        p->occc[pcolor(pc)] |= SQBB[s];
        p->slo[pcolor(pc)] |= SQBB[s] & SLOM[pc];
        p->sld[pcolor(pc)] |= SQBB[s] & SLDM[pc];
    }
    p->ksq[0] = p->ksq[1] = -1;
    for (int s = 0; s < 81; s++) {
        int pc = p->b[s];
        if (pc && ptype(pc) == KING)
            p->ksq[pcolor(pc)] = s;
    }
}


static int char_type(char c) {
    switch (c) {
    case 'P' :
        return PAWN;
    case 'L' :
        return LANCE;
    case 'N' :
        return KNIGHT;
    case 'S' :
        return SILVER;
    case 'G' :
        return GOLD;
    case 'B' :
        return BISHOP;
    case 'R' :
        return ROOK;
    case 'K' :
        return KING;
    }
    return 0;
}
static int parse_sfen(Pos* p, const char* sfen) {
    memset(p, 0, sizeof(*p));
    const char* s = sfen;
    int r = 0, c = 0, promo = 0;
    while (*s == ' ')
        s++;
    
    if (!strncmp(s, "sfen ", 5)) {
        s += 5;
        while (*s == ' ')
            s++;
    }
    while (*s && *s != ' ') {
        char ch = *s++;
        if (ch == '/') {
            r++;
            c = 0;
            continue;
        }
        if (ch == '+') {
            promo = 1;
            continue;
        }
        if (ch >= '1' && ch <= '9') {
            c += ch - '0';
            continue;
        }
        int col = (ch >= 'A' && ch <= 'Z') ? BLACK : WHITE;
        char up = (ch >= 'a' && ch <= 'z') ? ch - 32 : ch;
        int t = char_type(up);
        if (!t)
            return 0;
        if (promo) {
            t = PROMO[t];
            promo = 0;
            if (!t)
                return 0;
        }   
        if (r < 0 || r > 8 || c < 0 || c > 8)
            return 0;
        p->b[SQ(r, c)] = mkpc(t, col);
        c++;
    }
    while (*s == ' ')
        s++;
    p->side = (*s == 'w') ? WHITE : BLACK;
    if (*s)
        s++;
    while (*s == ' ')
        s++;
    if (*s == '-') {
        s++;
    }
    else {
        int num = 0;
        while (*s && *s != ' ') {
            char ch = *s++;
            if (ch >= '0' && ch <= '9') {
                num = num * 10 + (ch - '0');
                continue;
            }
            int col = (ch >= 'A' && ch <= 'Z') ? BLACK : WHITE;
            char up = (ch >= 'a' && ch <= 'z') ? ch - 32 : ch;
            int t = char_type(up);
            if (!t || t == KING)
                return 0;
            p->hand[col][t] += num ? num : 1;
            num = 0;
        }
    }
    refresh_kings(p);
    p->key = compute_key(p);
    p->bkey = compute_bkey(p);
    ykey_refresh(p);
    return 1;
}


static void build_attack_tables(void) {
    static const int RD[8][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}, {-1, -1}, {-1, 1}, {1, -1}, {1, 1}};
    LANCE_INDIR[BLACK] = 1;
    LANCE_INDIR[WHITE] = 0;
    for (int s = 0; s < 81; s++)
        SQBB[s] = (ZBB) 1 << s;
    for (int s = 0; s < 81; s++) {
        int r = s / 9, c = s % 9;
        for (int d = 0; d < 8; d++) {
            int len = 0, rr = r + RD[d][0], cc = c + RD[d][1];
            while (rr >= 0 && rr < 9 && cc >= 0 && cc < 9) {
                RAY[s][d][len++] = rr * 9 + cc;
                rr += RD[d][0];
                cc += RD[d][1];
            }
            RAYN[s][d] = len;
            RAYBB[s][d] = 0;
            for (int k = 0; k < len; k++)
                RAYBB[s][d] |= (ZBB) 1 << RAY[s][d][k];
        }
        ORTHBB[s] = RAYBB[s][0] | RAYBB[s][1] | RAYBB[s][2] | RAYBB[s][3];
        DIAGBB[s] = RAYBB[s][4] | RAYBB[s][5] | RAYBB[s][6] | RAYBB[s][7];
    }
    for (int pc = 0; pc < 32; pc++) {
        int t = pc >= WOFF ? pc - WOFF : pc;
        SLOM[pc] = (pc && (t == ROOK || t == DRAGON || t == LANCE)) ? ~(ZBB) 0 : 0;
        SLDM[pc] = (pc && (t == BISHOP || t == HORSE)) ? ~(ZBB) 0 : 0;
    }
    for (int by = 0; by < 2; by++)
        for (int s = 0; s < 81; s++) {
            uint64_t tmp[81];
            for (int i = 0; i < 81; i++)
                tmp[i] = 0;
            int r = s / 9, c = s % 9, sgn = (by == BLACK) ? 1 : -1;
#define ADD(D, N, PT) \
    for (int i = 0; i < N; i++) { \
        int qr = r - sgn * D[i][0], qc = c - sgn * D[i][1]; \
        if (qr >= 0 && qr < 9 && qc >= 0 && qc < 9) \
            tmp[qr * 9 + qc] |= (1ULL << mkpc(PT, by)); \
    }
            ADD(PAWN_D, 1, PAWN)
            ADD(KNIGHT_D, 2, KNIGHT) ADD(SILVER_D, 5, SILVER) ADD(KING_D, 8, KING)
                ADD(ROOK_D, 4, HORSE) ADD(BISHOP_D, 4, DRAGON)
#undef ADD
                    for (int i = 0; i < 6; i++) {
                int qr = r - sgn * GOLD_D[i][0], qc = c - sgn * GOLD_D[i][1];
                if (qr >= 0 && qr < 9 && qc >= 0 && qc < 9) {
                    int q = qr * 9 + qc;
                    tmp[q] |= (1ULL << mkpc(GOLD, by)) | (1ULL << mkpc(PPAWN, by)) | (1ULL << mkpc(PLANCE, by))
                            | (1ULL << mkpc(PKNIGHT, by)) | (1ULL << mkpc(PSILVER, by));
                }
            }
            int n = 0;
            STEPBB[by][s] = 0;
            for (int q = 0; q < 81; q++)
                if (tmp[q]) {
                    STEP_ATK[by][s][n].q = q;
                    STEP_ATK[by][s][n].mask = tmp[q];
                    n++;
                    STEPBB[by][s] |= SQBB[q];
                }
            STEP_ATK_N[by][s] = n;
            for (int i = 0; i < n; i++) {
                uint64_t* rel = &STEP_REL[by][STEP_ATK[by][s][i].q - s + 19];
                assert(*rel == 0 || *rel == STEP_ATK[by][s][i].mask);
                *rel = STEP_ATK[by][s][i].mask;
            }
        }
    for (int by = 0; by < 2; by++)   
        for (int s = 0; s < 81; s++) {
            KLZONE[by][s] = 0;
            for (int dr = -1; dr <= 1; dr++)
                for (int dc = -1; dc <= 1; dc++) {
                    int rr = s / 9 + dr, cc = s % 9 + dc;
                    if ((dr || dc) && rr >= 0 && rr < 9 && cc >= 0 && cc < 9)
                        KLZONE[by][s] |= STEPBB[by][rr * 9 + cc];
                }
        }
    for (int col = 0; col < 2; col++) {
        int sgn = (col == BLACK) ? 1 : -1;
#define FILL(PT, D, ND) \
    for (int s = 0; s < 81; s++) { \
        int r = s / 9, c = s % 9, n = 0; \
        for (int i = 0; i < ND; i++) { \
            int nr = r + sgn * D[i][0], nc = c + sgn * D[i][1]; \
            if (nr >= 0 && nr < 9 && nc >= 0 && nc < 9) \
                MV_ST[col][PT][s][n++] = nr * 9 + nc; \
        } \
        MV_STN[col][PT][s] = n; \
    }
        FILL(PAWN, PAWN_D, 1)
        FILL(KNIGHT, KNIGHT_D, 2) FILL(SILVER, SILVER_D, 5) FILL(KING, KING_D, 8)
            FILL(GOLD, GOLD_D, 6) FILL(PPAWN, GOLD_D, 6) FILL(PLANCE, GOLD_D, 6) FILL(PKNIGHT, GOLD_D, 6)
                FILL(PSILVER, GOLD_D, 6) FILL(HORSE, ROOK_D, 4) FILL(DRAGON, BISHOP_D, 4)
#undef FILL
                    for (int t = 0; t < 15; t++) for (int s = 0; s < 81; s++) {
            MVSTBB[col][t][s] = 0;
            for (int k = 0; k < MV_STN[col][t][s]; k++)
                MVSTBB[col][t][s] |= SQBB[MV_ST[col][t][s][k]];
        }
        MV_SDIR[col][LANCE][0] = (col == BLACK) ? 0 : 1;
        MV_SDN[col][LANCE] = 1;
        for (int i = 0; i < 4; i++) {
            MV_SDIR[col][BISHOP][i] = 4 + i;
            MV_SDIR[col][HORSE][i] = 4 + i;
            MV_SDIR[col][ROOK][i] = i;
            MV_SDIR[col][DRAGON][i] = i;
        }
        MV_SDN[col][BISHOP] = MV_SDN[col][HORSE] = MV_SDN[col][ROOK] = MV_SDN[col][DRAGON] = 4;
        for (int t = 0; t < 15; t++)
            for (int s = 0; s < 81; s++) {
                MVREACH[col][t][s] = MVSTBB[col][t][s];
                for (int di = 0; di < MV_SDN[col][t]; di++)
                    MVREACH[col][t][s] |= RAYBB[s][MV_SDIR[col][t][di]];
            }
    }
    for (int att = 0; att < 2; att++)   
        for (int dk = 0; dk < 81; dk++) {
            ZBB nb = 0;
            for (int s = 0; s < 81; s++)
                for (int t = PAWN; t <= DRAGON; t++) {
                    if (t == KING || MV_SDN[att][t])
                        continue;
                    const int pt = IS_PROMOTABLE[t] ? PROMO[t] : 0;
                    for (int k = 0; k < MV_STN[att][t][s]; k++) {
                        const int to = MV_ST[att][t][s][k];
                        if ((MVSTBB[att][t][to] & SQBB[dk]) || (pt && (MVSTBB[att][pt][to] & SQBB[dk])))
                            nb |= SQBB[s];
                    }
                }
            M1N_NEAR[att][dk] = nb;
        }
}

static inline int is_attacked_occ(Pos* p, int sq, int by, const ZBB occ) {
    int* b = p->b;
    const StepAtk* sa = STEP_ATK[by][sq];
    int n = STEP_ATK_N[by][sq];
    (void) sa;
    (void) n;
    for (ZBB c = p->occc[by] & STEPBB[by][sq]; c; c &= c - 1) {
        int q = bb_lsb(c);
        if ((1ULL << b[q]) & STEP_REL[by][q - sq + 19])
            return 1;
    }
    if (p->slo[by] & ORTHBB[sq])
        for (int d = 0; d < 4; d++) {
            if (!(p->slo[by] & RAYBB[sq][d]))
                continue;
            ZBB m = occ & RAYBB[sq][d];
            int pc = b[bb_first(m, d)];
            if (pcolor(pc) == by) {
                int t = ptype(pc);
                if (t == ROOK || t == DRAGON)
                    return 1;
                if (t == LANCE && d == LANCE_INDIR[by])
                    return 1;
            }
        }
    if (p->sld[by] & DIAGBB[sq])
        for (int d = 4; d < 8; d++) {
            if (!(p->sld[by] & RAYBB[sq][d]))
                continue;
            ZBB m = occ & RAYBB[sq][d];
            int pc = b[bb_first(m, d)];
            if (pcolor(pc) == by) {
                int t = ptype(pc);
                if (t == BISHOP || t == HORSE)
                    return 1;
            }
        }
    return 0;
}
static int is_attacked(Pos* p, int sq, int by) { return is_attacked_occ(p, sq, by, p->occc[0] | p->occc[1]); }

static inline int king_move_safe(Pos* p, int from, int to, int side) { return !is_attacked_occ(p, to, side ^ 1, (p->occc[0] | p->occc[1]) & ~SQBB[from]); }

static inline int slide_att_occ(Pos* p, int sq, int by, const ZBB occ) {
    int* b = p->b;
    if (p->slo[by] & ORTHBB[sq])
        for (int d = 0; d < 4; d++) {
            if (!(p->slo[by] & RAYBB[sq][d]))
                continue;
            ZBB m = occ & RAYBB[sq][d];
            int pc = b[bb_first(m, d)];
            if (pcolor(pc) == by) {
                int t = ptype(pc);
                if (t == ROOK || t == DRAGON)
                    return 1;
                if (t == LANCE && d == LANCE_INDIR[by])
                    return 1;
            }
        }
    if (p->sld[by] & DIAGBB[sq])
        for (int d = 4; d < 8; d++) {
            if (!(p->sld[by] & RAYBB[sq][d]))
                continue;
            ZBB m = occ & RAYBB[sq][d];
            int pc = b[bb_first(m, d)];
            if (pcolor(pc) == by) {
                int t = ptype(pc);
                if (t == BISHOP || t == HORSE)
                    return 1;
            }
        }
    return 0;
}

static inline ZBB ring_step_att(Pos* p, int K, int by) {
    ZBB sa = 0;
    for (ZBB c = p->occc[by] & KLZONE[by][K]; c; c &= c - 1) {
        int q = bb_lsb(c);
        sa |= MVSTBB[by][ptype(p->b[q])][q];
    }
    return sa;
}
static inline int in_check(Pos* p, int col) { return p->ksq[col] >= 0 && is_attacked(p, p->ksq[col], col ^ 1); }


static inline int in_zone(int s, int col) {
    int r = RNK(s);
    return col == BLACK ? r <= 2 : r >= 6;
}
static inline int last_rank(int s, int col) {
    int r = RNK(s);
    return col == BLACK ? r == 0 : r == 8;
}
static inline int last_two(int s, int col) {
    int r = RNK(s);
    return col == BLACK ? r <= 1 : r >= 7;
}

static int nifu(Pos* p, int col, int c) {
    int tg = mkpc(PAWN, col);
    for (int r = 0; r < 9; r++)
        if (p->b[r * 9 + c] == tg)
            return 1;
    return 0;
}

static void emit(int from, int to, int t, int col, int* out, int* n) {
    int canp = IS_PROMOTABLE[t] && (in_zone(from, col) || in_zone(to, col));
    if (canp)
        out[(*n)++] = MV(from, to, 1, 0);
    int must = ((t == PAWN || t == LANCE) && last_rank(to, col)) || (t == KNIGHT && last_two(to, col));
    if (!must)
        out[(*n)++] = MV(from, to, 0, 0);
}



static inline int gen_board_z(Pos* p, int col, int* out, const ZBB zone, const int8_t* disc) {
    int n = 0;
    int* b = p->b;
    for (ZBB c = p->occc[col]; c; c &= c - 1) {
        int s = bb_lsb(c);
        int pc = b[s];
        int t = ptype(pc);
        if (disc && !disc[s] && !(MVREACH[col][t][s] & zone))
            continue;
        const ZBB zk = (disc && !disc[s]) ? zone : ~(ZBB) 0;   
        int* st = MV_ST[col][t][s];
        int sn = MV_STN[col][t][s];
        for (int k = 0; k < sn; k++) {
            int to = st[k];
            if (!(zk & SQBB[to]))
                continue;
            int tp = b[to];
            if (tp) {
                if (pcolor(tp) == col || ptype(tp) == KING)
                    continue;
            }
            emit(s, to, t, col, out, &n);
        }
        int sdn = MV_SDN[col][t];
        for (int di = 0; di < sdn; di++) {
            int dir = MV_SDIR[col][t][di];
            if (!(zk & RAYBB[s][dir]))
                continue;
            const int* ray = RAY[s][dir];
            int len = RAYN[s][dir];
            for (int k = 0; k < len; k++) {
                int to = ray[k];
                int tp = b[to];
                if (!tp) {
                    if (zk & SQBB[to])
                        emit(s, to, t, col, out, &n);
                }
                else {
                    if (pcolor(tp) != col && ptype(tp) != KING && (zk & SQBB[to]))
                        emit(s, to, t, col, out, &n);
                    break;
                }
            }
        }
    }
    return n;
}
static int gen_board(Pos* p, int col, int* out) { return gen_board_z(p, col, out, ~(ZBB) 0, NULL); }   
static int droppable_at(Pos* p, int col, int t, int to) {   
    if (t == PAWN) {
        if (last_rank(to, col) || nifu(p, col, COL(to)))
            return 0;
    }
    else if (t == LANCE) {
        if (last_rank(to, col))
            return 0;
    }
    else if (t == KNIGHT) {
        if (last_two(to, col))
            return 0;
    }
    return 1;
}
static int gen_pseudo(Pos* p, int col, int* out) {
    int n = gen_board(p, col, out);
    int* b = p->b;
    static const int HT[7] = {PAWN, LANCE, KNIGHT, SILVER, GOLD, BISHOP, ROOK};
    for (int hi = 0; hi < 7; hi++) {
        int t = HT[hi];
        if (p->hand[col][t] == 0)
            continue;
        for (int to = 0; to < 81; to++) {
            if (b[to])
                continue;
            if (droppable_at(p, col, t, to))
                out[n++] = MV(DROP_FROM, to, 0, t);
        }
    }
    assert(n <= MAXMOVES);
    return n;
}


static __thread Undo ustack[4096];
static __thread int usp = 0;
static void make_move(Pos* p, int m) {
    assert(usp < 4095);   
    int col = p->side;
    int* b = p->b;
    uint64_t pk = p->key, pbk = p->bkey, pyb = p->ybk, pyh = p->yhk;
    int to = M_TO(m);
    if (IS_DROP(m)) {
        int dt = M_DROP(m);
        int pc = mkpc(dt, col);
        int cnt = p->hand[col][dt];
        p->key ^= Z_HAND[col][dt][cnt];
        p->hand[col][dt] = cnt - 1;
        b[to] = pc;
        p->yhk -= Y_HAND[col][dt];
        p->occc[col] |= SQBB[to];
        p->slo[col] |= SQBB[to] & SLOM[pc];
        p->sld[col] |= SQBB[to] & SLDM[pc];
        p->key ^= Z_PIECE[pc][to];
        p->bkey ^= Z_PIECE[pc][to];
        p->ybk ^= Y_PSQ[pc][to];
        ustack[usp++] = (Undo) {m, EMPTY, pk, pbk, pyb, pyh};
    }
    else {
        int from = M_FROM(m);
        int moved = b[from];
        int cap = b[to];
        p->key ^= Z_PIECE[moved][from];
        p->bkey ^= Z_PIECE[moved][from];
        p->ybk ^= Y_PSQ[moved][from];
        b[from] = EMPTY;
        p->occc[col] = (p->occc[col] & ~SQBB[from]) | SQBB[to];
        p->slo[col] &= ~SQBB[from];
        p->sld[col] &= ~SQBB[from];
        if (cap) {
            p->occc[col ^ 1] &= ~SQBB[to];
            p->slo[col ^ 1] &= ~SQBB[to];
            p->sld[col ^ 1] &= ~SQBB[to];
            p->key ^= Z_PIECE[cap][to];
            p->bkey ^= Z_PIECE[cap][to];
            p->ybk ^= Y_PSQ[cap][to];
            int base = DEMO[ptype(cap)];
            int cnt = p->hand[col][base];
            p->key ^= Z_HAND[col][base][cnt + 1];
            p->hand[col][base] = cnt + 1;
            p->yhk += Y_HAND[col][base];
        }
        int mt = ptype(moved);
        int nt = M_PROMO(m) ? PROMO[mt] : mt;
        int npc = mkpc(nt, col);
        b[to] = npc;
        p->key ^= Z_PIECE[npc][to];
        p->bkey ^= Z_PIECE[npc][to];
        p->ybk ^= Y_PSQ[npc][to];
        p->slo[col] |= SQBB[to] & SLOM[npc];
        p->sld[col] |= SQBB[to] & SLDM[npc];
        if (mt == KING)
            p->ksq[col] = to;
        ustack[usp++] = (Undo) {m, cap, pk, pbk, pyb, pyh};
    }
    p->side ^= 1;
    p->key ^= Z_SIDE;
    p->bkey ^= Z_SIDE;
    p->ybk ^= Y_SIDE;
}
static void unmake_move(Pos* p) {
    Undo u = ustack[--usp];
    p->side ^= 1;
    int col = p->side;
    int* b = p->b;
    int m = u.move;
    int to = M_TO(m);
    p->key = u.prevkey;
    p->bkey = u.prev_bkey;
    p->ybk = u.prev_ybk;
    p->yhk = u.prev_yhk;
    if (IS_DROP(m)) {
        int dt = M_DROP(m);
        b[to] = EMPTY;
        p->hand[col][dt]++;
        p->occc[col] &= ~SQBB[to];
        p->slo[col] &= ~SQBB[to];
        p->sld[col] &= ~SQBB[to];
    }
    else {
        int from = M_FROM(m);
        int mt = ptype(b[to]);
        if (M_PROMO(m))
            mt = DEMO[mt];
        b[from] = mkpc(mt, col);
        b[to] = u.captured;
        p->occc[col] = (p->occc[col] & ~SQBB[to]) | SQBB[from];
        if (u.captured)
            p->occc[col ^ 1] |= SQBB[to];
        p->slo[col] = (p->slo[col] & ~SQBB[to]) | (SQBB[from] & SLOM[b[from]]);
        p->sld[col] = (p->sld[col] & ~SQBB[to]) | (SQBB[from] & SLDM[b[from]]);
        p->slo[col ^ 1] |= SQBB[to] & SLOM[u.captured];
        p->sld[col ^ 1] |= SQBB[to] & SLDM[u.captured];
        if (u.captured) {
            int base = DEMO[ptype(u.captured)];
            p->hand[col][base]--;
        }
        if (mt == KING)
            p->ksq[col] = from;
    }
}

static inline uint64_t child_key(const Pos* p, int m) {
    int col = p->side;
    uint64_t k = p->key ^ Z_SIDE;
    int to = M_TO(m);
    if (IS_DROP(m)) {
        int dt = M_DROP(m);
        return k ^ Z_HAND[col][dt][p->hand[col][dt]] ^ Z_PIECE[mkpc(dt, col)][to];
    }
    int from = M_FROM(m);
    int moved = p->b[from];
    int cap = p->b[to];
    k ^= Z_PIECE[moved][from];
    if (cap) {
        int base = DEMO[ptype(cap)];
        k ^= Z_PIECE[cap][to] ^ Z_HAND[col][base][p->hand[col][base] + 1];
    }
    int mt = ptype(moved);
    return k ^ Z_PIECE[mkpc(M_PROMO(m) ? PROMO[mt] : mt, col)][to];
}
static inline int own_safe(Pos* p, int mover) {
    int k = p->ksq[mover];
    return k < 0 || !is_attacked(p, k, mover ^ 1);
}


static long perft(Pos* p, int depth) {
    if (depth == 0)
        return 1;
    int mv[MAXMOVES];
    int n = gen_pseudo(p, p->side, mv);
    long tot = 0;
    int col = p->side;
    for (int i = 0; i < n; i++) {
        make_move(p, mv[i]);
        if (own_safe(p, col))
            tot += perft(p, depth - 1);
        unmake_move(p);
    }
    return tot;
}

static int is_mated(Pos* p);
static int gen_legal(Pos* p, int* out);
#define IS_MATED_KEEPPINS(p, dst) \
    do { \
        int8_t _pin_save[81]; \
        memcpy(_pin_save, g_pin, sizeof(_pin_save)); \
        (dst) = is_mated(p); \
        memcpy(g_pin, _pin_save, sizeof(_pin_save)); \
    } while (0)
static long g_vm_checked = 0;
static long perft_verify_ismated(Pos* p, int depth) {
    {
        int buf[MAXMOVES];
        int nl = gen_legal(p, buf);
        int im = is_mated(p);
        g_vm_checked++;
        if ((nl == 0) != (im != 0)) {
            fprintf(stderr, "IS_MATED MISMATCH: gen_legal=%d is_mated=%d side=%d\n", nl, im, p->side);
            abort();
        }
    }
    if (depth == 0)
        return 1;
    int mv[MAXMOVES];
    int n = gen_pseudo(p, p->side, mv);
    long tot = 0;
    int col = p->side;
    for (int i = 0; i < n; i++) {
        make_move(p, mv[i]);
        if (own_safe(p, col))
            tot += perft_verify_ismated(p, depth - 1);
        unmake_move(p);
    }
    return tot;
}


#define INF (1 << 28)

#define SH_MAX 60000
static inline int sh_dn(int sh) { return INF + 1 + (sh < 0 ? 0 : sh > SH_MAX ? SH_MAX : sh); }
static inline int dn_sh(int dn) { return dn > INF ? dn - INF - 1 : -1; }   



#define TWK 12
typedef struct {
    int pn, dn;
    uint32_t gen;
} TTRec;
typedef struct {
    uint64_t ah, dh;
} SHand;
typedef struct {
    uint64_t* bk;
    uint32_t* gen;
    SHand* h;
} SupTab;
struct ZCtx {
    uint32_t g_gen_ = 0;
    uint64_t* tt_key_ = NULL;
    TTRec* tt_rec_ = NULL;
    int g_attacker_ = 0;
    SupTab proof_tab_s_ {}, nomate_tab_s_ {};
    SupTab *proof_tab_ = NULL, *nomate_tab_ = NULL;
    int64_t g_limit_ = 0;   
    double g_t0_ = 0, g_tlimit_ = 0;
    uint64_t* tw_key_ = NULL;
    uint64_t (*tw_cause_)[TWK] = NULL;
    uint8_t *tw_n_ = NULL, *tw_used_ = NULL;
    long tw_live_ = 0;
    uint64_t* m3_key_ = NULL;
    uint32_t* m3_gen_ = NULL;
    void* mlh_tab_ = NULL;   
    uint64_t* lm_key_ = NULL;
    uint8_t *lm_val_ = NULL, *lm_used_ = NULL;
    long lm_nodes_ = 0, lm_limit_ = 0;
    jmp_buf lm_jmp_;
    int lm_honor_stop_ = 1;
    double lm_deadline_ = 0;
    double g_tes_deadline_ = 0;
};
static ZCtx g_ctx[2];
static thread_local ZCtx* zc = &g_ctx[0];
static inline void use_context(int i) { zc = &g_ctx[i == 1 ? 1 : 0]; }

#define g_gen zc->g_gen_
#define tt_key zc->tt_key_
#define tt_rec zc->tt_rec_
#define g_attacker zc->g_attacker_
#define proof_tab_s zc->proof_tab_s_
#define nomate_tab_s zc->nomate_tab_s_
#define proof_tab zc->proof_tab_
#define nomate_tab zc->nomate_tab_
#define g_limit zc->g_limit_
#define g_t0 zc->g_t0_
#define g_tlimit zc->g_tlimit_
#define tw_key zc->tw_key_
#define tw_cause zc->tw_cause_
#define tw_n zc->tw_n_
#define tw_used zc->tw_used_
#define tw_live zc->tw_live_
#define m3_key zc->m3_key_
#define m3_gen zc->m3_gen_
#define mlh_tab ((MlhEnt*) zc->mlh_tab_)
#define lm_key zc->lm_key_
#define lm_val zc->lm_val_
#define lm_used zc->lm_used_
#define lm_nodes zc->lm_nodes_
#define lm_limit zc->lm_limit_
#define lm_jmp zc->lm_jmp_
#define lm_honor_stop zc->lm_honor_stop_
#define lm_deadline zc->lm_deadline_
#define g_tes_deadline zc->g_tes_deadline_

#ifdef _WIN32
#else
#endif
static unsigned tt_bits, st_bits, tw_bits;
static size_t tt_size, st_size, tw_size;
static uint64_t tt_mask, st_mask, tw_mask;
static uint64_t phys_ram_bytes(void) {
#ifdef _WIN32
    MEMORYSTATUSEX ms;
    ms.dwLength = sizeof(ms);
    if (GlobalMemoryStatusEx(&ms))
        return (uint64_t) ms.ullTotalPhys;
#else
    long pg = sysconf(_SC_PHYS_PAGES), ps = sysconf(_SC_PAGE_SIZE);
    if (pg > 0 && ps > 0)
        return (uint64_t) pg * (uint64_t) ps;
#endif
    return 8ULL << 30; 
}
static unsigned fit_bits(uint64_t budget, unsigned entry, unsigned lo, unsigned hi) {
    unsigned b = lo;
    while (b < hi && ((uint64_t) entry << (b + 1)) <= budget)
        b++;
    return b;
}
static void hash_autosize_once(void);
static void hash_autosize(void) {
    static std::once_flag once;
    std::call_once(once, hash_autosize_once);
}   
static void hash_autosize_once(void) {
    uint64_t budget;
    const char* ev = getenv("ZYFAMATE_HASH_MB");
    
    if (ev && atoll(ev) > 0) {
        budget = (uint64_t) atoll(ev) << 20;
        uint64_t cap = phys_ram_bytes() / 2;
        if (budget < (16ULL << 20))
            budget = 16ULL << 20;
        if (cap > (16ULL << 20) && budget > cap)
            budget = cap;
    }
    else {
        budget = phys_ram_bytes() / 16;
        if (budget < (256ULL << 20))
            budget = 256ULL << 20;
        if (budget > (8ULL << 30))
            budget = 8ULL << 30;
    }
    
    tt_bits = fit_bits(budget * 55 / 100, 20, 20, 30);
    st_bits = fit_bits(budget * 35 / 100, 64, 18, 28);
    tw_bits = fit_bits(budget * 10 / 100, 106, 16, 24);
    
    tt_size = (size_t) 1 << tt_bits;
    tt_mask = tt_size - 1;
    st_size = (size_t) 1 << st_bits;
    st_mask = st_size - 1;
    tw_size = (size_t) 1 << tw_bits;
    tw_mask = tw_size - 1;
    fprintf(stderr, "info hash tt=2^%u st=2^%u tw=2^%u (budget=%lluMB)\n",
            tt_bits, st_bits, tw_bits, (unsigned long long) (budget >> 20));
}
#define TTSIZE tt_size
#define TTMASK tt_mask
#define STSIZE st_size
#define STMASK st_mask
#define STBITS st_bits
#define TWSIZE tw_size
#define TWMASK tw_mask

static void zchk(const void* q, const char* what, uint64_t bytes) {
    if (!q) {
        fprintf(stderr, "info string FATAL: Zyfamate could not allocate %s (%llu MB). "
                        "Lower ZYFAMATE_HASH_MB.\n",
                what, (unsigned long long) (bytes >> 20));
        fflush(stderr);
        exit(1);
    }
}

#if defined(ZYFAMATE_HOST_YANEURAOU)

static void* zyf_big_alloc(size_t n) {
    if (n < (2u << 20))
        return (std::malloc) (n);
    void* p = YaneuraOu::aligned_large_pages_alloc(n);
#if !defined(_WIN32)   
    if (p)
        std::memset(p, 0, n);
#endif
    return p;
}
#define ZMALLOC(lhs, n, what) \
    do { \
        (lhs) = (decltype(lhs)) zyf_big_alloc(n); \
        zchk((lhs), (what), (uint64_t) (n)); \
    } while (0)
#define ZCALLOC(lhs, c, s, what) \
    do { \
        size_t _zn = (size_t) (c) * (size_t) (s); \
        (lhs) = (decltype(lhs)) (_zn < (2u << 20) ? (void*) (std::calloc) ((c), (s)) : zyf_big_alloc(_zn)); \
        zchk((lhs), (what), (uint64_t) _zn); \
    } while (0)
#elif defined(_WIN64)

static void* zyf_big_alloc(size_t n) {
    if (n < (2u << 20))
        return (std::malloc) (n);
    static const SIZE_T lp = [] {
        const char* e = getenv("ZYFAMATE_LARGE_PAGES");
        SIZE_T m = (e && e[0] == '0') ? 0 : GetLargePageMinimum();
        HANDLE tok;
        TOKEN_PRIVILEGES tp = {};
        if (!m || !OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &tok))
            return (SIZE_T) 0;
        tp.PrivilegeCount = 1;
        tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
        const int ok = LookupPrivilegeValueA(NULL, "SeLockMemoryPrivilege", &tp.Privileges[0].Luid)
                    && AdjustTokenPrivileges(tok, FALSE, &tp, 0, NULL, NULL) && GetLastError() == ERROR_SUCCESS;
        CloseHandle(tok);
        return ok ? m : (SIZE_T) 0;
    }();
    void* p = lp ? VirtualAlloc(NULL, (n + lp - 1) & ~(lp - 1), MEM_RESERVE | MEM_COMMIT | MEM_LARGE_PAGES, PAGE_READWRITE) : NULL;
    static std::atomic<int> said {0};
    if (p && !said.exchange(1))
        fprintf(stderr, "info string Zyfamate: Large Pages are used.\n");
    return p ? p : VirtualAlloc(NULL, n, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
}
#define ZMALLOC(lhs, n, what) \
    do { \
        (lhs) = (decltype(lhs)) zyf_big_alloc(n); \
        zchk((lhs), (what), (uint64_t) (n)); \
    } while (0)
#define ZCALLOC(lhs, c, s, what) \
    do { \
        size_t _zn = (size_t) (c) * (size_t) (s); \
        (lhs) = (decltype(lhs)) (_zn < (2u << 20) ? (void*) (std::calloc) ((c), (s)) : zyf_big_alloc(_zn)); \
        zchk((lhs), (what), (uint64_t) _zn); \
    } while (0)
#else
#define ZMALLOC(lhs, n, what) \
    do { \
        (lhs) = malloc(n); \
        zchk((lhs), (what), (uint64_t) (n)); \
    } while (0)
#define ZCALLOC(lhs, c, s, what) \
    do { \
        (lhs) = calloc((c), (s)); \
        zchk((lhs), (what), (uint64_t) (c) * (uint64_t) (s)); \
    } while (0)
#endif



static void tt_init() {
    hash_autosize();
    if (!tt_key) {
        ZMALLOC(tt_key, sizeof(uint64_t) * TTSIZE, "tt_key");
        ZCALLOC(tt_rec, TTSIZE, sizeof(TTRec), "tt_rec");
    }
}
static inline void tt_prefetch(uint64_t k) {
    __builtin_prefetch(&tt_key[k & TTMASK]);
    __builtin_prefetch(&tt_key[(k + 7) & TTMASK]);
    __builtin_prefetch(&tt_rec[k & TTMASK]);
    __builtin_prefetch(&tt_rec[(k + 5) & TTMASK]);   
    __builtin_prefetch((const char*) &tt_rec[(k + 7) & TTMASK] + sizeof(TTRec) - 1);
}
static inline void tt_clear_gen() {
    for (size_t i = 0; i < TTSIZE; i++)
        tt_rec[i].gen = 0;
}

// Credit: proof retention after KeepOnlyProofs of Suisho-BM (tayayan, read at 401452eb82).

#define PROOF_GEN 0xFFFFFFFFu
static int g_keep_proofs = 0;
static std::atomic<long> g_proof_hits {0};
static inline uint64_t tt_salt() { return g_attacker ? 0x9E3779B97F4A7C15ULL : 0x5851F42D4C957F2DULL; }
static int tt_find_keep(uint64_t k) {
    int i = (int) (k & TTMASK);
    for (int j = 0; j < 8; j++) {
        int x = (i + j) & TTMASK;
        if (tt_key[x] == k) {
            if (tt_rec[x].gen == g_gen)
                return x;
            if (tt_rec[x].gen == PROOF_GEN) {
                ++g_proof_hits;
                return x;
            }
        }
    }
    return -1;
}
static void tt_store_keep(uint64_t k, int pn, int dn) {
    int i = (int) (k & TTMASK);
    int slot = -1, fr = -1;
    for (int j = 0; j < 8; j++) {
        int x = (i + j) & TTMASK;
        if (tt_rec[x].gen == g_gen || tt_rec[x].gen == PROOF_GEN) {
            if (tt_key[x] == k) {
                slot = x;
                break;
            }
        }
        else if (fr < 0)
            fr = x;
    }
    if (slot < 0)
        slot = (fr >= 0 ? fr : i);
    tt_rec[slot].gen = (pn == 0 && dn >= INF) ? PROOF_GEN : g_gen;
    tt_key[slot] = k;
    tt_rec[slot].pn = pn;
    tt_rec[slot].dn = dn;
}
static int tt_find(uint64_t k) {
    if (g_keep_proofs)
        return tt_find_keep(k ^ tt_salt());
    int i = (int) (k & TTMASK);
    for (int j = 0; j < 8; j++) {
        int x = (i + j) & TTMASK;
        if (tt_key[x] == k && tt_rec[x].gen == g_gen)
            return x;
    }
    return -1;
}
static void tt_read(uint64_t k, int* pn, int* dn) {
    int x = tt_find(k);
    if (x < 0) {
        *pn = 1;
        *dn = 1;
    }
    else {
        *pn = tt_rec[x].pn;
        *dn = tt_rec[x].dn;
    }
}
static void tt_store(uint64_t k, int pn, int dn) {
    if (g_keep_proofs) {
        tt_store_keep(k ^ tt_salt(), pn, dn);
        return;
    }
    int i = (int) (k & TTMASK);
    int slot = -1, fr = -1;
    for (int j = 0; j < 8; j++) {
        int x = (i + j) & TTMASK;
        if (tt_rec[x].gen == g_gen) {
            if (tt_key[x] == k) {
                slot = x;
                break;
            }
        }
        else if (fr < 0)
            fr = x;
    }
    if (slot < 0)
        slot = (fr >= 0 ? fr : i);
    tt_rec[slot].gen = g_gen;
    tt_key[slot] = k;
    tt_rec[slot].pn = pn;
    tt_rec[slot].dn = dn;
}

static unsigned g_order_variant = 0; 
// Credit: proof and disproof pieces: M. Seo, 「詰将棋を解くアルゴリズムにおける優越関係の効率的な利用について」, Game Programming Workshop 1999.

#define STPROBE 16


static int use_superior = 1;
static void sup_alloc(SupTab* t, const char* what) {
    ZCALLOC(t->bk, STSIZE, sizeof(uint64_t), what);
    ZCALLOC(t->gen, STSIZE, sizeof(uint32_t), what);
    ZCALLOC(t->h, STSIZE, sizeof(SHand), what);
}
static void sup_clear(SupTab* t) {
    memset(t->bk, 0, STSIZE * sizeof(uint64_t));
    memset(t->gen, 0, STSIZE * sizeof(uint32_t));
    memset(t->h, 0, STSIZE * sizeof(SHand));
}
static void sup_init() {
    hash_autosize();
    if (!proof_tab) {
        sup_alloc(&proof_tab_s, "proof_tab");
        sup_alloc(&nomate_tab_s, "nomate_tab");
        proof_tab = &proof_tab_s;
        nomate_tab = &nomate_tab_s;
    }
}
static inline int sup_idx(uint64_t bk) { return (int) ((bk * 0x9E3779B97F4A7C15ULL) >> (64 - STBITS)); }
static inline void sup_prefetch(const SupTab* t, uint64_t bk) {   
    const int i0 = sup_idx(bk);
    __builtin_prefetch(&t->gen[i0]);
    __builtin_prefetch(&t->gen[(i0 + STPROBE - 1) & STMASK]);
    __builtin_prefetch(&t->bk[i0]);
    __builtin_prefetch(&t->bk[(i0 + 8) & STMASK]);
    __builtin_prefetch(&t->bk[(i0 + STPROBE - 1) & STMASK]);
}
static inline uint64_t hand_pack(Pos* p, int col) {
    uint64_t h = 0;
    for (int t = 1; t <= 7; t++)
        h |= (uint64_t) (uint8_t) p->hand[col][t] << (8 * (t - 1));
    return h;
}

static inline int subseteq(uint64_t a, uint64_t b) {
    const uint64_t H = 0x8080808080808080ULL;
    return (((b | H) - a) & H) == H;
}

static inline void sup_masks(const SupTab* t, int i0, uint64_t bk, unsigned* live, unsigned* hit) {
    unsigned g = 0, k = 0;
    for (int j = 0; j < STPROBE; j++) {
        int x = (i0 + j) & STMASK;
        if (t->gen[x] == g_gen) {
            g |= 1u << j;
            if (t->bk[x] == bk)
                k |= 1u << j;
        }
    }
    *live = g;
    *hit = k;
}

static int sup_mate(uint64_t bk, uint64_t A, uint64_t D) {
    int i0 = sup_idx(bk);
    unsigned live, hit;
    sup_masks(proof_tab, i0, bk, &live, &hit);
    for (; hit; hit &= hit - 1) {
        const SHand* e = &proof_tab->h[(i0 + __builtin_ctz(hit)) & STMASK];
        if (subseteq(e->ah, A) && subseteq(D, e->dh))
            return 1;
    }
    return 0;
}

static int sup_nomate(uint64_t bk, uint64_t A, uint64_t D) {
    int i0 = sup_idx(bk);
    unsigned live, hit;
    sup_masks(nomate_tab, i0, bk, &live, &hit);
    for (; hit; hit &= hit - 1) {
        const SHand* e = &nomate_tab->h[(i0 + __builtin_ctz(hit)) & STMASK];
        if (subseteq(A, e->ah) && subseteq(e->dh, D))
            return 1;
    }
    return 0;
}

static void sup_rec(SupTab* tab, uint64_t bk, uint64_t A, uint64_t D) {
    int i0 = sup_idx(bk);
    unsigned live, hit;
    sup_masks(tab, i0, bk, &live, &hit);
    if (hit) {
        SHand* e = &tab->h[(i0 + __builtin_ctz(hit)) & STMASK];
        e->ah = A;
        e->dh = D;
        return;
    }
    unsigned fr = ~live & ((1u << STPROBE) - 1);
    int s = fr ? (i0 + __builtin_ctz(fr)) & STMASK : (i0 & STMASK);
    tab->gen[s] = g_gen;
    tab->bk[s] = bk;
    tab->h[s].ah = A;
    tab->h[s].dh = D;
}

static __thread int64_t g_nodes;   
static __thread jmp_buf g_jmp;   

static __thread int g_stop_reason = 0;

static __thread unsigned g_poll_mask = 8191;
static std::atomic<int> g_stop {0};
static int g_parallel = 0;
static std::atomic<int> g_usi_user_stop {0};
static std::atomic<int> g_usi_pv_live {0};   
static volatile int g_usi_mode = 0;
static double g_usi_last_info = 0;
static __thread uint64_t g_path[4096];
static __thread int g_pathlen;
static int on_path(uint64_t k) {   
    const int n = g_pathlen;
    const uint64_t* a = g_path;
    uint64_t f = 0;
    for (int i = 0; i < n; i++)
        f |= (uint64_t) (a[i] == k);
    return f != 0;
}

// Credit: A. Kishimoto, M. Müller, "A General Solution to the Graph History Interaction Problem", AAAI 2004.




static void twin_init() {
    hash_autosize();
    if (!tw_key) {
        ZMALLOC(tw_key, sizeof(uint64_t) * TWSIZE, "tw_key");
        ZMALLOC(tw_cause, sizeof(uint64_t) * TWK * TWSIZE, "tw_cause");
        ZMALLOC(tw_n, TWSIZE, "tw_n");
        ZMALLOC(tw_used, TWSIZE, "tw_used");
    }
    memset(tw_used, 0, TWSIZE);
    tw_live = 0;
}

static int twin_find(uint64_t k) {
    if (!tw_used || tw_live == 0)
        return -1;
    int i = (int) (k & TWMASK);
    for (int j = 0; j < 8; j++) {
        int x = (i + j) & TWMASK;
        if (tw_used[x] == 0)
            return -1;
        if (tw_used[x] == 1 && tw_key[x] == k)
            return x;
    }
    return -1;
}
static void twin_remove(uint64_t k) {
    int x = twin_find(k);
    if (x >= 0) {
        tw_used[x] = 2;
        --tw_live;
    }
}
static void twin_put(uint64_t k, const uint64_t* causes, int n) {
    if (n > TWK)
        n = TWK;
    int i = (int) (k & TWMASK), slot = -1;
    for (int j = 0; j < 8; j++) {
        int x = (i + j) & TWMASK;
        if (tw_used[x] == 1 && tw_key[x] == k) {
            slot = x;
            break;
        }
        if (tw_used[x] != 1 && slot < 0)
            slot = x;
        if (tw_used[x] == 0)
            break;
    }
    if (slot < 0)
        slot = i & TWMASK;
    
    if (tw_used[slot] == 1 && tw_key[slot] != k)
        tt_store(tw_key[slot], 1, 1);
    if (tw_used[slot] != 1)
        ++tw_live;
    tw_used[slot] = 1;
    tw_key[slot] = k;
    tw_n[slot] = n;
    for (int t = 0; t < n; t++)
        tw_cause[slot][t] = causes[t];
}

#define TW_OVF 255
static long g_tw_ovf_put = 0, g_tw_all_rej = 0;
static uint64_t path_prefix_hash(int d) {
    uint64_t h = 0x9E3779B97F4A7C15ull;
    for (int i = 0; i < d; i++)
        h = (h ^ g_path[i]) * 0x100000001B3ull + (uint64_t) i;
    return h;
}
static int twin_cause_on_path(int x) {
    if (tw_n[x] == TW_OVF) {
        const int d = (int) tw_cause[x][1];
        return g_pathlen >= d && path_prefix_hash(d) == tw_cause[x][0];
    }
    int any = 0;
    for (int t = 0; t < tw_n[x]; t++) {
        if (!on_path(tw_cause[x][t])) {
            if (any)
                ++g_tw_all_rej;
            return 0;
        }
        any = 1;
    }
    return tw_n[x] > 0;
}
static inline void rt_add(uint64_t* rt, int* rtn, int* ovf, uint64_t a) {
    for (int j = 0; j < *rtn; j++)
        if (rt[j] == a)
            return;
    if (*rtn < 64)
        rt[(*rtn)++] = a;
    else
        *ovf = 1;
}

static void tt_read_ghi_rt(uint64_t k, int* pn, int* dn, uint64_t* rt, int* rtn, int* ovf) {
    int x = tt_find(k);
    if (x < 0) {
        *pn = 1;
        *dn = 1;
        return;
    }
    int tw = twin_find(k);
    if (tw >= 0) {
        if (twin_cause_on_path(tw)) {
            *pn = INF;
            *dn = 0;
            if (tw_n[tw] == TW_OVF)
                *ovf = 1;
            else
                for (int t = 0; t < tw_n[tw]; t++)
                    rt_add(rt, rtn, ovf, tw_cause[tw][t]);
        }
        else {
            *pn = 1;
            *dn = 1;
        }
        return;
    }
    *pn = tt_rec[x].pn;
    *dn = tt_rec[x].dn;
}
static void tt_read_ghi(uint64_t k, int* pn, int* dn) {
    int x = tt_find(k);
    if (x < 0) {
        *pn = 1;
        *dn = 1;
        return;
    }
    int tw = twin_find(k);
    if (tw >= 0) {
        if (twin_cause_on_path(tw)) {
            *pn = INF;
            *dn = 0;
        }
        else {
            *pn = 1;
            *dn = 1;
        }
        return;
    }
    *pn = tt_rec[x].pn;
    *dn = tt_rec[x].dn;
}
static int finalize_ghi(uint64_t key, int pn, int dn, const uint64_t* rt, int rtn, uint64_t* out, int ovf) {
    if (pn == 0) {
        tt_store(key, 0, dn > INF ? dn : INF);   
        twin_remove(key);
        return 0;
    }
    if (dn == 0) {
        int no = 0;
        for (int i = 0; i < rtn; i++) {
            uint64_t k = rt[i];
            if (k != key && on_path(k)) {
                int dup = 0;
                for (int j = 0; j < no; j++)
                    if (out[j] == k) {
                        dup = 1;
                        break;
                    }
                if (!dup && no < TWK)
                    out[no++] = k;
                else if (!dup)
                    ovf = 1;   
            }
        }
        tt_store(key, INF, 0);
        if (ovf) {   
            const int d = g_pathlen > 0 ? g_pathlen - 1 : 0;
            uint64_t hd[2] = {path_prefix_hash(d), (uint64_t) d};
            twin_put(key, hd, 2);
            const int x = twin_find(key);
            if (x >= 0)
                tw_n[x] = TW_OVF;
            ++g_tw_ovf_put;
            return -1;
        }
        if (no > 0) {
            twin_put(key, out, no);
            return no;
        }
        twin_remove(key);
        return 0;
    }
    tt_store(key, pn, dn);
    twin_remove(key);
    return 0;
}

static double now() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

static const int RD8[8][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}, {-1, -1}, {-1, 1}, {1, -1}, {1, 1}};
static __thread int8_t g_pin[81];   

static int g_verify = 0;
static int isPinner(int Qpc, int d) {
    int t = ptype(Qpc);
    if (d < 4) {
        if (t == ROOK || t == DRAGON)
            return 1;
        if (t == LANCE) {
            int fr = (pcolor(Qpc) == BLACK) ? -1 : 1;
            return RD8[d][1] == 0 && fr == -RD8[d][0];
        }
        return 0;
    }
    return t == BISHOP || t == HORSE;
}
static void compute_pins(Pos* p, int me) {
    memset(g_pin, 0, sizeof(g_pin));
    int K = p->ksq[me];
    if (K < 0)
        return;
    int* b = p->b;
    int en = me ^ 1;
    const ZBB occ = p->occc[0] | p->occc[1];
    for (int d = 0; d < 8; d++) {
        if (!((d < 4 ? p->slo[en] : p->sld[en]) & RAYBB[K][d]))   
            continue;
        ZBB m = occ & RAYBB[K][d];
        if (!m)
            continue;
        int cand = bb_first(m, d);
        if (pcolor(b[cand]) != me)
            continue;
        m &= ~SQBB[cand];
        if (!m)
            continue;
        int pc = b[bb_first(m, d)];
        if (pcolor(pc) == en && isPinner(pc, d))
            g_pin[cand] = d + 1;
    }
}
static inline int colinearK(Pos* p, int K, int to, int pinidx) {
    (void) p;
    int d = pinidx - 1;
    int tr = RNK(to) - RNK(K), tc = COL(to) - COL(K);
    return tr * RD8[d][1] == tc * RD8[d][0];
}

static inline int board_legal(Pos* p, int side, int K, int from, int to) {
    if (ptype(p->b[from]) == KING)
        return king_move_safe(p, from, to, side);
    return !g_pin[from] || colinearK(p, K, to, g_pin[from]);
}
static __thread int8_t g_disc[81];   
static void compute_disc(Pos* p, int att) {      
    memset(g_disc, 0, sizeof(g_disc));
    int dk = p->ksq[att ^ 1];
    if (dk < 0)
        return;
    int* b = p->b;
    const ZBB occ = p->occc[0] | p->occc[1];
    for (int d = 0; d < 8; d++) {
        if (!((d < 4 ? p->slo[att] : p->sld[att]) & RAYBB[dk][d]))   
            continue;
        ZBB m = occ & RAYBB[dk][d];
        if (!m)
            continue;
        int cand = bb_first(m, d);
        if (pcolor(b[cand]) != att)
            continue;
        m &= ~SQBB[cand];
        if (!m)
            continue;
        int pc = b[bb_first(m, d)];
        if (pcolor(pc) == att && isPinner(pc, d))
            g_disc[cand] = d + 1;
    }
}
static int attacks_sq(Pos* p, int to, int T, int att, int dk, int from) { 
  
    if (MVSTBB[att][T][to] & SQBB[dk])
        return 1;
    if (!(MVREACH[att][T][to] & SQBB[dk]))   
        return 0;
    int sdn = MV_SDN[att][T];
    if (!sdn)
        return 0;
    ZBB occ = p->occc[0] | p->occc[1];
    if (from < 81)
        occ &= ~SQBB[from];
    for (int di = 0; di < sdn; di++) {
        int dir = MV_SDIR[att][T][di];
        ZBB m = occ & RAYBB[to][dir];
        if (m && bb_first(m, dir) == dk)
            return 1;
    }
    return 0;
}
static int gives_check_fast(Pos* p, int m, int att, int dk) {
    int to = M_TO(m), from = M_FROM(m), T;
    if (from == DROP_FROM)
        T = M_DROP(m);
    else {
        int mt = ptype(p->b[from]);
        T = M_PROMO(m) ? PROMO[mt] : mt;
    }
    if (attacks_sq(p, to, T, att, dk, from))
        return 1;                 
    if (from != DROP_FROM && g_disc[from] && !colinearK(p, dk, to, g_disc[from]))
        return 1; 
    return 0;
}

typedef struct {
    int from, to, moved, cap, kfrom;
} TB;
static inline TB tb_apply(Pos* p, int m) {
    int* b = p->b;
    int col = p->side;
    int to = M_TO(m);
    TB t;
    t.to = to;
    t.kfrom = -1;
    if (M_FROM(m) == DROP_FROM) {
        t.from = -1;
        t.moved = 0;
        t.cap = 0;
        b[to] = mkpc(M_DROP(m), col);
        p->occc[col] |= SQBB[to];
        p->slo[col] |= SQBB[to] & SLOM[b[to]];
        p->sld[col] |= SQBB[to] & SLDM[b[to]];
        return t;
    }
    int from = M_FROM(m);
    int moved = b[from];
    int cap = b[to];
    t.from = from;
    t.moved = moved;
    t.cap = cap;
    b[from] = EMPTY;
    p->occc[col] = (p->occc[col] & ~SQBB[from]) | SQBB[to];
    if (cap)
        p->occc[col ^ 1] &= ~SQBB[to];
    int mt = ptype(moved);
    b[to] = mkpc(M_PROMO(m) ? PROMO[mt] : mt, col);
    p->slo[col] = (p->slo[col] & ~SQBB[from]) | (SQBB[to] & SLOM[b[to]]);
    p->sld[col] = (p->sld[col] & ~SQBB[from]) | (SQBB[to] & SLDM[b[to]]);
    p->slo[col ^ 1] &= ~SQBB[to];
    p->sld[col ^ 1] &= ~SQBB[to];
    if (mt == KING) {
        t.kfrom = from;
        p->ksq[col] = to;
    }
    return t;
}
static inline void tb_revert(Pos* p, TB t) {
    int* b = p->b;
    if (t.from == -1) {
        b[t.to] = EMPTY;
        p->occc[p->side] &= ~SQBB[t.to];
        p->slo[p->side] &= ~SQBB[t.to];
        p->sld[p->side] &= ~SQBB[t.to];
        return;
    }
    b[t.from] = t.moved;
    b[t.to] = t.cap;
    if (t.kfrom >= 0)
        p->ksq[p->side] = t.kfrom;
    p->occc[p->side] = (p->occc[p->side] & ~SQBB[t.to]) | SQBB[t.from];
    if (t.cap)
        p->occc[p->side ^ 1] |= SQBB[t.to];
    {
        int c = p->side;
        p->slo[c] = (p->slo[c] & ~SQBB[t.to]) | (SQBB[t.from] & SLOM[t.moved]);
        p->sld[c] = (p->sld[c] & ~SQBB[t.to]) | (SQBB[t.from] & SLDM[t.moved]);
        p->slo[c ^ 1] |= SQBB[t.to] & SLOM[t.cap];
        p->sld[c ^ 1] |= SQBB[t.to] & SLDM[t.cap];
    }
}


static __attribute__((noinline)) int gen_checks_slow(Pos* p, int att, int dk, int* out) {
    int m = 0;
    int pm[MAXMOVES];
    int n = gen_pseudo(p, att, pm);
    for (int i = 0; i < n; i++) {
        int mv = pm[i], from = M_FROM(mv);
        TB t = tb_apply(p, mv);
        int legal = own_safe(p, att);
        tb_revert(p, t);
        if (!legal)
            continue;
        if (!(dk >= 0 && gives_check_fast(p, mv, att, dk)))
            continue;
        
        if (from == DROP_FROM && M_DROP(mv) == PAWN) {
            make_move(p, mv);
            int mated;
            IS_MATED_KEEPPINS(p, mated);
            unmake_move(p);
            if (mated)
                continue;
        }
        out[m++] = mv;
    }
    return m;
}
static __thread int g_gc_bm[MAXMOVES];   
static int gen_checks(Pos* p, int* out) {
    int att = p->side, def = att ^ 1;
    int K = p->ksq[att];
    int incheck = (K >= 0 && is_attacked(p, K, def));
    compute_pins(p, att);
    compute_disc(p, att);
    int dk = p->ksq[def];
    int* b = p->b;
    int m = 0;
    if (incheck || dk < 0) {
        m = gen_checks_slow(p, att, dk, out);
    }
    else {
        ZBB zone = STEPBB[att][dk];
        for (int d = 0; d < 8; d++)
            zone |= RAYBB[dk][d];   
        int* const bm = g_gc_bm;   
        int bn = gen_board_z(p, att, bm, zone, g_disc);                 
        for (int i = 0; i < bn; i++) {
            int mv = bm[i], from = M_FROM(mv), to = M_TO(mv);
            if (!(zone & SQBB[to]) && !g_disc[from])
                continue;              
            if (!board_legal(p, att, K, from, to))
                continue;
            if (!gives_check_fast(p, mv, att, dk))
                continue;
            out[m++] = mv;
        }
        
        const StepAtk* sa = STEP_ATK[att][dk];
        int sn = STEP_ATK_N[att][dk];
        for (int i = 0; i < sn; i++) {
            int q = sa[i].q;
            if (b[q])
                continue;
            uint64_t mask = sa[i].mask;
            if ((mask & (1ULL << mkpc(PAWN, att))) && p->hand[att][PAWN] && droppable_at(p, att, PAWN, q)) {
                
                int mv = MV(DROP_FROM, q, 0, PAWN);
                make_move(p, mv);
                int mated;
                IS_MATED_KEEPPINS(p, mated);
                unmake_move(p);
                if (!mated)
                    out[m++] = mv;
            }
            if ((mask & (1ULL << mkpc(KNIGHT, att))) && p->hand[att][KNIGHT] && droppable_at(p, att, KNIGHT, q))
                out[m++] = MV(DROP_FROM, q, 0, KNIGHT);
            if ((mask & (1ULL << mkpc(SILVER, att))) && p->hand[att][SILVER])
                out[m++] = MV(DROP_FROM, q, 0, SILVER);
            if ((mask & (1ULL << mkpc(GOLD, att))) && p->hand[att][GOLD])
                out[m++] = MV(DROP_FROM, q, 0, GOLD);
        }
        if (p->hand[att][LANCE]) {
            int d = LANCE_INDIR[att];
            const int* ray = RAY[dk][d];
            int len = RAYN[dk][d];
            for (int k = 0; k < len; k++) {
                int q = ray[k];
                if (b[q])
                    break;
                if (droppable_at(p, att, LANCE, q))
                    out[m++] = MV(DROP_FROM, q, 0, LANCE);
            }
        }
        if (p->hand[att][ROOK]) {
            for (int d = 0; d < 4; d++) {
                const int* ray = RAY[dk][d];
                int len = RAYN[dk][d];
                for (int k = 0; k < len; k++) {
                    int q = ray[k];
                    if (b[q])
                        break;
                    out[m++] = MV(DROP_FROM, q, 0, ROOK);
                }
            }
        }
        if (p->hand[att][BISHOP]) {
            for (int d = 4; d < 8; d++) {
                const int* ray = RAY[dk][d];
                int len = RAYN[dk][d];
                for (int k = 0; k < len; k++) {
                    int q = ray[k];
                    if (b[q])
                        break;
                    out[m++] = MV(DROP_FROM, q, 0, BISHOP);
                }
            }
        }
    }
    if (g_verify) {
        int pm[MAXMOVES];
        int n = gen_pseudo(p, att, pm);
        int ref[MAXMOVES], rn = 0;
        for (int i = 0; i < n; i++) {
            int mv = pm[i], from = M_FROM(mv);
            TB t = tb_apply(p, mv);
            int legal = own_safe(p, att);
            tb_revert(p, t);
            if (!legal)
                continue;
            if (!(dk >= 0 && gives_check_fast(p, mv, att, dk)))
                continue;
            if (from == DROP_FROM && M_DROP(mv) == PAWN) {
                make_move(p, mv);
                int any = 0;
                int dm[MAXMOVES];
                int dn = gen_pseudo(p, def, dm);
                for (int j = 0; j < dn; j++) {
                    TB t2 = tb_apply(p, dm[j]);
                    if (own_safe(p, def))
                        any = 1;
                    tb_revert(p, t2);
                    if (any)
                        break;
                }
                unmake_move(p);
                if (!any)
                    continue;
            }
            ref[rn++] = mv;
        }
        if (rn != m) {
            fprintf(stderr, "CHECK COUNT MISMATCH new=%d old=%d incheck=%d\n", m, rn, incheck);
            abort();
        }
        for (int i = 0; i < rn; i++) {
            int f = 0;
            for (int j = 0; j < m; j++)
                if (out[j] == ref[i]) {
                    f = 1;
                    break;
                }
            if (!f) {
                fprintf(stderr, "CHECK SET MISMATCH mv=%d\n", ref[i]);
                abort();
            }
        }
    }
    if (g_order_variant && m > 1) {
        const unsigned offset = unsigned((p->key ^ (uint64_t(g_order_variant) * 0x9e3779b97f4a7c15ULL)) % m);
        std::rotate(out, out + offset, out + m);
    }
    assert(m <= MAXMOVES);
    return m;
}

static int find_checkers(Pos* p, int side, int K, int* chk) {
    int by = side ^ 1, nc = 0;
    const StepAtk* sa = STEP_ATK[by][K];
    int n = STEP_ATK_N[by][K];
    (void) sa;
    (void) n;
    for (ZBB c = p->occc[by] & STEPBB[by][K]; c; c &= c - 1) {
        int q = bb_lsb(c);
        if ((1ULL << p->b[q]) & STEP_REL[by][q - K + 19]) {
            if (nc < 2)
                chk[nc] = q;
            nc++;
        }
    }
    const ZBB occ = p->occc[0] | p->occc[1];
    for (int d = 0; d < 8; d++) {
        if (!((d < 4 ? p->slo[by] : p->sld[by]) & RAYBB[K][d]))
            continue;
        ZBB m = occ & RAYBB[K][d];
        int sq = bb_first(m, d);
        int pc = p->b[sq];
        if (pcolor(pc) == by) {
            int t = ptype(pc), hit = 0;
            if (d < 4) {
                if (t == ROOK || t == DRAGON)
                    hit = 1;
                else if (t == LANCE && d == LANCE_INDIR[by])
                    hit = 1;
            }
            else {
                if (t == BISHOP || t == HORSE)
                    hit = 1;
            }
            if (hit) {
                if (nc < 2)
                    chk[nc] = sq;
                nc++;
            }
        }
    }
    return nc;
}

static void build_targets(int K, int C, char* tgt, int* btw, int* nb) {
    tgt[C] = 1;
    *nb = 0;
    int kr = K / 9, kc = K % 9, cr = C / 9, cc = C % 9;
    int dr = cr - kr, dc = cc - kc;
    if (dr == 0 || dc == 0 || dr == dc || dr == -dc) {
        int sr = (dr > 0) - (dr < 0), sc = (dc > 0) - (dc < 0);
        int r = kr + sr, c = kc + sc;
        while (r != cr || c != cc) {
            int s = r * 9 + c;
            tgt[s] = 1;
            btw[(*nb)++] = s;
            r += sr;
            c += sc;
        }
    }
}


static void gen_moves_to(Pos* p, int side, int T, int* out, int* pm, int K) {
    int tp = p->b[T];
    if (tp && (pcolor(tp) == side || ptype(tp) == KING))
        return;
    for (ZBB c = p->occc[side] & STEPBB[side][T]; c; c &= c - 1) {
        int s = bb_lsb(c);
        int pc = p->b[s];
        int t = ptype(pc);
        if (t == KING)
            continue;
        if (!(STEP_REL[side][s - T + 19] & (1ULL << pc)))
            continue;
        if (g_pin[s] && !colinearK(p, K, T, g_pin[s]))
            continue;
        emit(s, T, t, side, out, pm);
    }
    const ZBB occ = p->occc[0] | p->occc[1];
    for (int d = 0; d < 8; d++) {
        if (!((d < 4 ? p->slo[side] : p->sld[side]) & RAYBB[T][d]))   
            continue;
        ZBB m = occ & RAYBB[T][d];
        if (!m)
            continue;
        int s = bb_first(m, d);
        int pc = p->b[s];
        if (pcolor(pc) == side) {
            int t = ptype(pc), hit = 0;
            if (d < 4) {
                if (t == ROOK || t == DRAGON)
                    hit = 1;
                else if (t == LANCE && d == LANCE_INDIR[side])
                    hit = 1;
            }
            else {
                if (t == BISHOP || t == HORSE)
                    hit = 1;
            }
            if (hit && !(g_pin[s] && !colinearK(p, K, T, g_pin[s])))
                emit(s, T, t, side, out, pm);
        }
    }
}

static __attribute__((noinline)) int gen_legal_nocheck(Pos* p, int side, int K, int* out) {
    int m = 0;
    compute_pins(p, side);
    int pm[MAXMOVES];
    int n = gen_pseudo(p, side, pm);
    for (int i = 0; i < n; i++) {
        const int mv = pm[i], from = M_FROM(mv);
        if (from == DROP_FROM || board_legal(p, side, K, from, M_TO(mv)))
            out[m++] = mv;
    }
    return m;
}
static int gen_legal(Pos* p, int* out) {
    int side = p->side, K = p->ksq[side];
    int m = 0;
    
    int chk[2];
    int nc = K >= 0 ? find_checkers(p, side, K, chk) : 0;
    int incheck = (nc > 0);
    if (!incheck)
        m = gen_legal_nocheck(p, side, K, out);   
    else {
        if (nc == 0) {
            int pm[MAXMOVES];
            int n = gen_pseudo(p, side, pm);
            for (int i = 0; i < n; i++) {
                TB t = tb_apply(p, pm[i]);
                if (own_safe(p, side))
                    out[m++] = pm[i];
                tb_revert(p, t);
            }
        }
        else {
            char tgt[81];
            memset(tgt, 0, 81);
            int btw[16], nb = 0;
            if (nc == 1)
                build_targets(K, chk[0], tgt, btw, &nb);
            compute_pins(p, side);
            {
                int* st = MV_ST[side][KING][K];
                int sn = MV_STN[side][KING][K];          
                ZBB ksa = 0, kocc = 0;
                int kset = 0;
                for (int k = 0; k < sn; k++) {
                    int to = st[k];
                    int tp = p->b[to];
                    if (tp && (pcolor(tp) == side || ptype(tp) == KING))
                        continue;
                    int mv = MV(K, to, 0, 0);
                    if (!kset) {   
                        ksa = ring_step_att(p, K, side ^ 1);
                        kocc = (p->occc[0] | p->occc[1]) & ~SQBB[K];
                        kset = 1;
                    }
                    if (!(ksa & SQBB[to]) && !slide_att_occ(p, to, side ^ 1, kocc))
                        out[m++] = mv;
                }
            }
            if (nc == 1) {
                gen_moves_to(p, side, chk[0], out, &m, K);                       
                for (int j = 0; j < nb; j++)
                    gen_moves_to(p, side, btw[j], out, &m, K);          
                static const int HT[7] = {PAWN, LANCE, KNIGHT, SILVER, GOLD, BISHOP, ROOK};  
                for (int j = 0; j < nb; j++) {
                    int s = btw[j];
                    for (int hi = 0; hi < 7; hi++) {
                        int t = HT[hi];
                        if (p->hand[side][t] == 0)
                            continue;
                        if (droppable_at(p, side, t, s))
                            out[m++] = MV(DROP_FROM, s, 0, t);
                    }
                }
            }
        }
    }
    if (g_verify) {
        int pm[MAXMOVES];
        int n = gen_pseudo(p, side, pm);
        int ref[MAXMOVES], rn = 0;
        for (int i = 0; i < n; i++) {
            TB t = tb_apply(p, pm[i]);
            if (own_safe(p, side))
                ref[rn++] = pm[i];
            tb_revert(p, t);
        }
        if (rn != m) {
            fprintf(stderr, "LEGAL COUNT MISMATCH new=%d old=%d incheck=%d\n", m, rn, incheck);
            abort();
        }
        for (int i = 0; i < rn; i++) {
            int f = 0;
            for (int j = 0; j < m; j++)
                if (out[j] == ref[i]) {
                    f = 1;
                    break;
                }
            if (!f) {
                fprintf(stderr, "LEGAL SET MISMATCH mv=%d\n", ref[i]);
                abort();
            }
        }
    }
    assert(m <= MAXMOVES);
    return m;
}
static int has_legal(Pos* p, int side) {
    int pm[MAXMOVES];
    int n = gen_pseudo(p, side, pm);
    for (int i = 0; i < n; i++) {
        TB t = tb_apply(p, pm[i]);
        int ok = own_safe(p, side);
        tb_revert(p, t);
        if (ok)
            return 1;
    }
    return 0;
}



static __attribute__((noinline)) int is_mated_nocheck(Pos* p, int side, int K) {
    compute_pins(p, side);
    int pm[MAXMOVES];
    int n = gen_pseudo(p, side, pm);
    for (int i = 0; i < n; i++) {
        const int mv = pm[i], from = M_FROM(mv);
        if (from == DROP_FROM || board_legal(p, side, K, from, M_TO(mv)))
            return 0;
    }
    return 1;
}
static int is_mated(Pos* p) {
    int side = p->side, K = p->ksq[side];
    
    int chk[2];
    int nc = K >= 0 ? find_checkers(p, side, K, chk) : 0;
    int incheck = (nc > 0);
    if (!incheck)
        return is_mated_nocheck(p, side, K);   
    if (nc == 0) {
        int pm[MAXMOVES];
        int n = gen_pseudo(p, side, pm);          
        for (int i = 0; i < n; i++) {
            TB t = tb_apply(p, pm[i]);
            int ok = own_safe(p, side);
            tb_revert(p, t);
            if (ok)
                return 0;
        }
        return 1;
    }
    {
        int* st = MV_ST[side][KING][K];
        int sn = MV_STN[side][KING][K];        
        ZBB ksa = 0, kocc = 0;
        int kset = 0;
        for (int k = 0; k < sn; k++) {
            int to = st[k];
            int tp = p->b[to];
            if (tp && (pcolor(tp) == side || ptype(tp) == KING))
                continue;
            if (!kset) {   
                ksa = ring_step_att(p, K, side ^ 1);
                kocc = (p->occc[0] | p->occc[1]) & ~SQBB[K];
                kset = 1;
            }
            if (!(ksa & SQBB[to]) && !slide_att_occ(p, to, side ^ 1, kocc))
                return 0;
        }
    }
    if (nc >= 2)
        return 1;                                                 
    {
        char tgt[81];
        memset(tgt, 0, 81);
        int btw[16], nb = 0;
        build_targets(K, chk[0], tgt, btw, &nb);
        compute_pins(p, side);
        int tmp[64];   
        int m;
        m = 0;
        gen_moves_to(p, side, chk[0], tmp, &m, K);
        if (m)
            return 0;        
        for (int j = 0; j < nb; j++) {
            m = 0;
            gen_moves_to(p, side, btw[j], tmp, &m, K);
            if (m)
                return 0;
        }  
        static const int HT[7] = {PAWN, LANCE, KNIGHT, SILVER, GOLD, BISHOP, ROOK};
        for (int j = 0; j < nb; j++) {
            int s = btw[j];                              
            for (int hi = 0; hi < 7; hi++) {
                int t = HT[hi];
                if (p->hand[side][t] == 0)
                    continue;
                if (droppable_at(p, side, t, s))
                    return 0;
            }
        }
    }
    return 1;
}
static int use_plus = 1;
// Credit: 1+ε threshold: J. Pawlewicz, Ł. Lew, "Improving Depth-First PN-Search: 1 + ε Trick", Computers and Games 2006.
static int g_eps = 16;  

static int g_order = 0;
static int g_sort = 0;    

#define ZY_SEED_MAX 64
static const int ZY_PVAL[15] = {0, 1, 2, 2, 3, 4, 5, 6, 0, 3, 3, 3, 3, 7, 8};  


static int king_libs(Pos* p, int ks) {
    int att = g_attacker, libs = 0;
    ZBB ring = MVSTBB[0][KING][ks] & ~p->occc[att ^ 1];
    ZBB sa = ring_step_att(p, ks, att);
    ZBB occ = p->occc[0] | p->occc[1];
    for (ZBB m = ring & ~sa; m; m &= m - 1)
        libs += !slide_att_occ(p, bb_lsb(m), att, occ);
    return libs;
}

static int mv_score(Pos* p, int mv, int ks, int libs) {
    int s = libs * 6;                                 
    int to = M_TO(mv);
    
    if (!is_attacked(p, to, g_attacker))
        s += 3;
    
    {
        int cap = ustack[usp - 1].captured;
        if (cap) {
            int v = ZY_PVAL[ptype(cap)];
            s -= (v > 2 ? 2 : v);
        }
    }
    
    {
        int dr2 = RNK(to) - RNK(ks), dc2 = COL(to) - COL(ks);
        if (dr2 < 0)
            dr2 = -dr2;
        if (dc2 < 0)
            dc2 = -dc2;
        int d = dr2 > dc2 ? dr2 : dc2;
        s += (d > 3 ? 3 : d);
    }
    return s;
}
static void estimate_mv(Pos* p, int mv, int* epn, int* edn) {
    int def = g_attacker ^ 1;
    int ks = p->ksq[def];
    if (ks < 0) {
        *epn = 1;
        *edn = 1;
        return;
    }
    int libs = king_libs(p, ks);
    int e = libs + 1;                                   
    if (g_order && mv >= 0) {
        
        int s = mv_score(p, mv, ks, libs);
        if (s < 0)
            s = 0;
        e = s + 1;                                        
        if (e > ZY_SEED_MAX)
            e = ZY_SEED_MAX;               
    }
    if (p->side == g_attacker) {
        *epn = 1;
        *edn = e;
    }
    else {
        *epn = e;
        *edn = 1;
    }
}

static int move_quality(Pos* p, int mv) {
    int def = g_attacker ^ 1;
    int ks = p->ksq[def];
    if (ks < 0)
        return 0;
    return mv_score(p, mv, ks, king_libs(p, ks));
}



#ifndef MFD
#define MFD 3
#endif
static int g_mfd = MFD;
static int g_nodelay = 0;
static int g_snda = 1;   
static int mate_and(Pos* p, int depth);
static __thread int g_ms_cm[MFD + 1][MAXMOVES];   
static __thread int g_ms_dm[MFD + 1][MAXMOVES];


static int g_m3f = 1;
static int mate_search_with(Pos* p, int depth, const int* cm, int n) {   
    for (int i = 0; i < n; i++) {
        make_move(p, cm[i]);
        int r;
        if (on_path(p->key))
            r = 0;                   
        else {
            if ((!g_m3f || depth <= 1) && is_mated(p))
                r = 1;                 
            else if (depth <= 1)
                r = 0;
            else {
                g_path[g_pathlen++] = p->key;
                r = mate_and(p, depth - 1);
                g_pathlen--;
            }
        }
        
        if (r) {
            tt_store(p->key, 0, sh_dn(depth - 1));   
            twin_remove(p->key);
        }   
        unmake_move(p);
        if (r)
            return 1;
    }
    return 0;
}


static int g_m1f = 1;
static inline int m1f_att(int to, int T, int att, int r, ZBB occ) {   
    if (MVSTBB[att][T][to] & SQBB[r])
        return 1;
    if (!(MVREACH[att][T][to] & SQBB[r]))
        return 0;
    const ZBB o = occ | SQBB[r];
    for (int di = 0; di < MV_SDN[att][T]; di++) {
        const int dir = MV_SDIR[att][T][di];
        const ZBB m = o & RAYBB[to][dir];
        if (m && bb_first(m, dir) == r)
            return 1;
    }
    return 0;
}
static inline int m1f_slide(Pos* p, int sq, int by, const ZBB occ) {   
    const int* b = p->b;
    for (int d = 0; d < 8; d++) {
        if (!((d < 4 ? p->slo[by] : p->sld[by]) & RAYBB[sq][d]))
            continue;
        const ZBB m = occ & RAYBB[sq][d];
        if (!m)
            continue;
        const int pc = b[bb_first(m, d)];
        if (pcolor(pc) != by)
            continue;
        const int t = ptype(pc);
        if (d < 4 ? (t == ROOK || t == DRAGON || (t == LANCE && d == LANCE_INDIR[by])) : (t == BISHOP || t == HORSE))
            return 1;
    }
    return 0;
}
static int mate1_filtered(Pos* p, const int* cm, int n) {
    const int att = p->side, def = att ^ 1, K = p->ksq[def];
    if (K < 0 || n == 0)
        return mate_search_with(p, 1, cm, n);
    const ZBB occK = (p->occc[0] | p->occc[1]) & ~SQBB[K];
    const ZBB ring = MVSTBB[def][KING][K] & ~p->occc[def];
    ZBB F = 0;
    if (ring) {
        const ZBB sa = ring_step_att(p, K, att);
        for (ZBB c = ring & ~sa; c; c &= c - 1) {
            const int r = bb_lsb(c);
            if (!slide_att_occ(p, r, att, occK))
                F |= SQBB[r];
        }
    }
    if (!F)
        return mate_search_with(p, 1, cm, n);
    for (int i = 0; i < n; i++) {
        const int mv = cm[i], to = M_TO(mv), from = M_FROM(mv);
        int T;
        ZBB occ1 = occK | SQBB[to];
        if (from == DROP_FROM)
            T = M_DROP(mv);
        else {
            const int mt = ptype(p->b[from]);
            T = M_PROMO(mv) ? PROMO[mt] : mt;
            occ1 &= ~SQBB[from];
        }
        int esc = 0;
        for (ZBB c = F & ~SQBB[to]; c; c &= c - 1) {
            const int r = bb_lsb(c);
            if (m1f_att(to, T, att, r, occ1))
                continue;
            if (from != DROP_FROM && m1f_slide(p, r, att, occ1))
                continue;
            esc = 1;
            break;
        }
        if (!esc && mate_search_with(p, 1, cm + i, 1))
            return 1;
    }
    return 0;
}

static int g_m1g = 1;
static __thread int g_m1g_bm[MAXMOVES];
static inline int m1g_fit(int pc, int d, int by) {   
    if (!pc || pcolor(pc) != by)
        return 0;
    const int t = ptype(pc);
    return d < 4 ? (t == ROOK || t == DRAGON || (t == LANCE && d == LANCE_INDIR[by])) : (t == BISHOP || t == HORSE);
}
static inline int m1g_esc(Pos* p, int from, int to, int T, int att, ZBB F, ZBB occK) {   
    ZBB occ1 = occK | SQBB[to];
    if (from != DROP_FROM)
        occ1 &= ~SQBB[from];
    for (ZBB c = F & ~SQBB[to]; c; c &= c - 1) {
        const int r = bb_lsb(c);
        if (m1f_att(to, T, att, r, occ1))
            continue;
        if (from != DROP_FROM && m1f_slide(p, r, att, occ1))
            continue;
        return 1;
    }
    return 0;
}
static inline int m1g_mtype(Pos* p, int mv) {
    if (M_FROM(mv) == DROP_FROM)
        return M_DROP(mv);
    const int mt = ptype(p->b[M_FROM(mv)]);
    return M_PROMO(mv) ? PROMO[mt] : mt;
}
static inline ZBB m1g_cz(ZBB F, int def, int T) {   
    ZBB z = ~(ZBB) 0;
    for (ZBB c = F; c; c &= c - 1) {
        const int r = bb_lsb(c);
        z &= MVREACH[def][T][r] | SQBB[r];
    }
    return z;
}

static int m1g_gen(Pos* p, int* out, const ZBB F, const ZBB occK) {
    const int att = p->side, def = att ^ 1, Ka = p->ksq[att], dk = p->ksq[def];
    compute_pins(p, att);
    compute_disc(p, att);
    const int* b = p->b;
    ZBB zone = STEPBB[att][dk];
    for (int d = 0; d < 8; d++)
        zone |= RAYBB[dk][d];
    ZBB O = 0;   
    for (ZBB c = F; c; c &= c - 1) {
        const int r = bb_lsb(c);
        for (int d = 0; d < 8; d++) {
            if (!((d < 4 ? p->slo[att] : p->sld[att]) & RAYBB[r][d]))
                continue;
            ZBB m = occK & RAYBB[r][d];
            if (!m)
                continue;
            const int s1 = bb_first(m, d);
            if (pcolor(b[s1]) != att)
                continue;
            m &= ~SQBB[s1];
            if (m && m1g_fit(b[bb_first(m, d)], d, att))
                O |= SQBB[s1];
        }
    }
    ZBB cz[15];
    unsigned czd = 0;
#define M1G_CZ(T) ((czd >> (T) & 1) ? cz[T] : (czd |= 1u << (T), cz[T] = m1g_cz(F, def, (T))))
    int bn = 0;
    int* const bm = g_m1g_bm;
    for (ZBB c = p->occc[att]; c; c &= c - 1) {   
        const int s = bb_lsb(c);
        const int t = ptype(b[s]);
        ZBB zk = g_disc[s] ? ~(ZBB) 0 : zone;
        if (!(O & SQBB[s]))
            zk &= IS_PROMOTABLE[t] ? (M1G_CZ(t), cz[t] | M1G_CZ(PROMO[t])) : M1G_CZ(t);   
        if (!(MVREACH[att][t][s] & zk))
            continue;
        const int* st = MV_ST[att][t][s];
        const int sn = MV_STN[att][t][s];
        for (int k = 0; k < sn; k++) {
            const int to = st[k];
            if (!(zk & SQBB[to]))
                continue;
            const int tp = b[to];
            if (tp && (pcolor(tp) == att || ptype(tp) == KING))
                continue;
            emit(s, to, t, att, bm, &bn);
        }
        const int sdn = MV_SDN[att][t];
        for (int di = 0; di < sdn; di++) {
            const int dir = MV_SDIR[att][t][di];
            if (!(zk & RAYBB[s][dir]))
                continue;
            const int* ray = RAY[s][dir];
            const int len = RAYN[s][dir];
            for (int k = 0; k < len; k++) {
                const int to = ray[k];
                const int tp = b[to];
                if (!tp) {
                    if (zk & SQBB[to])
                        emit(s, to, t, att, bm, &bn);
                }
                else {
                    if (pcolor(tp) != att && ptype(tp) != KING && (zk & SQBB[to]))
                        emit(s, to, t, att, bm, &bn);
                    break;
                }
            }
        }
    }
    int m = 0;
    for (int i = 0; i < bn; i++) {
        const int mv = bm[i], from = M_FROM(mv), to = M_TO(mv);
        if (!(zone & SQBB[to]) && !g_disc[from])
            continue;
        if (!board_legal(p, att, Ka, from, to))
            continue;
        if (!gives_check_fast(p, mv, att, dk))
            continue;
        if (F && m1g_esc(p, from, to, m1g_mtype(p, mv), att, F, occK))
            continue;
        out[m++] = mv;
    }
#define M1G_DROP(T, q) \
    do { \
        if ((M1G_CZ(T) & SQBB[q]) && !(F && m1g_esc(p, DROP_FROM, (q), (T), att, F, occK))) \
            out[m++] = MV(DROP_FROM, (q), 0, (T)); \
    } while (0)
    const StepAtk* sa = STEP_ATK[att][dk];
    const int san = STEP_ATK_N[att][dk];
    for (int i = 0; i < san; i++) {   
        const int q = sa[i].q;
        if (b[q])
            continue;
        const uint64_t mask = sa[i].mask;
        if ((mask & (1ULL << mkpc(KNIGHT, att))) && p->hand[att][KNIGHT] && droppable_at(p, att, KNIGHT, q))
            M1G_DROP(KNIGHT, q);
        if ((mask & (1ULL << mkpc(SILVER, att))) && p->hand[att][SILVER])
            M1G_DROP(SILVER, q);
        if ((mask & (1ULL << mkpc(GOLD, att))) && p->hand[att][GOLD])
            M1G_DROP(GOLD, q);
    }
    if (p->hand[att][LANCE]) {
        const int d = LANCE_INDIR[att];
        const int* ray = RAY[dk][d];
        const int len = RAYN[dk][d];
        for (int k = 0; k < len; k++) {
            const int q = ray[k];
            if (b[q])
                break;
            if (droppable_at(p, att, LANCE, q))
                M1G_DROP(LANCE, q);
        }
    }
    if (p->hand[att][ROOK])
        for (int d = 0; d < 4; d++) {
            const int* ray = RAY[dk][d];
            const int len = RAYN[dk][d];
            for (int k = 0; k < len; k++) {
                const int q = ray[k];
                if (b[q])
                    break;
                M1G_DROP(ROOK, q);
            }
        }
    if (p->hand[att][BISHOP])
        for (int d = 4; d < 8; d++) {
            const int* ray = RAY[dk][d];
            const int len = RAYN[dk][d];
            for (int k = 0; k < len; k++) {
                const int q = ray[k];
                if (b[q])
                    break;
                M1G_DROP(BISHOP, q);
            }
        }
#undef M1G_DROP
#undef M1G_CZ
    return m;
}

static int g_m1h = 1;
static int g_m1n = 1;   
static inline ZBB m1h_cz(ZBB F, int def, int T, ZBB z) {   
    for (ZBB c = F; c && z; c &= c - 1) {
        const int r = bb_lsb(c);
        z &= MVREACH[def][T][r] | SQBB[r];
    }
    return z;
}
static int m1h_gen(Pos* p, int* out, const ZBB F, const ZBB occK) {
    const int att = p->side, def = att ^ 1, Ka = p->ksq[att], dk = p->ksq[def];
    compute_disc(p, att);
    const int* b = p->b;
    const ZBB zone = STEPBB[att][dk] | ORTHBB[dk] | DIAGBB[dk];
    ZBB O = 0;   
    for (ZBB c = F; c; c &= c - 1) {
        const int r = bb_lsb(c);
        for (int d = 0; d < 8; d++) {
            if (!((d < 4 ? p->slo[att] : p->sld[att]) & RAYBB[r][d]))
                continue;
            ZBB m = occK & RAYBB[r][d];
            if (!m)
                continue;
            const int s1 = bb_first(m, d);
            if (pcolor(b[s1]) != att)
                continue;
            m &= ~SQBB[s1];
            if (m && m1g_fit(b[bb_first(m, d)], d, att))
                O |= SQBB[s1];
        }
    }
    ZBB cz[15];
    unsigned czd = 0;
    const ZBB natt = ~p->occc[att], tz = zone & natt;   
#define M1G_CZ(T) ((czd >> (T) & 1) ? cz[T] : (czd |= 1u << (T), cz[T] = m1h_cz(F, def, (T), tz)))
    int bn = 0;
    int* const bm = g_m1g_bm;
    
    const ZBB vis = g_m1n ? p->occc[att] & (M1N_NEAR[att][dk] | p->slo[att] | p->sld[att] | ORTHBB[dk] | DIAGBB[dk])
                          : p->occc[att];
    for (ZBB c = vis; c; c &= c - 1) {   
        const int s = bb_lsb(c);
        const int t = ptype(b[s]);
        ZBB zk;
        if (!g_disc[s]) {
            if (t == KING)   
                continue;
            zk = (O & SQBB[s]) ? zone : IS_PROMOTABLE[t] ? (M1G_CZ(t), cz[t] | M1G_CZ(PROMO[t])) : M1G_CZ(t);   
        }
        else if (O & SQBB[s])
            zk = ~(ZBB) 0;
        else
            zk = m1h_cz(F, def, t, natt) | (IS_PROMOTABLE[t] ? m1h_cz(F, def, PROMO[t], natt) : 0);
        if (!(MVREACH[att][t][s] & zk))
            continue;
        const int* st = MV_ST[att][t][s];
        const int sn = MV_STN[att][t][s];
        for (int k = 0; k < sn; k++) {
            const int to = st[k];
            if (!(zk & SQBB[to]))
                continue;
            const int tp = b[to];
            if (tp && (pcolor(tp) == att || ptype(tp) == KING))
                continue;
            emit(s, to, t, att, bm, &bn);
        }
        const int sdn = MV_SDN[att][t];
        for (int di = 0; di < sdn; di++) {
            const int dir = MV_SDIR[att][t][di];
            if (!(zk & RAYBB[s][dir]))
                continue;
            const int* ray = RAY[s][dir];
            const int len = RAYN[s][dir];
            for (int k = 0; k < len; k++) {
                const int to = ray[k];
                const int tp = b[to];
                if (!tp) {
                    if (zk & SQBB[to])
                        emit(s, to, t, att, bm, &bn);
                }
                else {
                    if (pcolor(tp) != att && ptype(tp) != KING && (zk & SQBB[to]))
                        emit(s, to, t, att, bm, &bn);
                    break;
                }
            }
        }
    }
    if (bn)   
        compute_pins(p, att);
    int m = 0;
    for (int i = 0; i < bn; i++) {
        const int mv = bm[i], from = M_FROM(mv), to = M_TO(mv);
        if (!(zone & SQBB[to]) && !g_disc[from])
            continue;
        if (!board_legal(p, att, Ka, from, to))
            continue;
        if (!gives_check_fast(p, mv, att, dk))
            continue;
        if (F && m1g_esc(p, from, to, m1g_mtype(p, mv), att, F, occK))
            continue;
        out[m++] = mv;
    }
#define M1G_DROP(T, q) \
    do { \
        if ((M1G_CZ(T) & SQBB[q]) && !(F && m1g_esc(p, DROP_FROM, (q), (T), att, F, occK))) \
            out[m++] = MV(DROP_FROM, (q), 0, (T)); \
    } while (0)
    const StepAtk* sa = STEP_ATK[att][dk];
    const int san = STEP_ATK_N[att][dk];
    
    const int hn = p->hand[att][KNIGHT] && M1G_CZ(KNIGHT), hs = p->hand[att][SILVER] && M1G_CZ(SILVER),
              hg = p->hand[att][GOLD] && M1G_CZ(GOLD);
    if (hn | hs | hg)
    for (int i = 0; i < san; i++) {   
        const int q = sa[i].q;
        if (b[q])
            continue;
        const uint64_t mask = sa[i].mask;
        if ((mask & (1ULL << mkpc(KNIGHT, att))) && hn && droppable_at(p, att, KNIGHT, q))
            M1G_DROP(KNIGHT, q);
        if ((mask & (1ULL << mkpc(SILVER, att))) && hs)
            M1G_DROP(SILVER, q);
        if ((mask & (1ULL << mkpc(GOLD, att))) && hg)
            M1G_DROP(GOLD, q);
    }
    if (p->hand[att][LANCE] && (M1G_CZ(LANCE) & RAYBB[dk][LANCE_INDIR[att]])) {
        const int d = LANCE_INDIR[att];
        const int* ray = RAY[dk][d];
        const int len = RAYN[dk][d];
        for (int k = 0; k < len; k++) {
            const int q = ray[k];
            if (b[q])
                break;
            if (droppable_at(p, att, LANCE, q))
                M1G_DROP(LANCE, q);
        }
    }
    if (p->hand[att][ROOK])
        for (int d = 0; d < 4; d++) {
            if (!(M1G_CZ(ROOK) & RAYBB[dk][d]))
                continue;
            const int* ray = RAY[dk][d];
            const int len = RAYN[dk][d];
            for (int k = 0; k < len; k++) {
                const int q = ray[k];
                if (b[q])
                    break;
                M1G_DROP(ROOK, q);
            }
        }
    if (p->hand[att][BISHOP])
        for (int d = 4; d < 8; d++) {
            if (!(M1G_CZ(BISHOP) & RAYBB[dk][d]))
                continue;
            const int* ray = RAY[dk][d];
            const int len = RAYN[dk][d];
            for (int k = 0; k < len; k++) {
                const int q = ray[k];
                if (b[q])
                    break;
                M1G_DROP(BISHOP, q);
            }
        }
#undef M1G_DROP
#undef M1G_CZ
    return m;
}
static int mate1_gen(Pos* p, int* cm) {
    const int att = p->side, def = att ^ 1, K = p->ksq[def], Ka = p->ksq[att];
    if (K < 0 || g_order_variant || (Ka >= 0 && is_attacked(p, Ka, def))) {
        const int n = gen_checks(p, cm);
        return mate1_filtered(p, cm, n);
    }
    const ZBB occK = (p->occc[0] | p->occc[1]) & ~SQBB[K];
    const ZBB ring = MVSTBB[def][KING][K] & ~p->occc[def];
    ZBB F = 0;
    if (ring) {
        const ZBB sa = ring_step_att(p, K, att);
        for (ZBB c = ring & ~sa; c; c &= c - 1) {
            const int r = bb_lsb(c);
            if (!slide_att_occ(p, r, att, occK))
                F |= SQBB[r];
        }
    }
    const int n = g_m1h ? m1h_gen(p, cm, F, occK) : m1g_gen(p, cm, F, occK);
    return mate_search_with(p, 1, cm, n);
}
static int mate_search(Pos* p, int depth) {
    int* const cm = g_ms_cm[depth];
    if (depth == 1 && g_m1g && g_m1f)
        return mate1_gen(p, cm);
    int n = gen_checks(p, cm);
    return (depth == 1 && g_m1f) ? mate1_filtered(p, cm, n) : mate_search_with(p, depth, cm, n);
}

static int g_m2l = 1;
static int m2l_try(Pos* p, int depth, int mv) {   
    make_move(p, mv);
    int r;
    if (on_path(p->key))
        r = 0;                    
    else {
        g_path[g_pathlen++] = p->key;
        r = mate_search(p, depth - 1);
        g_pathlen--;
    }
    if (r) {
        tt_store(p->key, 0, sh_dn(depth - 1));   
        twin_remove(p->key);
    }
    unmake_move(p);
    return r;
}
static int m2l_kmoves(Pos* p, int side, int K, int* out) {   
    int m = 0;
    int* st = MV_ST[side][KING][K];
    int sn = MV_STN[side][KING][K];
    ZBB ksa = 0, kocc = 0;
    int kset = 0;
    for (int k = 0; k < sn; k++) {
        int to = st[k];
        int tp = p->b[to];
        if (tp && (pcolor(tp) == side || ptype(tp) == KING))
            continue;
        int mv = MV(K, to, 0, 0);
        if (!kset) {
            ksa = ring_step_att(p, K, side ^ 1);
            kocc = (p->occc[0] | p->occc[1]) & ~SQBB[K];
            kset = 1;
        }
        if (!(ksa & SQBB[to]) && !slide_att_occ(p, to, side ^ 1, kocc))
            out[m++] = mv;
    }
    return m;
}
static int m2l_rest(Pos* p, int side, int K, int C, int* out, int m) {   
    char tgt[81];
    memset(tgt, 0, 81);
    int btw[16], nb = 0;
    build_targets(K, C, tgt, btw, &nb);
    compute_pins(p, side);
    gen_moves_to(p, side, C, out, &m, K);
    for (int j = 0; j < nb; j++)
        gen_moves_to(p, side, btw[j], out, &m, K);
    static const int HT[7] = {PAWN, LANCE, KNIGHT, SILVER, GOLD, BISHOP, ROOK};
    for (int j = 0; j < nb; j++) {
        int s = btw[j];
        for (int hi = 0; hi < 7; hi++) {
            int t = HT[hi];
            if (p->hand[side][t] == 0)
                continue;
            if (droppable_at(p, side, t, s))
                out[m++] = MV(DROP_FROM, s, 0, t);
        }
    }
    return m;
}
static int mate_and(Pos* p, int depth) {          
    int* const dm = g_ms_dm[depth];
    if (g_m2l && depth > 0 && !g_verify) {   
        const int side = p->side, K = p->ksq[side];
        int chk[2];
        const int nc = K >= 0 ? find_checkers(p, side, K, chk) : 0;
        if (nc > 0) {
            int m = m2l_kmoves(p, side, K, dm);
            for (int j = 0; j < m; j++)
                if (!m2l_try(p, depth, dm[j]))
                    return 0;
            const int mk = m;
            if (nc == 1)
                m = m2l_rest(p, side, K, chk[0], dm, m);
            if (m == 0) {
                tt_store(p->key, 0, sh_dn(0));   
                twin_remove(p->key);
                return 1;
            }
            for (int j = mk; j < m; j++)
                if (!m2l_try(p, depth, dm[j]))
                    return 0;
            return 1;
        }
    }
    int nd = gen_legal(p, dm);
    
    if (nd == 0) {
        tt_store(p->key, 0, sh_dn(0));   
        twin_remove(p->key);
        return 1;
    }  
    if (depth <= 0)
        return 0;
    for (int j = 0; j < nd; j++) {
        make_move(p, dm[j]);
        int r;
        if (on_path(p->key))
            r = 0;                    
        else {
            g_path[g_pathlen++] = p->key;
            r = mate_search(p, depth - 1);
            g_pathlen--;
        }
        
        if (r) {
            tt_store(p->key, 0, sh_dn(depth - 1));   
            twin_remove(p->key);
        }   
        unmake_move(p);
        if (!r)
            return 0;
    }          
    return 1;
}

#define MLHBITS 16
#define MLHSIZE (1u << MLHBITS)
#define MLHN 28
struct alignas(64) MlhEnt {
    uint64_t key;
    uint32_t gen;
    int32_t n;
    int mv[MLHN];
};
static int g_mlh = 1;
static inline int mlh_gen(Pos* p, uint64_t key, int* moves, int is_or) {
    if (!g_mlh)
        return is_or ? gen_checks(p, moves) : gen_legal(p, moves);
    const uint64_t k = key ^ (uint64_t) is_or;
    MlhEnt* e = &mlh_tab[k & (MLHSIZE - 1)];
    if (e->gen == g_gen && e->key == k) {
        memcpy(moves, e->mv, sizeof(int) * e->n);
        return e->n;
    }
    const int n = is_or ? gen_checks(p, moves) : gen_legal(p, moves);
    if (n > 0 && n <= MLHN) {
        e->key = k;
        e->gen = g_gen;
        e->n = n;
        memcpy(e->mv, moves, sizeof(int) * n);
    }
    return n;
}


#define M3BITS 22
#define M3SIZE (1 << M3BITS)
#define M3MASK (M3SIZE - 1)

static void m3_init() {
    if (!m3_key) {
        ZMALLOC(m3_key, sizeof(uint64_t) * M3SIZE, "m3_key");
        ZCALLOC(m3_gen, M3SIZE, sizeof(uint32_t), "m3_gen");
    }
    if (!zc->mlh_tab_)
        ZCALLOC(zc->mlh_tab_, MLHSIZE, sizeof(MlhEnt), "mlh_tab");
}
static int m3_seen(uint64_t k) {
    int i = k & M3MASK;
    for (int j = 0; j < 6; j++) {
        int x = (i + j) & M3MASK;
        if (m3_gen[x] == g_gen && m3_key[x] == k)
            return 1;
    }
    return 0;
}
static inline void m3_prefetch(uint64_t k) {   
    __builtin_prefetch(&m3_gen[k & M3MASK]);
    __builtin_prefetch(&m3_gen[(k + 5) & M3MASK]);
    __builtin_prefetch(&m3_key[k & M3MASK]);
    __builtin_prefetch(&m3_key[(k + 5) & M3MASK]);
}
static void m3_add(uint64_t k) {
    int i = k & M3MASK, slot = -1, fr = -1;
    for (int j = 0; j < 6; j++) {
        int x = (i + j) & M3MASK;
        if (m3_gen[x] == g_gen) {
            if (m3_key[x] == k) {
                slot = x;
                break;
            }
        }
        else if (fr < 0)
            fr = x;
    }
    if (slot < 0)
        slot = (fr >= 0 ? fr : i & M3MASK);
    m3_gen[slot] = g_gen;
    m3_key[slot] = k;
}

#define ZYF_MAX_DEPTH 3900

static int zyf_thread_create(pthread_t* t, void* (*fn)(void*), void* arg) {
    pthread_attr_t at;
    pthread_attr_init(&at);
    pthread_attr_setstacksize(&at, (size_t) 128 << 20);
    const int r = pthread_create(t, &at, fn, arg);
    pthread_attr_destroy(&at);
    return r;
}

static __thread std::vector<std::pair<uint64_t, uint16_t>>* g_yexport = nullptr;
static __thread size_t g_yexport_cap = 0;

static __thread void (*g_ylive)(uint64_t, uint16_t) = nullptr;
static void move_usi(int m, char* buf);
#if defined(ZYFAMATE_HOST_YANEURAOU)
static inline uint16_t yo_move16(int m) {
    char buf[8] = {0};
    move_usi(m, buf);
    return YaneuraOu::USIEngine::to_move16(buf).to_u16();
}
#else
static inline uint16_t yo_move16(int) { return 0; }   
#endif

static int g_lzs = 1;
static void lzs_seed(Pos* p, int mv, uint64_t k) {
    if (use_plus && tt_find(k) < 0 && twin_find(k) < 0) {
        make_move(p, mv);
        int ep, ed;
        estimate_mv(p, mv, &ep, &ed);
        tt_store(p->key, ep, ed);
        unmake_move(p);
    }
}

static int g_mfdl = 1;
#define MFDL_SALT 1ull

#define MFDLK 3
#define MFDLT 7

static int sh_children(int is_or, int nm, const uint64_t* ck, const uint8_t* repf) {
    int r = is_or ? SH_MAX + 1 : -1;
    for (int i = 0; i < nm; i++) {
        if (repf[i])
            continue;
        int cpn, cdn;
        tt_read_ghi(ck[i], &cpn, &cdn);
        const int c = cpn == 0 ? dn_sh(cdn) : -1;
        if (c >= 0 && (is_or ? c < r : c > r))
            r = c;
    }
    return (r < 0 || r > SH_MAX) ? INF : sh_dn(r + 1);
}
static int mid(Pos* p, int thpn, int thdn, uint64_t* rtout) {
    
    
    if (g_stop.load(std::memory_order_relaxed)) {
        g_stop_reason = 3;
        longjmp(g_jmp, 1);
    }
    if ((++g_nodes & g_poll_mask) == 0) {
        if (g_stop || g_nodes > g_limit || now() - g_t0 > g_tlimit) {
            g_stop_reason = g_stop ? 3 : (g_nodes > g_limit ? 1 : 2);
            longjmp(g_jmp, 1);
        }
        if (g_usi_mode) {
            double t = now() - g_t0;
            if (t - g_usi_last_info >= 1.0) {
                g_usi_last_info = t;
                long nps = t > 0 ? (long) (g_nodes / t) : 0;
                printf("info nodes %lld nps %ld\n", (long long) g_nodes, nps);
                fflush(stdout);
            }
        }
    }
    if (g_pathlen >= ZYF_MAX_DEPTH) {
        g_stop_reason = 4;
        longjmp(g_jmp, 1);
    }
    uint64_t key = p->key;
    if (use_superior) {   
        sup_prefetch(proof_tab, p->bkey);
        sup_prefetch(nomate_tab, p->bkey);
    }
    if (p->side == g_attacker)
        m3_prefetch(key);
    if (g_mlh)
        __builtin_prefetch(&mlh_tab[(key ^ (uint64_t) (p->side == g_attacker)) & (MLHSIZE - 1)]);
    uint64_t A = 0, D = 0;
    if (use_superior) {
        A = hand_pack(p, g_attacker);
        D = hand_pack(p, g_attacker ^ 1);
        if (sup_mate(p->bkey, A, D)) {
            tt_store(key, 0, INF);
            twin_remove(key);
            return 0;
        }
        if (sup_nomate(p->bkey, A, D)) {
            tt_store(key, INF, 0);
            twin_remove(key);
            return 0;
        }
    }
    int is_or = (p->side == g_attacker);
    int moves[MAXMOVES];
    int nm;
    if (is_or) {
        nm = mlh_gen(p, key, moves, 1);
        if (nm == 0) {
            tt_store(key, INF, 0);
            twin_remove(key);
            if (use_superior)
                sup_rec(nomate_tab, p->bkey, A, D);
            return 0;
        }
        
        int pd = 0;   
        if (!m3_seen(key)) {
            m3_add(key);
            pd = g_mfdl ? 1 : g_mfd;
        }
        else if (g_mfdl && nm >= MFDLK && thpn <= MFDLT && !m3_seen(key ^ MFDL_SALT)) {
            m3_add(key ^ MFDL_SALT);
            pd = g_mfd;
        }
        if (pd) {
            if (mate_search_with(p, pd, moves, nm)) {
                tt_store(key, 0, sh_dn(pd));   
                twin_remove(key);
                if (use_superior)
                    sup_rec(proof_tab, p->bkey, A, D);
                return 0;
            }
        }
    }
    else {
        nm = mlh_gen(p, key, moves, 0);
        if (nm == 0) {
            tt_store(key, 0, sh_dn(0));   
            twin_remove(key);
            if (use_superior)
                sup_rec(proof_tab, p->bkey, A, D);
            return 0;
        }
    }

    uint64_t ck[MAXMOVES];
    uint8_t repf[MAXMOVES];
    // Credit: delayed expansion of interposed drops after KomoringHeights (komori-n).
    uint8_t dly[MAXMOVES];
    int gnx[MAXMOVES];                 
    for (int i = 0; i < nm; i++) {
        dly[i] = 0;
        gnx[i] = -1;
    }
    if (!is_or && !g_nodelay) {                          
        int head = -1, tail = -1;
        for (int i = 0; i < nm; i++) {
            if (IS_DROP(moves[i])) {
                if (head >= 0 && M_TO(moves[i]) == M_TO(moves[head])) {
                    gnx[tail] = i;
                    dly[i] = 1;
                    tail = i;
                }
                else {
                    head = i;
                    tail = i;
                }
            }
            else
                head = -1;
        }
    }
    const int lzs = g_lzs && !is_or && !g_nodelay;   
    
    for (int i = 0; i < nm; i++) {
        ck[i] = child_key(p, moves[i]);
        if (lzs && dly[i])
            continue;
        tt_prefetch(ck[i]);
        if (tw_used && tw_live)   
            __builtin_prefetch(&tw_used[ck[i] & TWMASK]);
    }
    
    for (int i = 0; i < nm; i++) {
        repf[i] = 0;
        if (lzs && dly[i])
            continue;
        if (use_plus && tt_find(ck[i]) < 0 && twin_find(ck[i]) < 0) {
            make_move(p, moves[i]);
            assert(ck[i] == p->key);
            int ep, ed;
            estimate_mv(p, moves[i], &ep, &ed);
            tt_store(p->key, ep, ed);
            unmake_move(p);
        }
    }

    uint64_t rep_targets[64];
    int rtn = 0;   
    int rt_ovf = 0;   

    for (;;) {
        int pn, dn, best = -1, best1 = INF, best2 = INF;
        int shr;   
        
        if (is_or) {
            pn = INF;
            shr = SH_MAX + 1;
            int64_t dnsum = 0;
            int dnmax = 0;
            int best_d = 99;
            int kr = -1, kc = -1;
            if (g_sort) {
                int ks = p->ksq[g_attacker ^ 1];
                if (ks >= 0) {
                    kr = RNK(ks);
                    kc = COL(ks);
                }
            }
            for (int i = 0; i < nm; i++) {
                int cpn, cdn;
                if (repf[i]) {
                    cpn = INF;
                    cdn = 0;
                }
                else
                    tt_read_ghi_rt(ck[i], &cpn, &cdn, rep_targets, &rtn, &rt_ovf);
                if (cpn == 0) {   
                    const int c = dn_sh(cdn);
                    if (c >= 0 && c < shr)
                        shr = c;
                }
                if (cpn < pn)
                    pn = cpn;
                if (g_snda && cdn > (INF / 16)) {
                    if (cdn > dnmax)
                        dnmax = cdn;
                }
                else
                    dnsum += cdn;
                if (cpn < best1) {
                    best2 = best1;
                    best1 = cpn;
                    best = i;
                    if (kr >= 0) {
                        int to = M_TO(moves[i]), dr = RNK(to) - kr, dc = COL(to) - kc;
                        if (dr < 0)
                            dr = -dr;
                        if (dc < 0)
                            dc = -dc;
                        best_d = dr > dc ? dr : dc;
                    }
                }
                else if (cpn == best1 && kr >= 0) {
                    int to = M_TO(moves[i]), dr = RNK(to) - kr, dc = COL(to) - kc;
                    if (dr < 0)
                        dr = -dr;
                    if (dc < 0)
                        dc = -dc;
                    int d = dr > dc ? dr : dc;
                    if (d < best_d) {
                        best = i;
                        best_d = d;
                    }
                    if (cpn < best2)
                        best2 = cpn;
                }
                else if (cpn < best2)
                    best2 = cpn;
            }
            {
                
                int64_t dd = dnsum + dnmax;
                dn = dd >= INF ? (pn == 0 ? INF : INF - 1) : (int) dd;
            }
        }
        else {
            int act = 1;
            int64_t pnsum = 0;
            int pnmax = 0;
            while (act) {
                act = 0;
                pnsum = 0;
                pnmax = 0;
                shr = -1;   
                dn = INF;
                best = -1;
                best1 = INF;
                best2 = INF;
                for (int i = 0; i < nm; i++) {
                    if (dly[i])
                        continue;
                    int cpn, cdn;
                    if (repf[i]) {
                        cpn = INF;
                        cdn = 0;
                    }
                    else
                        tt_read_ghi_rt(ck[i], &cpn, &cdn, rep_targets, &rtn, &rt_ovf);
                    if (cpn == 0) {   
                        const int c = dn_sh(cdn);
                        if (c > shr)
                            shr = c;
                    }
                    if (g_snda && cpn > (INF / 16)) {
                        if (cpn > pnmax)
                            pnmax = cpn;
                    }
                    else
                        pnsum += cpn;
                    if (cdn < dn)
                        dn = cdn;
                    if (cdn < best1) {
                        best2 = best1;
                        best1 = cdn;
                        best = i;
                    }
                    else if (cdn < best2)
                        best2 = cdn;
                    if (gnx[i] >= 0 && cpn == 0 && dly[gnx[i]]) {
                        dly[gnx[i]] = 0;
                        act = 1;
                        if (lzs)
                            lzs_seed(p, moves[gnx[i]], ck[gnx[i]]);
                    }
                }
            }
            {
                int64_t pp = pnsum + pnmax;
                pn = pp >= INF ? (dn == 0 ? INF : INF - 1) : (int) pp;   
            }
            int anyd = 0;
            for (int i = 0; i < nm; i++)
                if (dly[i]) {
                    anyd = 1;
                    break;
                }
            if (anyd && pn < INF - 1)
                pn += 1;                       
        }
        if (pn == 0 && is_or && g_yexport && best >= 0 && g_yexport->size() < g_yexport_cap) {
            g_yexport->emplace_back(yo_key(p), yo_move16(moves[best]));
            if (g_ylive)
                g_ylive(g_yexport->back().first, g_yexport->back().second);
        }
        if (pn >= thpn || dn >= thdn) {
            uint64_t out[TWK];
            if (pn == 0)
                dn = (shr < 0 || shr > SH_MAX) ? INF : sh_dn(shr + 1);   
            int no = finalize_ghi(key, pn, dn, rep_targets, rtn, out, rt_ovf);
            if (use_superior) {
                if (pn == 0)
                    sup_rec(proof_tab, p->bkey, A, D);
                else if (dn == 0 && no == 0)
                    sup_rec(nomate_tab, p->bkey, A, D);
            }
            for (int i = 0; i < no; i++)
                rtout[i] = out[i];
            return no;
        }
        int ctp, ctd, cpn, cdn;
        if (repf[best]) {
            cpn = INF;
            cdn = 0;
        }
        else
            tt_read_ghi(ck[best], &cpn, &cdn);
        
        {
            const int64_t e2 = (int64_t) best2 + 1 + (((int64_t) best2 * g_eps) >> 8);
            const int b2 = e2 > INF ? INF : (int) e2;
            if (is_or) {
                ctp = (thpn < b2 ? thpn : b2);
                int64_t v = (int64_t) thdn - (dn - cdn);
                ctd = v > INF ? INF : (int) v;
            }
            else {
                ctd = (thdn < b2 ? thdn : b2);
                int64_t v = (int64_t) thpn - (pn - cpn);
                ctp = v > INF ? INF : (int) v;
            }
        }
        make_move(p, moves[best]);
        if (on_path(p->key)) {
            repf[best] = 1;
            rt_add(rep_targets, &rtn, &rt_ovf, p->key);   
            unmake_move(p);
            continue;
        }
        g_path[g_pathlen++] = p->key;
        uint64_t crt[TWK];
        int crn = mid(p, ctp, ctd, crt);
        g_pathlen--;
        unmake_move(p);
        if (crn < 0)
            rt_ovf = 1;   
        for (int i = 0; i < crn; i++)
            rt_add(rep_targets, &rtn, &rt_ovf, crt[i]);
    }
}

// Credit: T. Kaneko, "Parallel Depth First Proof Number Search", AAAI 2010.

static pthread_mutex_t g_mtx = PTHREAD_MUTEX_INITIALIZER;
static void ttp_read(uint64_t k, int* pn, int* dn) {
    pthread_mutex_lock(&g_mtx);
    tt_read(k, pn, dn);
    pthread_mutex_unlock(&g_mtx);
}
static void ttp_store(uint64_t k, int pn, int dn) {
    pthread_mutex_lock(&g_mtx);
    tt_store(k, pn, dn);
    pthread_mutex_unlock(&g_mtx);
}
static int ttp_has(uint64_t k) {
    pthread_mutex_lock(&g_mtx);
    int r = tt_find(k) >= 0;
    pthread_mutex_unlock(&g_mtx);
    return r;
}

#define WKSIZE (1 << 21)
#define WKMASK (WKSIZE - 1)
static uint64_t* wk_key = NULL;
static int* wk_cnt;
static uint8_t* wk_used;
static void wk_init() {
    if (!wk_key) {
        ZMALLOC(wk_key, 8 * WKSIZE, "wk_key");
        ZMALLOC(wk_cnt, 4 * WKSIZE, "wk_cnt");
        ZMALLOC(wk_used, WKSIZE, "wk_used");
    }
    memset(wk_used, 0, WKSIZE);
}
static void wk_inc(uint64_t k) {
    pthread_mutex_lock(&g_mtx);
    int i = k & WKMASK;
    for (int j = 0; j < 16; j++) {
        int x = (i + j) & WKMASK;
        if (!wk_used[x]) {
            wk_used[x] = 1;
            wk_key[x] = k;
            wk_cnt[x] = 1;
            break;
        }
        if (wk_key[x] == k) {
            wk_cnt[x]++;
            break;
        }
    }
    pthread_mutex_unlock(&g_mtx);
}
static void wk_dec(uint64_t k) {
    pthread_mutex_lock(&g_mtx);
    int i = k & WKMASK;
    for (int j = 0; j < 16; j++) {
        int x = (i + j) & WKMASK;
        if (!wk_used[x])
            break;
        if (wk_key[x] == k) {
            if (wk_cnt[x] > 0)
                wk_cnt[x]--;
            break;
        }
    }
    pthread_mutex_unlock(&g_mtx);
}
static int wk_get(uint64_t k) {
    pthread_mutex_lock(&g_mtx);
    int i = k & WKMASK;
    int r = 0;
    for (int j = 0; j < 16; j++) {
        int x = (i + j) & WKMASK;
        if (!wk_used[x])
            break;
        if (wk_key[x] == k) {
            r = wk_cnt[x];
            break;
        }
    }
    pthread_mutex_unlock(&g_mtx);
    return r;
}


static void mid_par(Pos* p, int thpn, int thdn, int* outrep) {
    if ((++g_nodes & std::min(g_poll_mask, 4095u)) == 0) {
        if (g_stop || g_nodes > g_limit || now() - g_t0 > g_tlimit) {
            g_stop_reason = g_stop ? 3 : (g_nodes > g_limit ? 1 : 2);
            longjmp(g_jmp, 1);
        }
    }
    if (g_pathlen >= ZYF_MAX_DEPTH) {
        g_stop_reason = 4;
        longjmp(g_jmp, 1);
    }   
    uint64_t key = p->key;
    int rep_here = 0;
    int is_or = (p->side == g_attacker);
    int moves[MAXMOVES];
    int nm;
    if (is_or) {
        nm = gen_checks(p, moves);
        if (nm == 0) {
            ttp_store(key, INF, 0);
            *outrep = 0;
            return;
        }
    }
    else {
        nm = gen_legal(p, moves);
        if (nm == 0) {
            ttp_store(key, 0, INF);
            *outrep = 0;
            return;
        }
    }
    wk_inc(key);
    uint64_t ck[MAXMOVES];
    uint8_t repf[MAXMOVES];
    for (int i = 0; i < nm; i++) {
        make_move(p, moves[i]);
        ck[i] = p->key;
        if (use_plus && !ttp_has(p->key)) {
            int ep, ed;
            estimate_mv(p, moves[i], &ep, &ed);
            ttp_store(p->key, ep, ed);
        }
        repf[i] = 0;
        unmake_move(p);
    }
    for (;;) {
        int best = -1, ctp, ctd;
        if (is_or) {
            int real_pn = INF, real_dn = 0, rp1 = INF, rp2 = INF, argmin = -1, effbest = INF, bestdn = 0;
            for (int i = 0; i < nm; i++) {
                int cpn, cdn, w;
                if (repf[i]) {
                    cpn = INF;
                    cdn = 0;
                    w = 0;
                }
                else {
                    ttp_read(ck[i], &cpn, &cdn);
                    w = wk_get(ck[i]);
                }
                real_dn += cdn;
                if (real_dn > INF)
                    real_dn = INF;
                if (cpn < rp1) {
                    rp2 = rp1;
                    rp1 = cpn;
                    argmin = i;
                }
                else if (cpn < rp2)
                    rp2 = cpn;
                int eff = cpn + w;
                if (eff > INF)
                    eff = INF;
                if (eff < effbest) {
                    effbest = eff;
                    best = i;
                    bestdn = cdn;
                }
            }
            real_pn = rp1;
            if (real_pn >= thpn || real_dn >= thdn) {
                ttp_store(key, real_pn, real_dn);
                wk_dec(key);
                *outrep = rep_here;
                return;
            }
            int om = (best == argmin) ? rp2 : rp1;
            ctp = thpn < om + 1 ? thpn : om + 1;
            long v = (long) thdn - (real_dn - bestdn);
            ctd = v > INF ? INF : (int) v;
        }
        else {
            int real_pn = 0, real_dn = INF, rd1 = INF, rd2 = INF, argmin = -1, effbest = INF, bestpn = 0;
            for (int i = 0; i < nm; i++) {
                int cpn, cdn, w;
                if (repf[i]) {
                    cpn = INF;
                    cdn = 0;
                    w = 0;
                }
                else {
                    ttp_read(ck[i], &cpn, &cdn);
                    w = wk_get(ck[i]);
                }
                real_pn += cpn;
                if (real_pn > INF)
                    real_pn = INF;
                if (cdn < rd1) {
                    rd2 = rd1;
                    rd1 = cdn;
                    argmin = i;
                }
                else if (cdn < rd2)
                    rd2 = cdn;
                int eff = cdn + w;
                if (eff > INF)
                    eff = INF;
                if (eff < effbest) {
                    effbest = eff;
                    best = i;
                    bestpn = cpn;
                }
            }
            real_dn = rd1;
            if (real_pn >= thpn || real_dn >= thdn) {
                ttp_store(key, real_pn, real_dn);
                wk_dec(key);
                *outrep = rep_here;
                return;
            }
            int om = (best == argmin) ? rd2 : rd1;
            ctd = thdn < om + 1 ? thdn : om + 1;
            long v = (long) thpn - (real_pn - bestpn);
            ctp = v > INF ? INF : (int) v;
        }
        make_move(p, moves[best]);
        if (on_path(p->key)) {
            repf[best] = 1;
            rep_here = 1;
            unmake_move(p);
            continue;
        }
        g_path[g_pathlen++] = p->key;
        int cr = 0;
        mid_par(p, ctp, ctd, &cr);
        g_pathlen--;
        unmake_move(p);
        rep_here |= cr;
    }
}

static int solve(Pos* p, int64_t nodelimit, double tlimit, long* nodes_out) {
    g_attacker = p->side;
    tt_init();
    twin_init();
    m3_init();
    if (use_superior)
        sup_init();
    g_stop_reason = 0;
    g_poll_mask = tlimit <= 0.02 ? 63u : tlimit <= 0.05 ? 255u
                                   : tlimit <= 0.25     ? 1023u
                                                        : 8191u;   
    if (++g_gen == 0 || g_gen == PROOF_GEN) {
        tt_clear_gen();
        memset(m3_gen, 0, sizeof(uint32_t) * M3SIZE);
        if (proof_tab) {
            sup_clear(proof_tab);
            sup_clear(nomate_tab);
        }
        g_gen = 1;
    }
    g_nodes = 0;
    g_limit = nodelimit;
    g_t0 = now();
    g_tlimit = tlimit;
    g_pathlen = 0;
    int usp_save = usp;
    if (setjmp(g_jmp)) {
        usp = usp_save;
        if (nodes_out)
            *nodes_out = g_nodes;
        return 2;
    } 
    g_path[g_pathlen++] = p->key;
    {
        uint64_t rt[16];
        mid(p, INF, INF, rt);
    }
    if (getenv("ZYF_GHIDBG"))   
        fprintf(stderr, "ghidbg ovf_put %ld all_rej %ld tw_live %ld\n", g_tw_ovf_put, g_tw_all_rej, (long) tw_live);
    g_pathlen = 0;                 
    if (nodes_out)
        *nodes_out = g_nodes;
    int pn, dn;
    tt_read_ghi(p->key, &pn, &dn);
    if (pn == 0)
        return 1;
    if (dn == 0)
        return 0;
    return 2;
}

typedef struct {
    const char* sfen;
    long nodes;
} PArg;

static void* pworker(void* arg) {
    PArg* a = (PArg*) arg;
    Pos p;
    parse_sfen(&p, a->sfen);
    g_nodes = 0;
    if (setjmp(g_jmp)) {
        a->nodes = g_nodes;
        return NULL;
    }
    g_pathlen = 0;
    g_path[g_pathlen++] = p.key;
    int rep = 0;
    mid_par(&p, INF, INF, &rep);
    g_stop = 1;
    a->nodes = g_nodes;
    return NULL;
}
static int solve_parallel(const char* sfen, int nthreads, long nl, double tl, long* nodes_out) {
    Pos p;
    if (!parse_sfen(&p, sfen)) {
        if (nodes_out)
            *nodes_out = 0;
        return 2;
    }
    
    if (nthreads <= 1 || !getenv("ZYFAMATE_ALLOW_PARALLEL")) {
        if (nthreads > 1)
            fprintf(stderr, "info string Zyfamate: parallel df-pn is a measured net loss "
                            "(0.60x at 2T) and mid_par lacks mate_search/superiority/GHI; using the serial solver. "
                            "Set ZYFAMATE_ALLOW_PARALLEL=1 to force the old behaviour.\n");
        return solve(&p, nl, tl, nodes_out);
    }
    g_attacker = p.side;
    g_limit = nl;
    g_t0 = now();
    g_tlimit = tl;
    g_stop = 0;
    
    int save_sup = use_superior;
    use_superior = 0;
    g_parallel = 1;
    tt_init();
    twin_init();
    wk_init();
    if (++g_gen == 0 || g_gen == PROOF_GEN) {
        tt_clear_gen();
        g_gen = 1;
    }
    if (nthreads < 1)
        nthreads = 1;
    if (nthreads > 64)
        nthreads = 64;
    pthread_t th[64];
    PArg a[64];
    for (int t = 0; t < nthreads; t++) {
        a[t].sfen = sfen;
        a[t].nodes = 0;
        zyf_thread_create(&th[t], pworker, &a[t]);
    }
    long tot = 0;
    for (int t = 0; t < nthreads; t++) {
        pthread_join(th[t], NULL);
        tot += a[t].nodes;
    }
    g_parallel = 0;
    use_superior = save_sup;
    if (nodes_out)
        *nodes_out = tot;
    int pn, dn;
    tt_read(p.key, &pn, &dn);
    return pn == 0 ? 1 : (dn == 0 ? 0 : 2);
}


#define LMBITS 22
#define LMSIZE (1 << LMBITS)
#define LMMASK (LMSIZE - 1)




static void lm_init() {
    if (!lm_key) {
        ZMALLOC(lm_key, sizeof(uint64_t) * LMSIZE, "lm_key");
        ZMALLOC(lm_val, LMSIZE, "lm_val");
        ZMALLOC(lm_used, LMSIZE, "lm_used");
    }
    memset(lm_used, 0, LMSIZE);
}
static int lm_get(uint64_t h, int* v) {
    int i = h & LMMASK;
    for (int j = 0; j < 6; j++) {
        int x = (i + j) & LMMASK;
        if (!lm_used[x])
            return 0;
        if (lm_key[x] == h) {
            *v = lm_val[x];
            return 1;
        }
    }
    return 0;
}
static void lm_put(uint64_t h, int v) {
    int i = h & LMMASK;
    int slot = -1;
    for (int j = 0; j < 6; j++) {
        int x = (i + j) & LMMASK;
        if (!lm_used[x] || lm_key[x] == h) {
            slot = x;
            break;
        }
    }
    if (slot < 0)
        slot = i;
    lm_used[slot] = 1;
    lm_key[slot] = h;
    lm_val[slot] = v;
}


#define PW_UNKNOWN 255
static int mate_len_tt(Pos* p, int cap) {
    CYF_ZYF_TEST_STAGE(2);
    
    if (g_stop || (lm_deadline > 0 && now() >= lm_deadline))
        return -2;
    if (cap < 0)
        return -2;
    
    uint64_t h = p->key ^ 0xD6E8FEB86659FD93ULL;
    
    int v;
    if (lm_get(h, &v)) {
        if (v == PW_UNKNOWN)
            return -1;
        if (v < 100)
            return v;
        if (cap <= v - 100)
            return -2;
    }
    int is_or = (p->side == g_attacker);
    int res;
    int cut = 0;
    if (!is_or) {
        int mv[MAXMOVES];
        int n = gen_legal(p, mv);
        if (n == 0) {
            lm_put(h, 0);
            return 0;
        }              
        if (cap == 0) {
            lm_put(h, 100);
            return -2;
        }   
        int worst = -1;
        for (int i = 0; i < n; i++) {
            make_move(p, mv[i]);
            int pn, dn;
            tt_read(p->key, &pn, &dn);
            int r = (pn == 0) ? mate_len_tt(p, cap - 1) : -1;
            unmake_move(p);
            if (r < 0) {
                lm_put(h, r == -2 ? 100 + cap : PW_UNKNOWN);
                return r;
            }   
            if (r > worst)
                worst = r;
        }                          
        res = 1 + worst;
    }
    else {
        if (cap == 0) {
            lm_put(h, 100);
            return -2;
        }   
        int mv[MAXMOVES];
        int n = gen_checks(p, mv);
        res = -1;
        for (int i = 0; i < n; i++) {
            make_move(p, mv[i]);
            int pn, dn;
            tt_read(p->key, &pn, &dn);
            int r = (pn == 0) ? mate_len_tt(p, cap - 1) : -1;
            unmake_move(p);
            if (r >= 0) {
                res = 1 + r;
                break;
            }
            if (r == -2)
                cut = 1;
        }   
        if (res < 0) {
            lm_put(h, cut ? 100 + cap : PW_UNKNOWN);
            return cut ? -2 : -1;
        }
    }
    if (res >= 0 && res < PW_UNKNOWN)
        lm_put(h, res);
    return res;
}

static int mate_length(Pos* p, int maxd, double budget_s);
static int mate_len_fast(Pos* p, int maxd, double budget_s) {
    lm_init();
    lm_nodes = 0;
    lm_limit = 200000000;
    lm_honor_stop = 1;
    lm_deadline = budget_s > 0 ? now() + budget_s : 0;
    int saved = g_pathlen;
    if (!setjmp(lm_jmp)) {
        int L = mate_len_tt(p, maxd < 99 ? maxd : 99);
        g_pathlen = saved;
        if (L > 0)
            return L;
    }
    else
        g_pathlen = saved;
    return mate_length(p, maxd, budget_s);   
}

static int mate_len_proof(Pos* p, int cap, double budget_s = 0) {
    lm_init();
    lm_nodes = 0;
    lm_limit = 20000000;
    lm_honor_stop = 1;
    lm_deadline = budget_s > 0 ? now() + budget_s : 0;
    int saved = g_pathlen;
    if (setjmp(lm_jmp)) {
        g_pathlen = saved;
        return -1;
    }
    int L = mate_len_tt(p, cap < 99 ? cap : 99);
    g_pathlen = saved;
    return L > 0 ? L : -1;
}


static int can_mate(Pos* p, int rem, int* rep_out) {
    CYF_ZYF_TEST_STAGE(4);
    if (lm_honor_stop && (g_stop || (lm_deadline > 0 && now() >= lm_deadline)))
        longjmp(lm_jmp, 1);
    *rep_out = 0;
    
    if ((++lm_nodes & 16383) == 0) {
        if ((lm_honor_stop && g_stop) || lm_nodes > lm_limit || (lm_deadline > 0 && now() > lm_deadline)
            || (g_usi_pv_live.load(std::memory_order_relaxed) && g_usi_user_stop.load(std::memory_order_relaxed)))
            longjmp(lm_jmp, 1);
    }
    uint64_t h = p->key ^ (0x9E3779B97F4A7C15ULL * (uint64_t) (rem + 1));
    int v;
    if (lm_get(h, &v))
        return v;              
    int is_or = (p->side == g_attacker);
    int res, subrep = 0;
    if (is_or) {
        if (rem <= 0) {
            lm_put(h, 0);
            return 0;
        }
        int pn, dn;
        tt_read(p->key, &pn, &dn);
        if (dn == 0 && pn >= INF && twin_find(p->key) < 0) {
            lm_put(h, 0);
            return 0;
        }
        int mv[MAXMOVES];
        int n = gen_checks(p, mv);
        res = 0;
        for (int i = 0; i < n; i++) {
            make_move(p, mv[i]);
            int r;
            if (on_path(p->key)) {
                r = 0;
                *rep_out = 1;
            }    
            else {
                int cr = 0;
                g_path[g_pathlen++] = p->key;
                r = can_mate(p, rem - 1, &cr);
                g_pathlen--;
                subrep |= cr;
            }
            unmake_move(p);
            if (r) {
                res = 1;
                break;
            }
        }
    }
    else {
        int mv[MAXMOVES];
        int n = gen_legal(p, mv);
        if (n == 0) {
            lm_put(h, 1);
            return 1;
        }
        if (rem <= 0) {
            lm_put(h, 0);
            return 0;
        }
        int pn, dn;
        tt_read(p->key, &pn, &dn);
        if (dn == 0 && pn >= INF && twin_find(p->key) < 0) {
            lm_put(h, 0);
            return 0;
        }
        res = 1;
        for (int i = 0; i < n; i++) {
            make_move(p, mv[i]);
            int r;
            if (on_path(p->key)) {
                r = 0;
                *rep_out = 1;
            }    
            else {
                int cr = 0;
                g_path[g_pathlen++] = p->key;
                r = can_mate(p, rem - 1, &cr);
                g_pathlen--;
                subrep |= cr;
            }
            unmake_move(p);
            if (!r) {
                res = 0;
                break;
            }
        }
    }
    int rep_involved = (*rep_out) | subrep;
    *rep_out = rep_involved;
    if (!rep_involved)
        lm_put(h, res);              
    return res;
}

static int mate_length(Pos* p, int maxd, double budget_s) {
    lm_init();
    lm_nodes = 0;
    lm_limit = 200000000;
    lm_honor_stop = 1;
    lm_deadline = budget_s > 0 ? now() + budget_s : 0;
    int saved = g_pathlen, savedu = usp;
    const Pos original = *p;
    if (setjmp(lm_jmp)) {
        g_pathlen = saved;
        usp = savedu;
        *p = original;
        return -1;
    }
    for (int d = 1; d <= maxd; d += 2) {
        g_pathlen = 0;
        g_path[g_pathlen++] = p->key;
        int rep = 0;
        if (can_mate(p, d, &rep)) {
            g_pathlen = saved;
            return d;
        }
    }
    g_pathlen = saved;
    return -1;
}
static int node_dist(Pos* p, int cap) {
    int saved = g_pathlen, r = INF;
    for (int d = 0; d <= cap; d++) {
        g_pathlen = 0;
        g_path[g_pathlen++] = p->key;
        int rep = 0;
        if (can_mate(p, d, &rep)) {
            r = d;
            break;
        }
    }
    g_pathlen = saved;
    return r;
}


static const char* CSAN[15] = {"", "FU", "KY", "KE", "GI", "KI", "KA", "HI", "OU", "TO", "NY", "NK", "NG", "UM", "RY"};
static void move_csa(Pos* p, int m, int col, char* buf) {
    int to = M_TO(m), tf = 9 - COL(to), tr = RNK(to) + 1;
    char sg = col == BLACK ? '+' : '-';
    if (IS_DROP(m))
        sprintf(buf, "%c00%d%d%s", sg, tf, tr, CSAN[M_DROP(m)]);
    else {
        int f = M_FROM(m), ff = 9 - COL(f), fr = RNK(f) + 1, mt = ptype(p->b[f]), nt = M_PROMO(m) ? PROMO[mt] : mt;
        sprintf(buf, "%c%d%d%d%d%s", sg, ff, fr, tf, tr, CSAN[nt]);
    }
}

static void move_usi(int m, char* buf) {
    int to = M_TO(m);
    char tf = '1' + (8 - COL(to)), tr = 'a' + RNK(to);
    if (IS_DROP(m)) {
        static const char DP[] = "?PLNSGBR";
        int dt = M_DROP(m);
        buf[0] = (dt >= 1 && dt <= 7) ? DP[dt] : '?';
        buf[1] = '*';
        buf[2] = tf;
        buf[3] = tr;
        buf[4] = 0;
    }
    else {
        int f = M_FROM(m);
        buf[0] = '1' + (8 - COL(f));
        buf[1] = 'a' + RNK(f);
        buf[2] = tf;
        buf[3] = tr;
        buf[4] = M_PROMO(m) ? '+' : 0;
        buf[5] = 0;
    }
}
static int parse_usi_move(Pos* p, const char* s) {
    if (!s || strlen(s) < 4)
        return -1;
    int mv[MAXMOVES], nm = gen_legal(p, mv);
    for (int i = 0; i < nm; i++) {
        char buf[8];
        move_usi(mv[i], buf);
        if (!strcmp(buf, s))
            return mv[i];
    }
    return -1;
}


static int pv_next(Pos* p, int cur, int* m, int* dist) {
    const int att = p->side == g_attacker;
    int mv[MAXMOVES];
    const int n = att ? gen_checks(p, mv) : gen_legal(p, mv);
    int best = -1, bd = att ? INF : -1;
    for (int i = 0; i < n; i++) {
        make_move(p, mv[i]);
        const int d = node_dist(p, cur - 1);
        unmake_move(p);
        if (att ? d < bd : d < INF && d > bd) {
            bd = d;
            best = i;
        }
    }
    if (best < 0)
        return 0;
    *m = mv[best];
    *dist = bd;
    return 1;
}


static void print_pv(Pos* p, int D, char* out, double budget_s, int honor_stop = 0) {
    CYF_ZYF_TEST_STAGE(3);
    out[0] = 0;
    if (honor_stop && g_stop)
        return;
    int cur = D, guard = 0;
    char mb[16];
    lm_init();
    lm_nodes = 0;
    lm_limit = 200000000;
    lm_honor_stop = honor_stop; 
    lm_deadline = budget_s > 0 ? now() + budget_s : 0;
    int savedp = g_pathlen, savedu = usp;
    const Pos original = *p;
    if (setjmp(lm_jmp)) {
        g_pathlen = savedp;
        usp = savedu;
        *p = original;
        return;
    }   
    while (cur > 0 && guard++ < 2000) {
        if ((honor_stop && g_stop) || (lm_deadline > 0 && now() >= lm_deadline))
            break;
        int m, dist;
        if (!pv_next(p, cur, &m, &dist))
            break;
        move_csa(p, m, p->side, mb);
        if (out[0])
            strcat(out, " ");
        strcat(out, mb);
        make_move(p, m);
        cur = dist;
    }
    g_pathlen = savedp;
    usp = savedu;
    *p = original;
}

static int csa_type(const char* s) {
    static const char* N[15] = {"", "FU", "KY", "KE", "GI", "KI", "KA", "HI", "OU", "TO", "NY", "NK", "NG", "UM", "RY"};
    for (int t = 1; t < 15; t++)
        if (s[0] == N[t][0] && s[1] == N[t][1])
            return t;
    return 0;
}
static int parse_csa(Pos* p, const char* text) {
    memset(p, 0, sizeof *p);
    p->ksq[0] = p->ksq[1] = -1;
    p->side = BLACK;
    int al = -1;
    const char* s = text;
    char line[256];
    while (*s) {
        int n = 0;
        while (*s && *s != '\n' && n < 255)
            line[n++] = *s++;
        line[n] = 0;
        if (*s == '\n')
            s++;
        while (n > 0 && line[n - 1] == '\r')
            line[--n] = 0;
        if (n >= 2 && line[0] == 'P' && line[1] >= '1' && line[1] <= '9') {
            int r = line[1] - '1';
            for (int i = 0; i < 9; i++) {
                int b = 2 + 3 * i;
                if (b + 2 >= n)
                    break;
                char c0 = line[b];
                if (c0 == '+' || c0 == '-') {
                    int col = c0 == '+' ? BLACK : WHITE;
                    int t = csa_type(&line[b + 1]);
                    if (t)
                        p->b[r * 9 + i] = mkpc(t, col);
                }
            }
        }
        else if (n >= 2 && line[0] == 'P' && (line[1] == '+' || line[1] == '-')) {
            int col = line[1] == '+' ? BLACK : WHITE;
            int b = 2;
            while (b + 3 < n) {
                if (line[b + 2] == 'A' && line[b + 3] == 'L') {
                    al = col;
                    break;
                }
                int t = csa_type(&line[b + 2]);
                if (t >= 1 && t <= 7)
                    p->hand[col][t]++;
                b += 4;
            }
        }
        else if (n == 1 && (line[0] == '+' || line[0] == '-'))
            p->side = line[0] == '+' ? BLACK : WHITE;
    }
    if (al >= 0) {
        int full[8] = {0, 18, 4, 4, 4, 4, 2, 2}, used[8] = {0};
        for (int sq = 0; sq < 81; sq++) {
            int pc = p->b[sq];
            if (pc) {
                int t = ptype(pc), base = DEMO[t];
                if (base >= 1 && base <= 7)
                    used[base]++;
            }
        }
        for (int c = 0; c < 2; c++)
            for (int t = 1; t <= 7; t++)
                used[t] += p->hand[c][t];
        for (int t = 1; t <= 7; t++) {
            int rest = full[t] - used[t];
            if (rest > 0)
                p->hand[al][t] += rest;
        }
    }
    refresh_kings(p);
    p->key = compute_key(p);
    p->bkey = compute_bkey(p);
    ykey_refresh(p);
    return 1;
}


#define ZYF_RH_MAX 2048
static uint64_t g_rh_key[ZYF_RH_MAX + 1];
static unsigned char g_rh_chk[ZYF_RH_MAX];
static int g_rh_n = -1;
static void zyf_set_root_history(const uint64_t* keys, const unsigned char* checks, int nmoves) {
    if (!keys || nmoves < 0 || nmoves > ZYF_RH_MAX) {
        g_rh_n = -1;
        return;
    }
    for (int i = 0; i <= nmoves; i++)
        g_rh_key[i] = keys[i];
    for (int i = 0; i < nmoves; i++)
        g_rh_chk[i] = checks ? checks[i] : 0;
    g_rh_n = nmoves;
}
static void zyf_clear_root_history(void) { g_rh_n = -1; }

static int root_move_perpetual(Pos* p, int mv) {
    if (g_rh_n < 0 || g_rh_key[g_rh_n] != p->key)
        return 0;
    make_move(p, mv);
    const uint64_t k = p->key;
    const int chk = in_check(p, p->side);
    unmake_move(p);
    if (!chk)
        return 0;
    int occ = 1, i0 = g_rh_n + 1;
    for (int i = 0; i <= g_rh_n; i++)
        if (g_rh_key[i] == k) {
            occ++;
            if (i < i0)
                i0 = i;
        }
    if (occ < 4)
        return 0;
    
    for (int j = i0; j < g_rh_n; j++)
        if (((g_rh_n - j) & 1) == 0 && !g_rh_chk[j])
            return 0;
    return 1;
}

static int first_mate_move(Pos* p, int honor_stop = 0) {
    if (honor_stop && g_stop)
        return -1;
    int mv[MAXMOVES];
    int n = gen_checks(p, mv);
    int first = -1;
    for (int i = 0; i < n; i++) {
        if (honor_stop && g_stop)
            return -1;
        if (root_move_perpetual(p, mv[i]))
            continue;
        int pn, dn;
        make_move(p, mv[i]);
        tt_read(p->key, &pn, &dn);
        
        int reply[MAXMOVES];
        const int mated = gen_legal(p, reply) == 0;
        unmake_move(p);
        if (mated)
            return mv[i];
        if (pn == 0 && first < 0)
            first = mv[i];
    }
    if (first >= 0)
        return first;   
    return -1;
}

static void report_solve(Pos p, long nl, double tl, int wantpv) {
    Pos p0 = p;
    long nodes;
    double t = now(), deadline = t + tl;
    int r = solve(&p, nl, tl, &nodes);
    double dt = now() - t;
    if (r == 1) {
        double rem = deadline - now();
        if (rem < 0.05)
            rem = 0.05;
        Pos q = p0;
        g_attacker = q.side;
        int L = mate_len_fast(&q, 399, rem * 0.7);
        if (L > 0) {
            printf("mate %d nodes %ld time %.3f\n", L, nodes, dt);
            if (wantpv) {
                char pv[8192];
                Pos q2 = p0;
                g_attacker = q2.side;
                double rem2 = deadline - now();
                if (rem2 < 0.05)
                    rem2 = 0.05;
                print_pv(&q2, L, pv, rem2);
                printf("%s\n", pv);
            }
        }
        else {
            printf("mate ? nodes %ld time %.3f\n", nodes, dt);   
            if (wantpv) {
                Pos q3 = p0;
                g_attacker = q3.side;
                int fm = first_mate_move(&q3);
                if (fm >= 0) {
                    char mb[16];
                    move_csa(&q3, fm, q3.side, mb);
                    printf("%s\n", mb);
                }
            }
        }
    }
    else if (r == 0)
        printf("nomate nodes %ld time %.3f\n", nodes, dt);
    else
        printf("unknown nodes %ld time %.3f\n", nodes, dt);
}
static void report_tsumero(Pos p, long nl, double tl) {
    int def = p.side;
    if (p.ksq[def] >= 0 && is_attacked(&p, p.ksq[def], def ^ 1)) {
        printf("False (oute/王手)\n");
        return;
    }
    Pos n = p;
    n.side ^= 1;
    n.key ^= Z_SIDE;
    n.bkey ^= Z_SIDE;
    n.ybk ^= Y_SIDE;
    double t0 = now(), deadline = t0 + tl;
    Pos work = n;
    long nd;
    int r = solve(&work, nl, tl, &nd);
    if (r == 1) {
        double rem = deadline - now();
        if (rem < 0.05)
            rem = 0.05;
        Pos q = n;
        g_attacker = q.side;
        int L = mate_len_fast(&q, 399, rem * 0.7);
        if (L > 0) {
            char pv[8192];
            Pos q2 = n;
            g_attacker = q2.side;
            double rem2 = deadline - now();
            if (rem2 < 0.05)
                rem2 = 0.05;
            print_pv(&q2, L, pv, rem2);
            printf("True (threat %d)\n%s\n", L, pv);
        }
        else
            printf("True (threat ?)\n");
    }
    else if (r == 0)
        printf("False\n");
    else
        printf("Unknown\n");
}



static int is_tsumero_p(Pos* p, long nl, double tl) {
    int d = p->side;
    if (p->ksq[d] >= 0 && is_attacked(p, p->ksq[d], d ^ 1))
        return 0;
    Pos w = *p;
    w.side ^= 1;
    w.key ^= Z_SIDE;
    w.bkey ^= Z_SIDE;
    w.ybk ^= Y_SIDE;
    {
        double left = g_tes_deadline - now();
        if (tl > left)
            tl = left < 0.001 ? 0.001 : left;
    }   
    long nd;
    int r = solve(&w, nl, tl, &nd);
    return r == 1;
}
static int defmated(Pos* p) {
    int d = p->side;
    return p->ksq[d] >= 0 && is_attacked(p, p->ksq[d], d ^ 1) && !has_legal(p, d);
}
static int tesuki(Pos* p, int maxn, long nl, double tl) {
    if (now() > g_tes_deadline)
        return -2;
    if (defmated(p))
        return 0;
    if (is_tsumero_p(p, nl, tl))
        return 1;
    if (maxn <= 1)
        return -1;
    p->side ^= 1;
    p->key ^= Z_SIDE;
    p->bkey ^= Z_SIDE;
    p->ybk ^= Y_SIDE;
    int mv[MAXMOVES];
    int nm = gen_legal(p, mv);
    int best = -1, unk = 0;
    for (int i = 0; i < nm; i++) {
        if (now() > g_tes_deadline) {
            unk = 1;
            break;
        }   
        make_move(p, mv[i]);
        int t = tesuki(p, maxn - 1, nl, tl);
        unmake_move(p);
        if (t == -2) {
            unk = 1;
            continue;
        }
        if (t >= 1) {
            int v = 1 + t;
            if (best < 0 || v < best)
                best = v;
            if (best == 2)
                break;
        }
    }
    p->side ^= 1;
    p->key ^= Z_SIDE;
    p->bkey ^= Z_SIDE;
    p->ybk ^= Y_SIDE;
    return best >= 1 ? best : (unk ? -2 : -1);
}
static void report_tesuki(Pos p, int maxn, long nl, double tl, double overall) {
    int d = p.side;
    if (p.ksq[d] >= 0 && is_attacked(&p, p.ksq[d], d ^ 1)) {
        if (!has_legal(&p, d))
            printf("tesuki 0 (mated)\n");
        else
            printf("tesuki - (in check)\n");
        return;
    }
    g_tes_deadline = now() + overall;
    int r = tesuki(&p, maxn, nl, tl);
    if (r == 0)
        printf("tesuki 0 (mated)\n");
    else if (r >= 1)
        printf("tesuki %d\n", r);
    else if (r == -1)
        printf("tesuki >%d (no threat within cap)\n", maxn);
    else
        printf("tesuki unknown (budget)\n");
}

static double tes_each(double overall) {
    double e = overall / 4.0;
    if (e < 0.05)
        e = 0.05;
    return e;
}


static void serve_loop(void) {
    char line[16384];
    while (fgets(line, sizeof line, stdin)) {
        size_t L = strlen(line);
        while (L && (line[L - 1] == '\n' || line[L - 1] == '\r'))
            line[--L] = 0;
        if (!L)
            continue;
        if (!strcmp(line, "quit"))
            break;
        usp = 0;
        g_pathlen = 0;      
        if (!strcmp(line, "ping")) {
            printf("pong\n=done\n");
            fflush(stdout);
            continue;
        }
        long nl;
        double tl;
        int off = -1, maxn;
        if (sscanf(line, "solve %ld %lf %n", &nl, &tl, &off) == 2 && off > 0 && line[off]) {
            Pos p;
            if (!parse_sfen(&p, line + off))
                printf("parse error\n");
            else
                report_solve(p, nl, tl, 1);
        }
        else if (sscanf(line, "tsumero %ld %lf %n", &nl, &tl, &off) == 2 && off > 0 && line[off]) {
            Pos p;
            if (!parse_sfen(&p, line + off))
                printf("parse error\n");
            else
                report_tsumero(p, nl, tl);
        }
        else if (sscanf(line, "tesuki %d %ld %lf %n", &maxn, &nl, &tl, &off) == 3 && off > 0 && line[off]) {
            Pos p;
            if (!parse_sfen(&p, line + off))
                printf("parse error\n");
            else
                report_tesuki(p, maxn, nl, tes_each(tl), tl);
        }
        else
            printf("error unknown command\n");
        printf("=done\n");
        fflush(stdout);
    }
}


static Pos g_usi_pos;
static int g_usi_has_pos = 0;
static volatile int g_usi_searching = 0;
static volatile int g_usi_done = 0;
static int g_usi_gomate = 0;
static pthread_t g_usi_thread;

typedef struct {
    long nodes;
    int result;
    int mate_len;
    int bestmove;
} UsiResult;
static UsiResult g_usi_result;


static void print_pv_usi(Pos* p, int D, char* out, double budget_s) {
    out[0] = 0;
    int cur = D, guard = 0;
    char mb[8];
    lm_init();
    lm_nodes = 0;
    lm_limit = 200000000;
    lm_honor_stop = 0;
    lm_deadline = budget_s > 0 ? now() + budget_s : 0;
    int savedp = g_pathlen;
    if (setjmp(lm_jmp)) {
        g_pathlen = savedp;
        g_usi_pv_live = 0;
        return;
    }
    g_usi_pv_live = 1;
    while (cur > 0 && guard++ < 2000) {
        int m, dist;
        if (!pv_next(p, cur, &m, &dist))
            break;
        move_usi(m, mb);
        if (out[0])
            strcat(out, " ");
        strcat(out, mb);
        make_move(p, m);
        cur = dist;
    }
    g_pathlen = savedp;
    g_usi_pv_live = 0;
}



static int print_pv_tt(Pos* p, int first, char* out) {
    char mb[8];
    int n = 0, m = first;
    uint64_t seen[640];
    out[0] = 0;
    while (m >= 0 && n < 600) {
        move_usi(m, mb);
        if (n)
            strcat(out, " ");
        strcat(out, mb);
        make_move(p, m);
        n++;
        int rp[MAXMOVES];
        int k = gen_legal(p, rp);
        if (k == 0)
            break;
        int rep = -1, nxt = -1;
        for (int i = 0; i < k && rep < 0; i++) {
            make_move(p, rp[i]);
            int dup = 0;
            for (int j = 0; j < n / 2 && !dup; j++)
                dup = (seen[j] == p->key);
            int f = dup ? -1 : first_mate_move(p);
            unmake_move(p);
            if (f >= 0) {
                rep = rp[i];
                nxt = f;
            }
        }
        if (rep < 0)
            break;
        move_usi(rep, mb);
        strcat(out, " ");
        strcat(out, mb);
        make_move(p, rep);
        n++;
        seen[n / 2 - 1] = p->key;
        m = nxt;
    }
    return n;
}

static double g_usi_deadline = 0;   
static double usi_post_budget(void) {
    double b = 5.0;
    if (g_usi_deadline > 0) {
        double r = g_usi_deadline - now();
        if (r < b)
            b = r;
    }
    if (g_usi_user_stop.load())
        b = 0.05;
    return b < 0.05 ? 0.05 : b;
}


#define LPV_INF (1 << 29)
#define LPV_MEMO_CAP 6000000
#define LPV_REPROVE_NODES 4000000L
static __thread std::unordered_map<uint64_t, int>* g_lpv_memo = nullptr;
static __thread double g_lpv_deadline = 0;
static __thread int g_lpv_abort = 0;
static __thread long g_lpv_reproofs = 0, g_lpv_onpath = 0, g_lpv_rnodes = 0;
static const long LPV_CAPS[] = {3000L, 60000L, 1000000L, LPV_REPROVE_NODES};   
static int lpv_reprove(Pos* p, long cap = LPV_REPROVE_NODES) {   
    if (g_lpv_abort)
        return 0;
    jmp_buf sj;
    memcpy(sj, g_jmp, sizeof(jmp_buf));
    const int64_t sl = g_limit, sn = g_nodes;
    const double st0 = g_t0, stl = g_tlimit;
    const int susp = usp, spl = g_pathlen, ssr = g_stop_reason;
    Pos q = *p;
    g_t0 = now();
    g_tlimit = g_lpv_deadline - g_t0;
    g_nodes = 0;
    g_limit = cap;
    ++g_lpv_reproofs;
    if (!setjmp(g_jmp)) {
        uint64_t rt[16];
        mid(&q, INF, INF, rt);
    }
    else if (g_stop_reason == 2 || g_stop_reason == 3)
        g_lpv_abort = 1;   
    g_lpv_rnodes += g_nodes;
    memcpy(g_jmp, sj, sizeof(jmp_buf));
    g_limit = sl;
    g_nodes = sn;
    g_t0 = st0;
    g_tlimit = stl;
    usp = susp;
    g_pathlen = spl;
    g_stop_reason = ssr;
    int pn, dn;
    tt_read_ghi(p->key, &pn, &dn);
    return pn == 0;
}

static inline int lpv_get(uint64_t k, int* v) {
    auto it = g_lpv_memo->find(k);
    if (it == g_lpv_memo->end())
        return 0;
    *v = it->second >> 1;
    return (it->second & 1) ? 2 : 1;   
}
static int lpv_dist(Pos* p, int root, int B) {   
    if (g_lpv_abort)
        return LPV_INF;
    if (g_stop.load(std::memory_order_relaxed) || g_usi_user_stop.load(std::memory_order_relaxed) || now() > g_lpv_deadline
        || g_lpv_memo->size() > LPV_MEMO_CAP) {
        g_lpv_abort = 1;
        return LPV_INF;
    }
    int mv0, mk = lpv_get(p->key, &mv0);
    if (mk == 1 || (mk == 2 && mv0 >= B))
        return mv0;
    if (g_pathlen >= ZYF_MAX_DEPTH - 64)
        return LPV_INF;
    const long op0 = g_lpv_onpath;
    int mv[MAXMOVES], res, exact = 1;
    if (p->side != g_attacker) {
        const int n = gen_legal(p, mv);
        res = 0;
        for (int i = 0; i < n; i++) {
            make_move(p, mv[i]);
            int d = LPV_INF;
            if (on_path(p->key))
                ++g_lpv_onpath;
            else {
                g_path[g_pathlen++] = p->key;
                int pn, dn;
                tt_read_ghi(p->key, &pn, &dn);
                if (pn == 0 || lpv_reprove(p))
                    d = lpv_dist(p, 0, B - 1);
                g_pathlen--;
            }
            unmake_move(p);
            if (d >= B - 1) {   
                res = d >= LPV_INF / 2 ? LPV_INF : B;
                exact = 0;
                break;
            }
            res = std::max(res, d + 1);
        }
    }
    else {
        const int n = gen_checks(p, mv);
        int best = B, ord[MAXMOVES], opn[MAXMOVES], m = 0;   
        for (int i = 0; i < n && !g_lpv_abort && best > 1; i++) {   
            if (root && root_move_perpetual(p, mv[i]))
                continue;
            make_move(p, mv[i]);
            if (on_path(p->key))
                ++g_lpv_onpath;
            else {
                int pn, dn;
                tt_read_ghi(p->key, &pn, &dn);
                if (pn == 0) {
                    g_path[g_pathlen++] = p->key;
                    const int d = lpv_dist(p, 0, best - 1);
                    g_pathlen--;
                    if (d < best - 1)
                        best = d + 1;
                }
                else if (dn != 0) {   
                    int j = m++;
                    for (; j > 0 && opn[j - 1] > pn; j--) {
                        ord[j] = ord[j - 1];
                        opn[j] = opn[j - 1];
                    }
                    ord[j] = i;
                    opn[j] = pn;
                }
            }
            unmake_move(p);
        }
        
        const int nc = B >= LPV_INF / 2 ? 4 : 2;   
        for (int c = 0; c < nc && best >= B && !g_lpv_abort; c++)
            for (int k = 0; k < m && best >= B && !g_lpv_abort; k++) {
                make_move(p, mv[ord[k]]);
                g_path[g_pathlen++] = p->key;
                int pn, dn;
                tt_read_ghi(p->key, &pn, &dn);
                if (dn != 0 && (pn == 0 || lpv_reprove(p, LPV_CAPS[c]))) {
                    const int d = lpv_dist(p, 0, best - 1);
                    if (d < best - 1)
                        best = d + 1;
                }
                g_pathlen--;
                unmake_move(p);
            }
        if (best < B)
            res = best;
        else {
            res = B;
            exact = 0;
        }
    }
    if (!g_lpv_abort && (exact ? res < LPV_INF : res < LPV_INF || g_lpv_onpath == op0))   
        (*g_lpv_memo)[p->key] = exact ? 2 * res : 2 * std::min(res, LPV_INF) + 1;
    return res;
}
static int lpv_walk(Pos* p, std::vector<int>& line) {   
    const int spl = g_pathlen;
    int ok = -1;
    line.clear();
    while ((int) line.size() < ZYF_MAX_DEPTH - 64) {
        int mv[MAXMOVES];
        const int att = p->side == g_attacker, k = att ? gen_checks(p, mv) : gen_legal(p, mv);
        if (!att && k == 0) {
            ok = (int) line.size();
            break;
        }
        int best = -1, bd = att ? LPV_INF : -1;
        for (int i = 0; i < k; i++) {
            if (att && line.empty() && root_move_perpetual(p, mv[i]))
                continue;
            make_move(p, mv[i]);
            int d = LPV_INF, v;
            if (!on_path(p->key) && lpv_get(p->key, &v) == 1)
                d = v;
            unmake_move(p);
            if (att ? d < bd : d > bd) {
                bd = d;
                best = i;
            }
        }
        if (best < 0 || bd >= LPV_INF)
            break;
        make_move(p, mv[best]);
        line.push_back(mv[best]);
        g_path[g_pathlen++] = p->key;
    }
    for (size_t i = 0; i < line.size(); i++)
        unmake_move(p);
    g_pathlen = spl;
    return ok;
}

static int lpv_improve(Pos* p, const std::vector<int>& line, long cap) {
    const int spl = g_pathlen;
    int got = 0;
    size_t i = 0;
    for (; i < line.size() && !g_lpv_abort; i++) {
        const size_t r = line.size() - i;   
        if (p->side == g_attacker && r >= 3) {
            int mv[MAXMOVES];
            const int k = gen_checks(p, mv);
            for (int j = 0; j < k && !g_lpv_abort; j++) {
                if (mv[j] == line[i] || (i == 0 && root_move_perpetual(p, mv[j])))
                    continue;
                make_move(p, mv[j]);
                int pn, dn, rep[MAXMOVES];
                tt_read_ghi(p->key, &pn, &dn);
                if (pn != 0 && dn != 0 && !on_path(p->key) && (r >= 5 || gen_legal(p, rep) == 0)) {
                    g_path[g_pathlen++] = p->key;
                    got += lpv_reprove(p, cap);
                    g_pathlen--;
                }
                unmake_move(p);
            }
            if (now() > g_lpv_deadline || g_usi_user_stop.load(std::memory_order_relaxed))
                g_lpv_abort = 1;
        }
        make_move(p, line[i]);
        g_path[g_pathlen++] = p->key;
    }
    for (size_t j = 0; j < i; j++)
        unmake_move(p);
    g_pathlen = spl;
    return got;
}
static std::string lpv_build(Pos root, double budget_s, int* first) {
    std::unordered_map<uint64_t, int> memo;
    memo.reserve(1 << 16);
    g_lpv_memo = &memo;
    const double t0 = now();
    g_lpv_deadline = t0 + budget_s;
    g_lpv_abort = 0;
    g_lpv_reproofs = 0;
    g_lpv_rnodes = 0;
    g_attacker = root.side;
    const int spl = g_pathlen;
    g_pathlen = 0;
    g_path[g_pathlen++] = root.key;
    std::vector<int> line, best;
    int d = LPV_INF, rounds = 0, d0 = -1;
    for (; rounds < 8 && !g_lpv_abort; rounds++) {   
        memo.clear();
        g_lpv_onpath = 0;
        d = lpv_dist(&root, 1, best.empty() ? LPV_INF : (int) best.size());   
        if (d >= LPV_INF || g_lpv_abort || (!best.empty() && d >= (int) best.size()) || lpv_walk(&root, line) != d)
            break;
        best = line;
        if (d0 < 0) {   
            d0 = d;
            g_lpv_deadline = std::min(g_lpv_deadline, now() + 2 * (now() - t0) + 0.2);
        }
        printf("info string lpv round %d plies %d %.3fs\n", rounds + 1, d, now() - t0);
        fflush(stdout);
        if (!lpv_improve(&root, line, 3000L))
            break;
    }
    std::string out;
    char mb[8];
    for (size_t i = 0; i < best.size(); i++) {
        move_usi(best[i], mb);
        if (i)
            out += ' ';
        out += mb;
    }
    if (!best.empty())
        *first = best[0];
    printf("info string lpv plies %d first %d rounds %d memo %zu reprove %ld rnodes %ld abort %d %.3fs\n", (int) best.size(), d0,
           rounds, memo.size(), g_lpv_reproofs, g_lpv_rnodes, g_lpv_abort, now() - t0);
    fflush(stdout);
    g_pathlen = spl;
    g_lpv_memo = nullptr;
    return out;
}

#define SHPV_MAXPLY 4000
#define SHPV_LONG 150   
static int shpv_proof(Pos* p, int c) {   
    int pn, dn;
    tt_read_ghi(p->key, &pn, &dn);
    if (pn != 0 && c > 0 && dn != 0) {
        lpv_reprove(p, LPV_CAPS[c - 1]);
        tt_read_ghi(p->key, &pn, &dn);
    }
    return pn == 0 ? dn_sh(dn) : -2;
}

static __thread std::unordered_set<uint64_t>* g_shpv_fail = nullptr;
static __thread long g_shpv_why[5];
static int shpv_dfs(Pos* p, std::vector<int>& line) {   
    if (g_lpv_abort)
        return 0;
    if (now() > g_lpv_deadline || g_usi_user_stop.load(std::memory_order_relaxed)) {
        g_lpv_abort = 1;
        ++g_shpv_why[4];
        return 0;
    }
    if ((int) line.size() >= SHPV_MAXPLY || g_pathlen >= ZYF_MAX_DEPTH - 64 || g_shpv_fail->size() > LPV_MEMO_CAP) {
        ++g_shpv_why[4];
        return 0;
    }
    if (g_shpv_fail->count(p->key))
        return 0;
    int mv[MAXMOVES];
    std::vector<std::pair<int, int>> cand;   
    const int att = p->side == g_attacker;
    const int n = att ? gen_checks(p, mv) : gen_legal(p, mv);
    if (!att && n == 0)
        return 1;
    for (int i = 0; i < n; i++) {
        if (att && line.empty() && root_move_perpetual(p, mv[i]))
            continue;
        make_move(p, mv[i]);
        int v = -1;
        if (on_path(p->key)) {
            if (!att) {
                unmake_move(p);
                ++g_shpv_why[2];
                g_shpv_fail->insert(p->key);
                return 0;
            }
        }
        else {
            g_path[g_pathlen++] = p->key;
            int sh = shpv_proof(p, 0);
            if (!att)
                for (int c = 1; c <= 4 && sh == -2 && !g_lpv_abort; c++)
                    sh = shpv_proof(p, c);
            g_pathlen--;
            if (!att && sh == -2) {
                unmake_move(p);
                ++g_shpv_why[3];
                if (!g_lpv_abort)
                    g_shpv_fail->insert(p->key);
                return 0;
            }
            int pn, dn;
            tt_read_ghi(p->key, &pn, &dn);
            if (att)   
                v = sh >= 0 ? sh : sh == -1 ? SH_MAX + 1 : dn != 0 ? SH_MAX + 2 : -1;
            else
                v = SH_MAX + 1 - (sh >= 0 ? sh : -1);   
        }
        unmake_move(p);
        if (v >= 0)
            cand.emplace_back(v, i);
    }
    std::stable_sort(cand.begin(), cand.end());
    for (size_t k = 0; k < cand.size() && !g_lpv_abort; k++) {
        const int i = cand[k].second;
        make_move(p, mv[i]);
        g_path[g_pathlen++] = p->key;
        int ok = 1;
        if (att && cand[k].first == SH_MAX + 2) {   
            int sh = -2;
            for (int c = 1; c <= 4 && sh == -2 && !g_lpv_abort; c++)
                sh = shpv_proof(p, c);
            ok = sh != -2;
        }
        if (ok) {
            line.push_back(mv[i]);
            if (shpv_dfs(p, line)) {
                g_pathlen--;
                unmake_move(p);
                return 1;
            }
            line.pop_back();
        }
        g_pathlen--;
        unmake_move(p);
    }
    if (att)
        ++g_shpv_why[1];
    if (!g_lpv_abort)
        g_shpv_fail->insert(p->key);
    return 0;
}
static std::string shpv_build(Pos root, double budget_s, int* first) {
    const double t0 = now();
    g_lpv_deadline = t0 + budget_s;
    g_lpv_abort = 0;
    g_lpv_reproofs = 0;
    g_lpv_rnodes = 0;
    for (long& w : g_shpv_why)
        w = 0;
    g_attacker = root.side;
    std::unordered_set<uint64_t> fail;
    g_shpv_fail = &fail;
    const int spl = g_pathlen, us0 = usp;
    g_pathlen = 0;
    g_path[g_pathlen++] = root.key;
    Pos p = root;
    std::vector<int> line;
    const int ok = shpv_dfs(&p, line);
    usp = us0;
    g_pathlen = spl;
    g_shpv_fail = nullptr;
    std::string out;
    if (ok && !line.empty()) {
        char mb[8];
        for (size_t i = 0; i < line.size(); i++) {
            move_usi(line[i], mb);
            if (i)
                out += ' ';
            out += mb;
        }
        *first = line[0];
    }
    printf("info string shpv plies %d ok %d fail %zu why %ld %ld %ld %ld reprove %ld rnodes %ld abort %d %.3fs\n", (int) line.size(), ok,
           fail.size(), g_shpv_why[1], g_shpv_why[2], g_shpv_why[3], g_shpv_why[4], g_lpv_reproofs, g_lpv_rnodes, g_lpv_abort, now() - t0);
    fflush(stdout);
    return out;
}
static std::string g_usi_lpv;   
static char g_pv0[8192];          

static int pv_mate_ok(const char* line) {
    Pos q = g_usi_pos;
    const int att = q.side, us0 = usp;
    int n = 0, lastpd = 0, ok = 1;
    char tok[16];
    for (const char* s = line; *s && ok;) {
        int ti = 0;
        while (*s == ' ')
            s++;
        while (*s && *s != ' ' && ti < 15)
            tok[ti++] = *s++;
        tok[ti] = 0;
        if (!ti)
            break;
        const int m = usp < 4000 ? parse_usi_move(&q, tok) : -1;
        if (m < 0) {
            ok = 0;
            break;
        }
        const int mover = q.side;
        make_move(&q, m);
        if (mover == att && !in_check(&q, q.side))
            ok = 0;
        lastpd = mover == att && tok[0] == 'P' && tok[1] == '*';
        n++;
    }
    int rep[MAXMOVES];
    ok = ok && n % 2 == 1 && !lastpd && gen_legal(&q, rep) == 0;
    usp = us0;
    return ok;
}
static void usi_print_mate(const char* line) {   
    if (g_pv0[0] && strcmp(line, g_pv0) && !pv_mate_ok(line) && pv_mate_ok(g_pv0)) {
        printf("info string lpv fallback pv0\n");
        line = g_pv0;
    }
    printf("checkmate %s\n", line);
}

static void usi_emit_checkmate(void) {
    if (g_usi_result.result == 1 && !g_usi_lpv.empty()) {
        printf("checkmate %s\n", g_usi_lpv.c_str());
        fflush(stdout);
        return;
    }
    if (g_usi_result.result == 1 && g_usi_result.bestmove >= 0) {
        int L = g_usi_result.mate_len;
        if (L > 0) {
            char pv[8192];
            Pos q = g_usi_pos;
            g_attacker = q.side;
            print_pv_usi(&q, L, pv, usi_post_budget());
            
            char fmb[8];
            move_usi(g_usi_result.bestmove, fmb);
            size_t fl = strlen(fmb);
            if (pv[0] && (strncmp(pv, fmb, fl) != 0 || (pv[fl] != ' ' && pv[fl] != 0)))
                strcpy(pv, fmb);
            {
                int n = 0;
                if (pv[0]) {
                    n = 1;
                    for (char* c = pv; *c; c++)
                        if (*c == ' ')
                            n++;
                }
                if (n < L) {
                    char pv2[8192];
                    Pos q2 = g_usi_pos;
                    g_attacker = q2.side;
                    if (print_pv_tt(&q2, g_usi_result.bestmove, pv2) > n)
                        strcpy(pv, pv2);
                }
            }
            if (pv[0])
                usi_print_mate(pv);
            else {
                char mb[8];
                move_usi(g_usi_result.bestmove, mb);
                usi_print_mate(mb);
            }
        }
        else {
            char pv2[8192];
            Pos q2 = g_usi_pos;
            g_attacker = q2.side;
            print_pv_tt(&q2, g_usi_result.bestmove, pv2);
            usi_print_mate(pv2);
        }
    }
    else if (g_usi_result.result == 0) {
        printf("checkmate nomate\n");
    }
    else {
        printf("checkmate timeout\n");
    }
    fflush(stdout);
}

static double g_usi_tlimit = 1e9;
static void* usi_solver(void* arg) {
    (void) arg;
    Pos p = g_usi_pos;
    long nodes;
    double tl = g_usi_tlimit;
    
    const int64_t nl = INT64_MAX;
    g_usi_lpv.clear();
    const double ts0 = now();
    int fm0 = -1;
    char* const pv0 = g_pv0;
    pv0[0] = 0;
    g_usi_result.result = solve(&p, nl, tl, &nodes);
    g_usi_result.nodes = nodes;
    if (g_usi_result.result == 1) {   
        
        
        const double bs = std::min(60.0, std::max(2.0, now() - ts0));
        const double b = g_usi_deadline > 0 ? std::min(bs, 0.7 * (g_usi_deadline - now())) : bs;
        int fm = -1;
        Pos q0 = g_usi_pos;   
        g_attacker = q0.side;
        fm0 = first_mate_move(&q0);
        if (fm0 >= 0) {
            q0 = g_usi_pos;
            print_pv_tt(&q0, fm0, pv0);
        }
        
        const double tsh = now();
        int fms = -1;
        std::string shl = b > 0.05 && !g_usi_user_stop.load() ? shpv_build(g_usi_pos, b, &fms) : std::string();
        if (!shl.empty() && !pv_mate_ok(shl.c_str()))
            shl.clear();
        const int shn = shl.empty() ? 0 : (int) std::count(shl.begin(), shl.end(), ' ') + 1;
        const double bl = b - (now() - tsh);
        if (shn > SHPV_LONG) {
            g_usi_lpv = shl;
            fm = fms;
        }
        else {
            if (bl > 0.05 && !g_usi_user_stop.load())
                g_usi_lpv = lpv_build(g_usi_pos, bl, &fm);
            if (g_usi_lpv.empty() && shn > 0) {
                g_usi_lpv = shl;
                fm = fms;
            }
        }
        if (!g_usi_lpv.empty()) {
            g_usi_result.bestmove = fm;
            g_usi_result.mate_len = (int) std::count(g_usi_lpv.begin(), g_usi_lpv.end(), ' ') + 1;
        }
    }
    if (g_usi_result.result == 1 && g_usi_lpv.empty()) {
        Pos q = g_usi_pos;
        g_attacker = q.side;
        g_usi_result.mate_len = mate_len_fast(&q, 399, usi_post_budget());
        Pos q2 = g_usi_pos;
        g_attacker = q2.side;
        g_usi_result.bestmove = first_mate_move(&q2);
        if (g_usi_result.bestmove < 0 && fm0 >= 0) {   
            g_usi_result.bestmove = fm0;
            g_usi_lpv = pv0;
        }
    }
    else if (g_usi_result.result != 1) {
        g_usi_result.mate_len = -1;
        g_usi_result.bestmove = -1;
    }
    g_usi_done = 1;
    if (g_usi_gomate)
        usi_emit_checkmate();
    g_usi_searching = 0;
    return NULL;
}

static void usi_loop(void) {
    g_usi_mode = 1;
    char line[16384];
    while (fgets(line, sizeof line, stdin)) {
        size_t L = strlen(line);
        while (L && (line[L - 1] == '\n' || line[L - 1] == '\r'))
            line[--L] = 0;
        if (!L)
            continue;

        if (!strcmp(line, "usi")) {
            printf("id name Zyfamate\n");
            printf("id author yfamate\n");
            printf("option name USI_Hash type spin default 256 min 16 max 4096\n");
            printf("usiok\n");
            fflush(stdout);
            continue;
        }

        if (!strcmp(line, "isready")) {
            
            tt_init();
            twin_init();
            m3_init();
            if (use_superior)
                sup_init();
            lm_init();
            printf("readyok\n");
            fflush(stdout);
            continue;
        }

        if (!strcmp(line, "usinewgame")) {
            continue;
        }

        if (!strncmp(line, "setoption ", 10)) {
            char name[256] = "", val[256] = "";
            if (sscanf(line, "setoption name %255s value %255s", name, val) == 2) {
                if (!strcmp(name, "USI_Hash")) {
                    int mb = atoi(val);
                    if (mb >= 16) {
#ifdef _WIN32
                        char ev[64];
                        snprintf(ev, sizeof ev, "ZYFAMATE_HASH_MB=%s", val);
                        _putenv(ev);
#else
                        setenv("ZYFAMATE_HASH_MB", val, 1);
#endif
                    }
                }
            }
            continue;
        }

        if (!strncmp(line, "position", 8)) {
            const char* s = line + 8;
            while (*s == ' ')
                s++;
            if (!strncmp(s, "startpos", 8)) {
                parse_sfen(&g_usi_pos, "lnsgkgsnl/1r5b1/ppppppppp/9/9/9/PPPPPPPPP/1B5R1/LNSGKGSNL b - 1");
                s += 8;
                while (*s == ' ')
                    s++;
            }
            else if (!strncmp(s, "sfen ", 5)) {
                s += 5;
                char sfen_buf[1024];
                int si = 0;
                int fields = 0;
                
                while (*s && fields < 4 && si < (int) sizeof sfen_buf - 1) {
                    if (*s == ' ') {
                        fields++;
                        if (fields < 4) {
                            sfen_buf[si++] = *s++;
                            continue;
                        }
                        else
                            break;
                    }
                    sfen_buf[si++] = *s++;
                }
                sfen_buf[si] = 0;
                if (!parse_sfen(&g_usi_pos, sfen_buf)) {
                    g_usi_has_pos = 0;
                    continue;
                }
                while (*s == ' ')
                    s++;
            }
            
            static uint64_t rh_k[ZYF_RH_MAX + 1];
            static unsigned char rh_c[ZYF_RH_MAX];
            int rh_n = 0, rh_ok = 1;
            g_usi_pos.key = compute_key(&g_usi_pos);
            rh_k[0] = g_usi_pos.key;
            if (!strncmp(s, "moves", 5)) {
                s += 5;
                while (*s == ' ')
                    s++;
                char tok[16];
                int ti;
                while (*s) {
                    ti = 0;
                    while (*s && *s != ' ' && ti < 15)
                        tok[ti++] = *s++;
                    tok[ti] = 0;
                    while (*s == ' ')
                        s++;
                    if (!ti)
                        continue;
                    int m = parse_usi_move(&g_usi_pos, tok);
                    if (m < 0) {
                        rh_ok = 0;
                        break;
                    }
                    make_move(&g_usi_pos, m);
                    g_usi_pos.key = compute_key(&g_usi_pos);
                    g_usi_pos.bkey = compute_bkey(&g_usi_pos);
                    ykey_refresh(&g_usi_pos);
                    if (rh_n < ZYF_RH_MAX) {
                        rh_c[rh_n] = (unsigned char) in_check(&g_usi_pos, g_usi_pos.side);
                        rh_k[++rh_n] = g_usi_pos.key;
                    }
                    else
                        rh_ok = 0;
                }
            }
            if (rh_ok)
                zyf_set_root_history(rh_k, rh_c, rh_n);
            else
                zyf_clear_root_history();
            g_usi_has_pos = 1;
            continue;
        }

        if (!strncmp(line, "go", 2)) {
            if (!g_usi_has_pos) {
                printf("bestmove resign\n");
                fflush(stdout);
                continue;
            }
            g_usi_gomate = !!strstr(line, "mate");
            
            g_usi_tlimit = 1e9;
            if (g_usi_gomate) {
                const char* mp = strstr(line, "mate") + 4;
                while (*mp == ' ')
                    mp++;
                if (*mp >= '0' && *mp <= '9') {
                    double ms = atof(mp);
                    if (ms > 0)
                        g_usi_tlimit = ms / 1000.0;
                }
            }
            g_usi_user_stop = 0;
            g_usi_deadline = (g_usi_gomate && g_usi_tlimit < 1e8) ? now() + g_usi_tlimit : 0;
            g_stop = 0;
            g_usi_searching = 1;
            g_usi_done = 0;
            usp = 0;
            g_pathlen = 0;
            zyf_thread_create(&g_usi_thread, usi_solver, NULL);
            continue;
        }

        if (!strcmp(line, "stop")) {
            g_usi_user_stop = 1;
            if (g_usi_searching) {
                g_stop = 1;
                pthread_join(g_usi_thread, NULL);
                g_usi_searching = 0;
            }
            if (g_usi_gomate) {
                if (!g_usi_done)
                    usi_emit_checkmate();
            }
            else {
                if (g_usi_result.result == 1 && g_usi_result.bestmove >= 0) {
                    char mb[8];
                    move_usi(g_usi_result.bestmove, mb);
                    if (g_usi_result.mate_len > 0)
                        printf("info score mate %d\n", g_usi_result.mate_len);
                    printf("bestmove %s\n", mb);
                }
                else {
                    printf("bestmove resign\n");
                }
            }
            fflush(stdout);
            continue;
        }

        if (!strcmp(line, "quit")) {
            if (g_usi_searching) {
                g_stop = 1;
                pthread_join(g_usi_thread, NULL);
            }
            break;
        }

        if (!strcmp(line, "gameover") || !strncmp(line, "gameover ", 9)) {
            continue;
        }
    }
}
#undef malloc
#undef calloc
} 



#undef ADD
#undef BLACK
#undef DROP_FROM
#undef FILL
#undef INF
#undef IS_DROP
#undef IS_MATED_KEEPPINS
#undef LMBITS
#undef LMMASK
#undef LMSIZE
#undef M3BITS
#undef M3MASK
#undef M3SIZE
#undef MAXMOVES
#undef MFD
#undef MV
#undef M_DROP
#undef M_FROM
#undef M_PROMO
#undef M_TO
#undef PW_UNKNOWN
#undef STBITS
#undef STMASK
#undef STPROBE
#undef STSIZE
#undef TTMASK
#undef TTSIZE
#undef TWK
#undef TWMASK
#undef TWSIZE
#undef WHITE
#undef WKMASK
#undef WKSIZE
#undef WOFF
#undef ZCALLOC
#undef ZMALLOC
#undef ZYF_MAX_DEPTH
#undef ZY_SEED_MAX
#pragma pop_macro("SQ")
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC pop_options
#endif
