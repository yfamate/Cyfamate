#pragma once
#include <atomic>
#include <cctype>
#include <cerrno>
#include <cstdlib>
#include <memory>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <deque>
#include <fstream>
#include <iostream>
#include <mutex>
#include <sstream>
#include <streambuf>
#include <string>
#include <thread>
#include <vector>
#if defined(_WIN32)
#include <windows.h>
#else
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#if defined(__linux__)
#include <signal.h>
#include <sys/prctl.h>
#endif
#endif

namespace CyfCsa {

#if defined(_WIN32)
typedef UINT_PTR sock_t;
static const sock_t BAD_SOCK = (sock_t) (~0);
struct WsApi {
    HMODULE dll = nullptr;
    int(WINAPI* WSAStartup_)(WORD, void*) = nullptr;
    sock_t(WINAPI* socket_)(int, int, int) = nullptr;
    int(WINAPI* connect_)(sock_t, const void*, int) = nullptr;
    int(WINAPI* send_)(sock_t, const char*, int, int) = nullptr;
    int(WINAPI* recv_)(sock_t, char*, int, int) = nullptr;
    int(WINAPI* closesocket_)(sock_t) = nullptr;
    int(WINAPI* setsockopt_)(sock_t, int, int, const char*, int) = nullptr;
    void*(WINAPI* gethostbyname_)(const char*) = nullptr;
    unsigned short(WINAPI* htons_)(unsigned short) = nullptr;
    int(WINAPI* lasterr_)() = nullptr;   
    bool load() {
        if (dll)
            return true;
        dll = LoadLibraryA("ws2_32.dll");
        if (!dll)
            return false;
        WSAStartup_ = (decltype(WSAStartup_)) GetProcAddress(dll, "WSAStartup");
        socket_ = (decltype(socket_)) GetProcAddress(dll, "socket");
        connect_ = (decltype(connect_)) GetProcAddress(dll, "connect");
        send_ = (decltype(send_)) GetProcAddress(dll, "send");
        recv_ = (decltype(recv_)) GetProcAddress(dll, "recv");
        closesocket_ = (decltype(closesocket_)) GetProcAddress(dll, "closesocket");
        setsockopt_ = (decltype(setsockopt_)) GetProcAddress(dll, "setsockopt");
        gethostbyname_ = (decltype(gethostbyname_)) GetProcAddress(dll, "gethostbyname");
        htons_ = (decltype(htons_)) GetProcAddress(dll, "htons");
        lasterr_ = (decltype(lasterr_)) GetProcAddress(dll, "WSAGetLastError");
        if (!WSAStartup_ || !socket_ || !connect_ || !send_ || !recv_ || !closesocket_ || !gethostbyname_ || !htons_)
            return false;
        char wsa[512];
        return WSAStartup_(MAKEWORD(2, 2), wsa) == 0;
    }
};
static WsApi& ws() {
    static WsApi w;
    return w;
}
struct HostEnt {
    char* h_name;
    char** h_aliases;
    short h_addrtype;
    short h_length;
    char** h_addr_list;
};
struct SockAddrIn {
    short sin_family;
    unsigned short sin_port;
    unsigned char sin_addr[4];
    char sin_zero[8];
};
#else
typedef int sock_t;
static const sock_t BAD_SOCK = -1;
#endif

static sock_t sock_connect(const std::string& host, int port, std::string& err) {
#if defined(_WIN32)
    if (!ws().load()) {
        err = "ws2_32.dll load / WSAStartup failed";
        return BAD_SOCK;
    }
    HostEnt* he = (HostEnt*) ws().gethostbyname_(host.c_str());
    if (!he || !he->h_addr_list || !he->h_addr_list[0]) {
        err = "host not found: " + host;
        return BAD_SOCK;
    }
    sock_t s = ws().socket_(2 , 1 , 6 );
    if (s == BAD_SOCK) {
        err = "socket() failed";
        return BAD_SOCK;
    }
    SockAddrIn a {};
    a.sin_family = 2;
    a.sin_port = ws().htons_((unsigned short) port);
    std::memcpy(a.sin_addr, he->h_addr_list[0], 4);
    if (ws().connect_(s, &a, sizeof(a)) != 0) {
        ws().closesocket_(s);
        err = "connect failed";
        return BAD_SOCK;
    }
    if (ws().setsockopt_) {
        int one = 1;
        ws().setsockopt_(s, 6 , 1 , (const char*) &one, sizeof(one));
        ws().setsockopt_(s, 0xffff , 8 , (const char*) &one, sizeof(one));   
    }
    return s;
#else
    addrinfo hints {}, *res = nullptr;
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host.c_str(), std::to_string(port).c_str(), &hints, &res) != 0 || !res) {
        err = "host not found: " + host;
        return BAD_SOCK;
    }
    sock_t s = BAD_SOCK;
    for (addrinfo* p = res; p; p = p->ai_next) {
        s = ::socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (s < 0)
            continue;
        if (::connect(s, p->ai_addr, p->ai_addrlen) == 0)
            break;
        ::close(s);
        s = BAD_SOCK;
    }
    freeaddrinfo(res);
    if (s == BAD_SOCK) {
        err = "connect failed";
        return BAD_SOCK;
    }
    int one = 1;
    setsockopt(s, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));
    setsockopt(s, SOL_SOCKET, SO_KEEPALIVE, &one, sizeof(one));   
    return s;
#endif
}
static int sock_err();
static bool sock_send_all(sock_t s, const std::string& data) {
    size_t off = 0;
    while (off < data.size()) {
#if defined(_WIN32)
        int n = ws().send_(s, data.data() + off, (int) (data.size() - off), 0);
#else
        ssize_t n = ::send(s, data.data() + off, data.size() - off, MSG_NOSIGNAL);
#endif
        if (n <= 0) {
            std::fprintf(stderr, "cyfcsa: send n=%d err=%d\n", (int) n, sock_err());   
            return false;
        }
        off += (size_t) n;
    }
    return true;
}
static int sock_err() {   
#if defined(_WIN32)
    return ws().lasterr_ ? ws().lasterr_() : -1;
#else
    return errno;
#endif
}
static int sock_recv(sock_t s, char* buf, int len) {
#if defined(_WIN32)
    return ws().recv_(s, buf, len, 0);
#else
    return (int) ::recv(s, buf, (size_t) len, 0);
#endif
}
static void sock_close(sock_t s) {
    if (s == BAD_SOCK)
        return;
#if defined(_WIN32)
    ws().closesocket_(s);
#else
    ::shutdown(s, SHUT_RDWR);
    ::close(s);
#endif
}

struct Event {
    int src;
    std::string line;
};   
class EventQueue {
    std::mutex m;
    std::condition_variable cv;
    std::deque<Event> q;

   public:
    void push(int src, const std::string& l) {
        {
            std::lock_guard<std::mutex> g(m);
            q.push_back({src, l});
        }
        cv.notify_all();
    }
    bool pop(Event& e, int timeout_ms) {
        std::unique_lock<std::mutex> g(m);
        if (!cv.wait_for(g, std::chrono::milliseconds(timeout_ms), [&] { return !q.empty(); }))
            return false;
        e = q.front();
        q.pop_front();
        return true;
    }
    void clear_src(int src) {
        std::lock_guard<std::mutex> g(m);
        for (auto it = q.begin(); it != q.end();)
            it = (it->src == src) ? q.erase(it) : it + 1;
    }
};

class PipeInBuf: public std::streambuf {
    std::mutex m;
    std::condition_variable cv;
    std::string buf;
    bool closed = false;
    char ch = 0;

   protected:
    int_type underflow() override {
        std::unique_lock<std::mutex> g(m);
        cv.wait(g, [&] { return !buf.empty() || closed; });
        if (buf.empty())
            return traits_type::eof();
        ch = buf[0];
        buf.erase(0, 1);
        setg(&ch, &ch, &ch + 1);
        return traits_type::to_int_type(ch);
    }

   public:
    void write_line(const std::string& l) {
        {
            std::lock_guard<std::mutex> g(m);
            buf += l;
            buf += '\n';
        }
        cv.notify_all();
    }
    void close() {
        {
            std::lock_guard<std::mutex> g(m);
            closed = true;
        }
        cv.notify_all();
    }
};
class TeeOutBuf: public std::streambuf {
    std::streambuf* orig;
    EventQueue* q;
    std::string line;
    std::mutex m;
    std::ofstream* log;

