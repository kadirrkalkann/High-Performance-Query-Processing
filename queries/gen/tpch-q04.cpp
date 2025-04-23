params.setParam("impl", "");
params.setParam("variant", "");
PerfEventBlock perfBlock(perf, db.lineitem.tupleCount, params, run == 0);
unsigned resultAssert36_idx = 0;
std::vector<std::string_view> resultAssert36_o_orderpriority = { { "1-URGENT", "2-HIGH", "3-MEDIUM", "4-NOT SPECIFIED", "5-LOW" } };
std::vector<int32_t> resultAssert36_countstar____33 = { { 10594, 10476, 10410, 10556, 10487 } };
if (db.lineitem.tupleCount != 6001215) {
    std::cout << "Skipping result check on larger scale factors" << std::endl;
}
struct { // 30; virtual void p2c::Sort::produce(const p2c::IUSet&, p2c::ConsumerFn)
    bool operator()(const tuple<std::string_view, int32_t>& lhs, const tuple<std::string_view, int32_t>& rhs) const
    { // 31; p2c::Sort::produce(const p2c::IUSet&, p2c::ConsumerFn)::<lambda()>
        if (get<0>(lhs) != get<0>(rhs))
            return get<0>(lhs) < get<0>(rhs);
        return false;
    }
} custom_cmp35;
vector<tuple<std::string_view, int32_t>> vector34;
unordered_map<tuple<std::string_view>, tuple<int32_t>> aggHT32;
unordered_multimap<tuple<int64_t>, tuple<bool, tuple<std::string_view>>> joinHT29;
for (uint64_t i = 0; i != db.orders.tupleCount; i++) { // 38; virtual void p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn)
    int64_t o_orderkey18 = db.orders.o_orderkey[i];
    date o_orderdate22 = db.orders.o_orderdate[i];
    std::string_view o_orderpriority23 = db.orders.o_orderpriority[i];
    { // 25; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn)::<lambda()>
        bool computedIU127 = std::greater_equal()(o_orderdate22, 2449170);
        if (computedIU127) { // 23; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn)::<lambda()>
            { // 25; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn)::<lambda()>
                bool computedIU228 = std::less_equal()(o_orderdate22, 2449261);
                if (computedIU228) { // 23; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn)::<lambda()>
                    joinHT29.insert({ { o_orderkey18 }, { false, { o_orderpriority23 } } });
                }
            }
        }
    }
}
for (uint64_t i = 0; i != db.lineitem.tupleCount; i++) { // 38; virtual void p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn)
    int64_t l_orderkey1 = db.lineitem.l_orderkey[i];
    date l_commitdate12 = db.lineitem.l_commitdate[i];
    date l_receiptdate13 = db.lineitem.l_receiptdate[i];
    { // 25; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn)::<lambda()>
        bool computedIU017 = std::less()(l_commitdate12, l_receiptdate13);
        if (computedIU017) { // 23; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn)::<lambda()>
            for (auto range = joinHT29.equal_range({ l_orderkey1 }); range.first != range.second; range.first++) { // 83; void p2c::HashJoin::iterateOverMatches(p2c::IU, p2c::IUSet, p2c::ConsumerFn)
                auto& match37 = range.first;
                auto& keys30 = match37->first;
                auto& payload31 = std::get<1>(match37->second);
                std::string_view o_orderpriority23 = get<0>(payload31);
                if (!std::get<0>(match37->second)) { // 24; p2c::LeftSemiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn)::<lambda()>::<lambda()>
                    auto it = aggHT32.find({ o_orderpriority23 });
                    if (it == aggHT32.end()) { // 96; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn)::<lambda()>
                        aggHT32.insert({ { o_orderpriority23 }, { 1 } });
                    } else { // 103; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn)::<lambda()>
                        get<0>(it->second) += 1;
                    }
                }
                std::get<0>(match37->second) = true;
            }
        }
    }
}
for (auto& it : aggHT32) { // 113; virtual void p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn)
    std::string_view o_orderpriority23 = get<0>(it.first);
    int32_t countstar____3333 = get<0>(it.second);
    vector34.push_back({ o_orderpriority23, countstar____3333 });
}
sort(vector34.begin(), vector34.end(), custom_cmp35);
for (auto& t : vector34) { // 50; virtual void p2c::Sort::produce(const p2c::IUSet&, p2c::ConsumerFn)
    std::string_view o_orderpriority23 = get<0>(t);
    int32_t countstar____3333 = get<1>(t);
    if (db.lineitem.tupleCount != 6001215) {
        continue;
    }
    ensure(type_tag<std::string_view>::approx(resultAssert36_o_orderpriority[resultAssert36_idx], o_orderpriority23));
    ensure(type_tag<int32_t>::approx(resultAssert36_countstar____33[resultAssert36_idx], countstar____3333));
    resultAssert36_idx++;
}
ensure(resultAssert36_idx == resultAssert36_o_orderpriority.size());
