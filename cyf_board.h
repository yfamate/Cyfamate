// Credit: Cyfamate, written anew 2026-11-20; no YaneuraOu code. standalone (¬included by cyfamate.cpp yet).
#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <sstream>
#if defined(__BMI2__)
#include <immintrin.h>
#endif

namespace cyfb {

using u64  = std::uint64_t;
using u32  = std::uint32_t;
using u128 = unsigned __int128;

enum Color : int { BLACK = 0, WHITE = 1 };
inline Color flip(Color c) { return Color(c ^ 1); }

enum : int { NO_PT = 0, PAWN = 1, LANCE, KNIGHT, SILVER, BISHOP, ROOK, GOLD, KING,
             PRO_PAWN, PRO_LANCE, PRO_KNIGHT, PRO_SILVER, HORSE, DRAGON, PT_NB = 15 };
constexpr int PROMOTE_BIT = 8;
constexpr int SQ_NB = 81;

inline int make_piece(Color c, int pt) { return pt | (int(c) << 4); }
inline int type_of(int pc) { return pc & 15; }
inline Color color_of(int pc) { return Color(pc >> 4); }
inline int unpromoted(int pt) { return pt > KING ? pt - PROMOTE_BIT : pt; }
inline bool can_promote_type(int pt) { return pt >= PAWN && pt <= ROOK; }

inline int file_of(int sq) { return sq / 9; }
inline int rank_of(int sq) { return sq % 9; }
inline int square(int f, int r) { return f * 9 + r; }

constexpr u32 M_DROP = 1u << 14, M_PROMO = 1u << 15;
inline int m_to(u32 m) { return m & 0x7f; }
inline int m_from(u32 m) { return (m >> 7) & 0x7f; }
inline bool m_is_drop(u32 m) { return m & M_DROP; }
inline bool m_is_promo(u32 m) { return m & M_PROMO; }

inline u64 lo64(u128 b) { return u64(b); }
inline u64 hi64(u128 b) { return u64(b >> 64); }
#if defined(CYFB_ENGINE_LAYOUT)
inline int bit_index(int sq) { return sq + (sq >= 63); }
inline int file_shift(int f) { return f * 9 + (f >= 7); }   
inline int lsb(u128 b) { u64 l = lo64(b); return l ? __builtin_ctzll(l) : 63 + __builtin_ctzll(hi64(b)); }
#else
inline int bit_index(int sq) { return sq; }
inline int file_shift(int f) { return f * 9; }
inline int lsb(u128 b) { u64 l = lo64(b); return l ? __builtin_ctzll(l) : 64 + __builtin_ctzll(hi64(b)); }
#endif
inline u128 bit(int sq) { return u128(1) << bit_index(sq); }
inline int popcnt(u128 b) { return __builtin_popcountll(lo64(b)) + __builtin_popcountll(hi64(b)); }
inline int pop_lsb(u128& b) { int s = lsb(b); b &= b - 1; return s; }
inline bool more_than_one(u128 b) { return (b & (b - 1)) != 0; }

inline u64 pext64(u64 x, u64 m) {
#if defined(__BMI2__)
    return _pext_u64(x, m);
#else
    u64 r = 0;
    for (u64 bb = 1; m; bb <<= 1, m &= m - 1)
        if (x & m & (0 - m)) r |= bb;
    return r;
#endif
}

struct PextSlot { u128 mask; int lo_bits; int offset; };

struct Tables {
    u128 board_mask, file_bb[9], rank_bb[9];
    u128 step[2][PT_NB][SQ_NB];     
    u128 lance[2][SQ_NB][128];      
    u128 lance_empty[2][SQ_NB];
    PextSlot rank_slot[SQ_NB], diag_slot[SQ_NB];
    std::vector<u128> rank_att, diag_att;
    const u128 *rank_p = nullptr, *diag_p = nullptr;   
    u128 rook_empty[SQ_NB], bishop_empty[SQ_NB];
    u128 between[SQ_NB][SQ_NB], line[SQ_NB][SQ_NB];
    u128 zone[2], last1[2], last2[2];
    u64 z_psq[32][SQ_NB], z_hand[2][8][20], z_side;
};
inline Tables g_tables;   
inline Tables& T() { return g_tables; }

inline u128 lance_att(Color c, int sq, u128 occ) {
    int idx = int((occ >> (file_shift(file_of(sq)) + 1)) & 0x7f);
    return g_tables.lance[c][sq][idx];
}
inline u128 pext_lookup(const PextSlot& s, const u128* tab, u128 occ) {
    u64 idx = pext64(lo64(occ), lo64(s.mask)) | (pext64(hi64(occ), hi64(s.mask)) << s.lo_bits);
    return tab[s.offset + idx];
}
inline u128 rook_att(int sq, u128 occ) {
    int idx = int((occ >> (file_shift(file_of(sq)) + 1)) & 0x7f);
    return g_tables.lance[BLACK][sq][idx] | g_tables.lance[WHITE][sq][idx] | pext_lookup(g_tables.rank_slot[sq], g_tables.rank_p, occ);
}
inline u128 bishop_att(int sq, u128 occ) { return pext_lookup(g_tables.diag_slot[sq], g_tables.diag_p, occ); }

namespace detail {
inline bool on_board(int f, int r) { return f >= 0 && f < 9 && r >= 0 && r < 9; }
inline u128 walk(int sq, int df, int dr, u128 occ) {
    u128 out = 0;
    int f = file_of(sq) + df, r = rank_of(sq) + dr;
    while (on_board(f, r)) {
        int s = square(f, r);
        out |= bit(s);
        if (occ & bit(s)) break;
        f += df, r += dr;
    }
    return out;
}
inline u128 inner_ray(int sq, int df, int dr) {
    u128 out = 0;
    int f = file_of(sq) + df, r = rank_of(sq) + dr;
    while (on_board(f + df, r + dr)) {
        out |= bit(square(f, r));
        f += df, r += dr;
    }
    return out;
}
inline u128 deposit(u64 idx, u128 mask) {   
    u128 out = 0;
    for (int i = 0; mask; ++i) {
        int s = pop_lsb(mask);
        if (idx >> i & 1) out |= bit(s);
    }
    return out;
}
inline u64 splitmix(u64& x) {
    u64 z = (x += 0x9E3779B97F4A7C15ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}
inline void build_pext(PextSlot* slots, std::vector<u128>& tab, const int (*dirs)[2], int ndir) {
    tab.clear();
    for (int sq = 0; sq < SQ_NB; ++sq) {
        u128 mask = 0;
        for (int d = 0; d < ndir; ++d) mask |= inner_ray(sq, dirs[d][0], dirs[d][1]);
        slots[sq] = {mask, __builtin_popcountll(lo64(mask)), int(tab.size())};
        int n = popcnt(mask);
        for (u64 idx = 0; idx < (u64(1) << n); ++idx) {
            u128 occ = deposit(idx, mask), a = 0;
            for (int d = 0; d < ndir; ++d) a |= walk(sq, dirs[d][0], dirs[d][1], occ);
            tab.push_back(a);
        }
    }
}
}  

inline void init() {
    static bool done = false;
    if (done) return;
    done = true;
    using namespace detail;
    Tables& t = T();
    std::memset(t.step, 0, sizeof t.step);
    t.board_mask = 0;
    for (int f = 0; f < 9; ++f) { t.file_bb[f] = u128(0x1ff) << file_shift(f); t.board_mask |= t.file_bb[f]; }
    for (int r = 0; r < 9; ++r) { t.rank_bb[r] = 0; for (int f = 0; f < 9; ++f) t.rank_bb[r] |= bit(square(f, r)); }
    static const int P_[][2] = {{0, -1}};
    static const int N_[][2] = {{-1, -2}, {1, -2}};
    static const int S_[][2] = {{-1, -1}, {0, -1}, {1, -1}, {-1, 1}, {1, 1}};
    static const int G_[][2] = {{-1, -1}, {0, -1}, {1, -1}, {-1, 0}, {1, 0}, {0, 1}};
    static const int K_[][2] = {{-1, -1}, {0, -1}, {1, -1}, {-1, 0}, {1, 0}, {-1, 1}, {0, 1}, {1, 1}};
    struct Step { int pt; const int (*d)[2]; int n; } steps[] = {{PAWN, P_, 1}, {KNIGHT, N_, 2}, {SILVER, S_, 5}, {GOLD, G_, 6}, {KING, K_, 8}};
    for (int c = 0; c < 2; ++c)
        for (auto& st : steps)
            for (int sq = 0; sq < SQ_NB; ++sq) {
                u128 b = 0;
                for (int i = 0; i < st.n; ++i) {
                    int df = st.d[i][0], dr = c == BLACK ? st.d[i][1] : -st.d[i][1];
                    if (c == WHITE) df = -df;
                    int f = file_of(sq) + df, r = rank_of(sq) + dr;
                    if (on_board(f, r)) b |= bit(square(f, r));
                }
                t.step[c][st.pt][sq] = b;
            }
    for (int c = 0; c < 2; ++c)
        for (int sq = 0; sq < SQ_NB; ++sq) {
            int dr = c == BLACK ? -1 : 1, f = file_of(sq);
            for (int idx = 0; idx < 128; ++idx) {
                u128 occ = u128(u64(idx) << 1) << file_shift(f);
                t.lance[c][sq][idx] = walk(sq, 0, dr, occ);
            }
            t.lance_empty[c][sq] = walk(sq, 0, dr, 0);
        }
    static const int RANK_D[][2] = {{-1, 0}, {1, 0}};
    static const int DIAG_D[][2] = {{-1, -1}, {1, -1}, {-1, 1}, {1, 1}};
    build_pext(t.rank_slot, t.rank_att, RANK_D, 2);
    build_pext(t.diag_slot, t.diag_att, DIAG_D, 4);
    t.rank_p = t.rank_att.data();
    t.diag_p = t.diag_att.data();
    static const int ALL8[][2] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}, {-1, -1}, {1, -1}, {-1, 1}, {1, 1}};
    for (int a = 0; a < SQ_NB; ++a) {
        t.rook_empty[a] = walk(a, 0, -1, 0) | walk(a, 0, 1, 0) | walk(a, -1, 0, 0) | walk(a, 1, 0, 0);
        t.bishop_empty[a] = walk(a, -1, -1, 0) | walk(a, 1, -1, 0) | walk(a, -1, 1, 0) | walk(a, 1, 1, 0);
        for (int b = 0; b < SQ_NB; ++b) t.between[a][b] = t.line[a][b] = 0;
        for (auto& d : ALL8) {
            u128 ray = walk(a, d[0], d[1], 0), back = walk(a, -d[0], -d[1], 0), mid = 0;
            int f = file_of(a) + d[0], r = rank_of(a) + d[1];
            while (on_board(f, r)) {
                int b = square(f, r);
                t.between[a][b] = mid;
                t.line[a][b] = ray | back | bit(a);
                mid |= bit(b);
                f += d[0], r += d[1];
            }
        }
    }
    t.zone[BLACK] = t.rank_bb[0] | t.rank_bb[1] | t.rank_bb[2];
    t.zone[WHITE] = t.rank_bb[6] | t.rank_bb[7] | t.rank_bb[8];
    t.last1[BLACK] = t.rank_bb[0];
    t.last1[WHITE] = t.rank_bb[8];
    t.last2[BLACK] = t.rank_bb[0] | t.rank_bb[1];
    t.last2[WHITE] = t.rank_bb[7] | t.rank_bb[8];
    u64 seed = 0xC7FA0A7E20261120ull;
    for (auto& row : t.z_psq) for (auto& z : row) z = splitmix(seed);
    for (auto& a : t.z_hand) for (auto& b : a) for (auto& z : b) z = splitmix(seed) & ~u64(1);
    t.z_side = 1;   
    for (auto& row : t.z_psq) for (auto& z : row) z &= ~u64(1);
}

