params.setParam("impl", "");
params.setParam("variant", "");
PerfEventBlock perfBlock(perf, db.part.tupleCount, params, run == 0);
unsigned resultAssert35_idx = 0;
std::vector<double> resultAssert35_promo_revenue = { { 16.380778 } };
if (db.lineitem.tupleCount != 6001215) {
    std::cerr << "Skipping result check on larger scale factors" << std::endl;
}
ParallelTupleBuffer<std::tuple<double, double>> tupleBuffer36;
ParallelTupleBuffer<std::tuple<int32_t, double, double>> tupleBuffer38;
parallel_for(4, BlockedRange { 0, db.lineitem.tupleCount }, [&](BlockedRange r) { // 38; virtual void p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    auto& localBuf39 = tupleBuffer38.local();
    for (size_t tid40 = r.begin; tid40 < r.end; ++tid40) { // 41; p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        int32_t l_partkey11 = db.lineitem.l_partkey[tid40];
        double l_extendedprice15 = db.lineitem.l_extendedprice[tid40];
        double l_discount16 = db.lineitem.l_discount[tid40];
        date l_shipdate20 = db.lineitem.l_shipdate[tid40];
        { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
            bool computedIU026 = std::greater_equal()(l_shipdate20, 2449962);
            if (computedIU026) { // 24; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                    bool computedIU127 = std::less_equal()(l_shipdate20, 2449991);
                    if (computedIU127) { // 24; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                        auto* raw = localBuf39.storeTuple();
                        new (raw) std::tuple<int32_t, double, double>(l_partkey11, l_extendedprice15, l_discount16);
                    }
                }
            }
        }
    }
});
tupleBuffer38.finalize();
unordered_multimap<tuple<int32_t>, tuple<double, double>> joinHT28;
for (auto& buf : tupleBuffer38) { // 62; virtual void p2c::InnerJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    for (auto& block : buf.buffers()) { // 65; p2c::InnerJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        char* base = reinterpret_cast<char*>(block.get()) + sizeof(hpqp::Buffer<std::tuple<int32_t, double, double>>);
        auto* tuples = reinterpret_cast<std::tuple<int32_t, double, double>*>(base);
        for (size_t i = 0; i < block->count; ++i) { // 75; p2c::InnerJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
            joinHT28.insert(std::make_pair(std::make_tuple(std::get<0>(tuples[i])), std::make_tuple(std::get<1>(tuples[i]), std::get<2>(tuples[i]))));
        }
    }
}
parallel_for(4, BlockedRange { 0, db.part.tupleCount }, [&](BlockedRange r) { // 38; virtual void p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    auto& localBuf37 = tupleBuffer36.local();
    for (size_t tid41 = r.begin; tid41 < r.end; ++tid41) { // 41; p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        int32_t p_partkey1 = db.part.p_partkey[tid41];
        std::string_view p_type5 = db.part.p_type[tid41];
        for (auto range = joinHT28.equal_range({ p_partkey1 }); range.first != range.second; range.first++) { // 94; p2c::InnerJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
            double l_extendedprice15 = get<0>(range.first->second);
            double l_discount16 = get<1>(range.first->second);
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
                    auto* raw = localBuf37.storeTuple();
                    new (raw) std::tuple<double, double>(sum___31input29, sum___32input30);
                }
            }
        }
    }
});
tupleBuffer36.finalize();
unordered_map<tuple<>, tuple<double, double>> aggHT31;
for (auto& buf : tupleBuffer36) { // 123; virtual void p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    for (auto& block : buf.buffers()) { // 126; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        char* base = reinterpret_cast<char*>(block.get()) + sizeof(hpqp::Buffer<std::tuple<double, double>>);
        auto* tuples = reinterpret_cast<std::tuple<double, double>*>(base);
        for (size_t i = 0; i < block->count; ++i) { // 149; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
            auto& input = tuples[i];
            auto key = std::make_tuple();
            auto it = aggHT31.find(key);
            if (it == aggHT31.end()) { // 163; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>
                aggHT31.insert({ key, std::make_tuple(std::get<0>(input), std::get<1>(input)) });
            } else { // 193; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>
                auto& agg = it->second;
                std::get<0>(agg) = std::get<0>(agg) + std::get<0>(input);
                std::get<1>(agg) = std::get<1>(agg) + std::get<1>(input);
            }
        }
    }
}
for (auto& [key, agg] : aggHT31) { // 227; virtual void p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    double sum___3132 = get<0>(agg);
    double sum___3233 = get<1>(agg);
    { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        double promo_revenue34 = std::divides()(std::multiplies()(100.0000000000, sum___3132), sum___3233);
        if (db.lineitem.tupleCount != 6001215) {
            continue;
        }
        ensure(type_tag<double>::approx(resultAssert35_promo_revenue[resultAssert35_idx], promo_revenue34));
        resultAssert35_idx++;
    }
}
if (db.lineitem.tupleCount == 6001215) {
    ensure(resultAssert35_idx == resultAssert35_promo_revenue.size());
}