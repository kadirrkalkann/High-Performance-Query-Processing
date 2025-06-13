params.setParam("impl", "");
params.setParam("variant", "");
PerfEventBlock perfBlock(perf, db.lineitem.tupleCount, params, run == 0);
unsigned resultAssert_idx = 0;
std::vector<std::string_view> resultAssert_o_orderpriority23 = { { "1-URGENT", "2-HIGH", "3-MEDIUM", "4-NOT SPECIFIED", "5-LOW" } };
std::vector<int32_t> resultAssert_countstar____3331 = { { 10594, 10476, 10410, 10556, 10487 } };
if (db.lineitem.tupleCount != 6001215) {
    std::cout << "Skipping result check on larger scale factors" << std::endl;
}
struct { // 31; virtual void p2c::Sort::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    bool operator()(const tuple<std::string_view, int32_t>& lhs, const tuple<std::string_view, int32_t>& rhs) const
    { // 32; p2c::Sort::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        if (get<0>(lhs) != get<0>(rhs))
            return get<0>(lhs) < get<0>(rhs);
        return false;
    }
} custom_cmp33;
ParallelTupleBuffer<std::tuple<std::string_view, int32_t>> tupleBuffer34;
ParallelTupleBuffer<std::tuple<std::string_view>> tupleBuffer36;
struct HashEntry38 {
    std::tuple<int64_t, std::string_view> data;
    std::atomic<bool> marked = false;
    std::atomic<HashEntry38*> next;
};
std::vector<std::atomic<HashEntry38*>> joinHT29(1 << 20);
parallel_for(4, BlockedRange { 0, db.orders.tupleCount }, [&](BlockedRange r) { // 38; virtual void p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    for (size_t tid39 = r.begin; tid39 < r.end; ++tid39) { // 41; p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        int64_t o_orderkey18 = db.orders.o_orderkey[tid39];
        date o_orderdate22 = db.orders.o_orderdate[tid39];
        std::string_view o_orderpriority23 = db.orders.o_orderpriority[tid39];
        { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
            bool computedIU127 = std::greater_equal()(o_orderdate22, 2449170);
            if (computedIU127) { // 24; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                    bool computedIU228 = std::less_equal()(o_orderdate22, 2449261);
                    if (computedIU228) { // 24; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                        auto keysemi = std::make_tuple(o_orderkey18);
                        auto datasemi = std::make_tuple(o_orderkey18, o_orderpriority23);
                        size_t pos = std::hash<std::tuple<int64_t>>()(keysemi) % (1 << 20);
                        auto* entry = new HashEntry38 { datasemi, false, nullptr };
                        HashEntry38* oldHead = joinHT29[pos].load(std::memory_order_relaxed);
                        do {
                            entry->next.store(oldHead, std::memory_order_relaxed);
                        } while (!joinHT29[pos].compare_exchange_weak(
                            oldHead, entry, std::memory_order_release, std::memory_order_relaxed));
                    }
                }
            }
        }
    }
});
parallel_for(4, BlockedRange { 0, db.lineitem.tupleCount }, [&](BlockedRange r) { // 38; virtual void p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    auto& localBuf37 = tupleBuffer36.local();
    for (size_t tid40 = r.begin; tid40 < r.end; ++tid40) { // 41; p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        int64_t l_orderkey1 = db.lineitem.l_orderkey[tid40];
        date l_commitdate12 = db.lineitem.l_commitdate[tid40];
        date l_receiptdate13 = db.lineitem.l_receiptdate[tid40];
        { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
            bool computedIU017 = std::less()(l_commitdate12, l_receiptdate13);
            if (computedIU017) { // 24; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                auto probe_semi_key = std::make_tuple(l_orderkey1);
                size_t pos_semi_probe = std::hash<std::tuple<int64_t>>()(probe_semi_key) % (1 << 20);
                for (auto* entryprobe = joinHT29[pos_semi_probe].load(); entryprobe != nullptr; entryprobe = entryprobe->next.load()) { // 97; p2c::LeftSemiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                    bool keyMatch = get<0>(entryprobe->data) == l_orderkey1;
                    if (keyMatch) {
                        std::string_view o_orderpriority23 = get<1>(entryprobe->data);
                        bool expected = false;
                        if (entryprobe->marked.compare_exchange_strong(expected, true, std::memory_order_acq_rel)) {
                            auto* raw = localBuf37.storeTuple();
                            new (raw) std::tuple<std::string_view>(o_orderpriority23);
                        }
                    }
                }
            }
        }
    }
});
for (auto& head : joinHT29) {
    auto* entry = head.load();
    while (entry) {
        auto* next = entry->next.load();
        delete entry;
        entry = next;
    }
}
tupleBuffer36.finalize();
unordered_map<tuple<std::string_view>, tuple<int32_t>> aggHT30;
for (auto& buf : tupleBuffer36) { // 186; virtual void p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    for (auto& block : buf.buffers()) { // 189; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        char* base = reinterpret_cast<char*>(block.get()) + sizeof(hpqp::Buffer<std::tuple<std::string_view>>);
        auto* tuples = reinterpret_cast<std::tuple<std::string_view>*>(base);
        for (size_t i = 0; i < block->count; ++i) { // 212; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
            auto& input = tuples[i];
            auto key = std::make_tuple(std::get<0>(input));
            auto it = aggHT30.find(key);
            if (it == aggHT30.end()) { // 230; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>
                aggHT30.insert({ key, std::make_tuple(1) });
            } else { // 264; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>
                auto& agg = it->second;
                std::get<0>(agg) = std::get<0>(agg) + 1;
            }
        }
    }
}
std::vector<std::pair<decltype(aggHT30.begin()->first), decltype(aggHT30.begin()->second)>> entriesVec41(aggHT30.begin(), aggHT30.end());
parallel_for(4, BlockedRange { 0, entriesVec41.size() }, [&](BlockedRange r) { // 314; virtual void p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    auto& localBuf35 = tupleBuffer34.local();
    for (size_t i42 = r.begin; i42 < r.end; ++i42) { // 319; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        auto& [key, agg] = entriesVec41[i42];
        std::string_view o_orderpriority23 = get<0>(key);
        int32_t countstar____3331 = get<0>(agg);
        auto* raw = localBuf35.storeTuple();
        new (raw) std::tuple<std::string_view, int32_t>(o_orderpriority23, countstar____3331);
    }
});
tupleBuffer34.finalize();
vector<tuple<std::string_view, int32_t>> sortedVector43;
for (auto& buf : tupleBuffer34) {
    for (auto& block : buf.buffers()) {
        char* base = reinterpret_cast<char*>(block.get()) + sizeof(hpqp::Buffer<std::tuple<std::string_view, int32_t>>);
        auto* tuples = reinterpret_cast<std::tuple<std::string_view, int32_t>*>(base);
        for (size_t i = 0; i < block->count; ++i)
            sortedVector43.push_back(tuples[i]);
    }
}
sort(sortedVector43.begin(), sortedVector43.end(), custom_cmp33);
for (auto& t : sortedVector43) { // 74; virtual void p2c::Sort::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    std::string_view o_orderpriority23 = get<0>(t);
    int32_t countstar____3331 = get<1>(t);
    if (db.lineitem.tupleCount != 6001215) {
        continue;
    }
    ensure(type_tag<std::string_view>::approx(resultAssert_o_orderpriority23[resultAssert_idx], o_orderpriority23));
    ensure(type_tag<int32_t>::approx(resultAssert_countstar____3331[resultAssert_idx], countstar____3331));
    resultAssert_idx++;
}
if (db.lineitem.tupleCount == 6001215)
    ensure(resultAssert_idx == resultAssert_o_orderpriority23.size());