struct MoveList {
    u32 m[600];
    int n = 0;
    void add(u32 x) { m[n++] = x; }
};

struct StateRec {
    u64 key;
    u128 checkers;
    int captured;   
    u32 move;
};

class Board {
   public:
    int sq_pc[SQ_NB];
    u128 by_color[2], by_type[PT_NB], occ;
    int hand[2][8];
    int king_sq[2];
    Color stm;
    int ply;
    std::vector<StateRec> hist;

    Board() { init(); set_sfen("lnsgkgsnl/1r5b1/ppppppppp/9/9/9/PPPPPPPPP/1B5R1/LNSGKGSNL b - 1"); }

    u128 pieces(Color c, int pt) const { return by_color[c] & by_type[pt]; }
    u128 golds(Color c) const {
        return by_color[c] & (by_type[GOLD] | by_type[PRO_PAWN] | by_type[PRO_LANCE] | by_type[PRO_KNIGHT] | by_type[PRO_SILVER]);
    }
    const StateRec& st() const { return hist.back(); }
    u64 key() const { return st().key; }
    u128 checkers() const { return st().checkers; }

    u128 attacks_from(int pc, int sq, u128 o) const {
        Color c = color_of(pc);
        const Tables& t = T();
        switch (type_of(pc)) {
        case PAWN: return t.step[c][PAWN][sq];
        case LANCE: return lance_att(c, sq, o);
        case KNIGHT: return t.step[c][KNIGHT][sq];
        case SILVER: return t.step[c][SILVER][sq];
        case BISHOP: return bishop_att(sq, o);
        case ROOK: return rook_att(sq, o);
        case KING: return t.step[c][KING][sq];
        case HORSE: return bishop_att(sq, o) | t.step[c][KING][sq];
        case DRAGON: return rook_att(sq, o) | t.step[c][KING][sq];
        default: return t.step[c][GOLD][sq];   
        }
    }
    u128 attackers(Color c, int sq, u128 o) const {
        const Tables& t = T();
        Color e = flip(c);
        u128 bh = pieces(c, BISHOP) | pieces(c, HORSE), rd = pieces(c, ROOK) | pieces(c, DRAGON);
        u128 kings_like = pieces(c, KING) | pieces(c, HORSE) | pieces(c, DRAGON);
        return (t.step[e][PAWN][sq] & pieces(c, PAWN)) | (t.step[e][KNIGHT][sq] & pieces(c, KNIGHT))
             | (t.step[e][SILVER][sq] & pieces(c, SILVER)) | (t.step[e][GOLD][sq] & golds(c))
             | (t.step[e][KING][sq] & kings_like) | (lance_att(e, sq, o) & pieces(c, LANCE))
             | (bishop_att(sq, o) & bh) | (rook_att(sq, o) & rd);
    }
    u128 pinned(Color us) const {
        const Tables& t = T();
        Color them = flip(us);
        int k = king_sq[us];
        u128 snipers = (t.rook_empty[k] & (pieces(them, ROOK) | pieces(them, DRAGON)))
                     | (t.bishop_empty[k] & (pieces(them, BISHOP) | pieces(them, HORSE)))
                     | (t.lance_empty[us][k] & pieces(them, LANCE));
        u128 out = 0;
        while (snipers) {
            int s = pop_lsb(snipers);
            u128 b = t.between[k][s] & occ;
            if (b && !more_than_one(b)) out |= b;
        }
        return out & by_color[us];
    }

