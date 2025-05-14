params.setParam("impl", "");
params.setParam("variant", "");
PerfEventBlock perfBlock(perf, db.lineitem.tupleCount, params, run == 0);
unsigned resultAssert_idx = 0;
std::vector<std::string_view> resultAssert_s_name62 = { { "Supplier#000002829", "Supplier#000005808", "Supplier#000000262", "Supplier#000000496", "Supplier#000002160", "Supplier#000002301", "Supplier#000002540", "Supplier#000003063", "Supplier#000005178", "Supplier#000008331", "Supplier#000002005", "Supplier#000002095", "Supplier#000005799", "Supplier#000005842", "Supplier#000006450", "Supplier#000006939", "Supplier#000009200", "Supplier#000009727", "Supplier#000000486", "Supplier#000000565", "Supplier#000001046", "Supplier#000001047", "Supplier#000001161", "Supplier#000001336", "Supplier#000001435", "Supplier#000003075", "Supplier#000003335", "Supplier#000005649", "Supplier#000006027", "Supplier#000006795", "Supplier#000006800", "Supplier#000006824", "Supplier#000007131", "Supplier#000007382", "Supplier#000008913", "Supplier#000009787", "Supplier#000000633", "Supplier#000001960", "Supplier#000002323", "Supplier#000002490", "Supplier#000002993", "Supplier#000003101", "Supplier#000004489", "Supplier#000005435", "Supplier#000005583", "Supplier#000005774", "Supplier#000007579", "Supplier#000008180", "Supplier#000008695", "Supplier#000009224", "Supplier#000000357", "Supplier#000000436", "Supplier#000000610", "Supplier#000000788", "Supplier#000000889", "Supplier#000001062", "Supplier#000001498", "Supplier#000002056", "Supplier#000002312", "Supplier#000002344", "Supplier#000002596", "Supplier#000002615", "Supplier#000002978", "Supplier#000003048", "Supplier#000003234", "Supplier#000003727", "Supplier#000003806", "Supplier#000004472", "Supplier#000005236", "Supplier#000005906", "Supplier#000006241", "Supplier#000006326", "Supplier#000006384", "Supplier#000006394", "Supplier#000006624", "Supplier#000006629", "Supplier#000006682", "Supplier#000006737", "Supplier#000006825", "Supplier#000007021", "Supplier#000007417", "Supplier#000007497", "Supplier#000007602", "Supplier#000008134", "Supplier#000008234", "Supplier#000009435", "Supplier#000009436", "Supplier#000009564", "Supplier#000009896", "Supplier#000000379", "Supplier#000000673", "Supplier#000000762", "Supplier#000000811", "Supplier#000000821", "Supplier#000001337", "Supplier#000001916", "Supplier#000001925", "Supplier#000002039", "Supplier#000002357", "Supplier#000002483" } };
std::vector<int32_t> resultAssert_countstar____8975 = { { 20, 18, 17, 17, 17, 17, 17, 17, 17, 17, 16, 16, 16, 16, 16, 16, 16, 16, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12 } };
if (db.lineitem.tupleCount != 6001215) {
    std::cout << "Skipping result check on larger scale factors" << std::endl;
}
struct { // 37; virtual void p2c::TopK::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    bool operator()(const tuple<int32_t, std::string_view>& lhs, const tuple<int32_t, std::string_view>& rhs) const
    { // 38; p2c::TopK::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        if (get<0>(lhs) != get<0>(rhs))
            return get<0>(lhs) > get<0>(rhs);
        if (get<1>(lhs) != get<1>(rhs))
            return get<1>(lhs) < get<1>(rhs);
        return false;
    }
} custom_cmp76;
priority_queue<tuple<int32_t, std::string_view>, vector<tuple<int32_t, std::string_view>>, decltype(custom_cmp76)> priority_queue79(custom_cmp76);
enumerable_thread_specific<priority_queue<tuple<int32_t, std::string_view>, vector<tuple<int32_t, std::string_view>>, decltype(custom_cmp76)>> localPQ80([&]() {
    return priority_queue<tuple<int32_t, std::string_view>, vector<tuple<int32_t, std::string_view>>, decltype(custom_cmp76)>(custom_cmp76);
});
ParallelTupleBuffer<std::tuple<std::string_view>> tupleBuffer81;
struct HashEntry83 {
    std::tuple<int64_t, std::string_view, int32_t> data;
    std::atomic<bool> marked = false;
    std::atomic<HashEntry83*> next;
};
std::vector<std::atomic<HashEntry83*>> joinHT73(1 << 20);
struct HashEntry84 {
    std::tuple<int64_t, std::string_view, int32_t> data;
    std::atomic<HashEntry84*> next;
};
std::vector<std::atomic<HashEntry84*>> joinHT72(1 << 20);
ParallelTupleBuffer<std::tuple<int64_t, std::string_view, int32_t>> tupleBuffer85;
struct HashEntry87 {
    std::tuple<int32_t, std::string_view> data;
    std::atomic<HashEntry87*> next;
};
std::vector<std::atomic<HashEntry87*>> joinHT69(1 << 20);
parallel_for(BlockedRange { 0, db.supplier.tupleCount }, [&](BlockedRange r) { // 38; virtual void p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    auto& localBuf86 = tupleBuffer85.local();
    for (size_t tid88 = r.begin; tid88 < r.end; ++tid88) { // 41; p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        int32_t s_suppkey61 = db.supplier.s_suppkey[tid88];
        std::string_view s_name62 = db.supplier.s_name[tid88];
        int32_t s_nationkey64 = db.supplier.s_nationkey[tid88];
        { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
            bool computedIU368 = std::equal_to()(s_nationkey64, 20);
            if (computedIU368) { // 24; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                auto keyinner = std::make_tuple(s_suppkey61);
                auto datainner = std::make_tuple(s_suppkey61, s_name62);
                size_t pos = std::hash<std::tuple<int32_t>>()(keyinner) % (1 << 20);
                auto* entry = new HashEntry87 { datainner, nullptr };
                HashEntry87* oldHead = joinHT69[pos].load(std::memory_order_relaxed);
                do {
                    entry->next.store(oldHead, std::memory_order_relaxed);
                } while (!joinHT69[pos].compare_exchange_weak(
                    oldHead, entry, std::memory_order_release, std::memory_order_relaxed));
            }
        }
    }
});
parallel_for(BlockedRange { 0, db.lineitem.tupleCount }, [&](BlockedRange r) { // 38; virtual void p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    auto& localBuf86 = tupleBuffer85.local();
    for (size_t tid89 = r.begin; tid89 < r.end; ++tid89) { // 41; p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        int64_t l_orderkey44 = db.lineitem.l_orderkey[tid89];
        int32_t l_suppkey46 = db.lineitem.l_suppkey[tid89];
        date l_commitdate55 = db.lineitem.l_commitdate[tid89];
        date l_receiptdate56 = db.lineitem.l_receiptdate[tid89];
        { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
            bool computedIU260 = std::greater()(l_receiptdate56, l_commitdate55);
            if (computedIU260) { // 24; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                auto probeinnerkey = std::make_tuple(l_suppkey46);
                size_t pos_inner_probe = std::hash<std::tuple<int32_t>>()(probeinnerkey) % (1 << 20);
                for (auto* entryprobe = joinHT69[pos_inner_probe].load(); entryprobe != nullptr; entryprobe = entryprobe->next.load()) { // 89; p2c::InnerJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                    bool keyMatch = get<0>(entryprobe->data) == l_suppkey46;
                    if (keyMatch) {
                        std::string_view s_name62 = get<1>(entryprobe->data);
                        auto* raw = localBuf86.storeTuple();
                        new (raw) std::tuple<int64_t, std::string_view, int32_t>(l_orderkey44, s_name62, l_suppkey46);
                    }
                }
            }
        }
    }
});
for (auto& head : joinHT69) {
    auto* entry = head.load();
    while (entry) {
        auto* next = entry->next.load();
        delete entry;
        entry = next;
    }
}
tupleBuffer85.finalize();
unordered_multimap<tuple<int64_t>, tuple<std::string_view, int32_t, bool>> joinHT70;
for (auto& buf : tupleBuffer85) { // 52; virtual void p2c::LeftAntiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    for (auto& block : buf.buffers()) { // 54; p2c::LeftAntiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        char* base = reinterpret_cast<char*>(block.get()) + sizeof(hpqp::Buffer<std::tuple<int64_t, std::string_view, int32_t>>);
        auto* tuples = reinterpret_cast<std::tuple<int64_t, std::string_view, int32_t>*>(base);
        for (size_t i = 0; i < block->count; ++i) { // 59; p2c::LeftAntiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
            joinHT70.insert(std::make_pair(std::make_tuple(std::get<0>(tuples[i])), std::make_tuple(std::get<1>(tuples[i]), std::get<2>(tuples[i]), false)));
        }
    }
}
parallel_for(BlockedRange { 0, db.lineitem.tupleCount }, [&](BlockedRange r) { // 38; virtual void p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    for (size_t tid90 = r.begin; tid90 < r.end; ++tid90) { // 41; p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        int64_t l_orderkey27 = db.lineitem.l_orderkey[tid90];
        int32_t l_suppkey29 = db.lineitem.l_suppkey[tid90];
        date l_commitdate38 = db.lineitem.l_commitdate[tid90];
        date l_receiptdate39 = db.lineitem.l_receiptdate[tid90];
        { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
            bool computedIU143 = std::greater()(l_receiptdate39, l_commitdate38);
            if (computedIU143) { // 24; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                for (auto range = joinHT70.equal_range({ l_orderkey27 }); range.first != range.second; range.first++) { // 76; p2c::LeftAntiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                    std::string_view s_name62 = get<0>(range.first->second);
                    int32_t l_suppkey46 = get<1>(range.first->second);
                    int64_t l_orderkey44 = get<0>(range.first->first);
                    if (std::not_equal_to()(l_suppkey29, l_suppkey46)) { // 88; p2c::LeftAntiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
                        get<2>(range.first->second) = true;
                    }
                }
            }
        }
    }
});
std::vector<std::pair<decltype(joinHT70.begin()->first), decltype(joinHT70.begin()->second)>> entriesVec(joinHT70.begin(), joinHT70.end());
parallel_for(BlockedRange { 0, entriesVec.size() }, [&](BlockedRange r) { // 103; virtual void p2c::LeftAntiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    for (size_t i91 = r.begin; i91 < r.end; ++i91) { // 106; p2c::LeftAntiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        auto& entry = entriesVec[i91];
        if (!get<2>(entry.second)) { // 108; p2c::LeftAntiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
            std::string_view s_name62 = get<0>(entry.second);
            int32_t l_suppkey46 = get<1>(entry.second);
            int64_t l_orderkey44 = get<0>(entry.first);
            auto keyinner = std::make_tuple(l_orderkey44);
            auto datainner = std::make_tuple(l_orderkey44, s_name62, l_suppkey46);
            size_t pos = std::hash<std::tuple<int64_t>>()(keyinner) % (1 << 20);
            auto* entry = new HashEntry84 { datainner, nullptr };
            HashEntry84* oldHead = joinHT72[pos].load(std::memory_order_relaxed);
            do {
                entry->next.store(oldHead, std::memory_order_relaxed);
            } while (!joinHT72[pos].compare_exchange_weak(
                oldHead, entry, std::memory_order_release, std::memory_order_relaxed));
        }
    }
});
parallel_for(BlockedRange { 0, db.orders.tupleCount }, [&](BlockedRange r) { // 38; virtual void p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    for (size_t tid92 = r.begin; tid92 < r.end; ++tid92) { // 41; p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        int64_t o_orderkey17 = db.orders.o_orderkey[tid92];
        char o_orderstatus19 = db.orders.o_orderstatus[tid92];
        { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
            bool computedIU026 = std::equal_to()(o_orderstatus19, 'F');
            if (computedIU026) { // 24; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                auto probeinnerkey = std::make_tuple(o_orderkey17);
                size_t pos_inner_probe = std::hash<std::tuple<int64_t>>()(probeinnerkey) % (1 << 20);
                for (auto* entryprobe = joinHT72[pos_inner_probe].load(); entryprobe != nullptr; entryprobe = entryprobe->next.load()) { // 89; p2c::InnerJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                    bool keyMatch = get<0>(entryprobe->data) == o_orderkey17;
                    if (keyMatch) {
                        std::string_view s_name62 = get<1>(entryprobe->data);
                        int32_t l_suppkey46 = get<2>(entryprobe->data);
                        int64_t l_orderkey44 = get<0>(entryprobe->data);
                        auto keysemi = std::make_tuple(l_orderkey44);
                        auto datasemi = std::make_tuple(l_orderkey44, s_name62, l_suppkey46);
                        size_t pos = std::hash<std::tuple<int64_t>>()(keysemi) % (1 << 20);
                        auto* entry = new HashEntry83 { datasemi, false, nullptr };
                        HashEntry83* oldHead = joinHT73[pos].load(std::memory_order_relaxed);
                        do {
                            entry->next.store(oldHead, std::memory_order_relaxed);
                        } while (!joinHT73[pos].compare_exchange_weak(
                            oldHead, entry, std::memory_order_release, std::memory_order_relaxed));
                    }
                }
            }
        }
    }
});
for (auto& head : joinHT72) {
    auto* entry = head.load();
    while (entry) {
        auto* next = entry->next.load();
        delete entry;
        entry = next;
    }
}
parallel_for(BlockedRange { 0, db.lineitem.tupleCount }, [&](BlockedRange r) { // 38; virtual void p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    auto& localBuf82 = tupleBuffer81.local();
    for (size_t tid93 = r.begin; tid93 < r.end; ++tid93) { // 41; p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        int64_t l_orderkey1 = db.lineitem.l_orderkey[tid93];
        int32_t l_suppkey3 = db.lineitem.l_suppkey[tid93];
        auto probe_semi_key = std::make_tuple(l_orderkey1);
        size_t pos_semi_probe = std::hash<std::tuple<int64_t>>()(probe_semi_key) % (1 << 20);
        for (auto* entryprobe = joinHT73[pos_semi_probe].load(); entryprobe != nullptr; entryprobe = entryprobe->next.load()) { // 97; p2c::LeftSemiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
            bool keyMatch = get<0>(entryprobe->data) == l_orderkey1;
            if (keyMatch) {
                std::string_view s_name62 = get<1>(entryprobe->data);
                int32_t l_suppkey46 = get<2>(entryprobe->data);
                if (std::not_equal_to()(l_suppkey3, l_suppkey46)) { // 127; p2c::LeftSemiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
                    bool expected = false;
                    if (entryprobe->marked.compare_exchange_strong(expected, true, std::memory_order_acq_rel)) {
                        auto* raw = localBuf82.storeTuple();
                        new (raw) std::tuple<std::string_view>(s_name62);
                    }
                }
            }
        }
    }
});
for (auto& head : joinHT73) {
    auto* entry = head.load();
    while (entry) {
        auto* next = entry->next.load();
        delete entry;
        entry = next;
    }
}
tupleBuffer81.finalize();
unordered_map<tuple<std::string_view>, tuple<int32_t>> aggHT74;
for (auto& buf : tupleBuffer81) { // 186; virtual void p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    for (auto& block : buf.buffers()) { // 189; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        char* base = reinterpret_cast<char*>(block.get()) + sizeof(hpqp::Buffer<std::tuple<std::string_view>>);
        auto* tuples = reinterpret_cast<std::tuple<std::string_view>*>(base);
        for (size_t i = 0; i < block->count; ++i) { // 212; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
            auto& input = tuples[i];
            auto key = std::make_tuple(std::get<0>(input));
            auto it = aggHT74.find(key);
            if (it == aggHT74.end()) { // 230; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>
                aggHT74.insert({ key, std::make_tuple(1) });
            } else { // 264; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>
                auto& agg = it->second;
                std::get<0>(agg) = std::get<0>(agg) + 1;
            }
        }
    }
}
std::vector<std::pair<decltype(aggHT74.begin()->first), decltype(aggHT74.begin()->second)>> entriesVec94(aggHT74.begin(), aggHT74.end());
parallel_for(BlockedRange { 0, entriesVec94.size() }, [&](BlockedRange r) { // 314; virtual void p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    for (size_t i95 = r.begin; i95 < r.end; ++i95) { // 319; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        auto& [key, agg] = entriesVec94[i95];
        std::string_view s_name62 = get<0>(key);
        int32_t countstar____8975 = get<0>(agg);
        auto& localPQ = localPQ80.local();
        if (localPQ.size() < 100) {
            localPQ.push({ countstar____8975, s_name62 });
        } else if (custom_cmp76({ countstar____8975, s_name62 }, localPQ.top())) {
            localPQ.pop();
            localPQ.push({ countstar____8975, s_name62 });
        }
    }
});
for (auto& localPQ : localPQ80) {
    while (!localPQ.empty()) {
        auto& t = localPQ.top();
        if (priority_queue79.size() < 100) {
            priority_queue79.push(t);
        } else if (custom_cmp76(t, priority_queue79.top())) {
            priority_queue79.pop();
            priority_queue79.push(t);
        }
        localPQ.pop();
    }
}
vector<tuple<int32_t, std::string_view>> topKFinalBuffer96;
while (!priority_queue79.empty()) {
    topKFinalBuffer96.push_back(priority_queue79.top());
    priority_queue79.pop();
}
sort(topKFinalBuffer96.begin(), topKFinalBuffer96.end(), custom_cmp76);
for (auto& t : topKFinalBuffer96) { // 118; virtual void p2c::TopK::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    int32_t countstar____8975 = get<0>(t);
    std::string_view s_name62 = get<1>(t);
    if (db.lineitem.tupleCount != 6001215) {
        continue;
    }
    ensure(type_tag<std::string_view>::approx(resultAssert_s_name62[resultAssert_idx], s_name62));
    ensure(type_tag<int32_t>::approx(resultAssert_countstar____8975[resultAssert_idx], countstar____8975));
    resultAssert_idx++;
}
if (db.lineitem.tupleCount == 6001215)
    ensure(resultAssert_idx == resultAssert_s_name62.size());