   protected:
    int_type overflow(int_type c) override {
        if (c == traits_type::eof())
            return 0;
        std::lock_guard<std::mutex> g(m);
        if (orig)
            orig->sputc((char) c);
        if (c == '\n') {
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            q->push(1, line);
            if (log && log->good()) {
                *log << "< " << line << '\n';
            }
            line.clear();
        }
        else
            line.push_back((char) c);
        return c;
    }
    int sync() override {
        std::lock_guard<std::mutex> g(m);
        if (orig)
            orig->pubsync();
        if (log)
            log->flush();
        return 0;
    }

   public:
    TeeOutBuf(std::streambuf* o, EventQueue* eq, std::ofstream* lg) :
        orig(o),
        q(eq),
        log(lg) { }
};

static const char* CSA_PT[] = {"FU", "KY", "KE", "GI", "KI", "KA", "HI", "OU", "TO", "NY", "NK", "NG", "UM", "RY"};
static const char* SFEN_PT[] = {"P", "L", "N", "S", "G", "B", "R", "K", "+P", "+L", "+N", "+S", "+B", "+R"};
static int pt_index(const std::string& c) {
    for (int i = 0; i < 14; ++i)
        if (c == CSA_PT[i])
            return i;
    return -1;
}
static int promote_pt(int i) { return i <= 2 ? i + 8 : i == 3 ? 11
                                                 : i == 5     ? 12
                                                 : i == 6     ? 13
                                                              : i; }
static int unpromote_pt(int i) { return i == 8 ? 0 : i == 9 ? 1
                                               : i == 10    ? 2
                                               : i == 11    ? 3
                                               : i == 12    ? 5
                                               : i == 13    ? 6
                                                            : i; }
struct Board {
    int sq[10][10];        
    int hand[2][7];        
    int side = 0;          
    int al = -1;           
    void clear() {
        std::memset(sq, 0, sizeof(sq));
        std::memset(hand, 0, sizeof(hand));
        side = 0;
        al = -1;
    }
    void hirate() {
        clear();
        const char* back[9] = {"KY", "KE", "GI", "KI", "OU", "KI", "GI", "KE", "KY"};
        for (int f = 1; f <= 9; ++f) {
            sq[f][1] = -(pt_index(back[9 - f]) + 1);
            sq[f][9] = pt_index(back[9 - f]) + 1;
            sq[f][3] = -1;
            sq[f][7] = 1;
        }
        sq[8][2] = -(pt_index("HI") + 1);
        sq[2][2] = -(pt_index("KA") + 1);
        sq[2][8] = pt_index("HI") + 1;
        sq[8][8] = pt_index("KA") + 1;
    }
    bool row(int rank, const std::string& body) {
        for (int i = 0; i < 9; ++i) {
            if (size_t(i) * 3 >= body.size()) {
                sq[9 - i][rank] = 0;
                continue;
            }
            std::string c = body.substr(i * 3, 3);
            int f = 9 - i;
            if (c == " * " || c.size() < 3) {
                sq[f][rank] = 0;
                continue;
            }
            int p = pt_index(c.substr(1, 2));
            if (p < 0)
                return false;
            sq[f][rank] = (c[0] == '+' ? 1 : -1) * (p + 1);
        }
        return true;
    }
    void hands(const std::string& l) {
        int col = l[1] == '+' ? 0 : 1;
        for (size_t i = 2; i + 4 <= l.size(); i += 4) {
            std::string pc = l.substr(i + 2, 2);
            int f = l[i] - '0', r = l[i + 1] - '0';
            if (pc == "AL") {
                if (f == 0 && r == 0)
                    al = col;
                continue;
            }
            int p = pt_index(pc);
            if (p < 0)
                continue;
            if (f >= 1 && f <= 9 && r >= 1 && r <= 9)
                sq[f][r] = (col == 0 ? 1 : -1) * (p + 1);
            else if (f == 0 && r == 0 && p != 7)
                hand[col][unpromote_pt(p)]++;
        }
    }
    static bool has_placement(const std::string& l) {
        for (size_t i = 2; i + 4 <= l.size(); i += 4)
            if (l[i] != '0' || l[i + 1] != '0')
                return true;
        return false;
    }
    void fill_al() {
        if (al < 0)
            return;
        const int total[7] = {18, 4, 4, 4, 4, 2, 2};
        int used[7] = {0};
        for (int f = 1; f <= 9; ++f)
            for (int r = 1; r <= 9; ++r)
                if (sq[f][r] && std::abs(sq[f][r]) - 1 != 7)
                    used[unpromote_pt(std::abs(sq[f][r]) - 1)]++;
        for (int k = 0; k < 7; ++k) {
            int rest = total[k] - used[k] - hand[0][k] - hand[1][k];
            if (rest > 0)
                hand[al][k] += rest;
        }
        al = -1;
    }
    std::string sfen() const {
        std::string s;
        for (int r = 1; r <= 9; ++r) {
            int empty = 0;
            for (int f = 9; f >= 1; --f) {
                int v = sq[f][r];
                if (!v) {
                    ++empty;
                    continue;
                }
                if (empty) {
                    s += std::to_string(empty);
                    empty = 0;
                }
                std::string p = SFEN_PT[std::abs(v) - 1];
                if (v < 0)
                    for (auto& ch : p)
                        ch = (char) std::tolower(ch);
                s += p;
            }
            if (empty)
                s += std::to_string(empty);
            if (r < 9)
                s += '/';
        }
        s += side == 0 ? " b " : " w ";
        std::string h;
        const int order[7] = {6, 5, 4, 3, 2, 1, 0};   
        for (int col = 0; col < 2; ++col)
            for (int k : order) {
                int n = hand[col][k];
                if (!n)
                    continue;
                if (n > 1)
                    h += std::to_string(n);
                std::string p = SFEN_PT[k];
                if (col == 1)
                    for (auto& ch : p)
                        ch = (char) std::tolower(ch);
                h += p;
            }
        s += h.empty() ? "-" : h;
        s += " 1";
        return s;
    }
    std::string csa() const {
        std::string o;
        for (int r = 1; r <= 9; ++r) {
            o += "P" + std::to_string(r);
            for (int f = 9; f >= 1; --f) {
                int v = sq[f][r];
                o += v ? std::string(v > 0 ? "+" : "-") + CSA_PT[std::abs(v) - 1] : std::string(" * ");
            }
            o += "\n";
        }
        for (int col = 0; col < 2; ++col) {
            o += col ? "P-" : "P+";
            for (int k = 6; k >= 0; --k)
                for (int n = 0; n < hand[col][k]; ++n)
                    o += std::string("00") + CSA_PT[k];
            o += "\n";
        }
        o += side == 0 ? "+\n" : "-\n";
        return o;
    }
    std::string apply_csa(const std::string& m) {
        if (m.size() < 7)
            return "";
        int col = m[0] == '+' ? 0 : 1;
        int ff = m[1] - '0', fr = m[2] - '0', tf = m[3] - '0', tr = m[4] - '0';
        int p = pt_index(m.substr(5, 2));
        if (p < 0 || tf < 1 || tf > 9 || tr < 1 || tr > 9)
            return "";
        if (ff != 0 && (ff < 1 || ff > 9 || fr < 1 || fr > 9))
            return "";
        if (std::abs(sq[tf][tr]) - 1 == 7)
            return "";
        std::string usi;
        auto sqs = [](int f, int r) { return std::to_string(f) + (char) ('a' + r - 1); };
        if (ff == 0) {
            if (p > 6 || hand[col][p] <= 0)
                return "";
            hand[col][p]--;
            sq[tf][tr] = (col == 0 ? 1 : -1) * (p + 1);
            usi = std::string(SFEN_PT[p]) + "*" + sqs(tf, tr);
        }
        else {
            int from = sq[ff][fr];
            if (!from)
                return "";
            int fromPt = std::abs(from) - 1;
            bool promo = (fromPt != p) && (promote_pt(fromPt) == p);
            int cap = sq[tf][tr];
            if (cap)
                hand[col][unpromote_pt(std::abs(cap) - 1)]++;
            sq[ff][fr] = 0;
            sq[tf][tr] = (col == 0 ? 1 : -1) * (p + 1);
            usi = sqs(ff, fr) + sqs(tf, tr) + (promo ? "+" : "");
        }
        side = 1 - col;
        return usi;
    }
    std::string usi_to_csa(const std::string& u) const {
        std::string sign = side == 0 ? "+" : "-";
        if (u.size() >= 4 && u[1] == '*') {
            int p = -1;
            for (int i = 0; i < 7; ++i)
                if (std::string(1, (char) std::toupper(u[0])) == SFEN_PT[i])
                    p = i;
            if (p < 0)
                return "";
            return sign + "00" + std::string(1, u[2]) + std::to_string(u[3] - 'a' + 1) + CSA_PT[p];
        }
        if (u.size() < 4)
            return "";
        int ff = u[0] - '0', fr = u[1] - 'a' + 1, tf = u[2] - '0', tr = u[3] - 'a' + 1;
        if (ff < 1 || ff > 9 || fr < 1 || fr > 9 || tf < 1 || tf > 9 || tr < 1 || tr > 9)
            return "";
        int from = sq[ff][fr];
        if (!from)
            return "";
        int pt = std::abs(from) - 1;
        if (u.size() >= 5 && u[4] == '+')
            pt = promote_pt(pt);
        return sign + std::to_string(ff) + std::to_string(fr) + std::to_string(tf) + std::to_string(tr) + CSA_PT[pt];
    }
};