    void put(int pc, int sq) {
        sq_pc[sq] = pc;
        u128 b = bit(sq);
        by_color[color_of(pc)] |= b; by_type[type_of(pc)] |= b; occ |= b;
    }
    void lift(int pc, int sq) {
        sq_pc[sq] = 0;
        u128 b = ~bit(sq);
        by_color[color_of(pc)] &= b; by_type[type_of(pc)] &= b; occ &= b;
    }
    u64 compute_key() const {
        const Tables& t = T();
        u64 k = stm == WHITE ? t.z_side : 0;
        for (int sq = 0; sq < SQ_NB; ++sq) if (sq_pc[sq]) k ^= t.z_psq[sq_pc[sq]][sq];
        for (int c = 0; c < 2; ++c)
            for (int pt = PAWN; pt <= GOLD; ++pt)
                for (int i = 0; i < hand[c][pt]; ++i) k ^= t.z_hand[c][pt][i];
        return k;
    }

    void do_move(u32 m) {
        const Tables& t = T();
        Color us = stm, them = flip(us);
        StateRec r{hist.back().key, 0, 0, m};
        int to = m_to(m);
        if (m_is_drop(m)) {
            int pt = m_from(m), pc = make_piece(us, pt);
            --hand[us][pt];
            r.key ^= t.z_hand[us][pt][hand[us][pt]] ^ t.z_psq[pc][to];
            put(pc, to);
        } else {
            int from = m_from(m), pc = sq_pc[from], cap = sq_pc[to];
            if (cap) {
                int rt = unpromoted(type_of(cap));
                lift(cap, to);
                r.key ^= t.z_psq[cap][to] ^ t.z_hand[us][rt][hand[us][rt]];
                ++hand[us][rt];
                r.captured = cap;
            }
            int npc = m_is_promo(m) ? pc + PROMOTE_BIT : pc;
            lift(pc, from);
            put(npc, to);
            r.key ^= t.z_psq[pc][from] ^ t.z_psq[npc][to];
            if (type_of(pc) == KING) king_sq[us] = to;
        }
        r.key ^= t.z_side;
        stm = them;
        ++ply;
        r.checkers = attackers(us, king_sq[them], occ);
        hist.push_back(r);
    }
    void undo_move() {
        StateRec r = hist.back();
        hist.pop_back();
        Color them = stm, us = flip(them);
        u32 m = r.move;
        int to = m_to(m);
        if (m_is_drop(m)) {
            int pt = m_from(m);
            lift(make_piece(us, pt), to);
            ++hand[us][pt];
        } else {
            int from = m_from(m), npc = sq_pc[to], pc = m_is_promo(m) ? npc - PROMOTE_BIT : npc;
            lift(npc, to);
            put(pc, from);
            if (type_of(pc) == KING) king_sq[us] = from;
            if (r.captured) {
                put(r.captured, to);
                --hand[us][unpromoted(type_of(r.captured))];
            }
        }
        stm = us;
        --ply;
    }

