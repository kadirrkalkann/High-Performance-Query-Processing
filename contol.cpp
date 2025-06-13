constexpr size_t num_partitions37 = 1024;
HyperLogLog hll38;
ParallelPartitionBuffer<std::tuple<double, double>, num_partitions37> parallelpartitionbuffer35;
ParallelTupleBuffer<std::tuple<double, double>> tupleBuffer39;
struct HashEntry43 {
    std::tuple<int32_t, double, double> data;
    std::atomic<HashEntry43*> next;
};
ParallelTupleBuffer<HashEntry43> tupleBuffer41;
parallel_for(BlockedRange { 0, db.lineitem.tupleCount }, [&](BlockedRange r) { // 38; virtual void p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    auto& localBuf42 = tupleBuffer41.local();
    for (size_t tid44 = r.begin; tid44 < r.end; ++tid44) { // 41; p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        int32_t l_partkey11 = db.lineitem.l_partkey[tid44];
        double l_extendedprice15 = db.lineitem.l_extendedprice[tid44];
        double l_discount16 = db.lineitem.l_discount[tid44];
        date l_shipdate20 = db.lineitem.l_shipdate[tid44];
        { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
            bool computedIU026 = std::greater_equal()(l_shipdate20, 2449962);
            if (computedIU026) { // 24; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                    bool computedIU127 = std::less_equal()(l_shipdate20, 2449991);
                    if (computedIU127) { // 24; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                        auto* raw = localBuf42.storeTuple();
                        new (raw) HashEntry43 { std::tuple { l_partkey11, l_extendedprice15, l_discount16 }, nullptr };
                    }
                }
            }
        }
    }
});
tupleBuffer41.finalize();
// spread threadlocalbuffers to available threads
size_t table_size45 = std::bit_ceil(tupleBuffer41.getTupleCount());
std::vector<std::atomic<HashEntry43*>> joinHT28(table_size45);
for (auto& buf : tupleBuffer41) { // 93; virtual void p2c::InnerJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    parallel_for(BlockedRange { 0, buf.getTupleCount() }, [&](BlockedRange r) { // 94; p2c::InnerJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        for (size_t i = r.begin; i < r.end; ++i) { // 96; p2c::InnerJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
            HashEntry43* current = const_cast<HashEntry43*>(&buf[i]);
            // Hash key from the tuple
            int32_t l_partkey11 = std::get<0>(current->data);
            auto keyinner = std::make_tuple(l_partkey11);
            size_t hash = std::hash<std::tuple<int32_t>> {}(keyinner);
            size_t bucket = hash & (table_size45 - 1);
            // Atomic CAS loop
            HashEntry43* oldPointer;
            do { // 120; p2c::InnerJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>
                oldPointer = joinHT28[bucket].load(std::memory_order_relaxed);
                current->next.store(oldPointer, std::memory_order_relaxed);
            } while (!joinHT28[bucket].compare_exchange_strong(
                oldPointer, current,
                std::memory_order_release,
                std::memory_order_relaxed));
        }
    });
}