struct SideTime {
    long long total_ms = -1, byoyomi_ms = -1, inc_ms = -1, least_ms = -1;
};
struct Summary {
    std::string game_id, my_turn = "+", to_move = "+", name_b, name_w;
    long long unit_ms = 1000, total_ms = 0, byoyomi_ms = -1, inc_ms = 0, least_ms = 0;
    bool byoyomi_seen = false;
    int max_moves = 0;   
    SideTime side[2];
    Board start;
    std::vector<std::pair<std::string, long long>> init_moves;   
};
struct PosParse {
    bool board_seen = false, side_seen = false;
};
static void csa_position_line(Summary& s, PosParse& pp, const std::string& l) {
    if (l.rfind("PI", 0) == 0) {
        s.start.hirate();
        pp.board_seen = true;
        for (size_t i = 2; i + 4 <= l.size(); i += 4) {
            int f = l[i] - '0', r = l[i + 1] - '0';
            if (f >= 1 && f <= 9 && r >= 1 && r <= 9)
                s.start.sq[f][r] = 0;
        }
    }
    else if (l.size() > 2 && l[0] == 'P' && l[1] >= '1' && l[1] <= '9') {
        if (!pp.board_seen) {
            s.start.clear();
            pp.board_seen = true;
        }
        s.start.row(l[1] - '0', l.substr(2));
    }
    else if (l.rfind("P+", 0) == 0 || l.rfind("P-", 0) == 0) {
        if (!pp.board_seen && Board::has_placement(l)) {
            s.start.clear();
            pp.board_seen = true;
        }
        s.start.hands(l);
    }
    else if (l == "+" || l == "-") {
        s.start.side = l == "+" ? 0 : 1;
        pp.side_seen = true;
    }
    else if ((l[0] == '+' || l[0] == '-') && l.size() >= 7) {
        std::stringstream ss(l);
        std::string tok;
        while (std::getline(ss, tok, ',')) {
            if (tok.size() >= 7 && (tok[0] == '+' || tok[0] == '-'))
                s.init_moves.push_back({tok, 0});
            else if (!tok.empty() && (tok[0] == 'T' || tok[0] == 't') && !s.init_moves.empty())
                s.init_moves.back().second = std::atoll(tok.c_str() + 1);
        }
    }
}
static void csa_position_end(Summary& s, const PosParse& pp) {
    s.start.fill_al();
    if (!pp.side_seen && !s.init_moves.empty())
        s.start.side = s.init_moves[0].first[0] == '+' ? 0 : 1;
}
static long long parse_unit(const std::string& v) {
    std::string s = v;
    while (!s.empty() && s.back() == ' ')
        s.pop_back();
    double n = 1;
    size_t i = 0;
    while (i < s.size() && (std::isdigit((unsigned char) s[i]) || s[i] == '.'))
        ++i;
    if (i)
        n = std::atof(s.substr(0, i).c_str());
    std::string u = s.substr(i);
    if (u == "msec")
        return (long long) (n + 0.5);
    if (u == "min")
        return (long long) (n * 60000 + 0.5);
    return (long long) (n * 1000 + 0.5);   
}

class Tui {
    bool live = false;
#if defined(_WIN32)
    HANDLE w = nullptr;
#endif
   public:
    bool on() const { return live; }
    bool open(const std::string& mode, std::string& info) {
#if defined(_WIN32)
        if (mode == "0" || mode == "off") {
            info = "tui=0";
            return false;
        }
        const bool autom = mode == "auto" || mode == "1";
        auto exists = [](const std::string& p) { DWORD a = GetFileAttributesA(p.c_str()); return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY); };
        HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
        std::string exe = autom ? std::string() : mode;
        if (autom) {
            DWORD cm = 0;
            if (!GetConsoleMode(out, &cm)) {
                info = "stdout not a console";
                return false;
            }
            std::vector<std::string> c;
            if (const char* e = std::getenv("PYFAMATE_CTUI"))
                c.push_back(e);
            char mp[MAX_PATH] = {0};
            GetModuleFileNameA(nullptr, mp, MAX_PATH);
            std::string d = mp;
            const size_t s = d.find_last_of("\\/");
            d = s == std::string::npos ? std::string(".") : d.substr(0, s);
            c.push_back(d + "\\pyftui.exe");
            c.push_back(d + "\\pyftui\\pyftui.exe");
            c.push_back("pyftui\\pyftui.exe");
            for (auto& p : c)
                if (!p.empty() && exists(p)) {
                    exe = p;
                    break;
                }
            if (exe.empty()) {
                info = "pyftui.exe not found";
                return false;
            }
        }
        else if (!exists(exe)) {
            info = "tui exe not found: " + exe;
            return false;
        }
        SECURITY_ATTRIBUTES sa {sizeof(sa), nullptr, TRUE};
        HANDLE r = nullptr, out_i = nullptr;
        if (!CreatePipe(&r, &w, &sa, 0)) {
            w = nullptr;
            info = "CreatePipe failed";
            return false;
        }
        SetHandleInformation(w, HANDLE_FLAG_INHERIT, 0);
        DuplicateHandle(GetCurrentProcess(), out, GetCurrentProcess(), &out_i, 0, TRUE, DUPLICATE_SAME_ACCESS);
        HANDLE nul = CreateFileA("NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, nullptr);
        STARTUPINFOA si {};
        si.cb = sizeof(si);
        si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdInput = r;
        si.hStdOutput = out_i ? out_i : out;
        si.hStdError = nul;
        PROCESS_INFORMATION pi {};
        std::string cl = "\"" + exe + "\"";
        std::vector<char> cb(cl.begin(), cl.end());
        cb.push_back(0);
        const BOOL ok = CreateProcessA(exe.c_str(), cb.data(), nullptr, nullptr, TRUE, 0, nullptr, nullptr, &si, &pi);
        const DWORD err = ok ? 0 : GetLastError();
        CloseHandle(r);
        if (out_i)
            CloseHandle(out_i);
        if (nul != INVALID_HANDLE_VALUE)
            CloseHandle(nul);
        if (!ok) {
            CloseHandle(w);
            w = nullptr;
            info = "CreateProcess " + exe + " error " + std::to_string(err);
            return false;
        }
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        live = true;
        info = exe;
        return true;
#else
        info = mode == "0" ? "tui=0" : "tui: Windows only";
        return false;
#endif
    }
    void send(const std::string& text) {   
        if (!live)
            return;
#if defined(_WIN32)
        DWORD n = 0;
        if (!WriteFile(w, text.data(), (DWORD) text.size(), &n, nullptr) || n != (DWORD) text.size()) {
            live = false;
            CloseHandle(w);
            w = nullptr;
        }
#endif
    }
    void close() {
        send("QUIT\n");
#if defined(_WIN32)
        if (w) {
            CloseHandle(w);
            w = nullptr;
        }
#endif
        live = false;
    }
};
static std::string csa_kanji(const Board& b, const std::string& m, int prev_to) {
    static const char* KP[] = {"歩", "香", "桂", "銀", "金", "角", "飛", "玉", "と", "成香", "成桂", "成銀", "馬", "龍"};
    static const char* ZF[] = {"", "１", "２", "３", "４", "５", "６", "７", "８", "９"};
    static const char* KR[] = {"", "一", "二", "三", "四", "五", "六", "七", "八", "九"};
    if (m.size() < 7)
        return m;
    const int ff = m[1] - '0', fr = m[2] - '0', tf = m[3] - '0', tr = m[4] - '0', p = pt_index(m.substr(5, 2));
    if (p < 0 || tf < 1 || tf > 9 || tr < 1 || tr > 9)
        return m;
    std::string o = tf * 10 + tr == prev_to ? std::string("同") : std::string(ZF[tf]) + KR[tr];
    if (ff == 0)
        return o + KP[p] + "打";
    if (ff < 1 || ff > 9 || fr < 1 || fr > 9 || !b.sq[ff][fr])
        return o + KP[p];
    const int before = std::abs(b.sq[ff][fr]) - 1;
    return o + KP[before] + (before != p ? "成" : "");
}