    void gen_legal(MoveList& ml) {
        const Tables& t = T();
        Color us = stm, them = flip(us);
        int k = king_sq[us];
        u128 chk = checkers();
        {
            u128 o = occ & ~bit(k), tg = t.step[us][KING][k] & ~by_color[us];
            while (tg) {
                int to = pop_lsb(tg);
                if (!attackers(them, to, o)) ml.add(u32(to) | u32(k) << 7 | u32(make_piece(us, KING)) << 16);
            }
        }
        if (more_than_one(chk)) return;
        u128 move_tg = ~by_color[us] & t.board_mask, drop_tg = ~occ & t.board_mask;
        if (chk) {
            int c = lsb(chk);
            move_tg = chk | t.between[k][c];
            drop_tg = t.between[k][c];
        }
        u128 pin = pinned(us);
        u128 own = by_color[us] & ~bit(k);
        {   
            u128 pw = pieces(us, PAWN) & ~pin;
            own &= ~pw;
            u128 tg = (us == BLACK ? pw >> 1 : pw << 1) & move_tg;
            const int back = us == BLACK ? 1 : -1;
            const u32 pcb = u32(make_piece(us, PAWN)) << 16, ppb = u32(make_piece(us, PRO_PAWN)) << 16;
            u128 pro = tg & t.zone[us], plain = tg & ~t.zone[us];
            while (plain) { int to = pop_lsb(plain); ml.m[ml.n++] = u32(to) | u32(to + back) << 7 | pcb; }
            while (pro) {
                int to = pop_lsb(pro);
                u32 base = u32(to) | u32(to + back) << 7;
                ml.m[ml.n++] = base | M_PROMO | ppb;
                if (!(t.last1[us] & bit(to))) ml.m[ml.n++] = base | pcb;
            }
        }
        while (own) {
            int from = pop_lsb(own), pc = sq_pc[from], pt = type_of(pc);
            u128 tg = attacks_from(pc, from, occ) & move_tg;
            if (pin & bit(from)) tg &= t.line[k][from];
            bool from_zone = t.zone[us] & bit(from);
            while (tg) {
                int to = pop_lsb(tg);
                u32 base = u32(to) | u32(from) << 7;
                if (can_promote_type(pt) && (from_zone || (t.zone[us] & bit(to)))) {
                    ml.add(base | M_PROMO | u32(pc + PROMOTE_BIT) << 16);
                    bool must = ((pt == PAWN || pt == LANCE) && (t.last1[us] & bit(to))) || (pt == KNIGHT && (t.last2[us] & bit(to)));
                    if (!must) ml.add(base | u32(pc) << 16);
                } else
                    ml.add(base | u32(pc) << 16);
            }
        }
        if (!drop_tg) return;
        const int* h = hand[us];
        u32 dbase[8];
        int n_sgbr = 0;
        for (int pt : {SILVER, GOLD, BISHOP, ROOK})
            if (h[pt]) dbase[n_sgbr++] = u32(pt) << 7 | M_DROP | u32(make_piece(us, pt)) << 16;
        int n_ln = n_sgbr;
        if (h[LANCE]) dbase[n_ln++] = u32(LANCE) << 7 | M_DROP | u32(make_piece(us, LANCE)) << 16;
        int n_l = n_ln;
        if (h[KNIGHT]) dbase[n_ln++] = u32(KNIGHT) << 7 | M_DROP | u32(make_piece(us, KNIGHT)) << 16;
        auto emit = [&](u128 tg, int n) {
            if (!n) return;
            while (tg) {
                u32 to = u32(pop_lsb(tg));
                for (int i = 0; i < n; ++i) ml.m[ml.n++] = dbase[i] | to;
            }
        };
        u128 band1 = drop_tg & t.last1[us], band2 = drop_tg & (t.last2[us] & ~t.last1[us]), band3 = drop_tg & ~t.last2[us];
        emit(band1, n_sgbr);
        emit(band2, n_l);
        emit(band3, n_ln);
        if (h[PAWN]) {
            u128 tg = drop_tg & ~t.last1[us];
            u128 p = pieces(us, PAWN);
            while (p) tg &= ~t.file_bb[file_of(pop_lsb(p))];
            u32 pbase = u32(PAWN) << 7 | M_DROP | u32(make_piece(us, PAWN)) << 16;
            u128 front = t.step[them][PAWN][king_sq[them]];
            if (tg & front) {   
                int fs = lsb(front);
                if (pawn_drop_mates(pbase | u32(fs))) tg &= ~front;
            }
            while (tg) ml.m[ml.n++] = pbase | u32(pop_lsb(tg));
        }
    }
    bool pawn_drop_mates(u32 m) {   
        do_move(m);
        MoveList r;
        gen_legal(r);
        undo_move();
        return r.n == 0;
    }

