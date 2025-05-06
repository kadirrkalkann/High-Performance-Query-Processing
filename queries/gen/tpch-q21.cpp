params.setParam("impl", "");
params.setParam("variant", "");
PerfEventBlock perfBlock(perf, db.lineitem.tupleCount, params, run == 0);
unsigned resultAssert79_idx = 0;
std::vector<std::string_view> resultAssert79_s_name = { { "Supplier#000002829", "Supplier#000005808", "Supplier#000000262", "Supplier#000000496", "Supplier#000002160", "Supplier#000002301", "Supplier#000002540", "Supplier#000003063", "Supplier#000005178", "Supplier#000008331", "Supplier#000002005", "Supplier#000002095", "Supplier#000005799", "Supplier#000005842", "Supplier#000006450", "Supplier#000006939", "Supplier#000009200", "Supplier#000009727", "Supplier#000000486", "Supplier#000000565", "Supplier#000001046", "Supplier#000001047", "Supplier#000001161", "Supplier#000001336", "Supplier#000001435", "Supplier#000003075", "Supplier#000003335", "Supplier#000005649", "Supplier#000006027", "Supplier#000006795", "Supplier#000006800", "Supplier#000006824", "Supplier#000007131", "Supplier#000007382", "Supplier#000008913", "Supplier#000009787", "Supplier#000000633", "Supplier#000001960", "Supplier#000002323", "Supplier#000002490", "Supplier#000002993", "Supplier#000003101", "Supplier#000004489", "Supplier#000005435", "Supplier#000005583", "Supplier#000005774", "Supplier#000007579", "Supplier#000008180", "Supplier#000008695", "Supplier#000009224", "Supplier#000000357", "Supplier#000000436", "Supplier#000000610", "Supplier#000000788", "Supplier#000000889", "Supplier#000001062", "Supplier#000001498", "Supplier#000002056", "Supplier#000002312", "Supplier#000002344", "Supplier#000002596", "Supplier#000002615", "Supplier#000002978", "Supplier#000003048", "Supplier#000003234", "Supplier#000003727", "Supplier#000003806", "Supplier#000004472", "Supplier#000005236", "Supplier#000005906", "Supplier#000006241", "Supplier#000006326", "Supplier#000006384", "Supplier#000006394", "Supplier#000006624", "Supplier#000006629", "Supplier#000006682", "Supplier#000006737", "Supplier#000006825", "Supplier#000007021", "Supplier#000007417", "Supplier#000007497", "Supplier#000007602", "Supplier#000008134", "Supplier#000008234", "Supplier#000009435", "Supplier#000009436", "Supplier#000009564", "Supplier#000009896", "Supplier#000000379", "Supplier#000000673", "Supplier#000000762", "Supplier#000000811", "Supplier#000000821", "Supplier#000001337", "Supplier#000001916", "Supplier#000001925", "Supplier#000002039", "Supplier#000002357", "Supplier#000002483" } };
std::vector<int32_t> resultAssert79_countstar____89 = { { 20, 18, 17, 17, 17, 17, 17, 17, 17, 17, 16, 16, 16, 16, 16, 16, 16, 16, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12 } };
if (db.lineitem.tupleCount != 6001215) {
    std::cerr << "Skipping result check on larger scale factors" << std::endl;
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
priority_queue<tuple<int32_t, std::string_view>, vector<tuple<int32_t, std::string_view>>, decltype(custom_cmp76)> priority_queue77;
unordered_map<tuple<std::string_view>, tuple<int32_t>> aggHT74;
unordered_multimap<tuple<int64_t>, tuple<std::string_view, int32_t, bool>> joinHT73;
unordered_multimap<tuple<int64_t>, tuple<std::string_view, int32_t>> joinHT72;
unordered_multimap<tuple<int64_t>, tuple<std::string_view, int32_t, bool>> joinHT70;
unordered_multimap<tuple<int32_t>, tuple<std::string_view>> joinHT69;
for (uint64_t i = 0; i != db.supplier.tupleCount; i++) { // 39; virtual void p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    int32_t s_suppkey61 = db.supplier.s_suppkey[i];
    std::string_view s_name62 = db.supplier.s_name[i];
    int32_t s_nationkey64 = db.supplier.s_nationkey[i];
    { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        bool computedIU368 = std::equal_to()(s_nationkey64, 20);
        if (computedIU368) { // 24; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
            joinHT69.insert({ { s_suppkey61 }, { s_name62 } });
        }
    }
}
for (uint64_t i = 0; i != db.lineitem.tupleCount; i++) { // 39; virtual void p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    int64_t l_orderkey44 = db.lineitem.l_orderkey[i];
    int32_t l_suppkey46 = db.lineitem.l_suppkey[i];
    date l_commitdate55 = db.lineitem.l_commitdate[i];
    date l_receiptdate56 = db.lineitem.l_receiptdate[i];
    { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        bool computedIU260 = std::greater()(l_receiptdate56, l_commitdate55);
        if (computedIU260) { // 24; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
            for (auto range = joinHT69.equal_range({ l_suppkey46 }); range.first != range.second; range.first++) { // 43; p2c::InnerJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                std::string_view s_name62 = get<0>(range.first->second);
                joinHT70.insert({ { l_orderkey44 }, { s_name62, l_suppkey46, false } });
            }
        }
    }
}
for (uint64_t i = 0; i != db.lineitem.tupleCount; i++) { // 39; virtual void p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    int64_t l_orderkey27 = db.lineitem.l_orderkey[i];
    int32_t l_suppkey29 = db.lineitem.l_suppkey[i];
    date l_commitdate38 = db.lineitem.l_commitdate[i];
    date l_receiptdate39 = db.lineitem.l_receiptdate[i];
    { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        bool computedIU143 = std::greater()(l_receiptdate39, l_commitdate38);
        if (computedIU143) { // 24; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
            for (auto range = joinHT70.equal_range({ l_orderkey27 }); range.first != range.second; range.first++) { // 50; p2c::LeftAntiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                std::string_view s_name62 = get<0>(range.first->second);
                int32_t l_suppkey46 = get<1>(range.first->second);
                int64_t l_orderkey44 = get<0>(range.first->first);
                if (std::not_equal_to()(l_suppkey29, l_suppkey46)) { // 69; p2c::LeftAntiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
                    get<2>(range.first->second) = true;
                }
            }
        }
    }
}
for (auto& entry : joinHT70) {
    if (!get<2>(entry.second)) {
        std::string_view s_name62 = get<0>(entry.second);
        int32_t l_suppkey46 = get<1>(entry.second);
        int64_t l_orderkey44 = get<0>(entry.first);
        joinHT72.insert({ { l_orderkey44 }, { s_name62, l_suppkey46 } });
    }
}
for (uint64_t i = 0; i != db.orders.tupleCount; i++) { // 39; virtual void p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    int64_t o_orderkey17 = db.orders.o_orderkey[i];
    char o_orderstatus19 = db.orders.o_orderstatus[i];
    { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        bool computedIU026 = std::equal_to()(o_orderstatus19, 'F');
        if (computedIU026) { // 24; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
            for (auto range = joinHT72.equal_range({ o_orderkey17 }); range.first != range.second; range.first++) { // 43; p2c::InnerJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                std::string_view s_name62 = get<0>(range.first->second);
                int32_t l_suppkey46 = get<1>(range.first->second);
                int64_t l_orderkey44 = get<0>(range.first->first);
                joinHT73.insert({ { l_orderkey44 }, { s_name62, l_suppkey46, false } });
            }
        }
    }
}
for (uint64_t i = 0; i != db.lineitem.tupleCount; i++) { // 39; virtual void p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    int64_t l_orderkey1 = db.lineitem.l_orderkey[i];
    int32_t l_suppkey3 = db.lineitem.l_suppkey[i];
    for (auto range = joinHT73.equal_range({ l_orderkey1 }); range.first != range.second; range.first++) { // 58; p2c::LeftSemiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        if (!get<2>(range.first->second)) {
            std::string_view s_name62 = get<0>(range.first->second);
            int32_t l_suppkey46 = get<1>(range.first->second);
            if (std::not_equal_to()(l_suppkey3, l_suppkey46)) { // 82; p2c::LeftSemiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
                get<2>(range.first->second) = true;
                auto key = std::make_tuple(s_name62);
                auto it = aggHT74.find(key);
                if (it == aggHT74.end()) {
                    aggHT74.insert({ key, std::make_tuple(1) });
                } else {
                    auto& agg = it->second;
                    std::get<0>(agg) = std::get<0>(agg) + 1;
                }
            }
        }
    }
}
for (auto& [key, agg] : aggHT74) { // 127; virtual void p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    std::string_view s_name62 = get<0>(key);
    int32_t countstar____8975 = get<0>(agg);
    if (priority_queue77.size() < 100) {
        priority_queue77.push({ countstar____8975, s_name62 });
    } else if (decltype(custom_cmp76)()({ countstar____8975, s_name62 }, priority_queue77.top())) {
        priority_queue77.pop();
        priority_queue77.push({ countstar____8975, s_name62 });
    }
}
vector<tuple<int32_t, std::string_view>> vector78;
while (!priority_queue77.empty()) {
    vector78.push_back(priority_queue77.top());
    priority_queue77.pop();
}
sort(vector78.begin(), vector78.end(), custom_cmp76);
for (auto& t : vector78) { // 76; virtual void p2c::TopK::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    int32_t countstar____8975 = get<0>(t);
    std::string_view s_name62 = get<1>(t);
    if (db.lineitem.tupleCount != 6001215) {
        continue;
    }
    ensure(type_tag<std::string_view>::approx(resultAssert79_s_name[resultAssert79_idx], s_name62));
    ensure(type_tag<int32_t>::approx(resultAssert79_countstar____89[resultAssert79_idx], countstar____8975));
    resultAssert79_idx++;
}
if (db.lineitem.tupleCount == 6001215) {
    ensure(resultAssert79_idx == resultAssert79_s_name.size());
}