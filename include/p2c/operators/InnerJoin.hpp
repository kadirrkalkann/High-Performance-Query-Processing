#pragma once
#include "Operator.hpp"
#include "HashJoin.hpp"

namespace p2c {

// hash join operator
struct InnerJoin : public HashJoin {
   

    // constructor
    InnerJoin(std::unique_ptr<Operator> left,
        std::unique_ptr<Operator> right,
        const std::vector<IU*>& leftKeyIUs,
        const std::vector<IU*>& rightKeyIUs,
        std::unique_ptr<Exp> joinCond)
  : HashJoin(std::move(left), std::move(right), leftKeyIUs, rightKeyIUs) {}

    // destructor
    ~InnerJoin() {}

    IUSet availableIUs() override { return left->availableIUs() | right->availableIUs(); }

    void produce(const IUSet& required, ConsumerFn consume, MorselInitFn init) override {
        // figure out where required IUs come from
        IUSet leftRequiredIUs = (required & left->availableIUs()) | IUSet(leftKeyIUs);
        IUSet rightRequiredIUs = (required & right->availableIUs()) | IUSet(rightKeyIUs);
        IUSet leftPayloadIUs =
            leftRequiredIUs - IUSet(leftKeyIUs);  // these we need to store in hash table as payload

        auto tupleBufVar = genVar("tupleBuffer");
        auto localBufVar = genVar("localBuf");

        // Prepare tuple buffer
        fmt::print("ParallelTupleBuffer<std::tuple<{}, {}>> {};\n", 
            formatTypes(leftKeyIUs), formatTypes(leftPayloadIUs.v),
            tupleBufVar);

        
           // Left side → produce and store tuples
        left->produce(leftRequiredIUs, [&]() {
            // Allocate raw memory slot from local buffer
            fmt::print("auto* raw = {}.storeTuple();\n", localBufVar);

            // Placement new → construct tuple in-place (safe + correct!)
            fmt::print("new (raw) std::tuple<{}, {}>({}, {});\n",
                    formatTypes(leftKeyIUs), formatTypes(leftPayloadIUs.v),
                    formatVarnames(leftKeyIUs), formatVarnames(leftPayloadIUs.v));

        }, [&]() {
                fmt::print("auto& {} = {}.local();\n", localBufVar, tupleBufVar);
            } );

           // Finalize tuple buffer
        fmt::print("{}.finalize();\n", tupleBufVar);

        // Build hash table
        fmt::print("unordered_multimap<tuple<{}>, tuple<{}>> {};\n",
            formatTypes(leftKeyIUs), formatTypes(leftPayloadIUs.v), ht.varname);

        // Begin outer loop: for (auto& buf : tupleBufVar)
        genBlock(fmt::format("for (auto& buf : {})", tupleBufVar), [&]() {
            
            // Begin inner loop: for (auto& block : buf.buffers())
            genBlock("for (auto& block : buf.buffers())", [&]() {
                
                fmt::print("char* base = reinterpret_cast<char*>(block.get()) + sizeof(hpqp::Buffer<std::tuple<{}, {}>>);\n",
                formatTypes(leftKeyIUs), formatTypes(leftPayloadIUs.v));

                fmt::print("auto* tuples = reinterpret_cast<std::tuple<{}, {}>*>(base);\n",
                formatTypes(leftKeyIUs), formatTypes(leftPayloadIUs.v));

                
                // Loop over each tuple in the block
                genBlock("for (size_t i = 0; i < block->count; ++i)", [&]() {
                    fmt::print("{}.insert(std::make_pair(std::make_tuple(std::get<0>(tuples[i])), std::make_tuple(",
                            ht.varname);
                    
                    for (size_t p = 0; p < leftPayloadIUs.v.size(); p++) {
                        if (p != 0) fmt::print(", ");
                        fmt::print("std::get<{}>(tuples[i])", 1 + p);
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
                    // consume
                    consume();
                });
        },init );
    }
};

}  // namespace p2c
