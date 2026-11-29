/* cyf_gp8_threat.h — shogi threat-input features (step-attacker profile 3, 33408 dims).
 *
 * Origin: the threat feature tables follow tatara crates/shogi-features/src/threat.rs by SH11235
 *   (https://github.com/SH11235/tatara): threat features added in tatara #306 (30bdfe525a, 2026-06-19),
 *   step-attacker profile id 3 / 33408 dims in tatara #311 (b704ba8e9a, 2026-06-25).
 * Chess lineage of threat inputs: Monty #87 (Viren6), Yukari 2d482c64, Monty #114 / #116 (Viren6),
 *   PlentyChess #400 / #411 (Yoshie2000), Stockfish 8e5392d79a (sscg13, Shawn Xu; Carlos Esparza).
 *   Threat-input work is also credited to 87flowers.
 * Cyfamate's own parts: int8 paths, changed-index enumeration, game-phase routing.
 *
 * Portions derived from tatara are used under the MIT License:
 *
 * MIT License
 *
 * Copyright (c) 2026 SH11235
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */
#pragma once
#if defined(CYF_THREAT_O) && !defined(CYF_THREAT_FULL)
#error "CYF_THREAT_O needs CYF_THREAT_FULL (tools/net_shape.py flags)"
#endif
#if defined(CYF_THREAT_O) && !defined(CYF_THREAT_O_NOSKIP)
#define CYF_OSK_ON 1
#define CYF_OSK_CAP(n) &&(n)[1] < kMaxActive
#define CYF_OSK_PAIR(n, aw, tw) ((n)[1 - (aw)] -= int((tw) == (aw)))
#define CYF_OSK_VIEW(aw, tw, c) int(!((tw) == (aw) && (aw) != (c)))
#else
#define CYF_OSK_ON 0
#define CYF_OSK_CAP(n)
#define CYF_OSK_PAIR(n, aw, tw) ((void) 0)
#define CYF_OSK_VIEW(aw, tw, c) 1
#endif
#if defined(__AVX512VBMI__)
#define CYF_THREAT_ENUM_V8 1
#endif
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace YaneuraOu {
namespace Cyfamate {
namespace Gp8 {

constexpr int kMaxStacks = 9;
inline int stacks = 5;
inline double bounds[kMaxStacks - 1] = {0.4, 0.6, 0.8, 1.0, 0.0, 0.0, 0.0, 0.0};
inline std::string arch_string;          
inline std::uint32_t top_hash = 0;       
inline bool threat_enabled = false;      
inline bool hm = false;
inline std::vector<std::int32_t> gptab_hand, gptab_camp, gptab_th;
constexpr int kHmRows = 45 * 1629;
inline bool threat_hm = false;

struct LoadedState {
    int stacks_;
    double bounds_[kMaxStacks - 1];
    std::string arch_string_;
    std::uint32_t top_hash_;
    bool threat_enabled_, hm_;   

    bool threat_hm_ = false;   
    std::vector<std::int32_t> gptab_hand_, gptab_camp_, gptab_th_;   
    static LoadedState save() {
        LoadedState s {stacks, {}, arch_string, top_hash, threat_enabled, hm};
        std::copy(std::begin(bounds), std::end(bounds), s.bounds_);
        s.threat_hm_ = threat_hm;   
        s.gptab_hand_ = gptab_hand;
        s.gptab_camp_ = gptab_camp;
        s.gptab_th_ = gptab_th;   
        return s;
    }
    void restore() const {
        stacks = stacks_;
        std::copy(std::begin(bounds_), std::end(bounds_), bounds);
        arch_string = arch_string_;
        top_hash = top_hash_;
        threat_enabled = threat_enabled_;
        hm = hm_;
        threat_hm = threat_hm_;   
        gptab_hand = gptab_hand_;
        gptab_camp = gptab_camp_;
        gptab_th = gptab_th_;   
    }
};

constexpr std::uint32_t kTagGp5 = 0x35475000u;    
constexpr std::uint32_t kTagGpk = 0x004B5047u;    
constexpr std::uint32_t kTagH15 = 0x35314831u;    
constexpr std::uint32_t kTagThreat = 0x54524854u; 
constexpr std::uint32_t kTagHm = 0x00004D48u;     

struct ParsedArch {
    int ft_out = 0, h1 = 0, h2 = 0, stacks = 0;
    std::vector<double> bounds;
    bool threat = false, mirror_off = false, hm = false;
    int threat_dims = 0, threat_profile = 0;
    std::vector<std::int32_t> gptab_hand, gptab_camp, gptab_th;   
    std::string error;
};

inline bool parse_i32_list(const std::string& s, std::vector<std::int32_t>& out) {
    out.clear();
    std::size_t p = 0;
    while (p <= s.size()) {
        std::size_t e = s.find(',', p);
        if (e == std::string::npos)
            e = s.size();
        std::size_t q = p;
        const bool neg = q < e && s[q] == '-';
        if (neg)
            ++q;
        if (q == e || e - q > 10)
            return false;
        long long v = 0;
        for (; q < e; ++q) {
            if (s[q] < '0' || s[q] > '9')
                return false;
            v = v * 10 + (s[q] - '0');
        }
        if (neg)
            v = -v;
        if (v < INT32_MIN || v > INT32_MAX)
            return false;
        out.push_back(std::int32_t(v));
        p = e + 1;
    }
    return true;
}

inline bool parse_number(const std::string& s, std::size_t& p, int& out) {
    std::size_t q = p;
    while (q < s.size() && s[q] >= '0' && s[q] <= '9')
        ++q;
    if (q == p || q - p > 9)
        return false;   
    out = std::stoi(s.substr(p, q - p));
    p = q;
    return true;
}

#if defined(CYF_THREAT_DT)
constexpr int Threat_kDims_ = 232596, Threat_kProfile_ = 20;   
#elif defined(CYF_THREAT_MH)
constexpr int Threat_kDims_ = 222390, Threat_kProfile_ = 26;   
#elif defined(CYF_THREAT_PP)
constexpr int Threat_kDims_ = 231057, Threat_kProfile_ = 25;   
#elif defined(CYF_THREAT_EK)
constexpr int Threat_kDims_ = 218016, Threat_kProfile_ = 23;   
#elif defined(CYF_THREAT_O)
constexpr int Threat_kDims_ = 216720, Threat_kProfile_ = 18;   
#elif defined(CYF_THREAT_FULL)
constexpr int Threat_kDims_ = 216720, Threat_kProfile_ = 0;   
#else
constexpr int Threat_kDims_ = 33408, Threat_kProfile_ = 3;
#endif
inline ParsedArch parse_arch(const std::string& a) {
    ParsedArch r;
    const std::string prefix = "ModelType=SFNNWithoutPsqt;Features=HalfKA2(Friend)[131949->";
    const std::string prefix_hm = "ModelType=SFNNWithoutPsqt;Features=HalfKA2_hm(Friend)[73305->";
    std::size_t p;
    if (a.compare(0, prefix.size(), prefix) == 0)
        p = prefix.size();
    else if (a.compare(0, prefix_hm.size(), prefix_hm) == 0) {
        r.hm = true;
        p = prefix_hm.size();
    }
    else {
        r.error = "not a Cyfamate HalfKA2 file";
        return r;
    }
    if (!parse_number(a, p, r.ft_out) || a.compare(p, 3, "x2]") != 0) {
        r.error = "bad Features token";
        return r;
    }
    p += 3;
    const std::size_t net = a.find(",Network=", p);
    if (net == std::string::npos) {
        r.error = "no Network token";
        return r;
    }
    std::size_t t = p;
    while (t < net) {
        if (a[t] != ',') {
            r.error = "bad token separator";
            return r;
        }
        ++t;
        std::size_t e = a.find(',', t);
        if (e == std::string::npos || e > net)
            e = net;
        const std::string tok = a.substr(t, e - t);
        std::size_t k = 0;   
        if (tok.compare(0, 7, "Threat=") == 0) {
            r.threat = true;
            k = 7;
            if (!parse_number(tok, k, r.threat_dims) || k != tok.size()) {
                r.error = "bad token " + tok;
                return r;
            }
        }
        else if (tok.compare(0, 14, "ThreatProfile=") == 0) {
            k = 14;
            if (!parse_number(tok, k, r.threat_profile) || k != tok.size()) {
                r.error = "bad token " + tok;
                return r;
            }
        }
        else if (tok == "ThreatMirror=off")
            r.mirror_off = true;
        else if (tok == "ThreatMirror=hm")
            r.mirror_off = false;
        else {
            r.error = "unknown token " + tok;
            return r;
        }
        t = e;
    }
    p = net + 9;
    const std::string nprefix = "SFNN_HALFKA2_";
    if (a.compare(p, nprefix.size(), nprefix) != 0) {
        r.error = "bad Network name";
        return r;
    }
    p += nprefix.size();
    int w2 = 0;
    if (!parse_number(a, p, w2) || a[p] != '_') {
        r.error = "bad Network width";
        return r;
    }
    ++p;
    if (!parse_number(a, p, r.h1) || a[p] != '_') {
        r.error = "bad Network h1";
        return r;
    }
    ++p;
    if (!parse_number(a, p, r.h2) || a[p] != '_') {
        r.error = "bad Network h2";
        return r;
    }
    ++p;
    int n_name = 0;
    if (!parse_number(a, p, n_name) || a.compare(p, 3, "GP{") != 0) {
        r.error = "bad Network stacks";
        return r;
    }
    p += 3;
    if (a.compare(p, 11, "LayerStack=") != 0) {
        r.error = "no LayerStack";
        return r;
    }
    p += 11;
    if (!parse_number(a, p, r.stacks) || a.compare(p, 11, ";Bucket=GP(") != 0) {
        r.error = "no Bucket=GP(";
        return r;
    }
    p += 11;
    const std::size_t close = a.find(')', p);
    if (close == std::string::npos) {
        r.error = "bad Bucket list";
        return r;
    }
    std::size_t q = close + 1;
    if (q < a.size() && a[q] == ';') {
        if (a.compare(q, 7, ";GPTAB=") != 0) {
            r.error = "unsupported attribute " + a.substr(q);
            return r;
        }
        const std::size_t e = a.find('}', q);
        if (e == std::string::npos) {
            r.error = "bad GPTAB attribute";
            return r;
        }
        const std::string g = a.substr(q + 7, e - q - 7);
        const std::size_t s1 = g.find('/'), s2 = s1 == std::string::npos ? s1 : g.find('/', s1 + 1);
        if (s2 == std::string::npos || !parse_i32_list(g.substr(0, s1), r.gptab_hand) || !parse_i32_list(g.substr(s1 + 1, s2 - s1 - 1), r.gptab_camp)
            || !parse_i32_list(g.substr(s2 + 1), r.gptab_th)) {
            r.error = "bad GPTAB attribute (HAND/CAMP/TH int lists)";
            return r;
        }
        q = e;
    }
    if (q + 1 != a.size() || a[q] != '}') {
        r.error = "bad Network tail";
        return r;
    }
    std::string list = a.substr(p, close - p);
    std::size_t s = 0;
    while (s < list.size()) {
        std::size_t e = list.find(',', s);
        if (e == std::string::npos)
            e = list.size();
        r.bounds.push_back(std::strtod(list.substr(s, e - s).c_str(), nullptr));
        s = e + 1;
    }
    if (w2 != r.ft_out || n_name != r.stacks || int(r.bounds.size()) + 1 != r.stacks) {
        r.error = "Network / LayerStack / bounds disagree";
        return r;
    }
    if (r.stacks < 1 || r.stacks > kMaxStacks) {
        r.error = "unsupported stack count";
        return r;
    }
    if (!r.gptab_hand.empty()) {   
        if (r.gptab_hand.size() != 7 || r.gptab_camp.size() != 13 || r.gptab_th.size() != std::size_t(105 * (r.stacks - 1))) {
            r.error = "GPTAB sizes: HAND 7, CAMP 13, TH 105 x (stacks - 1)";
            return r;
        }
        for (const auto* v : {&r.gptab_hand, &r.gptab_camp})
            for (std::int32_t w : *v)
                if (w > 53687091 || w < -53687091) {
                    r.error = "GPTAB weight beyond int32 S headroom (|w| <= 2^31 / 40)";
                    return r;
                }
    }
    for (std::size_t i = 0; i < r.bounds.size(); ++i)
        if (!(r.bounds[i] > 0.0 && r.bounds[i] <= 1.5) || (i > 0 && r.bounds[i] <= r.bounds[i - 1])) {
            r.error = "bad boundary list";
            return r;
        }
    if (r.threat && (r.threat_dims != Threat_kDims_ || (r.threat_profile != Threat_kProfile_ && !(Threat_kProfile_ == 23 && r.threat_profile == 24)))) {   
        r.error = "threat dims / profile do not match this build (CYF_THREAT_FULL 216720 / 0, default 33408 / 3)";
        return r;
    }   
#if !defined(CYF_THREAT_FULL)
    if (r.threat && !r.mirror_off) {
        r.error = "threat block must be ThreatMirror=off for this engine";
        return r;
    }
#endif   
    return r;
}

inline std::uint32_t expected_top_hash(const ParsedArch& r, std::uint32_t base) {
    std::uint32_t h = base ^ kTagGp5 ^ kTagGpk;   
    if (r.h1 == 15)
        h ^= kTagH15;
    if (r.threat)
        h ^= kTagThreat;
    if (r.hm)
        h ^= kTagHm;
    return h;
}

namespace Threat {

#if defined(CYF_THREAT_EK) && !defined(CYF_THREAT_O)
#error "CYF_THREAT_EK needs CYF_THREAT_O (tools/net_shape.py flags)"
#endif
#if defined(CYF_THREAT_DT) && (!defined(CYF_THREAT_O) || defined(CYF_THREAT_EK))
#error "CYF_THREAT_DT needs CYF_THREAT_O, ¬CYF_THREAT_EK (no trainer profile has both)"
#endif
#if defined(CYF_THREAT_PP) && !defined(CYF_THREAT_EK)
#error "CYF_THREAT_PP needs CYF_THREAT_EK (PP rows follow the EK rows; trainer own-uke-ek-pp)"
#endif
#if defined(CYF_THREAT_MH) && (!defined(CYF_THREAT_EK) || defined(CYF_THREAT_PP))
#error "CYF_THREAT_MH needs CYF_THREAT_EK, not CYF_THREAT_PP (MH rows follow the EK rows; trainer own-uke-ek-mh)"   
#endif
#if defined(CYF_THREAT_DT)
constexpr int kDims = 216720 + 15876;   
constexpr int kProfileId = 20;
constexpr int kDtCap = 224;
#elif defined(CYF_THREAT_MH)
constexpr int kDims = 216720 + 1296 + 4374;   
constexpr int kProfileId = 26;
constexpr int kEkCap = 2;
constexpr int kMhCap = 40;
#elif defined(CYF_THREAT_PP)
constexpr int kDims = 216720 + 1296 + 13041;   
constexpr int kProfileId = 25;
constexpr int kEkCap = 2;
constexpr int kPpCap = 48;
#elif defined(CYF_THREAT_EK)
constexpr int kDims = 216720 + 1296;   
constexpr int kProfileId = 23;
constexpr int kEkCap = 2;
#elif defined(CYF_THREAT_O)
constexpr int kDims = 216720;   
constexpr int kProfileId = 18;
#elif defined(CYF_THREAT_FULL)
constexpr int kDims = 216720;   
constexpr int kProfileId = 0;
#else
constexpr int kDims = 33408;
constexpr int kProfileId = 3;
#endif
constexpr int kMaxActive = 128;
struct GprSq {
    std::uint64_t lo, hi;
    explicit GprSq(const Bitboard& b) :
        lo(b.p[0]),
        hi(b.p[1]) { }
    explicit operator bool() const { return (lo | hi) != 0; }
#if !defined(CYF_NO_GSQCMOV)   
    Square pop() {
        const std::uint64_t tl = _tzcnt_u64(lo), th = 63 + _tzcnt_u64(hi);
        const Square sq = Square(lo ? tl : th);
        const std::uint64_t nh = lo ? hi : (hi & (hi - 1));
        lo &= lo - 1;
        hi = nh;
        return sq;
    }
#else
    Square pop() {
        if (lo) {
            const int q = __builtin_ctzll(lo);
            lo &= lo - 1;
            return Square(q);
        }
        const int q = __builtin_ctzll(hi);
        hi &= hi - 1;
        return Square(q + 63);
    }
#endif
};
#define CYF_GSQ(b) GprSq(b)
struct Tpfe {
    const char* base = nullptr;
    std::size_t stride = 0;
};
#define CYF_TPFE_ARG const Tpfe&
#if !defined(CYF_TPFE)
#define CYF_TPFE (CYF_FT_WIDTH == 1024 ? 16 : 0)   
#endif
#if !defined(CYF_THREAT_DT)
constexpr int kDtCap = 0;
#endif
#if !defined(CYF_THREAT_EK)
constexpr int kEkCap = 0;
#endif
#if !defined(CYF_THREAT_PP)
constexpr int kPpCap = 0;   
#endif
#if !defined(CYF_THREAT_MH)
constexpr int kMhCap = 0;   
#endif
constexpr int kClasses = 9;

inline std::atomic<std::uint64_t>& list_drops() {
    static std::atomic<std::uint64_t> c {0};
    return c;
}   
struct List {
    std::uint32_t v[kMaxActive + kEkCap + kDtCap + kPpCap + kMhCap];   
    int n = 0;
    void push(int idx) {   
        ASSERT_LV3(n < kMaxActive);
        if (n < kMaxActive)
            v[n++] = std::uint32_t(idx);
        else
            list_drops().fetch_add(1, std::memory_order_relaxed);
    }
};
#if defined(CYF_THREAT_FULL)
#define CYF_PAIRROW 1
constexpr int kPatterns = 18;   
#else
constexpr int kPatterns = 14;
#endif
constexpr int kAttacksPerColor[kClasses] = {72, 324, 112, 328, 416, 816, 1296, 1104, 1552};

#if defined(CYF_EVAL_PROFILE)
struct EnumProf {
    std::uint64_t collect_cyc = 0, bb_cyc = 0, enum_cyc = 0, index_cyc = 0, prefetch_cyc = 0,
                  calls = 0, changed_sq = 0, cand = 0, full_enum_cyc = 0, full_sort_cyc = 0, full_n = 0;
};
inline EnumProf& enum_prof() {
    static EnumProf p;
    return p;
}
#endif

inline int class_of(PieceType pt) {
    switch (pt) {
    case PAWN :
        return 0;
    case LANCE :
        return 1;
    case KNIGHT :
        return 2;
    case SILVER :
        return 3;
    case GOLD :
    case PRO_PAWN :
    case PRO_LANCE :
    case PRO_KNIGHT :
    case PRO_SILVER :
        return 4;
    case BISHOP :
        return 5;
    case ROOK :
        return 6;
    case HORSE :
        return 7;
    case DRAGON :
        return 8;
    default :
        return -1;   
    }
}
inline bool is_step(int cls) { return cls == 0 || cls == 2 || cls == 3 || cls == 4; }
#if defined(CYF_THREAT_FULL)
inline bool excluded_attacker(int) { return false; }   
#else
inline bool excluded_attacker(int ac) { return ac == 1 || ac >= 5; }   
#endif

struct Tables {
    std::int32_t pair_base[2][kClasses][2][kClasses];
    std::int32_t from_offset[kPatterns][81];
    std::uint8_t attack_order[kPatterns][81][81];
    std::int32_t step_from_offset[8][81];
    std::uint8_t step_order[8][81][24];
    std::uint32_t orow_off[kPatterns][81];
    std::int8_t obias_tab[kPatterns][81];
    int dims = 0;
    Bitboard step_eff[8][81];
};
inline constexpr std::int8_t kStepSlot[kClasses] = {0, -1, 1, 2, 3, -1, -1, -1, -1};

inline void empty_board_targets(int cls, int white, int from, std::vector<int>& out) {
    out.clear();
    const int file = from / 9, rank = from % 9;
    const int fwd = white ? 1 : -1;
    auto step = [&](int df, int dr) {
        const int f = file + df, r = rank + dr;
        if (f >= 0 && f < 9 && r >= 0 && r < 9)
            out.push_back(f * 9 + r);
    };
    auto ray = [&](int df, int dr) {
        int f = file + df, r = rank + dr;
        while (f >= 0 && f < 9 && r >= 0 && r < 9) {
            out.push_back(f * 9 + r);
            f += df;
            r += dr;
        }
    };
    switch (cls) {
    case 0 :
        step(0, fwd);
        break;
    case 1 :
        ray(0, fwd);
        break;
    case 2 :
        step(-1, 2 * fwd);
        step(1, 2 * fwd);
        break;
    case 3 :
        step(-1, fwd);
        step(0, fwd);
        step(1, fwd);
        step(-1, -fwd);
        step(1, -fwd);
        break;
    case 4 :
        step(-1, fwd);
        step(0, fwd);
        step(1, fwd);
        step(-1, 0);
        step(1, 0);
        step(0, -fwd);
        break;
    case 5 :
        ray(-1, -1);
        ray(-1, 1);
        ray(1, -1);
        ray(1, 1);
        break;
    case 6 :
        ray(-1, 0);
        ray(1, 0);
        ray(0, -1);
        ray(0, 1);
        break;
    case 7 :
        ray(-1, -1);
        ray(-1, 1);
        ray(1, -1);
        ray(1, 1);
        step(-1, 0);
        step(1, 0);
        step(0, -1);
        step(0, 1);
        break;
    case 8 :
        ray(-1, 0);
        ray(1, 0);
        ray(0, -1);
        ray(0, 1);
        step(-1, -1);
        step(-1, 1);
        step(1, -1);
        step(1, 1);
        break;
    default :
        break;
    }
    std::sort(out.begin(), out.end());
}

#if defined(CYF_PAIRROW)
inline int pattern_id(int cls, int oriented_white) { return oriented_white ? kClasses + cls : cls; }   
#else
inline int pattern_id(int cls, int oriented_white) { return (oriented_white && cls <= 4) ? kClasses + cls : cls; }
#endif

inline const Tables& tables() {
    static const Tables t = [] {
        Tables tb {};
        std::vector<int> targets;
        for (int pat = 0; pat < kPatterns; ++pat) {
            const int cls = pat < kClasses ? pat : pat - kClasses;
            const int white = pat >= kClasses;
            std::memset(tb.attack_order[pat], 0xff, sizeof(tb.attack_order[pat]));
            int cumulative = 0;
            for (int from = 0; from < 81; ++from) {
                tb.from_offset[pat][from] = cumulative;
                empty_board_targets(cls, white, from, targets);
                for (std::size_t k = 0; k < targets.size(); ++k)
                    tb.attack_order[pat][from][targets[k]] = std::uint8_t(k);
                cumulative += int(targets.size());
            }
        }
#if defined(CYF_PAIRROW)
        for (int pat = 0; pat < kPatterns; ++pat) {
            const bool w = pat >= kClasses;
            for (int from = 0; from < 81; ++from) {
                tb.from_offset[pat][from] = w ? -2 * tb.from_offset[pat][from] - 254 : 2 * tb.from_offset[pat][from];
                for (int to = 0; to < 81; ++to) {
                    std::uint8_t& o = tb.attack_order[pat][from][to];
                    if (o != 0xff)
                        o = std::uint8_t(w ? 254 - 2 * o : 2 * o);
                }
            }
        }
        int cumulative = 0;
        for (int ac = 0; ac < kClasses; ++ac)
            for (int ds = 0; ds < 2; ++ds)
                for (int dc = 0; dc < kClasses; ++dc) {
                    if (excluded_attacker(ac)) {
                        tb.pair_base[0][ac][ds][dc] = tb.pair_base[1][ac][1 - ds][dc] = -1;
                        continue;
                    }
                    tb.pair_base[0][ac][ds][dc] = cumulative;
                    tb.pair_base[1][ac][1 - ds][dc] = cumulative + 2 * kAttacksPerColor[ac] - 1;
                    cumulative += 2 * kAttacksPerColor[ac];
                }
#else
        int cumulative = 0;
        for (int as = 0; as < 2; ++as)
            for (int ac = 0; ac < kClasses; ++ac)
                for (int ds = 0; ds < 2; ++ds)
                    for (int dc = 0; dc < kClasses; ++dc) {
                        if (excluded_attacker(ac)) {
                            tb.pair_base[as][ac][ds][dc] = -1;
                            continue;
                        }
#if CYF_OSK_ON
                        tb.pair_base[as][ac][ds][dc] = (CYF_OSK_ON && as == 1 && ds == 1) ? -1 : cumulative;   
#else
                        tb.pair_base[as][ac][ds][dc] = cumulative;
#endif
                        cumulative += kAttacksPerColor[ac];
                    }
#endif
        tb.dims = cumulative;
        std::memset(tb.step_order, 0xff, sizeof(tb.step_order));
        for (int pat = 0; pat < kPatterns; ++pat) {
            const int cls = pat < kClasses ? pat : pat - kClasses;
            if (!is_step(cls))
                continue;
            const int slot = (pat >= kClasses ? 4 : 0) + kStepSlot[cls];
            for (int from = 0; from < 81; ++from) {
                tb.step_from_offset[slot][from] = tb.from_offset[pat][from];
                for (int to = 0; to < 81; ++to) {
                    const std::uint8_t ord = tb.attack_order[pat][from][to];
                    if (ord == 0xff)
                        continue;
                    const int d = to - from + 11;
                    tb.step_order[slot][from][d] = ord;   
                }
            }
        }
        {   
            static constexpr PieceType kSlotPt[4] = {PAWN, KNIGHT, SILVER, GOLD};
            for (int slot = 0; slot < 8; ++slot)
                for (int sq = 0; sq < 81; ++sq)
                    tb.step_eff[slot][sq] = effects_from(make_piece(slot >= 4 ? WHITE : BLACK, kSlotPt[slot & 3]), Square(sq), Bitboard(ZERO));
        }
        for (int pat = 0; pat < kPatterns; ++pat) {   
            const int cls = pat < kClasses ? pat : pat - kClasses;
            const std::uintptr_t b0 = reinterpret_cast<std::uintptr_t>(&tb);
            for (int fn = 0; fn < 81; ++fn) {
                if (is_step(cls)) {
                    const int slot = (pat >= kClasses ? 4 : 0) + kStepSlot[cls];
                    tb.orow_off[pat][fn] = std::uint32_t(reinterpret_cast<std::uintptr_t>(tb.step_order[slot][fn]) - b0);
                    tb.obias_tab[pat][fn] = std::int8_t(11 - fn);
                }
                else {
                    tb.orow_off[pat][fn] = std::uint32_t(reinterpret_cast<std::uintptr_t>(tb.attack_order[pat][fn]) - b0);
                    tb.obias_tab[pat][fn] = 0;
                }
            }
        }
        return tb;
    }();
    return t;
}

#if defined(CYF_PAIRROW)
inline const std::vector<std::uint32_t>& pairrow_slots() {
    static const std::vector<std::uint32_t> s = [] {
        const Tables& tb = tables();
        std::vector<std::uint32_t> v(std::size_t(tb.dims));
        int b0 = 0;
        for (int as = 0; as < 2; ++as)
            for (int ac = 0; ac < kClasses; ++ac)
                for (int ds = 0; ds < 2; ++ds)
                    for (int dc = 0; dc < kClasses; ++dc) {
                        if (excluded_attacker(ac))
                            continue;
                        const int K = kAttacksPerColor[ac], nb = tb.pair_base[as][ac][ds][dc];
                        for (int L = 0; L < K; ++L)
                            v[std::size_t(b0 + L)] = std::uint32_t(as ? nb - 2 * L : nb + 2 * L);
                        b0 += K;
                    }
        v.resize(std::size_t(kDims));
        for (std::size_t j = std::size_t(tb.dims); j < v.size(); ++j)
            v[j] = std::uint32_t(j);   
        return v;
    }();
    return s;
}
#define CYF_PR_ROW(j) (Cyfamate::Gp8::Threat::pairrow_slots()[std::size_t(j)])
#else
#define CYF_PR_ROW(j) (j)
#endif

struct Edge {
    std::uint8_t from, to;
    std::int8_t a_class, t_class;
    std::uint8_t a_white, t_white;
};

inline int index_of(const Edge& e, Color perspective) {
    const Tables& t = tables();
    const int pw = perspective == WHITE;
    const int as = e.a_white != pw, ds = e.t_white != pw;
    const int base = t.pair_base[as][e.a_class][ds][e.t_class];
    if (base < 0)
        return -1;
#if CYF_OSK_ON
    if (as == 1 && ds == 1)
        return -1;   
#endif
    const int oriented_white = e.a_white != pw;   
    const int from_n = pw ? 80 - e.from : e.from;
    const int to_n = pw ? 80 - e.to : e.to;
    if (is_step(e.a_class)) {   
        const int slot = (oriented_white ? 4 : 0) + kStepSlot[e.a_class];
        return base + t.step_from_offset[slot][from_n] + t.step_order[slot][from_n][to_n - from_n + 11];
    }
    const int pat = pattern_id(e.a_class, oriented_white);
    const int ord = t.attack_order[pat][from_n][to_n];
    return base + t.from_offset[pat][from_n] + ord;
}

#if defined(CYF_PAIRROW)
inline void pairrow_check(int& edges, int& bad, int& bij) {
    edges = bad = bij = 0;
    std::vector<int> tg;
    for (int aw = 0; aw < 2; ++aw)
        for (int ac = 0; ac < kClasses; ++ac)
            for (int from = 0; from < 81; ++from) {
                empty_board_targets(ac, aw, from, tg);
                for (const int to : tg)
                    for (int tw = 0; tw < 2; ++tw)
                        for (int tc = 0; tc < kClasses; ++tc) {
                            const Edge e {std::uint8_t(from), std::uint8_t(to), std::int8_t(ac), std::int8_t(tc), std::uint8_t(aw), std::uint8_t(tw)};
                            const int i0 = index_of(e, BLACK), i1 = index_of(e, WHITE);
                            if (i0 < 0 && i1 < 0)
                                continue;
                            ++edges;
#if CYF_OSK_ON
                            if (aw == tw && (i0 < 0) != (i1 < 0))
                                continue;   
#endif
                            if (i0 < 0 || i1 < 0 || (i0 ^ 1) != i1)
                                ++bad;
                        }
            }
    const auto& sl = pairrow_slots();
    std::vector<char> seen(sl.size());
    for (const auto x : sl)
        if (x < sl.size() && !seen[x]) {
            seen[x] = 1;
            ++bij;
        }
}
#endif

inline Bitboard step_effect(int cls, Color c, Square s) {
    switch (cls) {
    case 0 :
        return pawnEffect(c, s);
    case 2 :
        return knightEffect(c, s);
    case 3 :
        return silverEffect(c, s);
    case 4 :
        return goldEffect(c, s);
    default :
        return Bitboard(ZERO);
    }
}

template<typename F>
inline void for_each_edge(const Position& pos, F f) {
    const Bitboard targets = pos.pieces() ^ (pos.pieces(BLACK, KING) | pos.pieces(WHITE, KING));
    for (Color c : {BLACK, WHITE}) {
        for (int cls : {0, 2, 3, 4}) {
            Bitboard bb = cls == 0 ? pos.pieces(c, PAWN) : cls == 2 ? pos.pieces(c, KNIGHT)
                                                     : cls == 3     ? pos.pieces(c, SILVER)
                                                                    : pos.pieces(c, GOLDS);
            while (bb) {
                const Square s = bb.pop();
                Bitboard t = step_effect(cls, c, s) & targets;
                while (t) {
                    const Square to = t.pop();
                    const Piece tp = pos.piece_on(to);
                    f(Edge {std::uint8_t(s), std::uint8_t(to), std::int8_t(cls), std::int8_t(class_of(type_of(tp))),
                            std::uint8_t(c == WHITE), std::uint8_t(color_of(tp) == WHITE)});
                }
            }
        }
    }
}

inline bool bona_board(int bp, Square& sq, int& cls, Color& col) {
    if (bp < int(Eval::fe_hand_end) || bp >= int(Eval::f_king))
        return false;
    const int idx = bp - int(Eval::fe_hand_end);
    const int plane = idx / 81;
    static constexpr std::int8_t kClassOfPlane[9] = {0, 1, 2, 3, 4, 5, 7, 6, 8};   
    sq = Square(idx % 81);
    col = (plane & 1) ? WHITE : BLACK;
    cls = kClassOfPlane[plane / 2];
    return true;
}

#if defined(CYF_THREAT_FULL)
struct FBoard {
    std::uint8_t c[81];
};
inline void fboard_from_pos(const Position& pos, FBoard& b) {
    for (int sq = 0; sq < 81; ++sq) {
        const Piece p = pos.piece_on(Square(sq));
        if (p == NO_PIECE) {
            b.c[sq] = 0;
            continue;
        }
        const int col = color_of(p) == WHITE;
        b.c[sq] = type_of(p) == KING ? std::uint8_t(0x1F | col << 5) : std::uint8_t((class_of(type_of(p)) + 1) | col << 5);
    }
}
inline bool fdecode(int bp, int& sq, std::uint8_t& cell) {
    if (bp >= int(Eval::f_king) && bp < int(Eval::f_king) + 81) {
        sq = bp - int(Eval::f_king);
        cell = 0x1F;
        return true;
    }
    if (bp >= int(Eval::e_king) && bp < int(Eval::e_king) + 81) {
        sq = bp - int(Eval::e_king);
        cell = 0x1F | 1 << 5;
        return true;
    }
    Square s;
    int cls;
    Color col;
    if (!bona_board(bp, s, cls, col))
        return false;
    sq = int(s);
    cell = std::uint8_t((cls + 1) | int(col == WHITE) << 5);
    return true;
}
static_assert(int(Eval::f_king) - int(Eval::fe_hand_end) == 18 * 81 && int(Eval::fe_end2) == int(Eval::e_king) + 81);
struct FdecLut {
    static constexpr int N = int(Eval::fe_end2);
    std::uint16_t v[N];
    FdecLut() {
        for (int bp = 0; bp < N; ++bp) {
            int sq;
            std::uint8_t cell;
            v[bp] = fdecode(bp, sq, cell) ? std::uint16_t(sq | cell << 8) : std::uint16_t(0xFFFF);
        }
    }
};
inline const FdecLut g_fdec_lut;
inline bool fdecode_lut(int bp, int& sq, std::uint8_t& cell) {
    if (unsigned(bp) >= unsigned(FdecLut::N))
        return fdecode(bp, sq, cell);
    const std::uint16_t e = g_fdec_lut.v[bp];
    if (e == 0xFFFF)
        return false;
    sq = e & 0xFF;
    cell = std::uint8_t(e >> 8);
    return true;
}
inline void fboard_undo(FBoard& b, const Eval::DirtyPiece& dp) {
    int sq;
    std::uint8_t cell;
    for (int i = 0; i < dp.dirty_num; ++i)
        if (fdecode(int(dp.changed_piece[i].new_piece.fb), sq, cell))
            b.c[sq] = 0;
    for (int i = 0; i < dp.dirty_num; ++i)
        if (fdecode(int(dp.changed_piece[i].old_piece.fb), sq, cell))
            b.c[sq] = cell;
}
struct FDir {
    std::int8_t df, dr;
    bool ray;
};
inline void fboard_indices(const FBoard& b, List out[2], const bool* mask = nullptr) {
    out[0].n = out[1].n = 0;
    static const std::vector<FDir> dirs[9] = {
        {{0, -1, false}},                                                                       
        {{0, -1, true}},                                                                        
        {{-1, -2, false}, {1, -2, false}},                                                      
        {{-1, -1, false}, {0, -1, false}, {1, -1, false}, {-1, 1, false}, {1, 1, false}},       
        {{-1, -1, false}, {0, -1, false}, {1, -1, false}, {-1, 0, false}, {1, 0, false}, {0, 1, false}},   
        {{-1, -1, true}, {1, -1, true}, {-1, 1, true}, {1, 1, true}},                           
        {{0, -1, true}, {0, 1, true}, {-1, 0, true}, {1, 0, true}},                             
        {{-1, -1, true}, {1, -1, true}, {-1, 1, true}, {1, 1, true}, {0, -1, false}, {0, 1, false}, {-1, 0, false}, {1, 0, false}},   
        {{0, -1, true}, {0, 1, true}, {-1, 0, true}, {1, 0, true}, {-1, -1, false}, {1, -1, false}, {-1, 1, false}, {1, 1, false}},   
    };
    for (int from = 0; from < 81; ++from) {
        const std::uint8_t a = b.c[from];
        if (!a || (a & 0x1F) == 0x1F || (mask && !mask[from]))
            continue;
        const int cls = (a & 0x1F) - 1, aw = a >> 5, f0 = from / 9, r0 = from % 9;
        for (const FDir& d : dirs[cls]) {
            const int dr = aw ? -d.dr : d.dr;   
            for (int f = f0 + d.df, r = r0 + dr; f >= 0 && f < 9 && r >= 0 && r < 9; f += d.df, r += dr) {
                const std::uint8_t t = b.c[f * 9 + r];
                if (t) {
                    if ((t & 0x1F) != 0x1F) {
                        const Edge e {std::uint8_t(from), std::uint8_t(f * 9 + r), std::int8_t(cls), std::int8_t((t & 0x1F) - 1), std::uint8_t(aw), std::uint8_t(t >> 5)};
                        for (int c = 0; c < 2; ++c) {
                            const int idx = index_of(e, Color(c));
                            if (idx >= 0)
                                out[c].push(idx);
                        }
                    }
                    break;
                }
                if (!d.ray)
                    break;
            }
        }
    }
    for (int c = 0; c < 2; ++c)
        std::sort(out[c].v, out[c].v + out[c].n);
}
inline Piece cell_piece(std::uint8_t cell) {
    static const PieceType kRep[9] = {PAWN, LANCE, KNIGHT, SILVER, GOLD, BISHOP, ROOK, HORSE, DRAGON};   
    if (!cell)
        return NO_PIECE;
    const Color col = (cell >> 5) ? WHITE : BLACK;
    return (cell & 0x1F) == 0x1F ? make_piece(col, KING) : make_piece(col, kRep[(cell & 0x1F) - 1]);
}
inline std::uint8_t piece_cell(Piece p) {
    if (p == NO_PIECE)
        return 0;
    const int col = color_of(p) == WHITE;
    return type_of(p) == KING ? std::uint8_t(0x1F | col << 5) : std::uint8_t((class_of(type_of(p)) + 1) | col << 5);
}
inline bool is_step_cell(std::uint8_t cell) {
    switch (type_of(cell_piece(cell))) {
    case PAWN :
    case KNIGHT :
    case SILVER :
    case GOLD :
    case PRO_PAWN :
    case PRO_LANCE :
    case PRO_KNIGHT :
    case PRO_SILVER :
        return true;
    default :
        return false;
    }
}
struct CellLut {
    std::uint8_t cell_of[PIECE_NB];
    Piece piece_of[64];
    bool step[64];
    std::uint8_t eslot[64];   
    CellLut() {
        for (int p = 0; p < int(PIECE_NB); ++p)
            cell_of[p] = piece_cell(Piece(p));
        for (int c = 0; c < 64; ++c) {
            const int k = c & 0x1F;
            const bool ok = c != 0 && (k == 0x1F || (k >= 1 && k <= 9));
            piece_of[c] = ok ? cell_piece(std::uint8_t(c)) : NO_PIECE;
            step[c] = ok && is_step_cell(std::uint8_t(c));
            eslot[c] = step[c] ? std::uint8_t(((c >> 5) ? 4 : 0) + kStepSlot[k - 1]) : 0;
        }
    }
};
inline const CellLut g_cell_lut;
inline Bitboard slider_effect(std::uint8_t cell, Square sq, const Bitboard& occ) {
    const int cls = (cell & 0x1F) - 1;
    if (cls == 1)
        return lanceEffect((cell >> 5) ? WHITE : BLACK, sq, occ);
    const Bitboard e = (cls == 5 || cls == 7) ? bishopEffect(sq, occ) : rookEffect(sq, occ);
    return cls >= 7 ? (e | kingEffect(sq)) : e;
}
struct alignas(64) HmFlipT {
    std::uint8_t v[81];
    constexpr HmFlipT() :
        v() {
        for (int s = 0; s < 81; ++s)
            v[s] = std::uint8_t((8 - s / 9) * 9 + s % 9);
    }
};
inline constexpr HmFlipT kHmFlip {};
inline int hm_flip(int s) { return kHmFlip.v[s]; }
inline bool* tflip() {
    static thread_local bool f[2] = {false, false};
    return f;
}   
inline bool hm_flag(Square ksq, int c) {
    const int f = int(ksq) / 9;
    return c ? f <= 3 : f >= 5;
}
#if defined(CYF_THREAT_EK)   
constexpr int kEkBase = 216720;
struct EkTok {
    std::int8_t col[int(Eval::fe_end2)];
    std::int8_t val[int(Eval::fe_end2)];
    EkTok() {
        for (int bp = 0; bp < int(Eval::fe_end2); ++bp) {
            col[bp] = -1;
            val[bp] = 0;
        }
        const int hb[15] = {int(Eval::f_hand_pawn), int(Eval::e_hand_pawn), int(Eval::f_hand_lance), int(Eval::e_hand_lance), int(Eval::f_hand_knight),
                            int(Eval::e_hand_knight), int(Eval::f_hand_silver), int(Eval::e_hand_silver), int(Eval::f_hand_gold), int(Eval::e_hand_gold),
                            int(Eval::f_hand_bishop), int(Eval::e_hand_bishop), int(Eval::f_hand_rook), int(Eval::e_hand_rook), int(Eval::fe_hand_end)};
        for (int r = 0; r < 14; ++r)
            for (int bp = hb[r]; bp < hb[r + 1]; ++bp) {
                col[bp] = std::int8_t(r & 1);
                val[bp] = std::int8_t(r >= 10 ? 5 : 1);
            }
        for (int bp = int(Eval::fe_hand_end); bp < int(Eval::fe_end2); ++bp) {
            int sq;
            std::uint8_t cell;
            if (!fdecode(bp, sq, cell) || (cell & 0x1F) == 0x1F)
                continue;
            const int cw = cell >> 5, cls = (cell & 0x1F) - 1, rk = sq % 9;
            if (cw ? rk >= 6 : rk <= 2) {
                col[bp] = std::int8_t(cw);
                val[bp] = std::int8_t(cls >= 5 ? 5 : 1);
            }
        }
    }
};
inline const EkTok g_ek_tok;
inline void ek_points(const Position& pos, int p[2]) {
    for (int c = 0; c < 2; ++c) {
        const Color cc = Color(c);
        const Bitboard camp = enemy_field(cc);
        const Bitboard own = pos.pieces(cc) & ~pos.pieces(cc, KING) & camp;
        const Bitboard big = pos.pieces(cc, BISHOP_HORSE, ROOK_DRAGON) & camp;   
        const Hand h = pos.hand_of(cc);
        p[c] = own.pop_count() + 4 * big.pop_count() + hand_count(h, PAWN) + hand_count(h, LANCE) + hand_count(h, KNIGHT) + hand_count(h, SILVER)
             + hand_count(h, GOLD) + 5 * (hand_count(h, BISHOP) + hand_count(h, ROOK));
    }
}
inline std::uint32_t ek_row(int c, int col, int p, int k, bool m) {
    int s = c ? 80 - k : k;
    if (m)
        s = hm_flip(s);
    return std::uint32_t(kEkBase + ((col != c) * 8 + std::min(p / 4, 7)) * 81 + s);
}
inline void ek_append(const Position& pos, List out[2]) {
    int p[2];
    ek_points(pos, p);
    const int k[2] = {int(pos.square<KING>(BLACK)), int(pos.square<KING>(WHITE))};
    for (int c = 0; c < 2; ++c) {
        const bool m = threat_hm && hm_flag(Square(k[c]), c);
        out[c].v[out[c].n++] = ek_row(c, c, p[c], k[c], m);
        out[c].v[out[c].n++] = ek_row(c, 1 - c, p[1 - c], k[1 - c], m);
    }
}
inline void ek_changes(const Position& pos, const Eval::DirtyPiece* const* plies, int nplies, List removed[2], List added[2]) {
    const int kn[2] = {int(pos.square<KING>(BLACK)), int(pos.square<KING>(WHITE))};
    int kb[2] = {kn[0], kn[1]};
    int d[2] = {0, 0};
    for (int j = nplies - 1; j >= 0; --j) {   
        const Eval::DirtyPiece& dp = *plies[j];
        for (int i = 0; i < dp.dirty_num; ++i) {
            const int bn = int(dp.changed_piece[i].new_piece.fb), bo = int(dp.changed_piece[i].old_piece.fb);
            if (g_ek_tok.col[bn] >= 0)
                d[g_ek_tok.col[bn]] += g_ek_tok.val[bn];
            if (g_ek_tok.col[bo] >= 0)
                d[g_ek_tok.col[bo]] -= g_ek_tok.val[bo];
            if (bo >= int(Eval::f_king) && bo < int(Eval::f_king) + 81)
                kb[0] = bo - int(Eval::f_king);
            else if (bo >= int(Eval::e_king) && bo < int(Eval::e_king) + 81)
                kb[1] = bo - int(Eval::e_king);
        }
    }
    if (!(d[0] | d[1]) && kb[0] == kn[0] && kb[1] == kn[1] && !tflip()[0] && !tflip()[1])
        return;
    int pn[2];
    ek_points(pos, pn);
    const int pb[2] = {pn[0] - d[0], pn[1] - d[1]};
    for (int c = 0; c < 2; ++c) {
        const bool mc = threat_hm && hm_flag(Square(kn[c]), c), mo = threat_hm && hm_flag(Square(kb[c]), c);
        for (int col = 0; col < 2; ++col) {
            const std::uint32_t rn = ek_row(c, col, pn[col], kn[col], mc);
            if (tflip()[c]) {
                added[c].v[added[c].n++] = rn;
                continue;
            }   
            const std::uint32_t ro = ek_row(c, col, pb[col], kb[col], mo);
            if (ro != rn) {
                removed[c].v[removed[c].n++] = ro;
                added[c].v[added[c].n++] = rn;
            }
        }
    }
}
#define CYF_EK_APPEND(pos, out) ek_append(pos, out)
#define CYF_EK_CHANGES(pos, plies, nplies, removed, added) ek_changes(pos, plies, nplies, removed, added)
#else
#define CYF_EK_APPEND(pos, out) ((void) 0)
#define CYF_EK_CHANGES(pos, plies, nplies, removed, added) ((void) 0)
#endif
#if defined(CYF_THREAT_PP)   
constexpr int kPpBase = 216720 + 1296;
constexpr int kPpListCap = kMaxActive + kEkCap + kDtCap + kPpCap;
struct PpMask {
    std::uint64_t w[2][2] = {{0, 0}, {0, 0}};   
    void set(int c, int s) { w[c][s >> 6] |= std::uint64_t(1) << (s & 63); }
    void clr(int c, int s) { w[c][s >> 6] &= ~(std::uint64_t(1) << (s & 63)); }
};
struct PpSet {
    int n = 0;
    std::uint8_t sq[24], col[24], tag[24];
};
inline bool pp_bp(int bp, int& col, int& sq) {   
    if (bp >= int(Eval::f_pawn) && bp < int(Eval::f_pawn) + 81) {
        col = 0;
        sq = bp - int(Eval::f_pawn);
        return true;
    }
    if (bp >= int(Eval::e_pawn) && bp < int(Eval::e_pawn) + 81) {
        col = 1;
        sq = bp - int(Eval::e_pawn);
        return true;
    }
    return false;
}
inline void pp_now(const Position& pos, PpMask& m) {
    for (int c = 0; c < 2; ++c)
        for (Bitboard b = pos.pieces(Color(c), PAWN); b;)
            m.set(c, int(b.pop()));
}
inline void pp_list(const PpMask& m, const PpMask& t, PpSet& s) {   
    for (int c = 0; c < 2; ++c)
        for (int w = 0; w < 2; ++w)
            for (std::uint64_t x = m.w[c][w]; x; x &= x - 1) {
                const int b = __builtin_ctzll(x);
                if (s.n < 24) {
                    s.sq[s.n] = std::uint8_t(w * 64 + b);
                    s.col[s.n] = std::uint8_t(c);
                    s.tag[s.n] = std::uint8_t((t.w[c][w] >> b) & 1);
                    ++s.n;
                }
            }
}
inline std::uint32_t pp_id(int c, int col, int sq, bool m) {
    int s = c ? 80 - sq : sq;
    if (m)
        s = hm_flip(s);
    return std::uint32_t((col != c) * 81 + s);
}
inline void pp_emit(const PpSet& s, int c, bool m, bool tagged, List& out) {
    for (int i = 0; i < s.n; ++i)
        for (int j = i + 1; j < s.n; ++j) {
            const int d = int(s.sq[i] / 9) - int(s.sq[j] / 9);
            if (d < -1 || d > 1 || (tagged && !(s.tag[i] | s.tag[j])))
                continue;
            const std::uint32_t a = pp_id(c, s.col[i], s.sq[i], m), b = pp_id(c, s.col[j], s.sq[j], m);
            const std::uint32_t lo = a < b ? a : b, hi = a < b ? b : a;
            if (out.n < kPpListCap)
                out.v[out.n++] = std::uint32_t(kPpBase) + hi * (hi - 1) / 2 + lo;
            else
                list_drops().fetch_add(1, std::memory_order_relaxed);
        }
}
inline void pp_append(const Position& pos, List out[2]) {
    PpMask m;
    pp_now(pos, m);
    PpSet s;
    pp_list(m, PpMask {}, s);
    for (int c = 0; c < 2; ++c) {
        const bool f = threat_hm && hm_flag(pos.square<KING>(Color(c)), c);
        const int  n0 = out[c].n;
        pp_emit(s, c, f, false, out[c]);
        std::sort(out[c].v + n0, out[c].v + out[c].n);   
    }
}
inline void pp_changes(const Position& pos, const Eval::DirtyPiece* const* plies, int nplies, List removed[2], List added[2]) {
    bool touched = false;
    for (int j = 0; j < nplies && !touched; ++j) {
        const Eval::DirtyPiece& dp = *plies[j];
        for (int i = 0; i < dp.dirty_num; ++i) {
            int col, sq;
            if (pp_bp(int(dp.changed_piece[i].new_piece.fb), col, sq) || pp_bp(int(dp.changed_piece[i].old_piece.fb), col, sq)) {
                touched = true;
                break;
            }
        }
    }
    if (!touched && !tflip()[0] && !tflip()[1])
        return;   
    PpMask now;
    pp_now(pos, now);
    PpMask old = now;
    for (int j = nplies - 1; j >= 0; --j) {   
        const Eval::DirtyPiece& dp = *plies[j];
        int col, sq;
        for (int i = 0; i < dp.dirty_num; ++i)
            if (pp_bp(int(dp.changed_piece[i].new_piece.fb), col, sq))
                old.clr(col, sq);
        for (int i = 0; i < dp.dirty_num; ++i)
            if (pp_bp(int(dp.changed_piece[i].old_piece.fb), col, sq))
                old.set(col, sq);
    }
    PpMask gone, came;
    for (int c = 0; c < 2; ++c)
        for (int w = 0; w < 2; ++w) {
            gone.w[c][w] = old.w[c][w] & ~now.w[c][w];
            came.w[c][w] = now.w[c][w] & ~old.w[c][w];
        }
    PpSet so, sn;
    pp_list(old, gone, so);
    pp_list(now, came, sn);
    for (int c = 0; c < 2; ++c) {
        const bool f = threat_hm && hm_flag(pos.square<KING>(Color(c)), c);   
        if (tflip()[c]) {
            pp_emit(sn, c, f, false, added[c]);   
            continue;
        }
        pp_emit(so, c, f, true, removed[c]);
        pp_emit(sn, c, f, true, added[c]);
    }
}
#define CYF_PP_APPEND(pos, out) pp_append(pos, out)
#define CYF_PP_CHANGES(pos, plies, nplies, removed, added) pp_changes(pos, plies, nplies, removed, added)
#else
#define CYF_PP_APPEND(pos, out) ((void) 0)
#define CYF_PP_CHANGES(pos, plies, nplies, removed, added) ((void) 0)
#endif
#if defined(CYF_THREAT_MH)   
constexpr int kMhBase = 216720 + 1296;
constexpr int kMhListCap = kMaxActive + kEkCap + kDtCap + kPpCap + kMhCap;
struct MhTok {
    std::int8_t col[int(Eval::fe_end2)];   
    MhTok() {
        for (int bp = 0; bp < int(Eval::fe_end2); ++bp)
            col[bp] = -1;
        for (int bp = int(Eval::f_hand_bishop); bp < int(Eval::e_hand_bishop); ++bp)
            col[bp] = 0;
        for (int bp = int(Eval::e_hand_bishop); bp < int(Eval::f_hand_rook); ++bp)
            col[bp] = 1;
        for (int bp = int(Eval::f_hand_rook); bp < int(Eval::e_hand_rook); ++bp)
            col[bp] = 0;
        for (int bp = int(Eval::e_hand_rook); bp < int(Eval::fe_hand_end); ++bp)
            col[bp] = 1;
        for (int bp = int(Eval::fe_hand_end); bp < int(Eval::fe_end2); ++bp) {
            int sq;
            std::uint8_t cell;
            if (fdecode(bp, sq, cell) && (cell & 0x1F) != 0x1F && (cell & 0x1F) - 1 >= 5)
                col[bp] = std::int8_t(cell >> 5);
        }
    }
};
inline const MhTok g_mh_tok;
inline int mh_st(int n) { return n <= 1 ? 0 : n == 2 ? 1 : 2; }
inline void mh_count(const Position& pos, int n[2]) {
    for (int c = 0; c < 2; ++c) {
        const Hand h = pos.hand_of(Color(c));
        n[c] = pos.pieces(Color(c), BISHOP_HORSE, ROOK_DRAGON).pop_count() + hand_count(h, BISHOP) + hand_count(h, ROOK);
    }
}
inline std::uint8_t mh_cell(Piece pc) {   
    if (pc == NO_PIECE)
        return 0;
    int cls;
    switch (type_of(pc)) {
    case PAWN: cls = 0; break;
    case LANCE: cls = 1; break;
    case KNIGHT: cls = 2; break;
    case SILVER: cls = 3; break;
    case GOLD: case PRO_PAWN: case PRO_LANCE: case PRO_KNIGHT: case PRO_SILVER: cls = 4; break;
    case BISHOP: cls = 5; break;
    case ROOK: cls = 6; break;
    case HORSE: cls = 7; break;
    case DRAGON: cls = 8; break;
    default: cls = 30; break;   
    }
    return std::uint8_t((cls + 1) | int(color_of(pc) == WHITE) << 5);
}
inline void mh_push(List& out, int c, bool m, int st, std::uint8_t cell, int sq) {
    if (!cell || (cell & 0x1F) == 0x1F)
        return;
    int s = c ? 80 - sq : sq;
    if (m)
        s = hm_flip(s);
    const std::uint32_t r = std::uint32_t(kMhBase + ((st * 2 + ((cell >> 5) != c)) * 9 + ((cell & 0x1F) - 1)) * 81 + s);
    if (out.n < kMhListCap)
        out.v[out.n++] = r;
    else
        list_drops().fetch_add(1, std::memory_order_relaxed);
}
inline bool mh_bit(const std::uint64_t* t, int s) { return (t[s >> 6] >> (s & 63)) & 1; }
inline void mh_emit_board(const Position& pos, int c, bool m, int st, List& out, const std::uint64_t* t = nullptr, const std::uint8_t* ob = nullptr) {
    for (Bitboard b = pos.pieces(BLACK) | pos.pieces(WHITE); b;) {
        const int s = int(b.pop());
        if (!t || !mh_bit(t, s))
            mh_push(out, c, m, st, mh_cell(pos.piece_on(Square(s))), s);
    }
    if (t)
        for (int w = 0; w < 2; ++w)
            for (std::uint64_t x = t[w]; x; x &= x - 1) {
                const int s = w * 64 + __builtin_ctzll(x);
                mh_push(out, c, m, st, ob[s], s);
            }
}
inline void mh_append(const Position& pos, List out[2]) {
    int n[2];
    mh_count(pos, n);
    for (int c = 0; c < 2; ++c) {
        const bool m = threat_hm && hm_flag(pos.square<KING>(Color(c)), c);
        const int  n0 = out[c].n;
        mh_emit_board(pos, c, m, mh_st(n[c]), out[c]);
        std::sort(out[c].v + n0, out[c].v + out[c].n);   
    }
}
inline void mh_changes(const Position& pos, const Eval::DirtyPiece* const* plies, int nplies, List removed[2], List added[2]) {
    std::uint64_t t[2] = {0, 0};   
    int d[2] = {0, 0};             
    for (int j = 0; j < nplies; ++j) {
        const Eval::DirtyPiece& dp = *plies[j];
        for (int i = 0; i < dp.dirty_num; ++i) {
            const int bn = int(dp.changed_piece[i].new_piece.fb), bo = int(dp.changed_piece[i].old_piece.fb);
            int sq;
            std::uint8_t cell;
            if (fdecode_lut(bn, sq, cell))
                t[sq >> 6] |= std::uint64_t(1) << (sq & 63);
            if (fdecode_lut(bo, sq, cell))
                t[sq >> 6] |= std::uint64_t(1) << (sq & 63);
            if (g_mh_tok.col[bn] >= 0)
                ++d[g_mh_tok.col[bn]];
            if (g_mh_tok.col[bo] >= 0)
                --d[g_mh_tok.col[bo]];
        }
    }
    if (!(t[0] | t[1]) && !(d[0] | d[1]) && !tflip()[0] && !tflip()[1])
        return;
    std::uint8_t nb[81], ob[81];   
    for (int w = 0; w < 2; ++w)
        for (std::uint64_t x = t[w]; x; x &= x - 1) {
            const int s = w * 64 + __builtin_ctzll(x);
            nb[s] = ob[s] = mh_cell(pos.piece_on(Square(s)));
        }
    for (int j = nplies - 1; j >= 0; --j) {   
        const Eval::DirtyPiece& dp = *plies[j];
        int sq;
        std::uint8_t cell;
        for (int i = 0; i < dp.dirty_num; ++i)
            if (fdecode_lut(int(dp.changed_piece[i].new_piece.fb), sq, cell))
                ob[sq] = 0;
        for (int i = 0; i < dp.dirty_num; ++i)
            if (fdecode_lut(int(dp.changed_piece[i].old_piece.fb), sq, cell))
                ob[sq] = cell;
    }
    int nn[2];
    mh_count(pos, nn);
    for (int c = 0; c < 2; ++c) {
        const bool m = threat_hm && hm_flag(pos.square<KING>(Color(c)), c);   
        const int  sn = mh_st(nn[c]), so = mh_st(nn[c] - d[c]);
        if (tflip()[c]) {
            mh_emit_board(pos, c, m, sn, added[c]);   
            continue;
        }
        if (sn != so) {
            mh_emit_board(pos, c, m, so, removed[c], t, ob);
            mh_emit_board(pos, c, m, sn, added[c]);
            continue;
        }
        for (int w = 0; w < 2; ++w)
            for (std::uint64_t x = t[w]; x; x &= x - 1) {
                const int s = w * 64 + __builtin_ctzll(x);
                if (ob[s] != nb[s]) {
                    mh_push(removed[c], c, m, so, ob[s], s);
                    mh_push(added[c], c, m, sn, nb[s], s);
                }
            }
    }
}
#define CYF_MH_APPEND(pos, out) mh_append(pos, out)
#define CYF_MH_CHANGES(pos, plies, nplies, removed, added) mh_changes(pos, plies, nplies, removed, added)
#else
#define CYF_MH_APPEND(pos, out) ((void) 0)
#define CYF_MH_CHANGES(pos, plies, nplies, removed, added) ((void) 0)
#endif
#if defined(CYF_THREAT_DT)   
constexpr int kDtBase = 216720;
inline constexpr PieceType kDtHt[7] = {PAWN, LANCE, KNIGHT, SILVER, GOLD, BISHOP, ROOK};   
struct DtTok {
    std::int8_t col[int(Eval::fe_end2)];
    std::int8_t ht[int(Eval::fe_end2)];
    DtTok() {   
        for (int bp = 0; bp < int(Eval::fe_end2); ++bp)
            col[bp] = ht[bp] = -1;
        const int hb[15] = {int(Eval::f_hand_pawn), int(Eval::e_hand_pawn), int(Eval::f_hand_lance), int(Eval::e_hand_lance), int(Eval::f_hand_knight),
                            int(Eval::e_hand_knight), int(Eval::f_hand_silver), int(Eval::e_hand_silver), int(Eval::f_hand_gold), int(Eval::e_hand_gold),
                            int(Eval::f_hand_bishop), int(Eval::e_hand_bishop), int(Eval::f_hand_rook), int(Eval::e_hand_rook), int(Eval::fe_hand_end)};
        for (int r = 0; r < 14; ++r)
            for (int bp = hb[r]; bp < hb[r + 1]; ++bp) {
                col[bp] = std::int8_t(r & 1);
                ht[bp] = std::int8_t(r >> 1);
            }
    }
};
inline const DtTok g_dt_tok;
struct DtBoard {
    Piece pc[SQ_NB];
    Bitboard occ, bc[2];
    int hand[2][7];
    void put(int sq, Piece p) {
        pc[sq] = p;
        const Bitboard b {Square(sq)};
        occ ^= b;
        bc[color_of(p) == WHITE] ^= b;
    }
    Piece take(int sq) {
        const Piece p = pc[sq];
        if (p == NO_PIECE)
            return p;
        pc[sq] = NO_PIECE;
        const Bitboard b {Square(sq)};
        occ ^= b;
        bc[color_of(p) == WHITE] ^= b;
        return p;
    }
};
inline void dt_from_pos(const Position& pos, DtBoard& b) {
    for (int sq = 0; sq < int(SQ_NB); ++sq)
        b.pc[sq] = pos.piece_on(Square(sq));
    b.occ = pos.pieces();
    b.bc[0] = pos.pieces(BLACK);
    b.bc[1] = pos.pieces(WHITE);
    for (int c = 0; c < 2; ++c) {
        const Hand h = pos.hand_of(Color(c));
        for (int u = 0; u < 7; ++u)
            b.hand[c][u] = hand_count(h, kDtHt[u]);
    }
}
inline void dt_undo(DtBoard& b, const Eval::DirtyPiece& dp) {
    Piece x[2] = {NO_PIECE, NO_PIECE};
    int rh[2] = {-1, -1};
    int sq;
    std::uint8_t cell;
    for (int u = 0; u < dp.dirty_num; ++u) {
        const int bn = int(dp.changed_piece[u].new_piece.fb);
        if (fdecode_lut(bn, sq, cell))
            x[u] = b.take(sq);
        else if (g_dt_tok.col[bn] >= 0) {
            --b.hand[g_dt_tok.col[bn]][g_dt_tok.ht[bn]];
            rh[u] = g_dt_tok.ht[bn];
        }
    }
    for (int u = 0; u < dp.dirty_num; ++u) {
        const int bo = int(dp.changed_piece[u].old_piece.fb);
        if (fdecode_lut(bo, sq, cell)) {
            Piece p = cell_piece(cell);
            if ((cell & 0x1F) == 5) {   
                const Color col = (cell >> 5) ? WHITE : BLACK;
                p = x[u] != NO_PIECE ? x[u] : rh[u] >= 0 && rh[u] != 4 ? make_promoted_piece(make_piece(col, kDtHt[rh[u]]))
                                                                       : make_piece(col, GOLD);
            }
            b.put(sq, p);
        }
        else if (g_dt_tok.col[bo] >= 0)
            ++b.hand[g_dt_tok.col[bo]][g_dt_tok.ht[bo]];
    }
}
inline int dt_codes(const DtBoard& b, std::uint16_t* out) {
    int n = 0;
    for (int c = 0; c < 2; ++c) {
        const int o = c ^ 1;
        const int* h = b.hand[c];
        if (!(h[0] | h[1] | h[2] | h[3] | h[4] | h[5] | h[6]))
            continue;
        Bitboard guarded(ZERO), pawn_ok;
        for (Bitboard w = b.bc[o]; w;) {
            const Square s = w.pop();
            guarded |= effects_from(b.pc[s], s, b.occ);
        }
        const Bitboard safe = ~(b.occ | guarded);
        pawn_ok = safe;
        if (h[0])
            for (Bitboard w = b.bc[c]; w;) {
                const Square s = w.pop();
                if (type_of(b.pc[s]) == PAWN)
                    pawn_ok &= ~FILE_BB[file_of(s)];
            }
        for (int u = 0; u < 7; ++u) {
            if (!h[u])
                continue;
            const Bitboard S = u == 0 ? pawn_ok : safe;
            const Piece rp = make_piece(Color(o), kDtHt[u]);
            for (Bitboard w = b.bc[o]; w;) {
                const Square s = w.pop();
                if ((effects_from(rp, s, b.occ) & S) && n < 224)
                    out[n++] = std::uint16_t(((c * 7 + u) * 14 + int(type_of(b.pc[s])) - 1) * 81 + int(s));
            }
        }
    }
    return n;
}
inline int dt_rows(int v, const std::uint16_t* code, int n, bool m, std::uint32_t* r) {   
    for (int j = 0; j < n; ++j) {
        const int s = code[j] % 81, cik = code[j] / 81, k = cik % 14, ci = cik / 14, c = ci / 7, u = ci % 7;
        int q = v ? 80 - s : s;
        if (m)
            q = hm_flip(q);
        r[j] = std::uint32_t(kDtBase + (((c != v) * 7 + u) * 14 + k) * 81 + q);
    }
    std::sort(r, r + n);
    return n;
}
struct DtSlot {
    Key key;
    int n;
    bool ok;
    std::uint16_t code[224];
};
inline thread_local DtSlot g_dt_slot[256];
inline const DtSlot& dt_now(const Position& pos) {   
    DtSlot& e = g_dt_slot[pos.game_ply() & 255];
    const Key k = pos.state()->key();
    if (e.ok && e.key == k)
        return e;
    DtBoard b;
    dt_from_pos(pos, b);
    e.n = dt_codes(b, e.code);
    e.key = k;
    e.ok = true;
    return e;
}
inline const DtSlot* dt_back(const Position& pos, const Eval::DirtyPiece* const* plies, int nplies) {   
    const StateInfo* so = pos.state();
    int ply = pos.game_ply();
    for (int j = nplies - 1; j >= 0; --j) {
        if (!so || plies[j] != &so->dirtyPiece)
            return nullptr;
        so = so->previous;
        --ply;
    }
    if (!so || ply < 0)
        return nullptr;
    const DtSlot& e = g_dt_slot[ply & 255];
    return e.ok && e.key == so->key() ? &e : nullptr;
}
inline void dt_append(const Position& pos, List out[2]) {
    const DtSlot& e = dt_now(pos);
    const std::uint16_t* code = e.code;
    const int n = e.n;
    std::uint32_t r[224];   
    for (int v = 0; v < 2; ++v) {
        const bool m = threat_hm && hm_flag(pos.square<KING>(Color(v)), v);
        dt_rows(v, code, n, m, r);
        for (int j = 0; j < n; ++j)
            out[v].v[out[v].n++] = r[j];
    }
}
inline void dt_changes(const Position& pos, const Eval::DirtyPiece* const* plies, int nplies, List removed[2], List added[2]) {
    const DtSlot& en = dt_now(pos);
    const std::uint16_t* cn = en.code;
    const int nn = en.n;
    const DtSlot* eo = dt_back(pos, plies, nplies);
    std::uint16_t cb[224];
    const std::uint16_t* co = cb;
    int no;
    if (eo) {
        co = eo->code;
        no = eo->n;
    }
    else {
        DtBoard b;
        dt_from_pos(pos, b);
        for (int j = nplies - 1; j >= 0; --j)
            dt_undo(b, *plies[j]);
        no = dt_codes(b, cb);
    }
    std::uint32_t rn[224], ro[224];
    for (int v = 0; v < 2; ++v) {
        const bool m = threat_hm && hm_flag(pos.square<KING>(Color(v)), v);   
        dt_rows(v, cn, nn, m, rn);
        if (tflip()[v]) {
            for (int j = 0; j < nn; ++j)
                added[v].v[added[v].n++] = rn[j];
            continue;
        }   
        dt_rows(v, co, no, m, ro);
        int w = 0, d = 0;
        while (w < no || d < nn) {
            if (d >= nn || (w < no && ro[w] < rn[d]))
                removed[v].v[removed[v].n++] = ro[w++];
            else if (w >= no || rn[d] < ro[w])
                added[v].v[added[v].n++] = rn[d++];
            else {
                ++w;
                ++d;
            }
        }
    }
}
#define CYF_DT_APPEND(pos, out) dt_append(pos, out)
#define CYF_DT_CHANGES(pos, plies, nplies, removed, added) dt_changes(pos, plies, nplies, removed, added)
#else
#define CYF_DT_APPEND(pos, out) ((void) 0)
#define CYF_DT_CHANGES(pos, plies, nplies, removed, added) ((void) 0)
#endif
#if defined(CYF_RAYFC) && (defined(__AVX512VBMI__) || defined(CYF_RAY_OK)) && defined(CYF_PAIRROW)
#define CYF_RAYFC_ON 1
#if defined(__AVX512VBMI__)
#define CYF_RAYFC_TGT
#else
#define CYF_RAYFC_TGT CYF_RAY_TGT
#endif
struct RayFcT {
    alignas(64) std::uint8_t idx[81][64];   
    alignas(64) std::uint8_t cellv[64];     
    alignas(64) std::uint8_t nearv[64];     
    alignas(64) std::uint8_t slidev[64];    
    alignas(64) std::uint8_t revv[64];      
    std::uint8_t stepd[64], slided[64];
    std::uint8_t pos[81][81];               
    std::uint8_t kn[81][4];                 
    RayFcT() {
        static constexpr int df[8] = {0, 1, 1, 1, 0, -1, -1, -1}, dr[8] = {-1, -1, 0, 1, 1, 1, 0, -1};
        std::memset(pos, 0xFF, sizeof(pos));
        for (int c = 0; c < 81; ++c) {
            const int f0 = c / 9, r0 = c % 9;
            for (int d = 0; d < 8; ++d)
                for (int k = 0; k < 8; ++k) {
                    const int f = f0 + df[d] * (k + 1), r = r0 + dr[d] * (k + 1);
                    const bool in = f >= 0 && f < 9 && r >= 0 && r < 9;
                    idx[c][d * 8 + k] = std::uint8_t(in ? f * 9 + r : 127);
                    if (in)
                        pos[c][f * 9 + r] = std::uint8_t(d * 8 + k);
                }
            auto sq = [](int f, int r) { return std::uint8_t(f >= 0 && f < 9 && r >= 0 && r < 9 ? f * 9 + r : 127); };
            kn[c][0] = sq(f0 - 1, r0 + 2);
            kn[c][1] = sq(f0 + 1, r0 + 2);
            kn[c][2] = sq(f0 - 1, r0 - 2);
            kn[c][3] = sq(f0 + 1, r0 - 2);
        }
        for (int i = 0; i < 64; ++i) {
            cellv[i] = i < int(PIECE_NB) ? g_cell_lut.cell_of[i] : 0;
            revv[i] = std::uint8_t(1u << ((i / 8) ^ 4));
            stepd[i] = slided[i] = 0;
        }
        std::vector<int> t;
        for (int cell = 1; cell < 64; ++cell) {
            const int k = cell & 0x1F;
            if (k < 1 || k > kClasses)
                continue;
            empty_board_targets(k - 1, cell >> 5, 40, t);
            auto has = [&](int s) { return std::find(t.begin(), t.end(), s) != t.end(); };
            for (int d = 0; d < 8; ++d) {
                const int s1 = (4 + df[d]) * 9 + 4 + dr[d], s2 = (4 + 2 * df[d]) * 9 + 4 + 2 * dr[d];
                if (!has(s1))
                    continue;
                if (has(s2))
                    slided[cell] |= std::uint8_t(1u << d);
                else
                    stepd[cell] |= std::uint8_t(1u << d);
            }
        }
        for (int i = 0; i < 64; ++i) {
            nearv[i] = std::uint8_t(stepd[i] | slided[i]);
            slidev[i] = slided[i];
        }
    }
};
inline const RayFcT g_rayfc;
struct RayFcB {
    std::uint64_t tg, clo, below, attk, sl;
};   
#else
#define CYF_RAYFC_ON 0
#define CYF_RAYFC_TGT
#if defined(CYF_RAYFC)
#error "CYF_RAYFC needs (-mavx512vbmi | -DCYF_RAYT) + CYF_PAIRROW"
#endif
#endif
#define CYF_RSIDE_INL __attribute__((always_inline))   
#define CYF_RPUT_INL __attribute__((always_inline))   
template<bool Hm>   
CYF_RAYFC_TGT inline void full_changes_t(const Position& pos, const Eval::DirtyPiece* const* plies, int nplies, List removed[2], List added[2], [[maybe_unused]] CYF_TPFE_ARG pf = {}) {   
    Square cs[24];
    std::uint8_t oldc[24], curc[24];
    int nc = 0;
    auto slot = [&](Square sq) {
        for (int i = 0; i < nc; ++i)
            if (cs[i] == sq)
                return i;
        cs[nc] = sq;
        curc[nc] = oldc[nc] = g_cell_lut.cell_of[pos.piece_on(sq)];
        return nc++;
    };
    for (int k = nplies - 1; k >= 0; --k) {   
        const Eval::DirtyPiece& dp = *plies[k];
        int sq;
        std::uint8_t cell;
        for (int i = 0; i < dp.dirty_num; ++i)
            if (fdecode_lut(int(dp.changed_piece[i].new_piece.fb), sq, cell))
                oldc[slot(Square(sq))] = 0;   
        for (int i = 0; i < dp.dirty_num; ++i)
            if (fdecode_lut(int(dp.changed_piece[i].old_piece.fb), sq, cell))
                oldc[slot(Square(sq))] = cell;
    }
    const Bitboard occ_cur = pos.pieces();
    Bitboard occ_old = occ_cur, cbb(ZERO), kings_cur = pos.pieces(BLACK, KING) | pos.pieces(WHITE, KING), kings_old = kings_cur;
    int ndiff = 0;
    for (int i = 0; i < nc; ++i) {
        if (oldc[i] == curc[i])
            continue;
        ++ndiff;
        const Bitboard b(cs[i]);
        cbb |= b;
        if (oldc[i])
            occ_old |= b;
        else
            occ_old &= ~b;
        if (oldc[i] && (oldc[i] & 0x1F) == 0x1F)
            kings_old |= b;
        else
            kings_old &= ~b;
    }
    removed[0].n = removed[1].n = added[0].n = added[1].n = 0;
    if (!ndiff)
        return;
    [[maybe_unused]] bool mo[2] = {false, false}, mc[2] = {false, false}, flip[2] = {false, false};
    if constexpr (Hm) {
        Square ko[2] = {pos.square<KING>(BLACK), pos.square<KING>(WHITE)};
        for (int c = 0; c < 2; ++c)
            mc[c] = hm_flag(ko[c], c);
        for (int i = 0; i < nc; ++i)
            if (oldc[i] && (oldc[i] & 0x1F) == 0x1F)
                ko[oldc[i] >> 5] = cs[i];
        for (int c = 0; c < 2; ++c) {
            mo[c] = hm_flag(ko[c], c);
            flip[c] = mo[c] != mc[c];
        }
    }
#if !CYF_RAYFC_ON
    Bitboard att = cbb;
    {   
        const Bitboard occ_both = occ_cur & occ_old;
        for (int i = 0; i < nc; ++i)
            if (oldc[i] != curc[i])
                att |= pos.attackers_to(cs[i], occ_both);
    }
#endif
    std::uint8_t covl[SQ_NB_PLUS1];   
    for (int i = 0; i < nc; ++i)
        covl[int(cs[i])] = oldc[i];
    auto cell_old = [&](Square sq) -> std::uint8_t {
        return cbb.test(sq) ? covl[int(sq)] : g_cell_lut.cell_of[pos.piece_on(sq)];
    };
    auto cell_cur = [&](Square sq) -> std::uint8_t { return g_cell_lut.cell_of[pos.piece_on(sq)]; };
    const Tables& tb = tables();
    std::uint32_t* const rv[2] = {removed[0].v, removed[1].v};
    std::uint32_t* const av[2] = {added[0].v, added[1].v};
    [[maybe_unused]] auto tpf = [&]([[maybe_unused]] std::uint32_t row) {   
#if CYF_TPFE
        if (pf.base) {
            const char* const r = pf.base + pf.stride * row;
            for (int o = 0; o < CYF_TPFE * 64; o += 64)
                __builtin_prefetch(r + o);
        }
#endif
    };
    int rn[2] = {0, 0}, an[2] = {0, 0};
    std::uint64_t drops = 0;
#if defined(CYF_PAIRROW)
    auto emit0 = [&](Square from, std::uint8_t ac, Bitboard tg, auto old_tag, std::uint32_t* const* v, int* n) {   
        constexpr bool kOld = decltype(old_tag)::value;
        const int acls = (ac & 0x1F) - 1, aw = ac >> 5;
        const std::int32_t (*const pb)[kClasses] = tb.pair_base[aw][acls];
        const int key = pattern_id(acls, aw), off = tb.from_offset[key][int(from)], obias = tb.obias_tab[key][int(from)];
        const std::uint8_t* const orow = reinterpret_cast<const std::uint8_t*>(&tb) + tb.orow_off[key][int(from)];
        for (auto tq = CYF_GSQ(tg); tq;) {   
            const Square to = tq.pop();
            const std::uint8_t tc = kOld ? cell_old(to) : cell_cur(to);
            const int tcls = (tc & 0x1F) - 1, tw = tc >> 5;
            const int base = pb[tw][tcls];
            if (base < 0)
                continue;
#if CYF_OSK_ON
            if (n[0] < kMaxActive CYF_OSK_CAP(n)) {
                const std::uint32_t i0 = std::uint32_t(base + off + orow[int(to) + obias]);
                v[0][n[0]++] = i0;
                v[1][n[1]++] = i0 ^ 1u;
                CYF_OSK_PAIR(n, aw, tw);
            }   
#else
            if (n[0] < kMaxActive) {
                const std::uint32_t i0 = std::uint32_t(base + off + orow[int(to) + obias]);
                v[0][n[0]++] = i0;
                v[1][n[1]++] = i0 ^ 1u;
                if (!kOld) {
                    tpf(i0);
                    tpf(i0 ^ 1u);
                }
            }
#endif
            else
                drops += 2;
        }
    };
#else
    auto emit = [&](Square from, std::uint8_t ac, Bitboard tg, auto old_tag, std::uint32_t* const* v, int* n) {
        constexpr bool kOld = decltype(old_tag)::value;
        const int acls = (ac & 0x1F) - 1, aw = ac >> 5;
        const bool step = is_step(acls);
        const std::int32_t (*pb[2])[kClasses];
        const std::uint8_t* orow[2];
        int obias[2], off[2];
        for (int c = 0; c < 2; ++c) {   
            const int as = aw != c, fn = c ? 80 - int(from) : int(from);
            pb[c] = tb.pair_base[as][acls];
            {
                const int key = pattern_id(acls, as);
                off[c] = tb.from_offset[key][fn];
                orow[c] = reinterpret_cast<const std::uint8_t*>(&tb) + tb.orow_off[key][fn];
                obias[c] = tb.obias_tab[key][fn];
            }   
        }
        for (auto tq = CYF_GSQ(tg); tq;) {   
            const Square to = tq.pop();
            const std::uint8_t tc = kOld ? cell_old(to) : cell_cur(to);
            const int tcls = (tc & 0x1F) - 1, tw = tc >> 5;
            for (int c = 0; c < 2; ++c) {
                const int base = pb[c][tw != c][tcls];
                if (base < 0)
                    continue;
                const int to_n = c ? 80 - int(to) : int(to);
                if (n[c] < kMaxActive)
                    v[c][n[c]++] = std::uint32_t(base + off[c] + orow[c][to_n + obias[c]]);
                else
                    ++drops;
            }
        }
    };
#endif
#if defined(CYF_PAIRROW)
    auto emit_hm = [&](Square from, std::uint8_t ac, Bitboard tg, auto old_tag, std::uint32_t* const* v, int* n, int c, bool m) {
        constexpr bool kOld = decltype(old_tag)::value;
        const int acls = (ac & 0x1F) - 1, aw = ac >> 5, f = m ? hm_flip(int(from)) : int(from);
        const std::int32_t (*const pb)[kClasses] = tb.pair_base[aw][acls];
        const int key = pattern_id(acls, aw), off = tb.from_offset[key][f], obias = tb.obias_tab[key][f];
        const std::uint8_t* const orow = reinterpret_cast<const std::uint8_t*>(&tb) + tb.orow_off[key][f];
        for (auto tq = CYF_GSQ(tg); tq;) {   
            const Square to = tq.pop();
            const std::uint8_t tc = kOld ? cell_old(to) : cell_cur(to);
            const int base = pb[tc >> 5][(tc & 0x1F) - 1];
            if (base < 0)
                continue;
#if CYF_OSK_ON
            if (n[c] < kMaxActive) {
                v[c][n[c]] = std::uint32_t(base + off + orow[(m ? hm_flip(int(to)) : int(to)) + obias]) ^ std::uint32_t(c);
                n[c] += CYF_OSK_VIEW(aw, tc >> 5, c);
            }   
#else
            if (n[c] < kMaxActive) {
                const std::uint32_t ix = std::uint32_t(base + off + orow[(m ? hm_flip(int(to)) : int(to)) + obias]) ^ std::uint32_t(c);
                v[c][n[c]++] = ix;
                if (!kOld)
                    tpf(ix);
            }
#endif
            else
                ++drops;
        }
    };
    [[maybe_unused]] const bool share = !flip[0] && !flip[1] && mc[0] == mc[1];
    auto emit_pair = [&](Square from, std::uint8_t ac, Bitboard tg, auto old_tag, std::uint32_t* const* v, int* n, bool m) {
        constexpr bool kOld = decltype(old_tag)::value;
        const int acls = (ac & 0x1F) - 1, aw = ac >> 5, f = m ? hm_flip(int(from)) : int(from);
        const std::int32_t (*const pb)[kClasses] = tb.pair_base[aw][acls];
        const int key = pattern_id(acls, aw), off = tb.from_offset[key][f], obias = tb.obias_tab[key][f];
        const std::uint8_t* const orow = reinterpret_cast<const std::uint8_t*>(&tb) + tb.orow_off[key][f];
        for (auto tq = CYF_GSQ(tg); tq;) {   
            const Square to = tq.pop();
            const std::uint8_t tc = kOld ? cell_old(to) : cell_cur(to);
            const int base = pb[tc >> 5][(tc & 0x1F) - 1];
            if (base < 0)
                continue;
#if CYF_OSK_ON
            if (n[0] < kMaxActive CYF_OSK_CAP(n)) {
                const std::uint32_t i0 = std::uint32_t(base + off + orow[(m ? hm_flip(int(to)) : int(to)) + obias]);
                v[0][n[0]++] = i0;
                v[1][n[1]++] = i0 ^ 1u;
                CYF_OSK_PAIR(n, aw, tc >> 5);   
#else
            if (n[0] < kMaxActive) {
                const std::uint32_t i0 = std::uint32_t(base + off + orow[(m ? hm_flip(int(to)) : int(to)) + obias]);
                v[0][n[0]++] = i0;
                v[1][n[1]++] = i0 ^ 1u;
                if (!kOld) {
                    tpf(i0);
                    tpf(i0 ^ 1u);
                }
#endif
            }
            else
                drops += 2;
        }
    };
    auto emit = [&](Square from, std::uint8_t ac, Bitboard tg, auto old_tag, std::uint32_t* const* v, int* n) {
        if constexpr (Hm) {
            if (share)
                emit_pair(from, ac, tg, old_tag, v, n, mc[0]);
            else
                for (int c = 0; c < 2; ++c)
                    if (!flip[c])
                        emit_hm(from, ac, tg, old_tag, v, n, c, mc[c]);
        }
        else
            emit0(from, ac, tg, old_tag, v, n);
    };
#endif
#if !CYF_RAYFC_ON
    {
        const Bitboard tg_old = occ_old & ~kings_old, tg_cur = occ_cur & ~kings_cur;
        Bitboard a = att & (tg_old | tg_cur);   
        Bitboard au = a & ~cbb;
        a &= cbb;
        const Bitboard sl = pos.pieces(LANCE) | pos.pieces(BISHOP_HORSE) | pos.pieces(ROOK_DRAGON);
        for (auto aq = CYF_GSQ(au & ~sl); aq;) {   
            const Square from = aq.pop();
            const std::uint8_t ac = cell_cur(from);
            const Bitboard ef = tb.step_eff[g_cell_lut.eslot[ac]][from] & cbb, eo = ef & tg_old, ec = ef & tg_cur;   
            if (eo)
                emit(from, ac, eo, std::true_type {}, rv, rn);
            if (ec)
                emit(from, ac, ec, std::false_type {}, av, an);
        }
        for (auto aq = CYF_GSQ(au & sl); aq;) {   
            const Square from = aq.pop();
            const std::uint8_t ac = cell_cur(from);
            Bitboard eo = slider_effect(ac, from, occ_old) & tg_old, ec = slider_effect(ac, from, occ_cur) & tg_cur;
            const Bitboard same = eo & ec & ~cbb;
            eo &= ~same;
            ec &= ~same;   
            if (eo)
                emit(from, ac, eo, std::true_type {}, rv, rn);
            if (ec)
                emit(from, ac, ec, std::false_type {}, av, an);
        }
        for (auto aq = CYF_GSQ(a); aq;) {   
            const Square from = aq.pop();
            const std::uint8_t ao = cell_old(from), ac = cell_cur(from);
            const bool vo = ao && (ao & 0x1F) != 0x1F, vc = ac && (ac & 0x1F) != 0x1F;
            Bitboard eo, ec;
            if (ao == ac && vo && g_cell_lut.step[ao]) {   
                const Bitboard ef = tb.step_eff[g_cell_lut.eslot[ao]][from] & cbb;
                eo = ef & tg_old;
                ec = ef & tg_cur;   
            }
            else {
                eo = vo ? ((g_cell_lut.step[ao] ? tb.step_eff[g_cell_lut.eslot[ao]][from] : slider_effect(ao, from, occ_old)) & tg_old) : Bitboard(ZERO);
                ec = vc ? ((g_cell_lut.step[ac] ? tb.step_eff[g_cell_lut.eslot[ac]][from] : slider_effect(ac, from, occ_cur)) & tg_cur) : Bitboard(ZERO);
                if (ao == ac) {
                    const Bitboard same = eo & ec & ~cbb;
                    eo &= ~same;
                    ec &= ~same;
                }   
            }
            if (vo && eo)
                emit(from, ao, eo, std::true_type {}, rv, rn);    
            if (vc && ec)
                emit(from, ac, ec, std::false_type {}, av, an);
        }
    }
#endif
#if CYF_RAYFC_ON
    {
        const RayFcT& rf = g_rayfc;
        constexpr std::uint64_t kL = 0x0101010101010101ull, kH = 0x8080808080808080ull;
        const std::uint8_t* const bd = reinterpret_cast<const std::uint8_t*>(pos.piece_array().data());
        const __m512i vcell = _mm512_load_si512(rf.cellv), vnear = _mm512_load_si512(rf.nearv), vslide = _mm512_load_si512(rf.slidev), vrev = _mm512_load_si512(rf.revv);
        const __m512i k1f = _mm512_set1_epi8(0x1F);
        const __m512i cl = _mm512_permutexvar_epi8(_mm512_loadu_si512(bd), vcell);
        const __m512i ch = _mm512_maskz_permutexvar_epi8(0x1FFFFull, _mm512_maskz_loadu_epi8(0x1FFFFull, bd + 64), vcell);
        __m512i ol = cl, oh = ch;
        int dsq[24];
        std::uint8_t dol[24], dcu[24];
        int nd = 0;
        for (int i = 0; i < nc; ++i) {
            if (oldc[i] == curc[i])
                continue;
            const int s = int(cs[i]);
            dsq[nd] = s;
            dol[nd] = oldc[i];
            dcu[nd] = curc[i];
            ++nd;
            const std::uint64_t b = 1ull << (s & 63);
            const __m512i v = _mm512_set1_epi8(char(oldc[i]));
            ol = _mm512_mask_mov_epi8(ol, s < 64 ? b : 0, v);
            oh = _mm512_mask_mov_epi8(oh, s < 64 ? 0 : b, v);
        }
        alignas(64) std::uint8_t mcu[128], mol[128];
        _mm512_store_si512(mcu, cl);
        _mm512_store_si512(mcu + 64, ch);
        _mm512_store_si512(mol, ol);
        _mm512_store_si512(mol + 64, oh);
        auto rput = [&](int from, std::uint8_t ac, int to, std::uint8_t tc, auto old_tag) CYF_RPUT_INL {   
            constexpr bool kOld = decltype(old_tag)::value;
            const int acls = (ac & 0x1F) - 1, aw = ac >> 5;
            [[maybe_unused]] const int tw = tc >> 5;
            const int base = tb.pair_base[aw][acls][tc >> 5][(tc & 0x1F) - 1];
            if (base < 0)
                return;
            const int key = pattern_id(acls, aw);
            std::uint32_t* const* const v = kOld ? rv : av;
            int* const n = kOld ? rn : an;
            auto ix = [&](bool m) -> std::uint32_t {
                const int f = m ? hm_flip(from) : from, t = m ? hm_flip(to) : to;
                const std::uint8_t* const orow = reinterpret_cast<const std::uint8_t*>(&tb) + tb.orow_off[key][f];
                return std::uint32_t(base + tb.from_offset[key][f] + orow[t + tb.obias_tab[key][f]]);
            };
            bool m = false;
            if constexpr (Hm) {
                if (!share) {
                    for (int c = 0; c < 2; ++c) {
                        if (flip[c])
                            continue;
                        if (n[c] < kMaxActive) {
                            const std::uint32_t i = ix(mc[c]) ^ std::uint32_t(c);
                            v[c][n[c]] = i;
#if CYF_OSK_ON
                            n[c] += CYF_OSK_VIEW(aw, tw, c);
#else
                            ++n[c];
                            if (!kOld)
                                tpf(i);
#endif
                        }
                        else
                            ++drops;
                    }
                    return;
                }
                m = mc[0];
            }
            if (n[0] < kMaxActive CYF_OSK_CAP(n)) {
                const std::uint32_t i0 = ix(m);
                v[0][n[0]++] = i0;
                v[1][n[1]++] = i0 ^ 1u;
#if CYF_OSK_ON
                CYF_OSK_PAIR(n, aw, tw);
#else
                if (!kOld) {
                    tpf(i0);
                    tpf(i0 ^ 1u);
                }
#endif
            }
            else
                drops += 2;
        };
        auto rscan = [&](const __m512i r) CYF_RAYFC_TGT -> RayFcB {
            const std::uint64_t occ = _mm512_test_epi8_mask(r, r);
            const std::uint64_t king = _mm512_cmpeq_epi8_mask(_mm512_and_si512(r, k1f), k1f);
            const std::uint64_t t = (occ | kH) - kL, clo = occ & ~t;
            const std::uint64_t mnear = _mm512_test_epi8_mask(_mm512_permutexvar_epi8(r, vnear), vrev);
            const std::uint64_t mslide = _mm512_test_epi8_mask(_mm512_permutexvar_epi8(r, vslide), vrev);
            return {occ & ~king, clo, t & ~(occ | kH), clo & ((mnear & kL) | mslide), clo & mslide};
        };
        auto nz8 = [](std::uint64_t x) -> unsigned { const __m128i v = _mm_cvtsi64_si128((long long)x); return unsigned(_mm_test_epi8_mask(v, v)) & 0xFFu; };
        auto rot4 = [](unsigned x) -> unsigned { return ((x << 4) | (x >> 4)) & 0xFFu; };
        auto rside = [&](const RayFcB& b, int c, std::uint8_t x, const std::uint8_t* mb, std::uint64_t cm, std::uint64_t nl, auto tag) CYF_RSIDE_INL {   
            const std::uint8_t* const ri = rf.idx[c];
            if (x) {
                if ((x & 0x1F) == 0x1F)
                    return;   
                const std::uint8_t* const kn = rf.kn[c];
                for (std::uint64_t a = b.attk & ~cm; a; a &= a - 1) {
                    const int s = ri[_tzcnt_u64(a)];
                    rput(s, mb[s], c, x, tag);
                }   
                for (int i = 0; i < 2; ++i) {
                    const int s = kn[i];
                    if (mb[s] == 0x03 && !cbb.test(Square(s)))
                        rput(s, std::uint8_t(0x03), c, x, tag);
                }
                for (int i = 2; i < 4; ++i) {
                    const int s = kn[i];
                    if (mb[s] == 0x23 && !cbb.test(Square(s)))
                        rput(s, std::uint8_t(0x23), c, x, tag);
                }
                std::uint64_t t = b.tg & ((kL & (_pdep_u64(rf.stepd[x], kL) * 0xFFull)) | (b.clo & (_pdep_u64(rf.slided[x], kL) * 0xFFull)));   
                for (; t; t &= t - 1) {
                    const int s = ri[_tzcnt_u64(t)];
                    rput(c, x, s, mb[s], tag);
                }
                if ((x & 0x1F) == 0x03) {
                    const int o = (x >> 5) ? 0 : 2;
                    for (int i = 0; i < 2; ++i) {
                        const int s = kn[o + i];
                        const std::uint8_t tc = mb[s];
                        if (tc && (tc & 0x1F) != 0x1F)
                            rput(c, x, s, tc, tag);
                    }
                }
            }
            else {   
                const unsigned a8 = nz8(b.sl & ~cm), t8 = nz8(b.clo & b.tg & ~cm), d8 = nz8(b.below & nl);
                for (unsigned ln = a8 & rot4(t8) & ~(d8 | rot4(d8)) & 0xFFu; ln; ln &= ln - 1) {
                    const int d = int(_tzcnt_u32(ln)), e = d ^ 4;
                    const int s = ri[d * 8 + int(_tzcnt_u64(b.clo >> (d * 8)))], t = ri[e * 8 + int(_tzcnt_u64(b.clo >> (e * 8)))];
                    rput(s, mb[s], t, mb[t], tag);
                }
            }
        };
        for (int j = 0; j < nd; ++j) {
            const int c = dsq[j];
            std::uint64_t cm = 0, no = 0, ne = 0;   
            for (int q = 0; q < nd; ++q) {
                if (q == j)
                    continue;
                const unsigned p = rf.pos[c][dsq[q]];
                const std::uint64_t b = p < 64 ? 1ull << p : 0ull;
                cm |= b;
                if (q < j) {
                    if (!dol[q])
                        no |= b;
                    if (!dcu[q])
                        ne |= b;
                }
            }
            const __m512i ix = _mm512_load_si512(rf.idx[c]);
            rside(rscan(_mm512_permutex2var_epi8(ol, ix, oh)), c, dol[j], mol, cm, no, std::true_type {});
            rside(rscan(_mm512_permutex2var_epi8(cl, ix, ch)), c, dcu[j], mcu, cm, ne, std::false_type {});
        }
    }
#endif
#if defined(CYF_PAIRROW)
    if constexpr (Hm) {   
        const Bitboard tgo = occ_old & ~kings_old, tgc = occ_cur & ~kings_cur;
        for (int c = 0; c < 2; ++c) {
            if (!flip[c])
                continue;
            tflip()[c] = true;   
            for (auto a = CYF_GSQ(tgo & Bitboard(ZERO)); a;) {   
                const Square from = a.pop();
                const std::uint8_t ao = cell_old(from);
                const Bitboard e = (g_cell_lut.step[ao] ? tb.step_eff[g_cell_lut.eslot[ao]][from] : slider_effect(ao, from, occ_old)) & tgo;
                if (e)
                    emit_hm(from, ao, e, std::true_type {}, rv, rn, c, mo[c]);
            }
            const Bitboard sl = pos.pieces(LANCE) | pos.pieces(BISHOP_HORSE) | pos.pieces(ROOK_DRAGON);
            for (auto a = CYF_GSQ(tgc & ~sl); a;) {   
                const Square from = a.pop();
                const std::uint8_t ac = cell_cur(from);
                const Bitboard e = tb.step_eff[g_cell_lut.eslot[ac]][from] & tgc;
                if (e)
                    emit_hm(from, ac, e, std::false_type {}, av, an, c, mc[c]);
            }
            for (auto a = CYF_GSQ(tgc & sl); a;) {   
                const Square from = a.pop();
                const std::uint8_t ac = cell_cur(from);
                const Bitboard e = slider_effect(ac, from, occ_cur) & tgc;
                if (e)
                    emit_hm(from, ac, e, std::false_type {}, av, an, c, mc[c]);
            }
        }
    }
#endif
    removed[0].n = rn[0];
    removed[1].n = rn[1];
    added[0].n = an[0];
    added[1].n = an[1];
    if (drops)
        list_drops().fetch_add(drops, std::memory_order_relaxed);   
}
inline void full_changes(const Position& pos, const Eval::DirtyPiece* const* plies, int nplies, List removed[2], List added[2], CYF_TPFE_ARG pf = {}) {   
    tflip()[0] = tflip()[1] = false;   
#if defined(CYF_PAIRROW)
    if (threat_hm) {
        full_changes_t<true>(pos, plies, nplies, removed, added, pf);
        CYF_DT_CHANGES(pos, plies, nplies, removed, added);
        CYF_EK_CHANGES(pos, plies, nplies, removed, added);
        CYF_PP_CHANGES(pos, plies, nplies, removed, added);   
        CYF_MH_CHANGES(pos, plies, nplies, removed, added);   
        return;
    }   
#endif
    full_changes_t<false>(pos, plies, nplies, removed, added, pf);
    CYF_DT_CHANGES(pos, plies, nplies, removed, added);   
    CYF_EK_CHANGES(pos, plies, nplies, removed, added);   
    CYF_PP_CHANGES(pos, plies, nplies, removed, added);   
    CYF_MH_CHANGES(pos, plies, nplies, removed, added);   
}
#if defined(CYF_PAIRROW)
template<bool Sorted>
inline void full_indices_hm(const Position& pos, List out[2]) {
    const Tables& tb = tables();
    const Bitboard occ = pos.pieces(), tg = occ & ~(pos.pieces(BLACK, KING) | pos.pieces(WHITE, KING));
    int n[2] = {0, 0};
    std::uint64_t drops = 0;
    const bool share = hm_flag(pos.square<KING>(BLACK), 0) == hm_flag(pos.square<KING>(WHITE), 1);
    for (int c = 0; c < (share ? 1 : 2); ++c) {
        const bool m = hm_flag(pos.square<KING>(Color(c)), c);
        for (Bitboard a = tg; a;) {
            const Square from = a.pop();
            const std::uint8_t ac = g_cell_lut.cell_of[pos.piece_on(from)];
            const int acls = (ac & 0x1F) - 1, aw = ac >> 5, f = m ? hm_flip(int(from)) : int(from);
            const std::int32_t (*const pb)[kClasses] = tb.pair_base[aw][acls];
            const int key = pattern_id(acls, aw), off = tb.from_offset[key][f], obias = tb.obias_tab[key][f];
            const std::uint8_t* const orow = reinterpret_cast<const std::uint8_t*>(&tb) + tb.orow_off[key][f];
            Bitboard t = (is_step(acls) ? tb.step_eff[g_cell_lut.eslot[ac]][from] : slider_effect(ac, from, occ)) & tg;
            while (t) {
                const Square to = t.pop();
                const std::uint8_t tc = g_cell_lut.cell_of[pos.piece_on(to)];
                const int base = pb[tc >> 5][(tc & 0x1F) - 1];
                if (base < 0)
                    continue;
                const std::uint32_t i0 = std::uint32_t(base + off + orow[(m ? hm_flip(int(to)) : int(to)) + obias]);
#if CYF_OSK_ON
                if (share) {
                    if (n[0] < kMaxActive CYF_OSK_CAP(n)) {
                        out[0].v[n[0]++] = i0;
                        out[1].v[n[1]++] = i0 ^ 1u;
                        CYF_OSK_PAIR(n, aw, tc >> 5);
                    }
                    else
                        drops += 2;
                }   
                else if (n[c] < kMaxActive) {
                    out[c].v[n[c]] = i0 ^ std::uint32_t(c);
                    n[c] += CYF_OSK_VIEW(aw, tc >> 5, c);
                }   
#else
                if (share) {
                    if (n[0] < kMaxActive) {
                        out[0].v[n[0]++] = i0;
                        out[1].v[n[1]++] = i0 ^ 1u;
                    }
                    else
                        drops += 2;
                }
                else if (n[c] < kMaxActive)
                    out[c].v[n[c]++] = i0 ^ std::uint32_t(c);
#endif
                else
                    ++drops;
            }
        }
    }
    out[0].n = n[0];
    out[1].n = n[1];
    if constexpr (Sorted)
        for (int c = 0; c < 2; ++c)
            std::sort(out[c].v, out[c].v + out[c].n);
    if (drops)
        list_drops().fetch_add(drops, std::memory_order_relaxed);
}
#endif
template<bool Sorted>
inline void full_indices(const Position& pos, List out[2]) {
#if defined(CYF_PAIRROW)
    if (threat_hm) {
        full_indices_hm<Sorted>(pos, out);
        CYF_DT_APPEND(pos, out);
        CYF_EK_APPEND(pos, out);
        CYF_PP_APPEND(pos, out);   
        CYF_MH_APPEND(pos, out);   
        return;
    }   
#endif
    const Tables& tb = tables();
    const Bitboard occ = pos.pieces(), tg = occ & ~(pos.pieces(BLACK, KING) | pos.pieces(WHITE, KING));
    int n[2] = {0, 0};
    std::uint64_t drops = 0;
    Bitboard a = tg;
#if defined(CYF_PAIRROW)
    while (a) {
        const Square from = a.pop();
        const std::uint8_t ac = g_cell_lut.cell_of[pos.piece_on(from)];
        const int acls = (ac & 0x1F) - 1, aw = ac >> 5;
        const bool step = is_step(acls);
        const std::int32_t (*const pb)[kClasses] = tb.pair_base[aw][acls];
        const int key = pattern_id(acls, aw), off = tb.from_offset[key][int(from)], obias = tb.obias_tab[key][int(from)];
        const std::uint8_t* const orow = reinterpret_cast<const std::uint8_t*>(&tb) + tb.orow_off[key][int(from)];
        Bitboard t = (step ? tb.step_eff[g_cell_lut.eslot[ac]][from] : slider_effect(ac, from, occ)) & tg;   
        while (t) {
            const Square to = t.pop();
            const std::uint8_t tc = g_cell_lut.cell_of[pos.piece_on(to)];
            const int tcls = (tc & 0x1F) - 1, tw = tc >> 5;
            const int base = pb[tw][tcls];
            if (base < 0)
                continue;
#if CYF_OSK_ON
            if (n[0] < kMaxActive CYF_OSK_CAP(n)) {
                const std::uint32_t i0 = std::uint32_t(base + off + orow[int(to) + obias]);
                out[0].v[n[0]++] = i0;
                out[1].v[n[1]++] = i0 ^ 1u;
                CYF_OSK_PAIR(n, aw, tw);
            }   
#else
            if (n[0] < kMaxActive) {
                const std::uint32_t i0 = std::uint32_t(base + off + orow[int(to) + obias]);
                out[0].v[n[0]++] = i0;
                out[1].v[n[1]++] = i0 ^ 1u;
            }
#endif
            else
                drops += 2;
        }
    }
#else
    while (a) {
        const Square from = a.pop();
        const std::uint8_t ac = g_cell_lut.cell_of[pos.piece_on(from)];
        const int acls = (ac & 0x1F) - 1, aw = ac >> 5;
        const bool step = is_step(acls);
        const std::int32_t (*pb[2])[kClasses];
        const std::uint8_t* orow[2];
        int obias[2], off[2];
        for (int c = 0; c < 2; ++c) {   
            const int as = aw != c, fn = c ? 80 - int(from) : int(from);
            pb[c] = tb.pair_base[as][acls];
            {
                const int key = pattern_id(acls, as);
                off[c] = tb.from_offset[key][fn];
                orow[c] = reinterpret_cast<const std::uint8_t*>(&tb) + tb.orow_off[key][fn];
                obias[c] = tb.obias_tab[key][fn];
            }   
        }
        Bitboard t = (step ? tb.step_eff[g_cell_lut.eslot[ac]][from] : slider_effect(ac, from, occ)) & tg;   
        while (t) {
            const Square to = t.pop();
            const std::uint8_t tc = g_cell_lut.cell_of[pos.piece_on(to)];
            const int tcls = (tc & 0x1F) - 1, tw = tc >> 5;
            for (int c = 0; c < 2; ++c) {
                const int base = pb[c][tw != c][tcls];
                if (base < 0)
                    continue;
                const int to_n = c ? 80 - int(to) : int(to);
                if (n[c] < kMaxActive)
                    out[c].v[n[c]++] = std::uint32_t(base + off[c] + orow[c][to_n + obias[c]]);
                else
                    ++drops;
            }
        }
    }
#endif
    out[0].n = n[0];
    out[1].n = n[1];
    if constexpr (Sorted)
        for (int c = 0; c < 2; ++c)
            std::sort(out[c].v, out[c].v + out[c].n);
    CYF_EK_APPEND(pos, out);   
    CYF_DT_APPEND(pos, out);   
    CYF_PP_APPEND(pos, out);   
    CYF_MH_APPEND(pos, out);   
    if (drops)
        list_drops().fetch_add(drops, std::memory_order_relaxed);   
}
inline bool fboard_affected(const FBoard& x, const FBoard& y, bool mask[81]) {
    bool any = false;
    for (int s = 0; s < 81; ++s)
        mask[s] = false;
    static const std::int8_t K8[8][2] = {{-1, -1}, {0, -1}, {1, -1}, {-1, 0}, {1, 0}, {-1, 1}, {0, 1}, {1, 1}};
    static const std::int8_t KN[4][2] = {{-1, -2}, {1, -2}, {-1, 2}, {1, 2}};
    for (int s = 0; s < 81; ++s) {
        if (x.c[s] == y.c[s])
            continue;
        any = true;
        mask[s] = true;
        const int f0 = s / 9, r0 = s % 9;
        for (const auto& d : KN) {
            const int f = f0 + d[0], r = r0 + d[1];
            if (f >= 0 && f < 9 && r >= 0 && r < 9)
                mask[f * 9 + r] = true;
        }
        for (const auto& d : K8)
            for (const FBoard* b : {&x, &y})
                for (int f = f0 + d[0], r = r0 + d[1]; f >= 0 && f < 9 && r >= 0 && r < 9; f += d[0], r += d[1])
                    if (b->c[f * 9 + r]) {
                        mask[f * 9 + r] = true;
                        break;
                    }
    }
    return any;
}
#else   
inline const bool* tflip() {
    static constexpr bool f[2] = {false, false};
    return f;
}
#endif

inline const std::vector<int>& startpos_golden() {
    static const std::vector<int> g = {1315, 1316, 1399, 1400, 5215, 5381, 10643, 10746,
                                       19015, 19016, 19099, 19100, 24672, 25162, 31045, 31148};
    return g;
}


struct Fast {
    std::int8_t cls_of_piece[PIECE_NB];        
    std::uint8_t rev_attack[PIECE_NB][24];     
    const Bitboard* step_eff[PIECE_NB];        
    Bitboard step_reach[SQ_NB];                
    Piece piece_of_plane[18];                  
};
inline const Fast& fast() {
    static const Fast f = [] {
        Fast t {};
        for (int p = 0; p < PIECE_NB; ++p) {
            const Piece pc = Piece(p);
            const PieceType pt = type_of(pc);
            const int cls = (pt == NO_PIECE_TYPE || pt == KING || pt == QUEEN) ? -1 : class_of(pt);
            t.cls_of_piece[p] = std::int8_t(cls);
            t.step_eff[p] = nullptr;
            if (cls >= 0 && is_step(cls)) {
                const Color c = color_of(pc);
                switch (cls) {
                case 0 :
                    t.step_eff[p] = &BB_Table::PawnEffectBB[0][c];
                    break;
                case 2 :
                    t.step_eff[p] = &BB_Table::KnightEffectBB[0][c];
                    break;
                case 3 :
                    t.step_eff[p] = &BB_Table::SilverEffectBB[0][c];
                    break;
                default :
                    t.step_eff[p] = &BB_Table::GoldEffectBB[0][c];
                    break;
                }
                constexpr int kCentre = 4 * 9 + 4;
                Bitboard eff = step_effect(cls, c, Square(kCentre));
                while (eff) {
                    const Square to = eff.pop();
                    t.rev_attack[p][int(to) - kCentre + 11] = 1;
                }
            }
        }
        for (int s = 0; s < SQ_NB; ++s)
            t.step_reach[s] = kingEffect(Square(s)) | knightEffect(BLACK, Square(s)) | knightEffect(WHITE, Square(s));
        static constexpr PieceType kTypeOfPlane[9] = {PAWN, LANCE, KNIGHT, SILVER, GOLD, BISHOP, HORSE, ROOK, DRAGON};
        for (int plane = 0; plane < 18; ++plane)
            t.piece_of_plane[plane] = Piece(int(kTypeOfPlane[plane / 2]) + ((plane & 1) ? int(PIECE_WHITE) : 0));
        return t;
    }();
    return f;
}

inline void emit2(const Tables& t, const Fast& f, Piece ap, Piece tp, int from, int to, List* out) {
    const int ac = f.cls_of_piece[ap], tc = f.cls_of_piece[tp];
    const int aw = ap >> 4, tw = tp >> 4;   
    const int slot_b = (aw ? 4 : 0) + kStepSlot[ac];
    out[BLACK].push(t.pair_base[aw][ac][tw][tc] + t.step_from_offset[slot_b][from] + t.step_order[slot_b][from][to - from + 11]);
    const int as = aw ^ 1, ds = tw ^ 1;
    const int slot_w = (as ? 4 : 0) + kStepSlot[ac];
    const int fn = 80 - from;
    out[WHITE].push(t.pair_base[as][ac][ds][tc] + t.step_from_offset[slot_w][fn] + t.step_order[slot_w][fn][from - to + 11]);
}
inline void emit1(const Tables& t, const Fast& f, Piece ap, Piece tp, int from, int to, Color perspective, List& out) {
    const int ac = f.cls_of_piece[ap], tc = f.cls_of_piece[tp];
    const int pw = perspective == WHITE;
    const int as = (ap >> 4) ^ pw, ds = (tp >> 4) ^ pw;
    const int slot = (as ? 4 : 0) + kStepSlot[ac];
    const int fn = pw ? 80 - from : from;
    const int d = pw ? from - to + 11 : to - from + 11;
    out.push(t.pair_base[as][ac][ds][tc] + t.step_from_offset[slot][fn] + t.step_order[slot][fn][d]);
}

struct ChangedSq {
    Square sq[6];
    Piece before[6], after[6];
    int n = 0;
    int find(Square s) const {
        for (int i = 0; i < n; ++i)
            if (sq[i] == s)
                return i;
        return -1;
    }
    int add(const Position& pos, Square s) {
        const int i = find(s);
        if (i >= 0)
            return i;
        sq[n] = s;
        after[n] = pos.piece_on(s);
        before[n] = after[n];
        return n++;
    }
};

inline bool bona_square(const Fast& f, int bp, Square& sq, Piece& pc) {
    if (bp < int(Eval::fe_hand_end) || bp >= int(Eval::f_king))
        return false;
    const int idx = bp - int(Eval::fe_hand_end);
    sq = Square(idx % 81);
    pc = f.piece_of_plane[idx / 81];
    return true;
}

inline void collect_changed_pieces(const Fast& f, const Position& pos, const Eval::DirtyPiece* const* plies, int nplies, ChangedSq& ch) {
    ch.n = 0;
    for (int k = nplies - 1; k >= 0; --k) {
        const Eval::DirtyPiece* dp = plies[k];
        for (int i = 0; i < dp->dirty_num; ++i) {
            Square s;
            Piece pc;
            if (bona_square(f, int(dp->changed_piece[i].new_piece.fb), s, pc)) {
                const int j = ch.add(pos, s);
                ch.before[j] = NO_PIECE;
            }
        }
        for (int i = 0; i < dp->dirty_num; ++i) {
            Square s;
            Piece pc;
            if (bona_square(f, int(dp->changed_piece[i].old_piece.fb), s, pc)) {
                const int j = ch.add(pos, s);
                ch.before[j] = pc;
            }
        }
    }
}

inline void changed_indices(const Position& pos, const Eval::DirtyPiece* const* plies, int nplies, List removed[2], List added[2]) {
    const Tables& t = tables();
    const Fast& f = fast();
#if defined(CYF_THREAT_SUBPROF)
    auto& ep = enum_prof();
    const std::uint64_t t0 = __rdtsc();
#endif
    ChangedSq ch;
    collect_changed_pieces(f, pos, plies, nplies, ch);
#if defined(CYF_THREAT_SUBPROF)
    const std::uint64_t t1 = __rdtsc();
    ep.collect_cyc += t1 - t0;
    ep.changed_sq += std::uint64_t(ch.n);
#endif
    if (ch.n == 0)
        return;
    const Bitboard kings = pos.pieces(BLACK, KING) | pos.pieces(WHITE, KING);
    const Bitboard nonking_now = pos.pieces() ^ kings;
    Bitboard chmask(ZERO);
    for (int i = 0; i < ch.n; ++i)
        chmask |= Bitboard(ch.sq[i]);
    Bitboard nonking_before = chmask.andnot(nonking_now);
    for (int i = 0; i < ch.n; ++i)
        if (f.cls_of_piece[ch.before[i]] >= 0)
            nonking_before |= Bitboard(ch.sq[i]);
    for (int i = 0; i < ch.n; ++i) {
        const Square s = ch.sq[i];
        const Piece bp = ch.before[i], ap = ch.after[i];
        const int btc = f.cls_of_piece[bp], atc = f.cls_of_piece[ap];
        if (btc >= 0 || atc >= 0) {
            Bitboard cand = chmask.andnot(f.step_reach[s] & nonking_now);
            while (cand) {
                const Square sp = cand.pop();
                const Piece p = pos.piece_on(sp);
#if defined(CYF_THREAT_SUBPROF)
                ++ep.cand;
#endif
                if (!f.rev_attack[p][int(s) - int(sp) + 11])
                    continue;
                if (btc >= 0)
                    emit2(t, f, p, bp, sp, s, removed);
                if (atc >= 0)
                    emit2(t, f, p, ap, sp, s, added);
            }
        }
        if (const Bitboard* eff = f.step_eff[bp]) {
            Bitboard tg = eff[2 * int(s)] & nonking_before;
            while (tg) {
                const Square to = tg.pop();
                const int j = ch.find(to);
                emit2(t, f, bp, j >= 0 ? ch.before[j] : pos.piece_on(to), s, to, removed);
            }
        }
        if (const Bitboard* eff = f.step_eff[ap]) {
            Bitboard tg = eff[2 * int(s)] & nonking_now;
            while (tg) {
                const Square to = tg.pop();
                emit2(t, f, ap, pos.piece_on(to), s, to, added);
            }
        }
    }
#if defined(CYF_THREAT_SUBPROF)
    ep.enum_cyc += __rdtsc() - t1;
#endif
}

#if defined(CYF_THREAT_ENUM_V8)
struct NbTable {
    alignas(16) std::uint8_t sq[SQ_NB][16];       
    alignas(64) std::uint32_t amask[SQ_NB][16];   
    std::uint8_t n[SQ_NB];
};
inline const NbTable& nb_table() {
    static const NbTable t = [] {
        NbTable nt {};
        const Fast& f = fast();
        for (int s = 0; s < SQ_NB; ++s) {
            int k = 0;
            Bitboard r = f.step_reach[s];
            while (r) {
                const Square sp = r.pop();
                nt.sq[s][k] = std::uint8_t(sp);
                std::uint32_t m = 0;
                for (int p = 0; p < 32; ++p)
                    if (p < PIECE_NB && f.rev_attack[p][s - int(sp) + 11])
                        m |= 1u << p;
                nt.amask[s][k] = m;
                ++k;
            }
            nt.n[s] = std::uint8_t(k);
            for (; k < 16; ++k) {
                nt.sq[s][k] = std::uint8_t(SQ_NB);
                nt.amask[s][k] = 0;
            }
        }
        return nt;
    }();
    return t;
}
inline void changed_indices_v8(const Position& pos, const Eval::DirtyPiece* const* plies, int nplies, List removed[2], List added[2]) {
    const Tables& t = tables();
    const Fast& f = fast();
    const NbTable& nt = nb_table();
    ChangedSq ch;
    collect_changed_pieces(f, pos, plies, nplies, ch);
    if (ch.n == 0)
        return;
    const Bitboard kings = pos.pieces(BLACK, KING) | pos.pieces(WHITE, KING);
    const Bitboard nonking_now = pos.pieces() ^ kings;
    Bitboard chmask(ZERO);
    for (int i = 0; i < ch.n; ++i)
        chmask |= Bitboard(ch.sq[i]);
    Bitboard nonking_before = chmask.andnot(nonking_now);
    for (int i = 0; i < ch.n; ++i)
        if (f.cls_of_piece[ch.before[i]] >= 0)
            nonking_before |= Bitboard(ch.sq[i]);
    const std::uint8_t* board = reinterpret_cast<const std::uint8_t*>(pos.piece_array().data());
    static_assert(sizeof(Piece) == 1);
    const __m512i b_lo = _mm512_loadu_si512(board);                                        
    const __m512i b_hi = _mm512_maskz_loadu_epi8((__mmask64(1) << (SQ_NB + 1 - 64)) - 1, board + 64);   
    const __m512i one = _mm512_set1_epi32(1);
    for (int i = 0; i < ch.n; ++i) {
        const Square s = ch.sq[i];
        const Piece bp = ch.before[i], ap = ch.after[i];
        const int btc = f.cls_of_piece[bp], atc = f.cls_of_piece[ap];
        if (btc >= 0 || atc >= 0) {
            const __m512i idx = _mm512_castsi128_si512(_mm_load_si128(reinterpret_cast<const __m128i*>(nt.sq[s])));
            const __m512i occ = _mm512_cvtepu8_epi32(_mm512_castsi512_si128(_mm512_permutex2var_epi8(b_lo, idx, b_hi)));
            const __m512i hit = _mm512_srlv_epi32(_mm512_load_si512(nt.amask[s]), occ);
            std::uint32_t lanes = _mm512_test_epi32_mask(hit, one);   
            while (lanes) {
                const int j = __builtin_ctz(lanes);
                lanes &= lanes - 1;
                const Square sp = Square(nt.sq[s][j]);
                if (chmask.test(sp))
                    continue;   
                const Piece p = Piece(board[sp]);
                if (btc >= 0)
                    emit2(t, f, p, bp, sp, s, removed);
                if (atc >= 0)
                    emit2(t, f, p, ap, sp, s, added);
            }
        }
        if (const Bitboard* eff = f.step_eff[bp]) {
            Bitboard tg = eff[2 * int(s)] & nonking_before;
            while (tg) {
                const Square to = tg.pop();
                const int j = ch.find(to);
                emit2(t, f, bp, j >= 0 ? ch.before[j] : pos.piece_on(to), s, to, removed);
            }
        }
        if (const Bitboard* eff = f.step_eff[ap]) {
            Bitboard tg = eff[2 * int(s)] & nonking_now;
            while (tg) {
                const Square to = tg.pop();
                emit2(t, f, ap, pos.piece_on(to), s, to, added);
            }
        }
    }
}
#endif

inline void all_indices(const Position& pos, Color perspective, List& out) {
    const Tables& t = tables();
    const Fast& f = fast();
    out.n = 0;
#if defined(CYF_THREAT_SUBPROF)
    auto& ep = enum_prof();
    const std::uint64_t t0 = __rdtsc();
#endif
    const Bitboard nonking = pos.pieces() ^ (pos.pieces(BLACK, KING) | pos.pieces(WHITE, KING));
    for (Color c : {BLACK, WHITE}) {
        Bitboard steppers = pos.pieces(c, PAWN) | pos.pieces(c, KNIGHT) | pos.pieces(c, SILVER) | pos.pieces(c, GOLDS);
        while (steppers) {
            const Square s = steppers.pop();
            const Piece ap = pos.piece_on(s);
            Bitboard tg = f.step_eff[ap][2 * int(s)] & nonking;
            while (tg) {
                const Square to = tg.pop();
                emit1(t, f, ap, pos.piece_on(to), s, to, perspective, out);
            }
        }
    }
#if defined(CYF_THREAT_SUBPROF)
    const std::uint64_t t1 = __rdtsc();
#endif
    std::sort(out.v, out.v + out.n);
#if defined(CYF_THREAT_SUBPROF)
    ep.full_enum_cyc += t1 - t0;
    ep.full_sort_cyc += __rdtsc() - t1;
    ++ep.full_n;
#endif
}


}  
}  
}  
}  
