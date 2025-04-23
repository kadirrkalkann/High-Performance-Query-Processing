params.setParam("impl", "");
params.setParam("variant", "");
PerfEventBlock perfBlock(perf, db.part.tupleCount, params, run == 0);
unsigned resultAssert37_idx = 0;
std::vector<double> resultAssert37_promo_revenue = { { 16.380778 } };
if (db.lineitem.tupleCount != 6001215) {
    std::cout << "Skipping result check on larger scale factors" << std::endl;
}
unordered_map<tuple<>, tuple<double, double>> aggHT33;
unordered_multimap<tuple<int32_t>, tuple<bool, tuple<double, double>>> joinHT28;
for (uint64_t i = 0; i != db.lineitem.tupleCount; i++) { // 38; virtual void p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn)
    int32_t l_partkey11 = db.lineitem.l_partkey[i];
    double l_extendedprice15 = db.lineitem.l_extendedprice[i];
    double l_discount16 = db.lineitem.l_discount[i];
    date l_shipdate20 = db.lineitem.l_shipdate[i];
    { // 25; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn)::<lambda()>
        bool computedIU026 = std::greater_equal()(l_shipdate20, 2449962);
        if (computedIU026) { // 23; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn)::<lambda()>
            { // 25; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn)::<lambda()>
                bool computedIU127 = std::less_equal()(l_shipdate20, 2449991);
                if (computedIU127) { // 23; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn)::<lambda()>
                    joinHT28.insert({ { l_partkey11 }, { false, { l_extendedprice15, l_discount16 } } });
                }
            }
        }
    }
}
for (uint64_t i = 0; i != db.part.tupleCount; i++) { // 38; virtual void p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn)
    int32_t p_partkey1 = db.part.p_partkey[i];
    std::string_view p_type5 = db.part.p_type[i];
    for (auto range = joinHT28.equal_range({ p_partkey1 }); range.first != range.second; range.first++) { // 83; void p2c::HashJoin::iterateOverMatches(p2c::IU, p2c::IUSet, p2c::ConsumerFn)
        auto& match38 = range.first;
        auto& keys29 = match38->first;
        auto& payload30 = std::get<1>(match38->second);
        double l_extendedprice15 = get<0>(payload30);
        double l_discount16 = get<1>(payload30);
        { // 25; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn)::<lambda()>
            double caseVar;
            if (p_type5.starts_with("PROMO")) { // 76; std::string p2c::CaseExp<ARGS>::compile() [with int ARGS = 1; std::string = std::__cxx11::basic_string<char>]
                caseVar = std::multiplies()(l_extendedprice15, std::minus()(1.0000000000, l_discount16));
            } else { // 81; std::string p2c::CaseExp<ARGS>::compile() [with int ARGS = 1; std::string = std::__cxx11::basic_string<char>]
                caseVar = 0.0000000000;
            }
            double sum___31input31 = caseVar;
            { // 25; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn)::<lambda()>
                double sum___32input32 = std::multiplies()(l_extendedprice15, std::minus()(1.0000000000, l_discount16));
                auto it = aggHT33.find({});
                if (it == aggHT33.end()) { // 96; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn)::<lambda()>
                    aggHT33.insert({ {}, { sum___31input31, sum___32input32 } });
                } else { // 103; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn)::<lambda()>
                    get<0>(it->second) += sum___31input31;
                    get<1>(it->second) += sum___32input32;
                }
            }
        }
        std::get<0>(match38->second) = true;
    }
}
for (auto& it : aggHT33) { // 113; virtual void p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn)
    double sum___3134 = get<0>(it.second);
    double sum___3235 = get<1>(it.second);
    { // 25; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn)::<lambda()>
        double promo_revenue36 = std::divides()(std::multiplies()(100.0000000000, sum___3134), sum___3235);
        if (db.lineitem.tupleCount != 6001215) {
            continue;
        }
        ensure(type_tag<double>::approx(resultAssert37_promo_revenue[resultAssert37_idx], promo_revenue36));
        resultAssert37_idx++;
    }
}
ensure(resultAssert37_idx == resultAssert37_promo_revenue.size());