struct Config {
    std::string host, id, pw, options_file, log_dir = "csa_logs";
    std::string profile = "server", gamename;   
    int port = 4081, games = 0, keepalive_s = 30;
    bool ponder = true, x1 = false, utf8 = false, reconnect = true, comment = false;   
    bool comment_black = true;
    int supervise = -1;   
    int grace_s = 60;     
    std::string tui = "auto";   
    std::vector<std::string> setoptions;
    std::vector<std::pair<int, int>> skip;   
};
static void parse_skip(const std::string& v, std::vector<std::pair<int, int>>& out) {   
    std::stringstream ss(v);
    std::string w;
    while (std::getline(ss, w, ',')) {
        int a = 0, b = 0;
        if (std::sscanf(w.c_str(), "%d-%d", &a, &b) == 2)
            out.push_back({a / 100 * 60 + a % 100, b / 100 * 60 + b % 100});
    }
}

class Client {
    Config cfg;
    EventQueue q;
    PipeInBuf* in = nullptr;
    sock_t sock = BAD_SOCK;
    std::ofstream log;
    std::thread reader;
    std::atomic<bool> reader_live {false};
    std::chrono::steady_clock::time_point last_send;
    std::string pending_echo;          
    std::string pending_comment;       
    bool mmd_user = false;             
    long long rem[2] = {0, 0}, inc_[2] = {0, 0}, byo[2] = {0, 0}, total0[2] = {0, 0};
    int moves_by[2] = {0, 0};

