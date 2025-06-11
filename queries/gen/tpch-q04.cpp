params.setParam("impl", "");
params.setParam("variant", "");
PerfEventBlock perfBlock(perf, db.lineitem.tupleCount, params, run == 0);
unsigned resultAssert_idx = 0;
std::vector<std::string_view> resultAssert_o_orderpriority23 = { "1-URGENT", "2-HIGH", "3-MEDIUM", "4-NOT SPECIFIED", "5-LOW" };
std::vector<int32_t> resultAssert_countstar____3331 = { 10594, 10476, 10410, 10556, 10487 };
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
constexpr size_t localHTCapacity40 = 1024;
constexpr size_t num_partitions38 = 64;
HyperLogLog hll39;
struct HashEntry41 {
    std::tuple<std::string_view> key;
    std::tuple<int32_t> result;
    std::atomic<HashEntry41*> next;
};
ParallelPartitionBuffer<HashEntry41, num_partitions38> parallelpartitionbuffer36;
ParallelTupleBuffer<std::tuple<std::string_view>> tupleBuffer42;
struct HashEntry46 {
    std::tuple<int64_t, std::string_view> data;
    std::atomic<bool> marked;
    std::atomic<HashEntry46*> next;
};
ParallelTupleBuffer<HashEntry46> tupleBuffer44;
parallel_for(BlockedRange { 0, db.num_rowgroups("orders") }, [&](BlockedRange rowgroups) { // 39; virtual void p2c::VectorScan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    PQLScan scan(db, "orders");
    auto& localBuf45 = tupleBuffer44.local();
    for (size_t rgid = rowgroups.begin; rgid < rowgroups.end; ++rgid) { // 43; p2c::VectorScan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        auto col_o_orderkey18 = scan.get_column_chunk<int64_t>(rgid, 0);
        auto col_o_orderdate22 = scan.get_column_chunk<date>(rgid, 4);
        auto col_o_orderpriority23 = scan.get_column_chunk<std::string_view>(rgid, 5);
        size_t rowCount = scan.rows_in_rowgroup(rgid);
        for (size_t i = 0; i < rowCount; ++i) { // 53; p2c::VectorScan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
            int64_t o_orderkey18 = col_o_orderkey18[i];
            date o_orderdate22 = col_o_orderdate22[i];
            std::string_view o_orderpriority23 = col_o_orderpriority23[i];
            { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                bool computedIU127 = std::greater_equal()(o_orderdate22, 2449170);
                if (computedIU127) { // 24; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                    { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                        bool computedIU228 = std::less_equal()(o_orderdate22, 2449261);
                        if (computedIU228) { // 24; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                            auto* raw = localBuf45.storeTuple();
                            new (raw) HashEntry46 { std::tuple { o_orderkey18, o_orderpriority23 }, false, nullptr };
                        }
                    }
                }
            }
        }
    }
});
tupleBuffer44.finalize();
// spread threadlocalbuffers to available threads
size_t table_size47 = std::bit_ceil(tupleBuffer44.getTupleCount());
std::vector<std::atomic<HashEntry46*>> joinHT29(table_size47);
for (auto& buf : tupleBuffer44) { // 95; virtual void p2c::LeftSemiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    parallel_for(BlockedRange { 0, buf.getTupleCount() }, [&](BlockedRange r) { // 96; p2c::LeftSemiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        for (size_t i = r.begin; i < r.end; ++i) { // 98; p2c::LeftSemiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
            HashEntry46* current = const_cast<HashEntry46*>(&buf[i]);
            // Hash key from the tuple
            auto h0 = murmur::hash64bit(get<0>(current->data));
            size_t hash = p2c::combineHashes(h0);
            size_t bucket = hash & (table_size47 - 1);
            // Atomic CAS loop
            HashEntry46* oldPointer;
            do { // 134; p2c::LeftSemiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>
                oldPointer = joinHT29[bucket].load(std::memory_order_relaxed);
                current->next.store(oldPointer, std::memory_order_relaxed);
            } while (!joinHT29[bucket].compare_exchange_strong(
                oldPointer, current,
                std::memory_order_release,
                std::memory_order_relaxed));
        }
    });
}
parallel_for(BlockedRange { 0, db.num_rowgroups("lineitem") }, [&](BlockedRange rowgroups) { // 39; virtual void p2c::VectorScan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    PQLScan scan(db, "lineitem");
    auto& localBuf43 = tupleBuffer42.local();
    for (size_t rgid = rowgroups.begin; rgid < rowgroups.end; ++rgid) { // 43; p2c::VectorScan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        auto col_l_orderkey1 = scan.get_column_chunk<int64_t>(rgid, 0);
        auto col_l_commitdate12 = scan.get_column_chunk<date>(rgid, 11);
        auto col_l_receiptdate13 = scan.get_column_chunk<date>(rgid, 12);
        size_t rowCount = scan.rows_in_rowgroup(rgid);
        for (size_t i = 0; i < rowCount; ++i) { // 53; p2c::VectorScan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
            int64_t l_orderkey1 = col_l_orderkey1[i];
            date l_commitdate12 = col_l_commitdate12[i];
            date l_receiptdate13 = col_l_receiptdate13[i];
            { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                bool computedIU017 = std::less()(l_commitdate12, l_receiptdate13);
                if (computedIU017) { // 24; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                    auto h0 = murmur::hash64bit(l_orderkey1);
                    size_t hash = p2c::combineHashes(h0);
                    size_t pos_semi_probe = hash & (table_size47 - 1);
                    for (auto* entryprobe = joinHT29[pos_semi_probe].load(); entryprobe != nullptr; entryprobe = entryprobe->next.load()) { // 199; p2c::LeftSemiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                        bool keyMatch = get<0>(entryprobe->data) == l_orderkey1;
                        if (keyMatch) {
                            std::string_view o_orderpriority23 = get<1>(entryprobe->data);
                            bool expected = false;
                            if (entryprobe->marked.compare_exchange_strong(expected, true, std::memory_order_acq_rel)) {
                                using Output48 = std::tuple<std::string_view>;
                                auto* raw = (Output48*)localBuf43.storeTuple();
                                *raw = Output48 { o_orderpriority23 };
                            }
                        }
                    }
                }
            }
        }
    }
});
tupleBuffer42.finalize();
enumerable_thread_specific<std::array<HyperLogLog, num_partitions38>> threadLocalHLLs49([&]() {
    return std::array<HyperLogLog, num_partitions38> {};
});
enumerable_thread_specific<std::unordered_map<std::tuple<std::string_view>, std::tuple<int32_t>>> localHT50([&]() {
    return std::unordered_map<std::tuple<std::string_view>, std::tuple<int32_t>> {};
});
enumerable_thread_specific<size_t> localHTEntryCount51([&]() {
    return 0;
});
using TupleTypeGroupBy52 = std::tuple<std::string_view>;
for (auto& buf : tupleBuffer42) { // 276; virtual void p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    parallel_for_phase_1(BlockedRange { 0, buf.getTupleCount() }, [&](BlockedRange r) { // 280; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        auto& localHT = localHT50.local();
        auto& entryCount = localHTEntryCount51.local();
        auto& localPartitions = parallelpartitionbuffer36.local();
        auto& localHLLs = threadLocalHLLs49.local();
        for (size_t i = r.begin; i < r.end; ++i) { // 295; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
            const TupleTypeGroupBy52& input = buf[i];
            auto key = std::make_tuple(std::get<0>(input));
            auto it = localHT.find(key);
            if (it == localHT.end()) { // 309; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>
                if (entryCount >= localHTCapacity40) { // 313; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>::<lambda()>
                    for (const auto& [k, v] : localHT) { // 315; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>::<lambda()>::<lambda()>
                        std::string_view o_orderpriority23 = get<0>(k);
                        int32_t countstar____3331 = get<0>(v);
                        std::string tmp0(get<0>(k));
                        auto h0 = murmur::murmurHash(tmp0.data(), tmp0.size());
                        size_t hash = p2c::combineHashes(h0);
                        size_t partitionId = hash & (num_partitions38 - 1); // q02 and q03 always put into partition0 ( with top bits ) so get low 8 bits for partitioning
                        localHLLs[partitionId].add(hash);
                        auto* raw = localPartitions[partitionId].storeTuple();
                        new (raw) HashEntry41 { std::tuple { o_orderpriority23 }, std::tuple { countstar____3331 }, nullptr };
                    }
                    localHT.clear();
                    entryCount = 0;
                }
                localHT[key] = std::make_tuple(1);
                entryCount += 1;
            } else { // 443; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>
                auto& agg = it->second;
                std::get<0>(agg) = std::get<0>(agg) + 1;
            }
        }
        for (const auto& [k, v] : localHT) { // 480; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
            std::string_view o_orderpriority23 = get<0>(k);
            int32_t countstar____3331 = get<0>(v);
            std::string tmp0(get<0>(k));
            auto h0 = murmur::murmurHash(tmp0.data(), tmp0.size());
            size_t hash = p2c::combineHashes(h0);
            size_t partitionId = hash & (num_partitions38 - 1); // q02 and q03 always put into partition0 ( with top bits ) so get low 8 bits for partitioning
            localHLLs[partitionId].add(hash);
            auto* raw = localPartitions[partitionId].storeTuple();
            new (raw) HashEntry41 { std::tuple { o_orderpriority23 }, std::tuple { countstar____3331 }, nullptr };
        }
        localHT.clear();
        entryCount = 0;
    });
}
parallelpartitionbuffer36.finalize();
std::vector<HyperLogLog> mergedHLLs53(num_partitions38);
for (const auto& localHLLs : threadLocalHLLs49) { // 589; virtual void p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    for (size_t pid = 0; pid < num_partitions38; ++pid) { // 591; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        mergedHLLs53[pid].merge(localHLLs[pid]);
    }
}
std::vector<size_t> estimated_cardinalities55(num_partitions38);
for (size_t pid = 0; pid < num_partitions38; ++pid) { // 612; virtual void p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    estimated_cardinalities55[pid] = std::bit_ceil(mergedHLLs53[pid].estimate());
}
size_t total_table_size56 = 0;
for (size_t pid = 0; pid < num_partitions38; ++pid) { // 624; virtual void p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    total_table_size56 += estimated_cardinalities55[pid];
}
size_t no_distinct_keysin_p057 = 0;
size_t capacity58 = total_table_size56;
std::vector<std::atomic<HashEntry41*>> castable59(capacity58);
std::mutex mu60;
parallel_for(BlockedRange { 0, num_partitions38 }, [&](BlockedRange r) { // 712; virtual void p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    thread_local size_t local_count = 0;
    size_t shift = std::countr_zero(num_partitions38);
    for (size_t pid61 = r.begin; pid61 < r.end; ++pid61) { // 720; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        ++local_count;
        for (const auto& threadPartitionArray : parallelpartitionbuffer36) { // 729; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
            const auto& buf = threadPartitionArray[pid61];
            for (size_t i62 = 0; i62 < buf.getTupleCount(); ++i62) { // 734; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>
                HashEntry41* current = const_cast<HashEntry41*>(&buf[i62]);
                // Hash key from the tuple
                std::string tmp0(get<0>(current->key));
                auto h0 = murmur::murmurHash(tmp0.data(), tmp0.size());
                size_t hash = p2c::combineHashes(h0);
                size_t bucket = (hash >> shift) & (capacity58 - 1);
                HashEntry41* head = castable59[bucket].load(std::memory_order_acquire);
                bool found = false;
                for (HashEntry41* entry = head; entry != nullptr; entry = entry->next.load(std::memory_order_relaxed)) { // 776; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>::<lambda()>
                    if (entry->key == current->key) { // 779; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>::<lambda()>::<lambda()>
                        auto& aggRef = *entry;
                        std::get<0>(aggRef.result) = std::get<0>(aggRef.result) + std::get<0>(current->result);
                        found = true;
                        break;
                    }
                }
                if (found)
                    continue;
                // Atomic CAS loop
                HashEntry41* oldPointer;
                do { // 849; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>::<lambda()>
                    oldPointer = castable59[bucket].load(std::memory_order_relaxed);
                    current->next.store(oldPointer, std::memory_order_relaxed);
                } while (!castable59[bucket].compare_exchange_strong(
                    oldPointer, current,
                    std::memory_order_release,
                    std::memory_order_relaxed));
            }
        }
    }
});
parallel_for(BlockedRange { 0, capacity58 }, [&](BlockedRange r) { // 886; virtual void p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    auto& localBuf35 = tupleBuffer34.local();
    for (size_t i63 = r.begin; i63 < r.end; ++i63) { // 891; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        auto* entry = castable59[i63].load(std::memory_order_acquire);
        while (entry) { // 894; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
            std::string_view o_orderpriority23 = get<0>(entry->key);
            int32_t countstar____3331 = get<0>(entry->result);
            entry = entry->next.load(std::memory_order_relaxed);
            auto* raw = localBuf35.storeTuple();
            new (raw) std::tuple<std::string_view, int32_t>(o_orderpriority23, countstar____3331);
        }
    }
});
tupleBuffer34.finalize();
vector<tuple<std::string_view, int32_t>> sortedVector64;
for (auto& buf : tupleBuffer34) {
    for (auto& block : buf.buffers()) {
        char* base = reinterpret_cast<char*>(block.get()) + sizeof(hpqp::Buffer<std::tuple<std::string_view, int32_t>>);
        auto* tuples = reinterpret_cast<std::tuple<std::string_view, int32_t>*>(base);
        for (size_t i = 0; i < block->count; ++i)
            sortedVector64.push_back(tuples[i]);
    }
}
sort(sortedVector64.begin(), sortedVector64.end(), custom_cmp33);
for (auto& t : sortedVector64) { // 74; virtual void p2c::Sort::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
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
