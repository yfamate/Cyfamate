struct BlendTable {
    uint64_t writes = 0, evictions = 0, duplicates = 0;
    struct Slot {
        std::atomic<uint64_t> kx{0};
        std::atomic<uint32_t> bits{0};   
        std::atomic<bool> valid{false};
        uint64_t key() const { return kx.load(std::memory_order_relaxed) ^ bits.load(std::memory_order_relaxed); }
    };
    struct LpFree { void operator()(Slot* p) const { aligned_large_pages_free(p); } };
    std::unique_ptr<Slot[], LpFree> slots;
    size_t mask = 0, count = 0;
    static constexpr int kOccShift = 4;
    std::unique_ptr<std::atomic<uint64_t>[]> occ;
    size_t occ_words = 0;

    bool occupied_region(size_t i) const {
        return (occ[i >> (kOccShift + 6)].load(std::memory_order_relaxed) >> ((i >> kOccShift) & 63)) & 1;
    }
    const void* occ_line(size_t i) const { return &occ[i >> (kOccShift + 6)]; }   

    void resize(size_t mb) {
        size_t n = 2;
        while (n * 2 * sizeof(Slot) <= mb * 1024 * 1024)
            n *= 2;
        if (n != count) {
            slots.reset();
            Slot* mem = static_cast<Slot*>(aligned_large_pages_alloc(n * sizeof(Slot)));
            if (!mem)
                throw std::bad_alloc();
            for (size_t i = 0; i < n; ++i)
                new (mem + i) Slot;   
            slots.reset(mem);
            count = n;
            mask = n - 1;
            occ_words = std::max<size_t>(1, (n >> kOccShift) / 64);
            occ.reset(new std::atomic<uint64_t>[occ_words]);
            for (size_t w = 0; w < occ_words; ++w)
                occ[w].store(0, std::memory_order_relaxed);   
        }
        clear();
    }

    void clear() {
        for (size_t w = 0; w < occ_words; ++w) {   
            for (uint64_t b = occ[w].load(std::memory_order_relaxed); b; b &= b - 1) {
                const size_t r = (w * 64 + size_t(__builtin_ctzll(b))) << kOccShift;
                for (size_t i = r; i < r + (size_t(1) << kOccShift) && i < count; ++i)
                    slots[i].valid.store(false, std::memory_order_relaxed);
            }
            occ[w].store(0, std::memory_order_relaxed);
        }
    }

    bool get(uint64_t k, float& v) const {
        if (!count)
            return false;
        const size_t i = size_t(k) & mask;
        if (!occupied_region(i))
            return false;   
        for (size_t j : {i, i ^ 1}) {
            const Slot& s = slots[j];
            if (!s.valid.load(std::memory_order_relaxed))
                continue;
            const uint32_t b = s.bits.load(std::memory_order_relaxed);
            if ((s.kx.load(std::memory_order_relaxed) ^ b) == k) {
                std::memcpy(&v, &b, sizeof v);
                return true;
            }
        }
        return false;
    }

    bool put(uint64_t k, float v, uint64_t* evicted = nullptr) {
        if (!count)
            return false;
        const size_t i = size_t(k) & mask;
        Slot* target = nullptr;
        for (size_t j : {i, i ^ 1}) {
            Slot& s = slots[j];
            if (!s.valid.load(std::memory_order_relaxed)) {
                if (!target)
                    target = &s;
            } else if (s.key() == k) {
                ++duplicates;
                return false;
            }
        }
        if (!target) {
            target = &slots[i];
            ++evictions;
            if (evicted)
                *evicted = slots[i].key();
        }
        ++writes;
        occ[i >> (kOccShift + 6)].fetch_or(uint64_t(1) << ((i >> kOccShift) & 63), std::memory_order_relaxed);   
        uint32_t b;
        std::memcpy(&b, &v, sizeof b);
        target->bits.store(b, std::memory_order_relaxed);
        target->kx.store(k ^ b, std::memory_order_relaxed);
        target->valid.store(true, std::memory_order_relaxed);
        return true;
    }

    size_t occupied() const {
        size_t c = 0;
        for (size_t i = 0; i < count; ++i)
            c += slots[i].valid.load(std::memory_order_relaxed);
        return c;
    }
};
