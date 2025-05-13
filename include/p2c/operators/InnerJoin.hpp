#pragma once
#include "Operator.hpp"
#include "HashJoin.hpp"

namespace p2c {

// hash join operator
struct InnerJoin : public HashJoin {

    std::unique_ptr<Exp> joinCond;
   

    // constructor
    InnerJoin(std::unique_ptr<Operator> left,
        std::unique_ptr<Operator> right,
        const std::vector<IU*>& leftKeyIUs,
        const std::vector<IU*>& rightKeyIUs,
        std::unique_ptr<Exp> joinCond)
  : HashJoin(std::move(left), std::move(right), leftKeyIUs, rightKeyIUs), joinCond(std::move(joinCond)) {}

    // destructor
    ~InnerJoin() {}

    IUSet availableIUs() override { return left->availableIUs() | right->availableIUs(); }

    void produce(const IUSet& required, ConsumerFn consume, MorselInitFn init) override {
        // figure out where required IUs come from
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

        auto tupleValues = leftPayloadIUs.v.empty()
            ? formatVarnames(leftKeyIUs)
            : fmt::format("{}, {}", formatVarnames(leftKeyIUs), formatVarnames(leftPayloadIUs.v));

        auto tupleTypes = leftPayloadIUs.v.empty()
            ? formatTypes(leftKeyIUs)
            : fmt::format("{}, {}", formatTypes(leftKeyIUs), formatTypes(leftPayloadIUs.v));

        fmt::print("ParallelTupleBuffer<std::tuple<{}>> {};\n", 
            tupleTypes, tupleBufVar);

        
           // Left side → produce and store tuples
        left->produce(leftRequiredIUs, [&]() {
            // Allocate raw memory slot from local buffer
            fmt::print("auto* raw = {}.storeTuple();\n", localBufVar);

            // Placement new → construct tuple in-place (safe + correct!)
            fmt::print("new (raw) std::tuple<{}>({});\n", tupleTypes, tupleValues);

        }, [&]() {
                fmt::print("auto& {} = {}.local();\n", localBufVar, tupleBufVar);
            } );

           // Finalize tuple buffer
        fmt::print("{}.finalize();\n", tupleBufVar);

        auto payloadTuple = leftPayloadIUs.v.empty() 
            ? "tuple<>" 
            : fmt::format("tuple<{}>", formatTypes(leftPayloadIUs.v));

        fmt::print("unordered_multimap<tuple<{}>, {}> {};\n",
            formatTypes(leftKeyIUs), payloadTuple, ht.varname);

        // Begin outer loop: for (auto& buf : tupleBufVar)
        genBlock(fmt::format("for (auto& buf : {})", tupleBufVar), [&]() {
            
            // Begin inner loop: for (auto& block : buf.buffers())
            genBlock("for (auto& block : buf.buffers())", [&]() {
                
                fmt::print("char* base = reinterpret_cast<char*>(block.get()) + sizeof(hpqp::Buffer<std::tuple<{}>>);\n",
                    tupleTypes);

                fmt::print("auto* tuples = reinterpret_cast<std::tuple<{}>*>(base);\n",
                    tupleTypes);

                
                    genBlock("for (size_t i = 0; i < block->count; ++i)", [&]() {
                        fmt::print("{}.insert(std::make_pair(std::make_tuple(", ht.varname);
                    
                        // Emit key fields
                        for (size_t i = 0; i < leftKeyIUs.size(); i++) {
                            if (i != 0) fmt::print(", ");
                            fmt::print("std::get<{}>(tuples[i])", i);
                        }
                    
                        fmt::print("), std::make_tuple(");
                    
                        // Emit payload fields
                        for (size_t i = 0; i < leftPayloadIUs.v.size(); i++) {
                            if (i != 0) fmt::print(", ");
                            fmt::print("std::get<{}>(tuples[i])", leftKeyIUs.size() + i);
                        }
                    
                        
                    
                        fmt::print(")));\n");
                    });
                    


                
            });
        });

        

        // probe hash table
        right->produce(rightRequiredIUs, [&]() {
            // iterate over matches
            genBlock(
                fmt::format("for (auto range = {}.equal_range({{{}}}); range.first!=range.second; "
                            "range.first++)",
                            ht.varname, formatVarnames(rightKeyIUs)),
                [&]() {
                    // unpack payload
                    unsigned countP = 0;
                    for (IU* iu : leftPayloadIUs)
                        provideIU(iu, fmt::format("get<{}>(range.first->second)", countP++));
                    // unpack keys if needed
                    for (unsigned i = 0; i < leftKeyIUs.size(); i++) {
                        IU* iu = leftKeyIUs[i];
                        if (required.contains(iu))
                            provideIU(iu, fmt::format("get<{}>(range.first->first)", i));
                    }
                    if (joinCond) {
                        genBlock(fmt::format("if ({})", joinCond->compile()), [&]() {
                            
                            consume();
                        });
                    } else {
                        
                        consume();
                    }
                    
                });
        },init );
    }
};

}  // namespace p2c
