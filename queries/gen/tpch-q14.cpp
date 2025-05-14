params.setParam("impl", "");
params.setParam("variant", "");
PerfEventBlock perfBlock(perf, db.part.tupleCount, params, run == 0);
unsigned resultAssert_idx = 0;
std::vector<double> resultAssert_promo_revenue34 = { { 16.380778 } };
if (db.lineitem.tupleCount != 6001215) {
    std::cout << "Skipping result check on larger scale factors" << std::endl;
}
ParallelTupleBuffer<std::tuple<double, double>> tupleBuffer35;
struct HashEntry37 {
    std::tuple<int32_t, double, double> data;
    std::atomic<HashEntry37*> next;
};
std::vector<std::atomic<HashEntry37*>> joinHT28(1 << 20);
parallel_for(4, BlockedRange { 0, db.lineitem.tupleCount }, [&](BlockedRange r) { // 38; virtual void p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    auto& localBuf36 = tupleBuffer35.local();
    for (size_t tid38 = r.begin; tid38 < r.end; ++tid38) { // 41; p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        int32_t l_partkey11 = db.lineitem.l_partkey[tid38];
        double l_extendedprice15 = db.lineitem.l_extendedprice[tid38];
        double l_discount16 = db.lineitem.l_discount[tid38];
        date l_shipdate20 = db.lineitem.l_shipdate[tid38];
        { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
            bool computedIU026 = std::greater_equal()(l_shipdate20, 2449962);
            if (computedIU026) { // 24; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                    bool computedIU127 = std::less_equal()(l_shipdate20, 2449991);
                    if (computedIU127) { // 24; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                        auto keyinner = std::make_tuple(l_partkey11);
                        auto datainner = std::make_tuple(l_partkey11, l_extendedprice15, l_discount16);
                        size_t pos = std::hash<std::tuple<int32_t>>()(keyinner) % (1 << 20);
                        auto* entry = new HashEntry37 { datainner, nullptr };
                        HashEntry37* oldHead = joinHT28[pos].load(std::memory_order_relaxed);
                        do {
                            entry->next.store(oldHead, std::memory_order_relaxed);
                        } while (!joinHT28[pos].compare_exchange_weak(
                            oldHead, entry, std::memory_order_release, std::memory_order_relaxed));
                    }
                }
            }
        }
    }
});
parallel_for(4, BlockedRange { 0, db.part.tupleCount }, [&](BlockedRange r) { // 38; virtual void p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    auto& localBuf36 = tupleBuffer35.local();
    for (size_t tid39 = r.begin; tid39 < r.end; ++tid39) { // 41; p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        int32_t p_partkey1 = db.part.p_partkey[tid39];
        std::string_view p_type5 = db.part.p_type[tid39];
        auto probeinnerkey = std::make_tuple(p_partkey1);
        size_t pos_inner_probe = std::hash<std::tuple<int32_t>>()(probeinnerkey) % (1 << 20);
        for (auto* entryprobe = joinHT28[pos_inner_probe].load(); entryprobe != nullptr; entryprobe = entryprobe->next.load()) { // 89; p2c::InnerJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
            bool keyMatch = get<0>(entryprobe->data) == p_partkey1;
            if (keyMatch) {
                double l_extendedprice15 = get<1>(entryprobe->data);
                double l_discount16 = get<2>(entryprobe->data);
                { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                    double caseVar;
                    if (p_type5.starts_with("PROMO")) { // 76; std::string p2c::CaseExp<ARGS>::compile() [with int ARGS = 1; std::string = std::__cxx11::basic_string<char>]
                        caseVar = std::multiplies()(l_extendedprice15, std::minus()(1.0000000000, l_discount16));
                    } else { // 81; std::string p2c::CaseExp<ARGS>::compile() [with int ARGS = 1; std::string = std::__cxx11::basic_string<char>]
                        caseVar = 0.0000000000;
                    }
                    double sum___31input29 = caseVar;
                    { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                        double sum___32input30 = std::multiplies()(l_extendedprice15, std::minus()(1.0000000000, l_discount16));
                        auto* raw = localBuf36.storeTuple();
                        new (raw) std::tuple<double, double>(sum___31input29, sum___32input30);
                    }
                }
            }
        }
    }
});
for (auto& head : joinHT28) {
    auto* entry = head.load();
    while (entry) {
        auto* next = entry->next.load();
        delete entry;
        entry = next;
    }
}
tupleBuffer35.finalize();
unordered_map<tuple<>, tuple<double, double>> aggHT31;
for (auto& buf : tupleBuffer35) { // 186; virtual void p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    for (auto& block : buf.buffers()) { // 189; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        char* base = reinterpret_cast<char*>(block.get()) + sizeof(hpqp::Buffer<std::tuple<double, double>>);
        auto* tuples = reinterpret_cast<std::tuple<double, double>*>(base);
        for (size_t i = 0; i < block->count; ++i) { // 212; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
            auto& input = tuples[i];
            auto key = std::make_tuple();
            auto it = aggHT31.find(key);
            if (it == aggHT31.end()) { // 230; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>
                aggHT31.insert({ key, std::make_tuple(std::get<0>(input), std::get<1>(input)) });
            } else { // 264; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>
                auto& agg = it->second;
                std::get<0>(agg) = std::get<0>(agg) + std::get<0>(input);
                std::get<1>(agg) = std::get<1>(agg) + std::get<1>(input);
            }
        }
    }
}
std::vector<std::pair<decltype(aggHT31.begin()->first), decltype(aggHT31.begin()->second)>> entriesVec40(aggHT31.begin(), aggHT31.end());
parallel_for(4, BlockedRange { 0, entriesVec40.size() }, [&](BlockedRange r) { // 314; virtual void p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    for (size_t i41 = r.begin; i41 < r.end; ++i41) { // 319; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        auto& [key, agg] = entriesVec40[i41];
        double sum___3132 = get<0>(agg);
        double sum___3233 = get<1>(agg);
        { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
            double promo_revenue34 = std::divides()(std::multiplies()(100.0000000000, sum___3132), sum___3233);
            if (db.lineitem.tupleCount != 6001215) {
                continue;
            }
            ensure(type_tag<double>::approx(resultAssert_promo_revenue34[resultAssert_idx], promo_revenue34));
            resultAssert_idx++;
        }
    }
});
if (db.lineitem.tupleCount == 6001215)
    ensure(resultAssert_idx == resultAssert_promo_revenue34.size());
