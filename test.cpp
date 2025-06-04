params.setParam("impl", "");
params.setParam("variant", "");
PerfEventBlock perfBlock(perf, db.lineitem.tupleCount, params, run == 0);
unsigned resultAssert_idx = 0;
std::vector<char> resultAssert_l_returnflag9 = { 'A', 'N', 'N', 'R' };
std::vector<char> resultAssert_l_linestatus10 = { 'F', 'F', 'O', 'F' };
std::vector<double> resultAssert_sum_l_quantity__2121 = { 37734107.00, 991417.00, 74476040.00, 37719753.00 };
std::vector<double> resultAssert_sum_l_extendedprice__2222 = { 56586554400.73, 1487504710.38, 111701729697.74, 56568041380.90 };
std::vector<double> resultAssert_sum___2323 = { 53758257134.8700, 1413082168.0541, 106118230307.6056, 53741292684.6040 };
std::vector<double> resultAssert_sum___2424 = { 55909065222.827692, 1469649223.194375, 110367043872.497010, 55889619119.831932 };
std::vector<double> resultAssert_avg_l_quantity__2529 = { 25.522005853257337031693, 25.516471920522983476604, 25.502226769584991511361, 25.505793612690770655973 };
std::vector<double> resultAssert_avg_l_extendedprice__2630 = { 38273.129734621672202709109, 38284.467760848303906933649, 38249.117988908269968161612, 38250.854626099657170677611 };
std::vector<double> resultAssert_avg_l_discount__2731 = { 0.049985295838397611622, 0.050093426674216296906, 0.049996586053704080367, 0.050009405830127056468 };
std::vector<int32_t> resultAssert_countstar____2828 = { 1478493, 38854, 2920374, 1478870 };
if (db.lineitem.tupleCount != 6001215) {
    std::cout << "Skipping result check on larger scale factors" << std::endl;
}
struct { // 31; virtual void p2c::Sort::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    bool operator()(const tuple<char, char, double, double, double, double, int32_t, double, double, double>& lhs, const tuple<char, char, double, double, double, double, int32_t, double, double, double>& rhs) const
    { // 32; p2c::Sort::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        if (get<0>(lhs) != get<0>(rhs))
            return get<0>(lhs) < get<0>(rhs);
        if (get<1>(lhs) != get<1>(rhs))
            return get<1>(lhs) < get<1>(rhs);
        return false;
    }
} custom_cmp33;
ParallelTupleBuffer<std::tuple<char, char, double, double, double, double, int32_t, double, double, double>> tupleBuffer34;
ParallelTupleBuffer<std::tuple<char, char, double, double, double, double, double>> tupleBuffer36;
parallel_for(BlockedRange { 0, db.lineitem.tupleCount }, [&](BlockedRange r) { // 38; virtual void p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    auto& localBuf37 = tupleBuffer36.local();
    for (size_t tid38 = r.begin; tid38 < r.end; ++tid38) { // 41; p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        double l_quantity5 = db.lineitem.l_quantity[tid38];
        double l_extendedprice6 = db.lineitem.l_extendedprice[tid38];
        double l_discount7 = db.lineitem.l_discount[tid38];
        double l_tax8 = db.lineitem.l_tax[tid38];
        char l_returnflag9 = db.lineitem.l_returnflag[tid38];
        char l_linestatus10 = db.lineitem.l_linestatus[tid38];
        date l_shipdate11 = db.lineitem.l_shipdate[tid38];
        { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
            bool computedIU017 = std::less_equal()(l_shipdate11, 2451059);
            if (computedIU017) { // 24; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                    double sum___23input18 = std::multiplies()(l_extendedprice6, std::minus()(1.0000000000, l_discount7));
                    { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                        double sum___24input19 = std::multiplies()(std::multiplies()(l_extendedprice6, std::minus()(1.0000000000, l_discount7)), std::plus()(1.0000000000, l_tax8));
                        auto* raw = localBuf37.storeTuple();
                        new (raw) std::tuple<char, char, double, double, double, double, double>(l_returnflag9, l_linestatus10, sum___23input18, sum___24input19, l_quantity5, l_extendedprice6, l_discount7);
                    }
                }
            }
        }
    }
});
tupleBuffer36.finalize();
unordered_map<tuple<char, char>, tuple<double, double, double, double, double, double, double, int32_t>> aggHT20;
for (auto& buf : tupleBuffer36) { // 186; virtual void p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    for (auto& block : buf.buffers()) { // 189; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        char* base = reinterpret_cast<char*>(block.get()) + sizeof(hpqp::Buffer<std::tuple<char, char, double, double, double, double, double>>);
        auto* tuples = reinterpret_cast<std::tuple<char, char, double, double, double, double, double>*>(base);
        for (size_t i = 0; i < block->count; ++i) { // 212; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
            auto& input = tuples[i];
            auto key = std::make_tuple(std::get<0>(input), std::get<1>(input));
            auto it = aggHT20.find(key);
            if (it == aggHT20.end()) { // 230; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>
                aggHT20.insert({ key, std::make_tuple(std::get<4>(input), std::get<5>(input), std::get<2>(input), std::get<3>(input), std::get<4>(input), std::get<5>(input), std::get<6>(input), 1) });
            } else { // 264; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>
                auto& agg = it->second;
                std::get<0>(agg) = std::get<0>(agg) + std::get<4>(input);
                std::get<1>(agg) = std::get<1>(agg) + std::get<5>(input);
                std::get<2>(agg) = std::get<2>(agg) + std::get<2>(input);
                std::get<3>(agg) = std::get<3>(agg) + std::get<3>(input);
                std::get<4>(agg) = std::get<4>(agg) + std::get<4>(input);
                std::get<5>(agg) = std::get<5>(agg) + std::get<5>(input);
                std::get<6>(agg) = std::get<6>(agg) + std::get<6>(input);
                std::get<7>(agg) = std::get<7>(agg) + 1;
            }
        }
    }
}
std::vector<std::pair<decltype(aggHT20.begin()->first), decltype(aggHT20.begin()->second)>> entriesVec39(aggHT20.begin(), aggHT20.end());
parallel_for(BlockedRange { 0, entriesVec39.size() }, [&](BlockedRange r) { // 314; virtual void p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    auto& localBuf35 = tupleBuffer34.local();
    for (size_t i40 = r.begin; i40 < r.end; ++i40) { // 319; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        auto& [key, agg] = entriesVec39[i40];
        char l_returnflag9 = get<0>(key);
        char l_linestatus10 = get<1>(key);
        double sum_l_quantity__2121 = get<0>(agg);
        double sum_l_extendedprice__2222 = get<1>(agg);
        double sum___2323 = get<2>(agg);
        double sum___2424 = get<3>(agg);
        double avg_l_quantity__25prepare25 = get<4>(agg);
        double avg_l_extendedprice__26prepare26 = get<5>(agg);
        double avg_l_discount__27prepare27 = get<6>(agg);
        int32_t countstar____2828 = get<7>(agg);
        { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
            double avg_l_quantity__2529 = std::divides()(avg_l_quantity__25prepare25, countstar____2828);
            { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                double avg_l_extendedprice__2630 = std::divides()(avg_l_extendedprice__26prepare26, countstar____2828);
                { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                    double avg_l_discount__2731 = std::divides()(avg_l_discount__27prepare27, countstar____2828);
                    auto* raw = localBuf35.storeTuple();
                    new (raw) std::tuple<char, char, double, double, double, double, int32_t, double, double, double>(l_returnflag9, l_linestatus10, sum_l_quantity__2121, sum_l_extendedprice__2222, sum___2323, sum___2424, countstar____2828, avg_l_quantity__2529, avg_l_extendedprice__2630, avg_l_discount__2731);
                }
            }
        }
    }
});
tupleBuffer34.finalize();
vector<tuple<char, char, double, double, double, double, int32_t, double, double, double>> sortedVector41;
for (auto& buf : tupleBuffer34) {
    for (auto& block : buf.buffers()) {
        char* base = reinterpret_cast<char*>(block.get()) + sizeof(hpqp::Buffer<std::tuple<char, char, double, double, double, double, int32_t, double, double, double>>);
        auto* tuples = reinterpret_cast<std::tuple<char, char, double, double, double, double, int32_t, double, double, double>*>(base);
        for (size_t i = 0; i < block->count; ++i)
            sortedVector41.push_back(tuples[i]);
    }
}
sort(sortedVector41.begin(), sortedVector41.end(), custom_cmp33);
for (auto& t : sortedVector41) { // 74; virtual void p2c::Sort::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    char l_returnflag9 = get<0>(t);
    char l_linestatus10 = get<1>(t);
    double sum_l_quantity__2121 = get<2>(t);
    double sum_l_extendedprice__2222 = get<3>(t);
    double sum___2323 = get<4>(t);
    double sum___2424 = get<5>(t);
    int32_t countstar____2828 = get<6>(t);
    double avg_l_quantity__2529 = get<7>(t);
    double avg_l_extendedprice__2630 = get<8>(t);
    double avg_l_discount__2731 = get<9>(t);
    if (db.lineitem.tupleCount != 6001215) {
        continue;
    }
    ensure(type_tag<char>::approx(resultAssert_l_returnflag9[resultAssert_idx], l_returnflag9));
    ensure(type_tag<char>::approx(resultAssert_l_linestatus10[resultAssert_idx], l_linestatus10));
    ensure(type_tag<double>::approx(resultAssert_sum_l_quantity__2121[resultAssert_idx], sum_l_quantity__2121));
    ensure(type_tag<double>::approx(resultAssert_sum_l_extendedprice__2222[resultAssert_idx], sum_l_extendedprice__2222));
    ensure(type_tag<double>::approx(resultAssert_sum___2323[resultAssert_idx], sum___2323));
    ensure(type_tag<double>::approx(resultAssert_sum___2424[resultAssert_idx], sum___2424));
    ensure(type_tag<double>::approx(resultAssert_avg_l_quantity__2529[resultAssert_idx], avg_l_quantity__2529));
    ensure(type_tag<double>::approx(resultAssert_avg_l_extendedprice__2630[resultAssert_idx], avg_l_extendedprice__2630));
    ensure(type_tag<double>::approx(resultAssert_avg_l_discount__2731[resultAssert_idx], avg_l_discount__2731));
    ensure(type_tag<int32_t>::approx(resultAssert_countstar____2828[resultAssert_idx], countstar____2828));
    resultAssert_idx++;
}
if (db.lineitem.tupleCount == 6001215)
    ensure(resultAssert_idx == resultAssert_l_returnflag9.size());