    bool set_sfen(const std::string& s) {
        std::istringstream is(s);
        std::string b, side, hands;
        int mv = 1;
        is >> b >> side >> hands;
        if (!(is >> mv)) mv = 1;
        std::memset(sq_pc, 0, sizeof sq_pc);
        std::memset(by_type, 0, sizeof by_type);
        by_color[0] = by_color[1] = occ = 0;
        std::memset(hand, 0, sizeof hand);
        int f = 8, r = 0;
        bool promo = false;
        for (char ch : b) {
            if (ch == '/') { ++r; f = 8; continue; }
            if (ch >= '1' && ch <= '9') { f -= ch - '0'; continue; }
            if (ch == '+') { promo = true; continue; }
            int pt = letter_type(ch);
            if (!pt || f < 0 || r > 8) return false;
            Color c = (ch >= 'a' && ch <= 'z') ? WHITE : BLACK;
            put(make_piece(c, promo ? pt + PROMOTE_BIT : pt), square(f, r));
            if (pt == KING) king_sq[c] = square(f, r);
            promo = false;
            --f;
        }
        stm = side == "w" ? WHITE : BLACK;
        if (hands != "-") {
            int cnt = 0;
            for (char ch : hands) {
                if (ch >= '0' && ch <= '9') { cnt = cnt * 10 + (ch - '0'); continue; }
                int pt = letter_type(ch);
                if (!pt || pt == KING) return false;
                hand[(ch >= 'a' && ch <= 'z') ? WHITE : BLACK][pt] += cnt ? cnt : 1;
                cnt = 0;
            }
        }
        ply = mv;
        hist.clear();
        hist.reserve(1024);   
        StateRec r0{compute_key(), 0, 0, 0};
        hist.push_back(r0);
        hist.back().checkers = attackers(flip(stm), king_sq[stm], occ);
        return true;
    }
    std::string sfen() const {
        static const char* L = " PLNSBRGK";
        std::string out;
        for (int r = 0; r < 9; ++r) {
            int empty = 0;
            for (int f = 8; f >= 0; --f) {
                int pc = sq_pc[square(f, r)];
                if (!pc) { ++empty; continue; }
                if (empty) out += char('0' + empty), empty = 0;
                int pt = type_of(pc);
                if (pt > KING) out += '+';
                char ch = L[unpromoted(pt)];
                out += color_of(pc) == WHITE ? char(ch - 'A' + 'a') : ch;
            }
            if (empty) out += char('0' + empty);
            if (r < 8) out += '/';
        }
        out += stm == BLACK ? " b " : " w ";
        std::string h;
        static const int ORDER[] = {ROOK, BISHOP, GOLD, SILVER, KNIGHT, LANCE, PAWN};
        for (int c = 0; c < 2; ++c)
            for (int pt : ORDER) {
                int n = hand[c][pt];
                if (!n) continue;
                if (n > 1) h += std::to_string(n);
                h += c == WHITE ? char(L[pt] - 'A' + 'a') : L[pt];
            }
        out += h.empty() ? "-" : h;
        out += " " + std::to_string(ply);
        return out;
    }
    static int letter_type(char ch) {
        switch (ch | 0x20) {
        case 'p': return PAWN; case 'l': return LANCE; case 'n': return KNIGHT; case 's': return SILVER;
        case 'b': return BISHOP; case 'r': return ROOK; case 'g': return GOLD; case 'k': return KING;
        default: return 0;
        }
    }
    static std::string sq_str(int sq) { return std::string(1, char('1' + file_of(sq))) + char('a' + rank_of(sq)); }
    static std::string usi(u32 m) {
        static const char* L = " PLNSBRG";
        if (m_is_drop(m)) return std::string(1, L[m_from(m)]) + "*" + sq_str(m_to(m));
        return sq_str(m_from(m)) + sq_str(m_to(m)) + (m_is_promo(m) ? "+" : "");
    }
    u32 parse_usi(const std::string& s) {
        MoveList ml;
        gen_legal(ml);
        for (int i = 0; i < ml.n; ++i) if (usi(ml.m[i]) == s) return ml.m[i];
        return 0;
    }

    u64 perft(int depth) {
        MoveList ml;
        gen_legal(ml);
        if (depth <= 1) return depth == 1 ? u64(ml.n) : 1;
        u64 n = 0;
        for (int i = 0; i < ml.n; ++i) {
            do_move(ml.m[i]);
            n += perft(depth - 1);
            undo_move();
        }
        return n;
    }
};

}  
