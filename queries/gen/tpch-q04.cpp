params.setParam("impl", "");
params.setParam("variant", "");
PerfEventBlock perfBlock(perf, db.lineitem.tupleCount, params, run == 0);
unsigned resultAssert34_idx = 0;
std::vector<std::string_view> resultAssert34_o_orderpriority = { { "1-URGENT", "2-HIGH", "3-MEDIUM", "4-NOT SPECIFIED", "5-LOW" } };
std::vector<int32_t> resultAssert34_countstar____33 = { { 10594, 10476, 10410, 10556, 10487 } };
if (db.lineitem.tupleCount != 6001215) {
    std::cerr << "Skipping result check on larger scale factors" << std::endl;
}
struct { // 31; virtual void p2c::Sort::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    bool operator()(const tuple<std::string_view, int32_t>& lhs, const tuple<std::string_view, int32_t>& rhs) const
    { // 32; p2c::Sort::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        if (get<0>(lhs) != get<0>(rhs))
            return get<0>(lhs) < get<0>(rhs);
        return false;
    }
} custom_cmp33;
vector<tuple<std::string_view, int32_t>> vector32;
ParallelTupleBuffer<std::tuple<std::string_view>> tupleBuffer35;
ParallelTupleBuffer<std::tuple<int64_t, std::string_view>> tupleBuffer37;
parallel_for(4, BlockedRange { 0, db.orders.tupleCount }, [&](BlockedRange r) { // 38; virtual void p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    auto& localBuf38 = tupleBuffer37.local();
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
                        auto* raw = localBuf38.storeTuple();
                        new (raw) std::tuple<int64_t, std::string_view>(o_orderkey18, o_orderpriority23);
                    }
                }
            }
        }
    }
});
tupleBuffer37.finalize();
unordered_multimap<tuple<int64_t>, tuple<std::string_view, bool>> joinHT29;
for (auto& buf : tupleBuffer37) { // 57; virtual void p2c::LeftSemiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    for (auto& block : buf.buffers()) { // 58; p2c::LeftSemiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        char* base = reinterpret_cast<char*>(block.get()) + sizeof(hpqp::Buffer<std::tuple<int64_t, std::string_view>>);
        auto* tuples = reinterpret_cast<std::tuple<int64_t, std::string_view>*>(base);
        for (size_t i = 0; i < block->count; ++i) { // 63; p2c::LeftSemiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
            joinHT29.insert(std::make_pair(std::make_tuple(std::get<0>(tuples[i])), std::make_tuple(std::get<1>(tuples[i]), false)));
        }
    }
}
parallel_for(4, BlockedRange { 0, db.lineitem.tupleCount }, [&](BlockedRange r) { // 38; virtual void p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    auto& localBuf36 = tupleBuffer35.local();
    for (size_t tid40 = r.begin; tid40 < r.end; ++tid40) { // 41; p2c::Scan::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        int64_t l_orderkey1 = db.lineitem.l_orderkey[tid40];
        date l_commitdate12 = db.lineitem.l_commitdate[tid40];
        date l_receiptdate13 = db.lineitem.l_receiptdate[tid40];
        { // 26; p2c::Map::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
            bool computedIU017 = std::less()(l_commitdate12, l_receiptdate13);
            if (computedIU017) { // 24; p2c::Selection::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                for (auto range = joinHT29.equal_range({ l_orderkey1 }); range.first != range.second; range.first++) { // 80; p2c::LeftSemiJoin::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
                    if (!get<1>(range.first->second)) {
                        std::string_view o_orderpriority23 = get<0>(range.first->second);
                        get<1>(range.first->second) = true;
                        auto* raw = localBuf36.storeTuple();
                        new (raw) std::tuple<std::string_view>(o_orderpriority23);
                    }
                }
            }
        }
    }
});
tupleBuffer35.finalize();
unordered_map<tuple<std::string_view>, tuple<int32_t>> aggHT30;
for (auto& buf : tupleBuffer35) { // 123; virtual void p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    for (auto& block : buf.buffers()) { // 126; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>
        char* base = reinterpret_cast<char*>(block.get()) + sizeof(hpqp::Buffer<std::tuple<std::string_view>>);
        auto* tuples = reinterpret_cast<std::tuple<std::string_view>*>(base);
        for (size_t i = 0; i < block->count; ++i) { // 149; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>
            auto& input = tuples[i];
            auto key = std::make_tuple(std::get<0>(input));
            auto it = aggHT30.find(key);
            if (it == aggHT30.end()) { // 163; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>
                aggHT30.insert({ key, std::make_tuple(1) });
            } else { // 193; p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)::<lambda()>::<lambda()>::<lambda()>
                auto& agg = it->second;
                std::get<0>(agg) = std::get<0>(agg) + 1;
            }
        }
    }
}
for (auto& [key, agg] : aggHT30) { // 227; virtual void p2c::GroupBy::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    std::string_view o_orderpriority23 = get<0>(key);
    int32_t countstar____3331 = get<0>(agg);
    vector32.push_back({ o_orderpriority23, countstar____3331 });
}
sort(vector32.begin(), vector32.end(), custom_cmp33);
for (auto& t : vector32) { // 51; virtual void p2c::Sort::produce(const p2c::IUSet&, p2c::ConsumerFn, p2c::MorselInitFn)
    std::string_view o_orderpriority23 = get<0>(t);
    int32_t countstar____3331 = get<1>(t);
    if (db.lineitem.tupleCount != 6001215) {
        continue;
    }
    ensure(type_tag<std::string_view>::approx(resultAssert34_o_orderpriority[resultAssert34_idx], o_orderpriority23));
    ensure(type_tag<int32_t>::approx(resultAssert34_countstar____33[resultAssert34_idx], countstar____3331));
    resultAssert34_idx++;
}
if (db.lineitem.tupleCount == 6001215) {
    ensure(resultAssert34_idx == resultAssert34_o_orderpriority.size());
}