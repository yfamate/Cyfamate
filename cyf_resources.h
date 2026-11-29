struct CpuBudget { int total, alpha, mate, share; };
inline CpuBudget cpu_budget(int total, bool enabled, int requested = 0, int share = 0, int most = 2) {
    total = std::max(1, total);
    const int wanted = std::min(requested > 0 ? requested : std::clamp(total / 16, 1, 8), std::max(1, most));
    const int room = total > 1 ? total - 1 : (share == 2 && requested > 0 ? 1 : 0);
    const int mate = enabled ? std::min(wanted, room) : 0;
    share = mate > 0 ? std::clamp(share, 0, 2) : 0;
    return {total, share ? total : total - mate, mate, share};
}

inline CpuBudget& active_cpu_budget() {
    static CpuBudget b{2, 2, 0, 0};
    return b;
}

inline std::atomic<int>& zyf_cpu_busy() {
    static std::atomic<int> n{0};
    return n;
}

struct ZyfCpuGuard {
    int n;
    explicit ZyfCpuGuard(int k = 1) : n(k) { zyf_cpu_busy().fetch_add(n, std::memory_order_relaxed); }
    ~ZyfCpuGuard() { zyf_cpu_busy().fetch_sub(n, std::memory_order_relaxed); }
    ZyfCpuGuard(const ZyfCpuGuard&) = delete;
    ZyfCpuGuard& operator=(const ZyfCpuGuard&) = delete;
};

struct ZyfPrioSlots {
    std::mutex m;
    HANDLE h[2] = {};
    std::atomic<bool> raised[2] = {};
};

inline ZyfPrioSlots& zyf_prio_slots() {
    static ZyfPrioSlots s;
    return s;
}

inline thread_local int zyf_prio_slot = -1;

inline void zyf_prio_keep(int slot) {   
    HANDLE h = nullptr;
    if (slot < 0 || slot > 1
        || !DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &h,
                            THREAD_SET_INFORMATION | THREAD_QUERY_INFORMATION, FALSE, 0))
        return;
    zyf_prio_slot = slot;
    auto& s = zyf_prio_slots();
    std::lock_guard<std::mutex> lk(s.m);
    if (s.h[slot])
        CloseHandle(s.h[slot]);
    s.h[slot] = h;
}

inline void zyf_prio_arm(int lo, int hi) {
    auto& s = zyf_prio_slots();
    for (int i = lo; i <= hi; ++i)
        s.raised[i].store(false);
}

inline void zyf_prio_boost(int lo, int hi) {
    const int c = GetThreadPriority(GetCurrentThread());
    const int p = c != THREAD_PRIORITY_ERROR_RETURN && c > THREAD_PRIORITY_NORMAL ? c : THREAD_PRIORITY_NORMAL;
    auto& s = zyf_prio_slots();
    for (int i = lo; i <= hi; ++i)
        s.raised[i].store(true);   
    std::lock_guard<std::mutex> lk(s.m);
    for (int i = lo; i <= hi; ++i)
        if (s.h[i] && GetThreadPriority(s.h[i]) < p)
            SetThreadPriority(s.h[i], p);
}

inline void zyf_thread_priority() {
    const bool low = active_cpu_budget().share == 2;
    const int slot = zyf_prio_slot;
    if (!low || slot < 0) {
        SetThreadPriority(GetCurrentThread(), low ? THREAD_PRIORITY_BELOW_NORMAL : THREAD_PRIORITY_NORMAL);
        return;
    }
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);   
    if (zyf_prio_slots().raised[slot].load())
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL);
}

struct ZyfPrioLeave {
    ~ZyfPrioLeave() {
        if (active_cpu_budget().share == 2 && zyf_prio_slot >= 0)
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL);
    }
};