    static std::string now_str() {
        auto t = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
        char b[32];
        std::strftime(b, sizeof(b), "%Y-%m-%dT%H:%M:%S", std::localtime(&t));
        return b;
    }
    void L(const std::string& s) {
        if (log.good()) {
            log << now_str() << " " << s << '\n';
            log.flush();
        }
    }
    void engine(const std::string& c) {
        L("E> " + c);
        in->write_line(c);
    }
    bool in_skip() const {   
        if (cfg.skip.empty())
            return false;
        auto t = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
        const std::tm* lt = std::localtime(&t);
        const int m = lt->tm_hour * 60 + lt->tm_min;
        for (auto& w : cfg.skip)
            if (w.first <= w.second ? (m >= w.first && m < w.second) : (m >= w.first || m < w.second))
                return true;
        return false;
    }
    bool send(const std::string& l, bool quiet = false) {
        if (!quiet)
            L("S> " + l);
        last_send = std::chrono::steady_clock::now();
        if (sock_send_all(sock, l + "\n"))
            return true;
        L("send failed: connection read as lost");   
        q.push(2, "");
        return false;
    }
    void start_reader() {
        reader_live = true;
        reader = std::thread([this] {
            std::string acc;
            char buf[4096];
            std::string why;   
            auto last_rx = std::chrono::steady_clock::now();
            for (;;) {
                int n = sock_recv(sock, buf, sizeof(buf));
                if (n <= 0) {
                    const int er = n < 0 ? sock_err() : 0;
                    const long long ms = (long long) std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - last_rx).count();
                    why = "recv n=" + std::to_string(n) + (n == 0 ? " (peer FIN)" : "") + " err=" + std::to_string(er) + " rx_quiet_ms=" + std::to_string(ms);
                    break;
                }
                last_rx = std::chrono::steady_clock::now();
                acc.append(buf, (size_t) n);
                size_t p;
                while ((p = acc.find('\n')) != std::string::npos) {
                    std::string l = acc.substr(0, p);
                    acc.erase(0, p + 1);
                    if (!l.empty() && l.back() == '\r')
                        l.pop_back();
                    q.push(0, l);
                }
                if (acc.size() > 65536) {   
                    std::fprintf(stderr, "cyfcsa: dropped %zu bytes without a newline\n", acc.size());
                    acc.clear();
                }
            }
            reader_live = false;
            q.push(2, why);
        });
    }
    void stop_reader() {   
        sock_close(sock);
        sock = BAD_SOCK;
        if (reader.joinable())
            reader.join();
        q.clear_src(0);
        q.clear_src(2);
        pushback.clear();
    }
    [[noreturn]] void die(int rc, const std::string& why) {   
        L(why + " -> exit " + std::to_string(rc));
        std::fprintf(stderr, "cyfcsa: %s -> exit %d\n", why.c_str(), rc);
        std::fflush(stderr);
        std::_Exit(rc);
    }

    bool server_line(std::string& out, int timeout_s = 0) {
        auto t0 = std::chrono::steady_clock::now();
        for (;;) {
            Event e;
            bool got = false;
            if (!pushback.empty()) {
                e = pushback.front();
                pushback.pop_front();
                got = true;
            }
            else
                got = q.pop(e, 500);
            if (got) {
                if (e.src == 2)
                    return false;
                if (e.src == 0) {
                    if (!e.line.empty())
                        L("S< " + e.line);
                    out = e.line;
                    return true;
                }
                continue;   
            }
            keepalive();
            if (timeout_s && std::chrono::steady_clock::now() - t0 > std::chrono::seconds(timeout_s)) {
                out.clear();
                return true;
            }
        }
    }
    void keepalive() {
        if (cfg.keepalive_s <= 0 || sock == BAD_SOCK)
            return;
        if (std::chrono::steady_clock::now() - last_send > std::chrono::seconds(cfg.keepalive_s))
            send("", true);
    }
    bool wait_engine(const std::string& prefix, std::string& out, int timeout_s) {
        auto t0 = std::chrono::steady_clock::now();
        for (;;) {
            Event e;
            keepalive();   
            if (q.pop(e, 500)) {
                if (e.src == 1 && e.line.rfind(prefix, 0) == 0) {
                    out = e.line;
                    return true;
                }
                if (e.src == 0 || e.src == 2) {
                    pushback.push_back(e);
                    continue;
                }
            }
            if (timeout_s && std::chrono::steady_clock::now() - t0 > std::chrono::seconds(timeout_s))
                return false;
        }
    }
    std::deque<Event> pushback;   
    static bool test_nogo() {
        const char* p = std::getenv("CYF_CSA_TEST_NOGO");
        return p && *p && std::remove(p) == 0;
    }
    bool next_event(Event& e, int timeout_ms) {
        if (!pushback.empty()) {
            e = pushback.front();
            pushback.pop_front();
            return true;
        }
        return q.pop(e, timeout_ms);
    }

    bool login() {
        if (cfg.utf8)
            send("'CSA encoding=UTF-8");
        std::string pw = cfg.pw;   
        if (cfg.profile == "floodgate" && !cfg.gamename.empty() && pw.find(',') == std::string::npos)
            pw = cfg.gamename + "," + pw;
        send("LOGIN " + cfg.id + " " + pw + (cfg.x1 ? " x1" : ""));
        std::string l;
        for (;;) {
            if (!server_line(l, 60))
                return false;
            if (l.empty()) {
                L("login timeout");
                return false;
            }
            if (l.rfind("LOGIN:", 0) == 0)
                return l.find(" OK") != std::string::npos;
        }
    }
    bool read_summary(Summary& s, bool& disconnected) {
        std::string l;
        bool in_pos = false;
        std::string in_time;
        int begun = 0;
        s.start.hirate();
        PosParse pp;
        std::vector<std::pair<long long*, double>> tu_raw;   
        disconnected = false;
        for (;;) {
            if (!begun && in_skip()) {
                L("skip window: LOGOUT before the pairing");
                send("LOGOUT");
                disconnected = true;
                return false;
            }   
            if (!server_line(l, begun || cfg.skip.empty() ? 0 : 5)) {
                disconnected = true;
                return false;
            }   
            if (l == "BEGIN Game_Summary") {
                begun = 1;
                continue;
            }
            if (!begun)
                continue;
            if (l == "END Game_Summary")
                break;
            if (l == "BEGIN Position") {
                in_pos = true;
                continue;
            }
            if (l == "END Position") {
                in_pos = false;
                continue;
            }
            if (l == "BEGIN Time") {
                in_time = "c";
                continue;
            }
            if (l == "BEGIN Time+") {
                in_time = "+";
                continue;
            }
            if (l == "BEGIN Time-") {
                in_time = "-";
                continue;
            }
            if (l.rfind("END Time", 0) == 0) {
                in_time.clear();
                continue;
            }
            auto val = [&](const std::string& k) { return l.substr(k.size()); };
            if (in_pos) {
                csa_position_line(s, pp, l);
                continue;
            }
            if (!in_time.empty()) {
                SideTime* st = in_time == "c" ? nullptr : &s.side[in_time == "+" ? 0 : 1];
                auto raw = [&](long long& dst, const std::string& k) { tu_raw.push_back({&dst, std::atof(val(k).c_str())}); };
                if (l.rfind("Time_Unit:", 0) == 0)
                    s.unit_ms = parse_unit(val("Time_Unit:"));
                else if (l.rfind("Total_Time:", 0) == 0)
                    raw(st ? st->total_ms : s.total_ms, "Total_Time:");
                else if (l.rfind("Byoyomi:", 0) == 0) {
                    raw(st ? st->byoyomi_ms : s.byoyomi_ms, "Byoyomi:");
                    if (!st)
                        s.byoyomi_seen = true;
                }
                else if (l.rfind("Increment:", 0) == 0)
                    raw(st ? st->inc_ms : s.inc_ms, "Increment:");
                else if (l.rfind("Least_Time_Per_Move:", 0) == 0)
                    raw(st ? st->least_ms : s.least_ms, "Least_Time_Per_Move:");
                continue;
            }
            if (l.rfind("Game_ID:", 0) == 0)
                s.game_id = val("Game_ID:");
            else if (l.rfind("Your_Turn:", 0) == 0)
                s.my_turn = val("Your_Turn:");
            else if (l.rfind("To_Move:", 0) == 0)
                s.to_move = val("To_Move:");
            else if (l.rfind("Name+:", 0) == 0)
                s.name_b = val("Name+:");
            else if (l.rfind("Name-:", 0) == 0)
                s.name_w = val("Name-:");
            else if (l.rfind("Max_Moves:", 0) == 0)
                s.max_moves = std::atoi(val("Max_Moves:").c_str());   
        }
        for (auto& t : tu_raw)
            *t.first = (long long) (t.second * s.unit_ms + 0.5);   
        csa_position_end(s, pp);
        if (s.byoyomi_ms < 0)
            s.byoyomi_ms = 0;
        return true;
    }

    void account(int col, long long t_units, bool add_inc) {
        long long ms = t_units * unit_ms_;
        rem[col] = (std::max) (0LL, rem[col] - ms);
        if (add_inc) {
            rem[col] += inc_[col];
            moves_by[col]++;
        }
        long long cap = total0[col] + inc_[col] * moves_by[col];
        if (add_inc && rem[col] > cap)
            rem[col] = cap;
    }
    long long unit_ms_ = 1000;
    int me_ = 0;
    std::string last_info;   
    std::string csa_comment(const Board& b0, const std::string& bm, const std::string& pm) const {
        long long score = 0;
        std::vector<std::string> pv;
        {
            std::stringstream ss(last_info);
            std::string t;
            while (ss >> t) {
                if (t == "cp") {
                    ss >> score;
                }
                else if (t == "mate") {
                    std::string m;
                    ss >> m;
                    long long n = std::atoll(m.c_str());
                    score = (m.find('-') == std::string::npos ? 1 : -1) * (100000 - std::llabs(n));
                }
                else if (t == "pv") {
                    while (ss >> t)
                        pv.push_back(t);
                }
            }
        }
        if (pv.empty() || pv[0] != bm) {
            pv = {bm};
            if (!pm.empty())
                pv.push_back(pm);
        }
        if (cfg.comment_black && me_ == 1)
            score = -score;   
        std::string out = std::string("'* ") + std::to_string(score);
        Board b = b0;
        bool own = true;
        for (auto& u : pv) {
            std::string c = b.usi_to_csa(u);
            if (c.empty() || b.apply_csa(c).empty())
                break;
            if (own) {
                own = false;
                continue;
            }
            out += " " + c;
        }
        return out;
    }
    Tui tui_;
    bool tui_drawn = false;
    std::string tui_names[2], tui_gid, tui_last, tui_mark;
    int tui_moveno = 0, tui_prev_to = -1;
    double tui_wr = -1;
    std::vector<std::string> tui_think;
    std::chrono::steady_clock::time_point tui_t {};
    static std::string one_line(std::string s) {
        for (auto& ch : s)
            if (ch == '\r' || ch == '\n')
                ch = ' ';
        return s;
    }
    void tui_log(const std::string& s) {
        if (tui_.on())
            tui_.send("LOG " + one_line(s) + "\n");
    }
    void LT(const std::string& s) {
        L(s);
        tui_log(s);
    }
    void tui_begin(const Summary& s) {
        if (!tui_.on())
            return;
        if (tui_drawn)
            tui_.send("RESET\n");
        tui_names[0] = s.name_b;
        tui_names[1] = s.name_w;
        tui_gid = s.game_id;
        tui_last.clear();
        tui_mark.clear();
        tui_moveno = 0;
        tui_prev_to = -1;
        tui_wr = -1;
        tui_think.clear();
    }
    void tui_move(const Board& before, const std::string& cm) {   
        if (!tui_.on() || cm.size() < 7)
            return;
        tui_mark = cm[0] == '+' ? "▲" : "△";
        tui_last = csa_kanji(before, cm, tui_prev_to);
        tui_prev_to = (cm[3] - '0') * 10 + (cm[4] - '0');
        ++tui_moveno;
    }
    void tui_frame(const Board& b) {
        if (!tui_.on())
            return;
        std::string f = "FRAME\nSFEN " + b.sfen() + "\nMOVENO " + std::to_string(tui_moveno) + "\nSTART 開始局面\n";
        if (tui_moveno > 0)
            f += "LAST " + tui_last + "\nMARK " + tui_mark + "\n";
        if (tui_wr >= 0) {
            char w[32];
            std::snprintf(w, sizeof(w), "WR %.1f\n", tui_wr);
            f += w;
        }
        f += "P ▲" + one_line(tui_names[0]) + "  △" + one_line(tui_names[1]) + "  " + one_line(tui_gid) + "  自分 " + (me_ == 0 ? "▲" : "△") + "\n";
        for (auto& t : tui_think)
            f += "P " + t + "\n";
        tui_.send(f + "END\n");
        tui_drawn = true;
        tui_t = std::chrono::steady_clock::now();
    }
    void tui_clock(int stm) {
        if (tui_.on())
            tui_.send("CLOCK " + std::to_string(rem[0]) + " " + std::to_string(rem[1]) + (stm == 0 ? " b\n" : " w\n"));
    }
    void tui_info(const Board& b, const std::string& info, const std::string& ponder) {
        if (!tui_.on())
            return;
        long long cp = 0, nodes = -1, nps = -1;
        int depth = -1;
        bool mate = false;
        std::vector<std::string> pv;
        {
            std::stringstream ss(info);
            std::string t;
            while (ss >> t) {
                if (t == "depth")
                    ss >> depth;
                else if (t == "nodes")
                    ss >> nodes;
                else if (t == "nps")
                    ss >> nps;
                else if (t == "cp")
                    ss >> cp;
                else if (t == "mate") {
                    std::string m;
                    ss >> m;
                    mate = true;
                    cp = m.find('-') == std::string::npos ? 1 : -1;
                }
                else if (t == "pv") {
                    while (ss >> t)
                        pv.push_back(t);
                }
            }
        }
        const long long cs = me_ == 1 ? -cp : cp;   
        tui_wr = mate ? (cs > 0 ? 100.0 : 0.0) : 100.0 / (1.0 + std::exp(-(double) cs / 600.0));
        std::string l1 = "深さ " + (depth >= 0 ? std::to_string(depth) : std::string("-")) + "  評価(▲) ";
        l1 += mate ? std::string(cs > 0 ? "+詰" : "-詰") : (cs >= 0 ? "+" : "") + std::to_string(cs);
        if (nodes >= 0)
            l1 += "  " + std::to_string(nodes / 1000) + "k nodes";
        if (nps >= 0)
            l1 += "  " + std::to_string(nps / 1000) + "k nps";
        if (!ponder.empty())
            l1 += "  (先読み中)";
        std::string l2 = "読み筋";
        Board pb = b;
        int prev = tui_prev_to, n = 0;
        std::vector<std::string> mv;
        if (!ponder.empty())
            mv.push_back(ponder);
        for (auto& u : pv)
            mv.push_back(u);
        for (auto& u : mv) {
            if (++n > 10) {
                l2 += " …";
                break;
            }
            const std::string cm = pb.usi_to_csa(u);
            if (cm.empty())
                break;
            const std::string k = csa_kanji(pb, cm, prev);
            if (pb.apply_csa(cm).empty())
                break;
            l2 += std::string(" ") + (cm[0] == '+' ? "▲" : "△") + k;
            prev = (cm[3] - '0') * 10 + (cm[4] - '0');
        }
        tui_think = {l1, l2};
        if (std::chrono::steady_clock::now() - tui_t >= std::chrono::milliseconds(250))
            tui_frame(b);
    }

   public:
    bool tui_open() {   
        std::string info;
        const bool ok = tui_.open(cfg.tui, info);
        L(std::string("tui ") + (ok ? "on: " : "off: ") + info);
        return ok;
    }

   private:
    std::string go_args() const {
        std::string a = " btime " + std::to_string(rem[0]) + " wtime " + std::to_string(rem[1]);
        if (inc_[0] > 0 || inc_[1] > 0)
            a += " binc " + std::to_string(inc_[0]) + " winc " + std::to_string(inc_[1]);
        else
            a += " byoyomi " + std::to_string(byo[me_]);
        return a;
    }
    static long long parse_T(const std::string& l) {
        size_t p = l.find(",T");
        return p == std::string::npos ? 0 : std::atoll(l.c_str() + p + 2);
    }

    bool play(const Summary& s) {
        unit_ms_ = s.unit_ms;
        pending_echo.clear();
        pending_comment.clear();   
        for (int c = 0; c < 2; ++c) {
            total0[c] = s.side[c].total_ms >= 0 ? s.side[c].total_ms : s.total_ms;
            inc_[c] = s.side[c].inc_ms >= 0 ? s.side[c].inc_ms : s.inc_ms;
            byo[c] = s.side[c].byoyomi_ms >= 0 ? s.side[c].byoyomi_ms : (std::max) (0LL, s.byoyomi_ms);
            rem[c] = total0[c];
            moves_by[c] = 0;
        }
        int me = s.my_turn == "+" ? 0 : 1;
        me_ = me;
        Board b = s.start;
        std::string start_sfen = b.sfen();
        std::vector<std::string> usi_moves, kifu;
        tui_begin(s);   
        for (auto& im : s.init_moves) {               
            int col = im.first[0] == '+' ? 0 : 1;
            tui_move(b, im.first);
            std::string u = b.apply_csa(im.first);
            if (u.empty()) {
                L("bad init move " + im.first + " -> REJECT");
                send("REJECT");
                return true;
            }
            usi_moves.push_back(u);
            kifu.push_back(im.first + ",T" + std::to_string(im.second));
            account(col, im.second, false);
        }
        std::string kpath = cfg.log_dir + "/" + (s.game_id.empty() ? std::string("game") : s.game_id) + ".csa";
        std::ofstream kf(kpath);
        kf << "V2.2\nN+" << s.name_b << "\nN-" << s.name_w << "\n$EVENT:" << s.game_id << "\n";
        kf << "' start sfen " << start_sfen << "\n";
        kf << s.start.csa();                       
        for (auto& k : kifu)
            kf << k << "\n";
        kf.flush();
        auto abandon = [&](const std::string& why) {
            if (!pending_echo.empty())
                kf << "'unechoed " << pending_echo << "\n";
            kf << "%CHUDAN\n'abandoned " << why << "\n";
            kf.flush();
            LT("game abandoned (" + why + ") kifu " + kpath);
            if (tui_.on())
                tui_.send("CLOCK OFF\n");
        };

        if (!mmd_user) {
            const int mmd = s.max_moves > 0 ? s.max_moves : 320;
            engine("setoption name MaxMovesToDraw value " + std::to_string(mmd));
            L((s.max_moves > 0 ? "Max_Moves " + std::to_string(s.max_moves) : std::string("no Max_Moves")) + " -> MaxMovesToDraw "
              + std::to_string(mmd));
        }
        engine("isready");   
        {
            std::string rdy;
            if (!wait_engine("readyok", rdy, 120))
                die(71, "engine: no readyok before game in 120 s");
        }
        send("AGREE");
        std::string l;
        for (;;) {
            if (!server_line(l)) {
                abandon("link lost before START");
                return false;
            }
            if (l.rfind("START:", 0) == 0)
                break;
            if (l.rfind("REJECT:", 0) == 0) {
                L("game rejected");
                return true;
            }
        }
        engine("usinewgame");
        if (tui_.on()) {   
            tui_log("対局開始 " + s.game_id + "  ▲" + s.name_b + "  △" + s.name_w + "  自分 " + (me == 0 ? "▲" : "△"));
            tui_frame(b);
            tui_clock(b.side);
        }
        auto position = [&](const std::vector<std::string>& mv) {
            std::string c = "position sfen " + start_sfen;
            if (!mv.empty()) {
                c += " moves";
                for (auto& m : mv)
                    c += " " + m;
            }
            return c;
        };
        enum {
            IDLE,
            THINK,
            PONDER
        } state = IDLE;
        last_info.clear();
        std::string ponder_move, result;
        bool chudan = false;
        std::string end_reason;
        bool kachi_seen = false;   
        typedef std::chrono::steady_clock clk;
        const auto grace = std::chrono::seconds(cfg.grace_s);
        clk::time_point think_dead = clk::now(), last_srv = clk::now();
        auto arm_think = [&] { think_dead = clk::now() + std::chrono::milliseconds(rem[me] + byo[me] + inc_[me]) + grace; };
        clk::time_point mv_rx = clk::now();   
        auto think = [&] {
            engine(position(usi_moves));
            const long long lag = std::chrono::duration_cast<std::chrono::milliseconds>(clk::now() - mv_rx).count();
            if (test_nogo()) L("test hook CYF_CSA_TEST_NOGO: go not sent"); else engine("go" + go_args() + (lag > 0 ? " cyflag " + std::to_string(lag) : std::string()));
            state = THINK;
            arm_think();
        };
        auto stop_and_drain = [&] {
            if (state == IDLE)
                return;
            engine("stop");
            std::string bm;
            if (!wait_engine("bestmove", bm, 60 + cfg.grace_s))
                die(70, "engine hang: no bestmove " + std::to_string(60 + cfg.grace_s) + " s after stop");
            state = IDLE;
        };
        if (b.side == me)
            think();
        bool over = false;
        while (!over) {
            Event e;
            keepalive();   
            const auto now = clk::now();
            if (state == THINK && now > think_dead)
                die(70, "engine hang: no bestmove past our clock + grace");
            const int opp = 1 - me;
            const long long lim = b.side == me ? (state == IDLE ? 0 : -1) : rem[opp] + byo[opp] + inc_[opp];
            if (lim >= 0 && now - last_srv > std::chrono::milliseconds(lim) + grace) {
                L("server silent " + std::to_string(std::chrono::duration_cast<std::chrono::seconds>(now - last_srv).count()) + " s (past the clock + grace): connection read as dead -> reconnect");
                abandon("server silent past clock + grace");
                stop_and_drain();
                engine("gameover lose");
                return false;
            }
            if (!next_event(e, 500))
                continue;
            if (e.src == 0)
                last_srv = clk::now();
            if (e.src == 2) {
                abandon(e.line.empty() ? "link lost" : "link lost: " + e.line);
                stop_and_drain();
                engine("gameover lose");
                return false;
            }
            if (e.src == 1) {
                const bool pv1 = e.line.find(" multipv ") == std::string::npos || e.line.find(" multipv 1 ") != std::string::npos;
                if (state == THINK && pv1 && e.line.rfind("info", 0) == 0 && e.line.find(" pv ") != std::string::npos)
                    last_info = e.line;
                if (state != IDLE && pv1 && e.line.rfind("info", 0) == 0 && e.line.find(" pv ") != std::string::npos)
                    tui_info(b, e.line, state == PONDER ? ponder_move : std::string());   
                if (e.line.rfind("info string cyfrec ", 0) == 0)
                    L("E< " + e.line);   
                if (e.line.rfind("bestmove", 0) != 0 || state != THINK)
                    continue;
                L("E< " + e.line);
                std::stringstream ss(e.line);
                std::string tok, mv, pm;
                ss >> tok >> mv;
                if (ss >> tok && tok == "ponder")
                    ss >> pm;
                state = IDLE;
                if (mv == "resign") {
                    send("%TORYO");
                    continue;
                }
                if (mv == "win") {
                    send("%KACHI");
                    continue;
                }
                std::string cm = b.usi_to_csa(mv);
                if (cm.empty()) {
                    L("cannot convert bestmove " + mv + " -> resign");
                    send("%TORYO");
                    continue;
                }
                pending_echo = cm;
                ponder_move = (cfg.ponder ? pm : "");
                pending_comment = cfg.comment ? csa_comment(b, mv, pm) : std::string();   
                send(pending_comment.empty() ? cm : cm + "," + pending_comment);
                last_info.clear();
                continue;
            }
            l = e.line;
            if (!l.empty())
                L("S< " + l);
            if (l.empty())
                continue;
            if (l[0] == '+' || l[0] == '-') {
                std::string cm = l.substr(0, 7); long long T = parse_T(l); int col = l[0] == '+' ? 0 : 1; mv_rx = clk::now();   
                if (col == me) {
                    if (pending_echo.empty()) {
                        L("unexpected own echo " + l + " (not counted)");
                        continue;
                    }   
                    if (cm != pending_echo)
                        L("own echo " + cm + " != sent " + pending_echo + ": server move applied");   
                    pending_echo.clear();
                }
                tui_move(b, cm);   
                std::string u = b.apply_csa(cm);
                if (u.empty()) {
                    L("bad move from server " + l);
                    abandon("desync: server move " + l + " ¬legal on own board");
                    stop_and_drain();
                    engine("gameover draw");
                    kf.close();
                    return true;
                }
                usi_moves.push_back(u);
                kifu.push_back(l);
                kf << l << "\n";
                if (col == me && !pending_comment.empty()) {
                    kf << "'*" << pending_comment.substr(1) << "\n";
                    pending_comment.clear();
                }
                kf.flush();
                account(col, T, true);
                tui_frame(b);
                tui_clock(b.side);   
                if (col == me) {
                    if (!ponder_move.empty()) {
                        auto pv = usi_moves;
                        pv.push_back(ponder_move);
                        engine(position(pv));
                        engine("go ponder" + go_args());
                        state = PONDER;
                    }
                }
                else {
                    if (state == PONDER && u == ponder_move) {
                        engine("ponderhit");
                        state = THINK;
                        arm_think();
                    }
                    else {
                        stop_and_drain();
                        think();
                    }
                    ponder_move.clear();
                }
                continue;
            }
            if (l[0] == '%') {
                kf << l << "\n";
                if (l.rfind("%KACHI", 0) == 0)
                    kachi_seen = true;
                continue;
            }   
            if (l[0] == '#') {
                kf << "'" << l << "\n";
                if (l != "#WIN" && l != "#LOSE" && l != "#DRAW" && l != "#CENSORED" && l != "#CHUDAN")
                    end_reason = l;   
                if (l == "#WIN" || l == "#LOSE" || l == "#DRAW" || l == "#CENSORED" || l == "#CHUDAN") {
                    result = l == "#WIN" ? "win" : l == "#LOSE" ? "lose"
                                                                : "draw";
                    if (l == "#CHUDAN") {
                        chudan = true;
                        kf << "%CHUDAN\n";
                    }
                    over = true;
                }
                continue;
            }
        }
        stop_and_drain();
        engine("gameover " + result);
        kf.close();
        if (!chudan && !usi_moves.empty()) {
            static const char* R[][2] = {{"#TORYO", "resign"}, {"#RESIGN", "resign"}, {"#KACHI", "win_declare"}, {"#SENNICHITE", "sennichite"}, {"#OUTE_SENNICHITE", "perpetual_check"}, {"#TIME_UP", "flag_fall"}, {"#ILLEGAL_MOVE", "illegal"}, {"#ILLEGAL_ACTION", "illegal"}, {"#JISHOGI", "jishogi"}, {"#MAX_MOVES", "move_limit"}};
            std::string reason = "resign";
            for (auto& r : R)
                if (end_reason == r[0])
                    reason = r[1];
            if (end_reason == "#JISHOGI" && kachi_seen && result != "draw")
                reason = "win_declare";
            const std::string sres = result == "draw" ? "draw" : ((result == "win") == (me == 0) ? "sente_win" : "gote_win");
            const std::string hira = "lnsgkgsnl/1r5b1/ppppppppp/9/9/9/PPPPPPPPP/1B5R1/LNSGKGSNL b -";
            std::string line = start_sfen.rfind(hira + " ", 0) == 0 ? "startpos moves" : "sfen " + start_sfen + " moves";
            for (auto& m : usi_moves)
                line += " " + m;
            std::ofstream lf(cfg.log_dir + "/csa_games.sfen", std::ios::app);
            lf << line << " " << sres << " " << reason << "\n";
        }
        L("game over " + (chudan ? std::string("abandoned (#CHUDAN)") : result) + " kifu " + kpath + " rem b " + std::to_string(rem[0]) + " w " + std::to_string(rem[1]));
        if (tui_.on()) {   
            tui_.send("CLOCK OFF\n");
            tui_log(std::string("終局 ") + (chudan ? "中断" : result == "win" ? "勝ち"
                                                          : result == "lose"  ? "負け"
                                                                              : "引き分け")
                    + (end_reason.empty() ? std::string() : " " + end_reason) + "  " + std::to_string(tui_moveno) + "手  棋譜 " + kpath);
        }
        return true;
    }

   public:
    explicit Client(const Config& c) :
        cfg(c) { }
    EventQueue& queue() { return q; }
    std::ofstream& logfile() { return log; }
    void open_log() {
#if defined(_WIN32)
        CreateDirectoryA(cfg.log_dir.c_str(), nullptr);
#else
        std::string mk = "mkdir -p '" + cfg.log_dir + "'";
        if (std::system(mk.c_str())) { }
#endif
        log.open(cfg.log_dir + "/csa_protocol.log", std::ios::app);
    }
    void attach_input(PipeInBuf* p) { in = p; }
    void run() {
        std::string l;
        engine("usi");
        if (!wait_engine("usiok", l, 60))
            die(71, "engine: no usiok in 60 s");   
        if (!cfg.options_file.empty()) {
            std::ifstream f(cfg.options_file);
            std::string o;
            while (std::getline(f, o)) {
                if (!o.empty() && o.back() == '\r')
                    o.pop_back();
                if (o.rfind("setoption", 0) == 0) {
                    engine(o);
                    if (o.find("MaxMovesToDraw") != std::string::npos)
                        mmd_user = true;
                }
                else if (o.rfind("csa skip=", 0) == 0)
                    parse_skip(o.substr(9), cfg.skip);
            }   
        }
        for (auto& kv : cfg.setoptions) {
            size_t p = kv.find('=');
            if (p != std::string::npos)
                engine("setoption name " + kv.substr(0, p) + " value " + kv.substr(p + 1));
            if (kv.rfind("MaxMovesToDraw=", 0) == 0)
                mmd_user = true;   
        }
        engine(std::string("setoption name USI_Ponder value ") + (cfg.ponder ? "true" : "false"));
        engine("isready");
        if (!wait_engine("readyok", l, 600))
            die(71, "engine: no readyok in 600 s");
        if (!cfg.skip.empty())
            L("skip windows " + std::to_string(cfg.skip.size()) + " (no login inside)");   
        pushback.clear();
        int played = 0, backoff = 10;
        for (;;) {
            if (in_skip()) {   
                L("skip window: no login until it ends");
                while (in_skip())
                    std::this_thread::sleep_for(std::chrono::seconds(5));
                L("skip window ended");
            }
            std::string err;
            sock = sock_connect(cfg.host, cfg.port, err);
            if (sock == BAD_SOCK) {
                LT("connect " + cfg.host + ":" + std::to_string(cfg.port) + " failed: " + err);
                if (!cfg.reconnect)
                    break;
                std::this_thread::sleep_for(std::chrono::seconds(backoff));
                continue;
            }
            start_reader();
            LT("connected " + cfg.host + ":" + std::to_string(cfg.port));
            if (!login()) {
                LT("LOGIN failed");
                stop_reader();
                if (!cfg.reconnect)
                    break;
                std::this_thread::sleep_for(std::chrono::seconds(backoff));
                continue;
            }
            bool alive = true;
            while (alive) {
                Summary s;
                bool disc = false;
                if (!read_summary(s, disc)) {
                    alive = false;
                    break;
                }
                alive = play(s);
                if (alive)
                    ++played;
                if (cfg.games && played >= cfg.games)
                    break;
            }
            if (alive)
                send("LOGOUT");
            stop_reader();
            if ((cfg.games && played >= cfg.games) || !cfg.reconnect)
                break;
            std::this_thread::sleep_for(std::chrono::seconds(3));
        }
        LT("client done, games " + std::to_string(played));
        tui_.close();   
        engine("quit");
    }
};

