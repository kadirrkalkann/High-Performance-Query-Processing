#pragma once
#include "HashJoin.hpp"

namespace p2c {

// hash join operator
struct LeftAntiJoin : public HashJoin {
    IU iterator{"iterator", Type::Undefined};
    std::unique_ptr<Exp> joinCond;

    // constructor
    LeftAntiJoin(std::unique_ptr<Operator> left, std::unique_ptr<Operator> right,
             const std::vector<IU*>& leftKeyIUs,const std::vector<IU*>& rightKeyIUs, std::unique_ptr<Exp>(joinCond)): HashJoin(std::move(left), std::move(right), leftKeyIUs, rightKeyIUs), joinCond(std::move(joinCond)) {}

    // destructor
    ~LeftAntiJoin() {}

    void produce(const IUSet& required, ConsumerFn consume, MorselInitFn init) override {
        IUSet joinCondLeftIUs, joinCondRightIUs;
        if (joinCond) {
            joinCondLeftIUs = joinCond->iusUsed() & left->availableIUs();
            joinCondRightIUs = joinCond->iusUsed() & right->availableIUs();
        }
    
        IUSet leftRequiredIUs = (required & left->availableIUs()) | IUSet(leftKeyIUs);
        if (joinCond) leftRequiredIUs = leftRequiredIUs | joinCondLeftIUs;
        IUSet leftPayloadIUs = leftRequiredIUs - IUSet(leftKeyIUs);
    
        IUSet rightRequiredIUs = (required & right->availableIUs()) | IUSet(rightKeyIUs);
        if (joinCond) rightRequiredIUs = rightRequiredIUs | joinCondRightIUs;
    
        auto tupleBufVar = genVar("tupleBuffer");
        auto localBufVar = genVar("localBuf");
    
        fmt::print("ParallelTupleBuffer<std::tuple<{}, {}>> {};\n",
                   formatTypes(leftKeyIUs), formatTypes(leftPayloadIUs.v), tupleBufVar);
    
        left->produce(leftRequiredIUs, [&]() {
            fmt::print("auto* raw = {}.storeTuple();\n", localBufVar);
            fmt::print("new (raw) std::tuple<{}, {}>({}, {});\n",
                       formatTypes(leftKeyIUs), formatTypes(leftPayloadIUs.v),
                       formatVarnames(leftKeyIUs), formatVarnames(leftPayloadIUs.v));
        }, [&]() {
            fmt::print("auto& {} = {}.local();\n", localBufVar, tupleBufVar);
        });
    
        fmt::print("{}.finalize();\n", tupleBufVar);
    
        fmt::print("unordered_multimap<tuple<{}>, tuple<{}, bool>> {};\n",
                   formatTypes(leftKeyIUs), formatTypes(leftPayloadIUs.v), ht.varname);
    
        genBlock(fmt::format("for (auto& buf : {})", tupleBufVar), [&]() {
            
            genBlock("for (auto& block : buf.buffers())", [&]() {
                fmt::print("char* base = reinterpret_cast<char*>(block.get()) + sizeof(hpqp::Buffer<std::tuple<{}, {}>>);\n",
                           formatTypes(leftKeyIUs), formatTypes(leftPayloadIUs.v));
                fmt::print("auto* tuples = reinterpret_cast<std::tuple<{}, {}>*>(base);\n",
                           formatTypes(leftKeyIUs), formatTypes(leftPayloadIUs.v));
                genBlock("for (size_t i = 0; i < block->count; ++i)", [&]() {
                    fmt::print("{}.insert(std::make_pair(std::make_tuple(", ht.varname);
                    for (size_t i = 0; i < leftKeyIUs.size(); i++) {
                        if (i != 0) fmt::print(", ");
                        fmt::print("std::get<{}>(tuples[i])", i);
                    }
                    fmt::print("), std::make_tuple(");
                    for (size_t i = 0; i < leftPayloadIUs.v.size(); i++) {
                        if (i != 0) fmt::print(", ");
                        fmt::print("std::get<{}>(tuples[i])", leftKeyIUs.size() + i);
                    }
                    fmt::print(", false)));\n");
                });
            });
        });
    
        right->produce(rightRequiredIUs, [&]() {
            genBlock(fmt::format("for (auto range = {}.equal_range({{{}}}); range.first!=range.second; range.first++)",
                                 ht.varname, formatVarnames(rightKeyIUs)), [&]() {

                unsigned countP = 0;
                for (IU* iu : leftPayloadIUs)
                    provideIU(iu, fmt::format("get<{}>(range.first->second)", countP++));
                for (unsigned i = 0; i < leftKeyIUs.size(); i++) {
                    IU* iu = leftKeyIUs[i];
                    if (required.contains(iu))
                        provideIU(iu, fmt::format("get<{}>(range.first->first)", i));
                }
                if (joinCond) {
                    genBlock(fmt::format("if ({})", joinCond->compile()), [&]() {
                        fmt::print("get<{}>(range.first->second) = true;\n", leftPayloadIUs.size());
                    });
                } else {
                    fmt::print("get<{}>(range.first->second) = true;\n", leftPayloadIUs.size());
                }
            });
        }, init);


        // Create indexable vector from hash table
        fmt::print("std::vector<std::pair<decltype({}.begin()->first), decltype({}.begin()->second)>> entriesVec({}.begin(), {}.end());\n",
            ht.varname, ht.varname, ht.varname, ht.varname);

        // Emit parallel for
        genBlock(fmt::format("parallel_for({}, BlockedRange{{0, entriesVec.size()}}, [&](BlockedRange r)", 4), [&]() {
        init(); // morsel init inside thread
        auto iVar = genVar("i");
        genBlock(fmt::format("for (size_t {} = r.begin; {} < r.end; ++{})", iVar, iVar, iVar), [&]() {
        fmt::print("auto& entry = entriesVec[{}];\n", iVar);
        genBlock(fmt::format("if (!get<{}>(entry.second))", leftPayloadIUs.size()), [&]() {
            unsigned count = 0;
            for (IU* iu : leftPayloadIUs)
                provideIU(iu, fmt::format("get<{}>(entry.second)", count++));
            
            for (unsigned i = 0; i < leftKeyIUs.size(); i++) {
                IU* iu = leftKeyIUs[i];
                if (required.contains(iu))
                    provideIU(iu, fmt::format("get<{}>(entry.first)", i));
            }

            consume();
        });
        });
        });
        fmt::print(");\n");

    
        
        
    }
    
    

    IUSet availableIUs() override { return left->availableIUs(); }
};

}  // namespace p2c