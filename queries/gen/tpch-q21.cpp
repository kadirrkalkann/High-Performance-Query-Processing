params.setParam("impl", "");
params.setParam("variant", "");
PerfEventBlock perfBlock(perf, db.lineitem.tupleCount, params, run == 0);
unsigned resultAssert_idx = 0;
std::vector<std::string_view> resultAssert_s_name62 = { "Supplier#000002829", "Supplier#000005808", "Supplier#000000262", "Supplier#000000496", "Supplier#000002160", "Supplier#000002301", "Supplier#000002540", "Supplier#000003063", "Supplier#000005178", "Supplier#000008331", "Supplier#000002005", "Supplier#000002095", "Supplier#000005799", "Supplier#000005842", "Supplier#000006450", "Supplier#000006939", "Supplier#000009200", "Supplier#000009727", "Supplier#000000486", "Supplier#000000565", "Supplier#000001046", "Supplier#000001047", "Supplier#000001161", "Supplier#000001336", "Supplier#000001435", "Supplier#000003075", "Supplier#000003335", "Supplier#000005649", "Supplier#000006027", "Supplier#000006795", "Supplier#000006800", "Supplier#000006824", "Supplier#000007131", "Supplier#000007382", "Supplier#000008913", "Supplier#000009787", "Supplier#000000633", "Supplier#000001960", "Supplier#000002323", "Supplier#000002490", "Supplier#000002993", "Supplier#000003101", "Supplier#000004489", "Supplier#000005435", "Supplier#000005583", "Supplier#000005774", "Supplier#000007579", "Supplier#000008180", "Supplier#000008695", "Supplier#000009224", "Supplier#000000357", "Supplier#000000436", "Supplier#000000610", "Supplier#000000788", "Supplier#000000889", "Supplier#000001062", "Supplier#000001498", "Supplier#000002056", "Supplier#000002312", "Supplier#000002344", "Supplier#000002596", "Supplier#000002615", "Supplier#000002978", "Supplier#000003048", "Supplier#000003234", "Supplier#000003727", "Supplier#000003806", "Supplier#000004472", "Supplier#000005236", "Supplier#000005906", "Supplier#000006241", "Supplier#000006326", "Supplier#000006384", "Supplier#000006394", "Supplier#000006624", "Supplier#000006629", "Supplier#000006682", "Supplier#000006737", "Supplier#000006825", "Supplier#000007021", "Supplier#000007417", "Supplier#000007497", "Supplier#000007602", "Supplier#000008134", "Supplier#000008234", "Supplier#000009435", "Supplier#000009436", "Supplier#000009564", "Supplier#000009896", "Supplier#000000379", "Supplier#000000673", "Supplier#000000762", "Supplier#000000811", "Supplier#000000821", "Supplier#000001337", "Supplier#000001916", "Supplier#000001925", "Supplier#000002039", "Supplier#000002357", "Supplier#000002483" };
std::vector<int32_t> resultAssert_countstar____8975 = { 20, 18, 17, 17, 17, 17, 17, 17, 17, 17, 16, 16, 16, 16, 16, 16, 16, 16, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12 };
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
constexpr size_t num_partitions83 = 1024;
HyperLogLog hll84;
ParallelPartitionBuffer<std::tuple<std::string_view, int32_t>, num_partitions83> parallelpartitionbuffer81;
ParallelTupleBuffer<std::tuple<std::string_view>> tupleBuffer85;
struct HashEntry89 {
    std::tuple<int64_t, std::string_view, int32_t> data;
    std::atomic<bool> marked;
    std::atomic<HashEntry89*> next;
};
ParallelTupleBuffer<HashEntry89> tupleBuffer87;
struct HashEntry92 {
    std::tuple<int64_t, std::string_view, int32_t> data;
    std::atomic<HashEntry92*> next;
};
ParallelTupleBuffer<HashEntry92> tupleBuffer90;
struct HashEntry95 {
    std::tuple<int64_t, std::string_view, int32_t> data;
    std::atomic<bool> marked;
    std::atomic<HashEntry95*> next;
};
ParallelTupleBuffer<HashEntry95> tupleBuffer93;
struct HashEntry98 {
    std::tuple<int32_t, std::string_view> data;
    std::atomic<HashEntry98*> next;
};
ParallelTupleBuffer<HashEntry98> tupleBuffer96;
parallel_for(BlockedRange { 0, db.supplier.tupleCount }, [&](BlockedRange r) { // 38; virtual void p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    auto& localBuf97 = tupleBuffer96.local();
    for (size_t tid99 = r.begin; tid99 < r.end; ++tid99) { // 41; p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        int32_t s_suppkey61 = db.supplier.s_suppkey[tid99];
        std::string_view s_name62 = db.supplier.s_name[tid99];
        int32_t s_nationkey64 = db.supplier.s_nationkey[tid99];
        { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
            bool computedIU368 = std::equal_to()(s_nationkey64, 20);
            if (computedIU368) { // 24; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                auto* raw = localBuf97.storeTuple();
                new (raw) HashEntry98 { std::tuple { s_suppkey61, s_name62 }, nullptr };
            }
        }
    }
});
tupleBuffer96.finalize();
// spread threadlocalbuffers to available threads
size_t table_size100 = std::bit_ceil(tupleBuffer96.getTupleCount());
std::vector<std::atomic<HashEntry98*>> joinHT69(table_size100);
for (auto& buf : tupleBuffer96) { // 93; virtual void p2c::InnerJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    parallel_for(BlockedRange { 0, buf.getTupleCount() }, [&](BlockedRange r) { // 94; p2c::InnerJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        for (size_t i = r.begin; i < r.end; ++i) { // 96; p2c::InnerJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
            HashEntry98* current = const_cast<HashEntry98*>(&buf[i]);
            // Hash key from the tuple
            int32_t s_suppkey61 = std::get<0>(current->data);
            auto keyinner = std::make_tuple(s_suppkey61);
            size_t hash = std::hash<std::tuple<int32_t>> {}(keyinner);
            size_t bucket = hash & (table_size100 - 1);
            // Atomic CAS loop
            HashEntry98* oldPointer;
            do { // 120; p2c::InnerJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>
                oldPointer = joinHT69[bucket].load(std::memory_order_relaxed);
                current->next.store(oldPointer, std::memory_order_relaxed);
            } while (!joinHT69[bucket].compare_exchange_strong(
                oldPointer, current,
                std::memory_order_release,
                std::memory_order_relaxed));
        }
    });
}
parallel_for(BlockedRange { 0, db.lineitem.tupleCount }, [&](BlockedRange r) { // 38; virtual void p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    auto& localBuf94 = tupleBuffer93.local();
    for (size_t tid101 = r.begin; tid101 < r.end; ++tid101) { // 41; p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        int64_t l_orderkey44 = db.lineitem.l_orderkey[tid101];
        int32_t l_suppkey46 = db.lineitem.l_suppkey[tid101];
        date l_commitdate55 = db.lineitem.l_commitdate[tid101];
        date l_receiptdate56 = db.lineitem.l_receiptdate[tid101];
        { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
            bool computedIU260 = std::greater()(l_receiptdate56, l_commitdate55);
            if (computedIU260) { // 24; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                auto probeinnerkey = std::make_tuple(l_suppkey46);
                size_t hash = std::hash<std::tuple<int32_t>> {}(probeinnerkey);
                size_t pos_inner_probe = hash & (table_size100 - 1);
                for (auto* entryprobe = joinHT69[pos_inner_probe].load(); entryprobe != nullptr; entryprobe = entryprobe->next.load()) { // 152; p2c::InnerJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                    bool keyMatch = get<0>(entryprobe->data) == l_suppkey46;
                    if (keyMatch) {
                        std::string_view s_name62 = get<1>(entryprobe->data);
                        auto* raw = localBuf94.storeTuple();
                        new (raw) HashEntry95 { std::tuple { l_orderkey44, s_name62, l_suppkey46 }, false, nullptr };
                    }
                }
            }
        }
    }
});
tupleBuffer93.finalize();
// spread threadlocalbuffers to available threads
size_t table_size102 = std::bit_ceil(tupleBuffer93.getTupleCount());
std::vector<std::atomic<HashEntry95*>> joinHT70(table_size102);
for (auto& buf : tupleBuffer93) { // 87; virtual void p2c::LeftAntiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    parallel_for(BlockedRange { 0, buf.getTupleCount() }, [&](BlockedRange r) { // 88; p2c::LeftAntiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        for (size_t i = r.begin; i < r.end; ++i) { // 90; p2c::LeftAntiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
            HashEntry95* current = const_cast<HashEntry95*>(&buf[i]);
            // Hash key from the tuple
            int64_t l_orderkey44 = std::get<0>(current->data);
            auto keyinner = std::make_tuple(l_orderkey44);
            size_t hash = std::hash<std::tuple<int64_t>> {}(keyinner);
            size_t bucket = hash & (table_size102 - 1);
            // Atomic CAS loop
            HashEntry95* oldPointer;
            do { // 112; p2c::LeftAntiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>
                oldPointer = joinHT70[bucket].load(std::memory_order_relaxed);
                current->next.store(oldPointer, std::memory_order_relaxed);
            } while (!joinHT70[bucket].compare_exchange_strong(
                oldPointer, current,
                std::memory_order_release,
                std::memory_order_relaxed));
        }
    });
}
parallel_for(BlockedRange { 0, db.lineitem.tupleCount }, [&](BlockedRange r) { // 38; virtual void p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    auto& localBuf91 = tupleBuffer90.local();
    for (size_t tid103 = r.begin; tid103 < r.end; ++tid103) { // 41; p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        int64_t l_orderkey27 = db.lineitem.l_orderkey[tid103];
        int32_t l_suppkey29 = db.lineitem.l_suppkey[tid103];
        date l_commitdate38 = db.lineitem.l_commitdate[tid103];
        date l_receiptdate39 = db.lineitem.l_receiptdate[tid103];
        { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
            bool computedIU143 = std::greater()(l_receiptdate39, l_commitdate38);
            if (computedIU143) { // 24; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                auto probe_anti_key = std::make_tuple(l_orderkey27);
                size_t hash = std::hash<std::tuple<int64_t>> {}(probe_anti_key);
                size_t pos_anti_probe = hash & (table_size102 - 1);
                for (auto* entryanti = joinHT70[pos_anti_probe].load(); entryanti != nullptr; entryanti = entryanti->next.load()) { // 139; p2c::LeftAntiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                    bool keyMatch = get<0>(entryanti->data) == l_orderkey27;
                    if (keyMatch) { // 151; p2c::LeftAntiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
                        std::string_view s_name62 = get<1>(entryanti->data);
                        int32_t l_suppkey46 = get<2>(entryanti->data);
                        int64_t l_orderkey44 = get<0>(entryanti->data);
                        if (std::not_equal_to()(l_suppkey29, l_suppkey46)) { // 163; p2c::LeftAntiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>
                            entryanti->marked.store(true, std::memory_order_release);
                        }
                    }
                }
            }
        }
    }
});
parallel_for(BlockedRange { 0, joinHT70.size() }, [&](BlockedRange r) { // 180; virtual void p2c::LeftAntiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    auto& localBuf91 = tupleBuffer90.local();
    for (size_t i104 = r.begin; i104 < r.end; ++i104) { // 184; p2c::LeftAntiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        HashEntry95* entry = joinHT70[i104].load();
        while (entry) { // 186; p2c::LeftAntiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
            if (!entry->marked.load(std::memory_order_acquire)) { // 188; p2c::LeftAntiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>
                std::string_view s_name62 = std::get<1>(entry->data);
                int32_t l_suppkey46 = std::get<2>(entry->data);
                int64_t l_orderkey44 = std::get<0>(entry->data);
                auto* raw = localBuf91.storeTuple();
                new (raw) HashEntry92 { std::tuple { l_orderkey44, s_name62, l_suppkey46 }, nullptr };
            }
            entry = entry->next.load();
        }
    }
});
tupleBuffer90.finalize();
// spread threadlocalbuffers to available threads
size_t table_size105 = std::bit_ceil(tupleBuffer90.getTupleCount());
std::vector<std::atomic<HashEntry92*>> joinHT72(table_size105);
for (auto& buf : tupleBuffer90) { // 93; virtual void p2c::InnerJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    parallel_for(BlockedRange { 0, buf.getTupleCount() }, [&](BlockedRange r) { // 94; p2c::InnerJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        for (size_t i = r.begin; i < r.end; ++i) { // 96; p2c::InnerJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
            HashEntry92* current = const_cast<HashEntry92*>(&buf[i]);
            // Hash key from the tuple
            int64_t l_orderkey44 = std::get<0>(current->data);
            auto keyinner = std::make_tuple(l_orderkey44);
            size_t hash = std::hash<std::tuple<int64_t>> {}(keyinner);
            size_t bucket = hash & (table_size105 - 1);
            // Atomic CAS loop
            HashEntry92* oldPointer;
            do { // 120; p2c::InnerJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>
                oldPointer = joinHT72[bucket].load(std::memory_order_relaxed);
                current->next.store(oldPointer, std::memory_order_relaxed);
            } while (!joinHT72[bucket].compare_exchange_strong(
                oldPointer, current,
                std::memory_order_release,
                std::memory_order_relaxed));
        }
    });
}
parallel_for(BlockedRange { 0, db.orders.tupleCount }, [&](BlockedRange r) { // 38; virtual void p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    auto& localBuf88 = tupleBuffer87.local();
    for (size_t tid106 = r.begin; tid106 < r.end; ++tid106) { // 41; p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        int64_t o_orderkey17 = db.orders.o_orderkey[tid106];
        char o_orderstatus19 = db.orders.o_orderstatus[tid106];
        { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
            bool computedIU026 = std::equal_to()(o_orderstatus19, 'F');
            if (computedIU026) { // 24; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                auto probeinnerkey = std::make_tuple(o_orderkey17);
                size_t hash = std::hash<std::tuple<int64_t>> {}(probeinnerkey);
                size_t pos_inner_probe = hash & (table_size105 - 1);
                for (auto* entryprobe = joinHT72[pos_inner_probe].load(); entryprobe != nullptr; entryprobe = entryprobe->next.load()) { // 152; p2c::InnerJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                    bool keyMatch = get<0>(entryprobe->data) == o_orderkey17;
                    if (keyMatch) {
                        std::string_view s_name62 = get<1>(entryprobe->data);
                        int32_t l_suppkey46 = get<2>(entryprobe->data);
                        int64_t l_orderkey44 = get<0>(entryprobe->data);
                        auto* raw = localBuf88.storeTuple();
                        new (raw) HashEntry89 { std::tuple { l_orderkey44, s_name62, l_suppkey46 }, false, nullptr };
                    }
                }
            }
        }
    }
});
tupleBuffer87.finalize();
// spread threadlocalbuffers to available threads
size_t table_size107 = std::bit_ceil(tupleBuffer87.getTupleCount());
std::vector<std::atomic<HashEntry89*>> joinHT73(table_size107);
for (auto& buf : tupleBuffer87) { // 95; virtual void p2c::LeftSemiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    parallel_for(BlockedRange { 0, buf.getTupleCount() }, [&](BlockedRange r) { // 96; p2c::LeftSemiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        for (size_t i = r.begin; i < r.end; ++i) { // 98; p2c::LeftSemiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
            HashEntry89* current = const_cast<HashEntry89*>(&buf[i]);
            // Hash key from the tuple
            int64_t l_orderkey44 = std::get<0>(current->data);
            auto keyinner = std::make_tuple(l_orderkey44);
            size_t hash = std::hash<std::tuple<int64_t>> {}(keyinner);
            size_t bucket = hash & (table_size107 - 1);
            // Atomic CAS loop
            HashEntry89* oldPointer;
            do { // 122; p2c::LeftSemiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>
                oldPointer = joinHT73[bucket].load(std::memory_order_relaxed);
                current->next.store(oldPointer, std::memory_order_relaxed);
            } while (!joinHT73[bucket].compare_exchange_strong(
                oldPointer, current,
                std::memory_order_release,
                std::memory_order_relaxed));
        }
    });
}
parallel_for(BlockedRange { 0, db.lineitem.tupleCount }, [&](BlockedRange r) { // 38; virtual void p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    auto& localBuf86 = tupleBuffer85.local();
    for (size_t tid108 = r.begin; tid108 < r.end; ++tid108) { // 41; p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        int64_t l_orderkey1 = db.lineitem.l_orderkey[tid108];
        int32_t l_suppkey3 = db.lineitem.l_suppkey[tid108];
        auto probe_semi_key = std::make_tuple(l_orderkey1);
        size_t hash = std::hash<std::tuple<int64_t>> {}(probe_semi_key);
        size_t pos_semi_probe = hash & (table_size107 - 1);
        for (auto* entryprobe = joinHT73[pos_semi_probe].load(); entryprobe != nullptr; entryprobe = entryprobe->next.load()) { // 167; p2c::LeftSemiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
            bool keyMatch = get<0>(entryprobe->data) == l_orderkey1;
            if (keyMatch) {
                std::string_view s_name62 = get<1>(entryprobe->data);
                int32_t l_suppkey46 = get<2>(entryprobe->data);
                if (std::not_equal_to()(l_suppkey3, l_suppkey46)) { // 197; p2c::LeftSemiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
                    bool expected = false;
                    if (entryprobe->marked.compare_exchange_strong(expected, true, std::memory_order_acq_rel)) {
                        using Output109 = std::tuple<std::string_view>;
                        auto* raw = (Output109*)localBuf86.storeTuple();
                        *raw = Output109 { s_name62 };
                    }
                }
            }
        }
    }
});
tupleBuffer85.finalize();
enumerable_thread_specific<std::array<HyperLogLog, num_partitions83>> threadLocalHLLs110([&]() {
    return std::array<HyperLogLog, num_partitions83> {};
});
enumerable_thread_specific<CustomHashTable<std::tuple<std::string_view>, std::tuple<int32_t>, 1024>> localHT111([&]() {
    return CustomHashTable<std::tuple<std::string_view>, std::tuple<int32_t>, 1024> {};
});
using TupleTypeGroupBy112 = std::tuple<std::string_view>;
for (auto& buf : tupleBuffer85) { // 237; virtual void p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    parallel_for(BlockedRange { 0, buf.getTupleCount() }, [&](BlockedRange r) { // 239; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        auto& localHT = localHT111.local();
        auto& localHLLs = threadLocalHLLs110.local();
        for (size_t i = r.begin; i < r.end; ++i) { // 247; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
            const TupleTypeGroupBy112& input = buf[i];
            if (localHT.isFull()) { // 256; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>
                localHT.evict_to([&](const auto& k, const auto& v) {
                    std::string_view s_name62 = get<0>(k);
                    int32_t countstar____8975 = get<0>(v);
                    size_t hash = std::hash<std::tuple<std::string_view>> {}(k);
                    size_t partitionId = hash & (num_partitions83 - 1); // q02 and q03 always put into partition0 ( with top bits ) so get low 8 bits for partitioning
                    uint64_t randomized1 = hll_hash(hash);
                    localHLLs[partitionId].add(randomized1);
                    auto& buf = parallelpartitionbuffer81.local(partitionId);
                    using Output1113 = std::tuple<std::string_view, int32_t>;
                    auto* raw = (Output1113*)buf.storeTuple();
                    *raw = Output1113 { s_name62, countstar____8975 };
                });
            }
            auto key = std::make_tuple(std::get<0>(input));
            auto* agg = localHT.find(key);
            if (!agg) { // 321; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>
                localHT.insert(key, std::make_tuple(1));
            } else { // 346; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>
                auto& aggRef = *agg;
                std::get<0>(aggRef) = std::get<0>(aggRef) + 1;
            }
        }
        localHT.evict_to([&](const auto& k, const auto& v) {
            std::string_view s_name62 = get<0>(k);
            int32_t countstar____8975 = get<0>(v);
            size_t hash = std::hash<std::tuple<std::string_view>> {}(k);
            size_t partitionId = hash & (num_partitions83 - 1); // q02 and q03 always put into partition0 ( with top bits ) so get low 8 bits for partitioning
            uint64_t randomized = hll_hash(hash);
            localHLLs[partitionId].add(randomized);
            auto& buf = parallelpartitionbuffer81.local(partitionId);
            using Output2114 = std::tuple<std::string_view, int32_t>;
            auto* raw = (Output2114*)buf.storeTuple();
            *raw = Output2114 { s_name62, countstar____8975 };
        });
    });
}
parallelpartitionbuffer81.finalize();
size_t estimated_cardinality115 = 0;
for (const auto& localHLLs : threadLocalHLLs110) { // 457; virtual void p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    for (size_t pid = 0; pid < num_partitions83; ++pid) { // 459; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        size_t estimate = localHLLs[pid].estimate();
        if (estimate > estimated_cardinality115) { // 463; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
            estimated_cardinality115 = estimate;
        }
    }
}
size_t capacity116 = std::bit_ceil(estimated_cardinality115 * num_partitions83);
CustomHLLHashTable<tuple<std::string_view>, tuple<int32_t>> globalHT117(capacity116);
parallel_for(BlockedRange { 0, num_partitions83 }, [&](BlockedRange r) { // 508; virtual void p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    for (size_t pid118 = r.begin; pid118 < r.end; ++pid118) { // 512; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        for (const auto& threadPartitionArray : parallelpartitionbuffer81) { // 513; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
            const auto& buf = threadPartitionArray[pid118];
            for (size_t i119 = 0; i119 < buf.getTupleCount(); ++i119) { // 516; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>
                const std::tuple<std::string_view, int32_t>& entry = buf[i119];
                auto key = std::make_tuple(std::get<0>(entry));
                auto* agg = globalHT117.find(key);
                if (!agg) { // 549; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>::<lambda()>
                    globalHT117.insert(key, std::make_tuple(std::get<1>(entry)));
                    bool inserted = globalHT117.insert(key, std::make_tuple(std::get<1>(entry)));
                    if (!inserted) { // 560; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>::<lambda()>::<lambda()>
                    }
                } else { // 579; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>::<lambda()>
                    auto& aggRef = *agg;
                    std::get<0>(aggRef) = std::get<0>(aggRef) + std::get<1>(entry);
                }
            }
        }
    }
});
parallel_for(BlockedRange { 0, capacity116 }, [&](BlockedRange r) { // 606; virtual void p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    for (size_t i120 = r.begin; i120 < r.end; ++i120) { // 611; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        if (!globalHT117.is_valid(i120))
            continue;
        auto& entry = globalHT117.entry_at(i120);
        const auto& key = entry.key;
        const auto& agg = entry.value;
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
vector<tuple<int32_t, std::string_view>> topKFinalBuffer121;
while (!priority_queue79.empty()) {
    topKFinalBuffer121.push_back(priority_queue79.top());
    priority_queue79.pop();
}
sort(topKFinalBuffer121.begin(), topKFinalBuffer121.end(), custom_cmp76);
for (auto& t : topKFinalBuffer121) { // 118; virtual void p2c::TopK::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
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