static PipeInBuf& g_in = *new PipeInBuf;
static TeeOutBuf* g_out = nullptr;
static Client* g_client = nullptr;
static std::thread g_thread;

static int supervise(const Config& c, int argc, char* argv[]) {
    (void) argc;
#if defined(_WIN32)
    CreateDirectoryA(c.log_dir.c_str(), nullptr);
#else
    std::string mk = "mkdir -p '" + c.log_dir + "'";
    if (std::system(mk.c_str())) { }
#endif
    std::ofstream sl(c.log_dir + "/supervisor.log", std::ios::app);
    auto S = [&](const std::string& s) {
        auto t = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
        char b[32];
        std::strftime(b, sizeof(b), "%Y-%m-%dT%H:%M:%S", std::localtime(&t));
        sl << b << " " << s << '\n';
        sl.flush();
        std::fprintf(stderr, "cyfcsa supervisor: %s\n", s.c_str());
        std::fflush(stderr);
    };
#if defined(_WIN32)
    SetEnvironmentVariableA("CYF_CSA_CHILD", "1");
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    HANDLE job = CreateJobObjectA(nullptr, nullptr);
    if (job) {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION li {};
        li.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        SetInformationJobObject(job, JobObjectExtendedLimitInformation, &li, sizeof(li));
    }
#else
    setenv("CYF_CSA_CHILD", "1", 1);
#endif
    int short_runs = 0, n = 0;
    for (;;) {
        ++n;
        const auto t0 = std::chrono::steady_clock::now();
        long long rc = 0;
#if defined(_WIN32)
        std::wstring cl = GetCommandLineW();
        std::vector<wchar_t> buf(cl.begin(), cl.end());
        buf.push_back(0);
        STARTUPINFOW si {};
        si.cb = sizeof(si);
        si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
        si.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
        si.hStdError = GetStdHandle(STD_ERROR_HANDLE);
        PROCESS_INFORMATION pi {};
        if (!CreateProcessW(nullptr, buf.data(), nullptr, nullptr, TRUE, CREATE_SUSPENDED, nullptr, nullptr, &si, &pi)) {
            S("CreateProcess failed, error " + std::to_string(GetLastError()));
            return 3;
        }
        if (job && !AssignProcessToJobObject(job, pi.hProcess))
            S("job assign failed (the child may outlive this process)");
        ResumeThread(pi.hThread);
        CloseHandle(pi.hThread);
        S("child " + std::to_string(n) + " pid " + std::to_string(pi.dwProcessId) + " started");
        WaitForSingleObject(pi.hProcess, INFINITE);
        DWORD x = 0;
        GetExitCodeProcess(pi.hProcess, &x);
        CloseHandle(pi.hProcess);
        rc = (long long) x;
#else
        pid_t pid = fork();
        if (pid < 0) {
            S("fork failed");
            return 3;
        }
        if (pid == 0) {
#if defined(__linux__)
            prctl(PR_SET_PDEATHSIG, SIGKILL);
            execv("/proc/self/exe", argv);
#endif
            execvp(argv[0], argv);
            _exit(127);
        }
        S("child " + std::to_string(n) + " pid " + std::to_string((long long) pid) + " started");
        int st = 0;
        while (waitpid(pid, &st, 0) < 0) { }
        rc = WIFEXITED(st) ? WEXITSTATUS(st) : 128 + WTERMSIG(st);
#endif
        const long long ran = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - t0).count();
        char hx[32];
        std::snprintf(hx, sizeof(hx), "0x%llX", rc);
        S("child " + std::to_string(n) + " rc " + std::to_string(rc) + " (" + hx + ") after " + std::to_string(ran) + " s");
        if (rc == 0)
            return 0;
        short_runs = ran < 120 ? short_runs + 1 : 0;
        if (short_runs >= 10) {
            S("10 short runs in a row: give up");
            return (int) rc;
        }
        const int wait_s = short_runs ? (std::min) (300, 5 << short_runs) : 5;
        S("restart in " + std::to_string(wait_s) + " s");
        std::this_thread::sleep_for(std::chrono::seconds(wait_s));
    }
}

static bool parse_args(int argc, char* argv[], Config& c) {
    if (argc < 3 || std::string(argv[1]) != "csa")
        return false;
    const std::string mode = argv[2];
    int first_kv = 7;
    if (mode == "server") {
        if (argc < 7)
            return false;
        c.host = argv[3];
        c.port = std::atoi(argv[4]);
        c.id = argv[5];
        c.pw = argv[6];
    }
    else if (mode == "floodgate" || mode == "dr") {
        c.profile = mode;
        first_kv = 3;
        if (mode == "floodgate") {
            c.host = "wdoor.c.u-tokyo.ac.jp";
            c.port = 4081;
            c.gamename = "floodgate-300-10F";
            c.comment = true;
            c.games = 0;
            c.reconnect = true;
        }
        else {
            c.host = "160.16.80.27";
            c.port = 4081;
            c.id = "cyfamate";
            c.pw = "dyfamate";
            c.games = 1;
            c.reconnect = true;
        }   
        std::ifstream lf("csa_login.txt");
        std::string l;
        while (std::getline(lf, l)) {
            std::stringstream ss(l);
            std::string pr, id, pw;
            if (ss >> pr >> id >> pw && pr == mode) {
                c.id = id;
                c.pw = pw;
            }
        }
    }
    else
        return false;
    for (int i = first_kv; i < argc; ++i) {
        std::string a = argv[i];
        size_t p = a.find('=');
        if (p == std::string::npos) {
            std::cerr << "csa: argument '" << a << "' has no '=' (ignored)\n";   
            continue;
        }
        std::string k = a.substr(0, p), v = a.substr(p + 1);
        if (k == "options")
            c.options_file = v;
        else if (k == "ponder")
            c.ponder = v != "0";
        else if (k == "x1")
            c.x1 = v != "0";
        else if (k == "utf8")
            c.utf8 = v != "0";
        else if (k == "games")
            c.games = std::atoi(v.c_str());
        else if (k == "reconnect")
            c.reconnect = v != "0";
        else if (k == "keepalive")
            c.keepalive_s = std::atoi(v.c_str());
        else if (k == "log")
            c.log_dir = v;
        else if (k == "setoption") {
            c.setoptions.push_back(v);
            if (v.find('=') == std::string::npos)
                std::cerr << "csa: setoption=" << v << " has no '=' (ignored; form setoption=Name=Value)\n";   
        }
        else if (k == "id")
            c.id = v;
        else if (k == "pw")
            c.pw = v;
        else if (k == "host")
            c.host = v;
        else if (k == "port")
            c.port = std::atoi(v.c_str());
        else if (k == "gamename")
            c.gamename = v;
        else if (k == "comment")
            c.comment = v != "0";
        else if (k == "comment_pov")
            c.comment_black = v != "engine";   
        else if (k == "skip")
            parse_skip(v, c.skip);   
        else if (k == "supervise")
            c.supervise = v != "0";   
        else if (k == "grace")
            c.grace_s = (std::max) (1, std::atoi(v.c_str()));
        else if (k == "tui")
            c.tui = v;   
        else   
            std::cerr << "csa: unknown key '" << k << "' (ignored)\n";
    }
    if (c.supervise < 0)
        c.supervise = c.profile == "server" ? 0 : 1;   
    return true;
}
static bool start_if_requested(int argc, char* argv[]) {
    Config c;
    if (argc >= 2 && std::string(argv[1]) == "csa" && !parse_args(argc, argv, c)) {
        std::cerr << "usage: " << argv[0] << " csa server <host> <port> <id> <password> [k=v ...]\n"
                  << "       " << argv[0] << " csa floodgate [id=ID pw=PW gamename=floodgate-300-10F ...]  (wdoor.c.u-tokyo.ac.jp:4081, continuous, comments)\n"
                  << "       " << argv[0] << " csa dr [id=ID pw=PW ...]  (denryu-sen 160.16.80.27:4081, 1 game, plain password; default id cyfamate)\n"
                  << "  k=v: options=FILE ponder=0|1 x1=0|1 utf8=0|1 games=N reconnect=0|1 keepalive=S log=DIR setoption=Name=Value host= port= comment=0|1 comment_pov=black|engine skip=HHMM-HHMM[,...] supervise=0|1 grace=S tui=auto|0|EXE\n"
                  << "  floodgate / dr id + pw: id= pw= or ./csa_login.txt lines '<floodgate|dr> <id> <pw>' (machine-local)\n";
        std::exit(2);
    }
    if (argc < 2 || std::string(argv[1]) != "csa")
        return false;
    if (c.id.empty() || c.pw.empty()) {
        std::cerr << "csa: no login id / password (id= pw= or csa_login.txt)\n";
        std::exit(2);
    }
    if (c.supervise == 1 && !std::getenv("CYF_CSA_CHILD"))
        std::exit(supervise(c, argc, argv));   
    g_client = new Client(c);
    g_client->open_log();
    const bool tui = g_client->tui_open();   
    g_out = new TeeOutBuf(tui ? nullptr : std::cout.rdbuf(), &g_client->queue(), nullptr);   
    std::cout.rdbuf(g_out);
    std::cin.rdbuf(&g_in);
    g_client->attach_input(&g_in);
    g_thread = std::thread([] { g_client->run(); });
    g_thread.detach();
    return true;
}

}  
