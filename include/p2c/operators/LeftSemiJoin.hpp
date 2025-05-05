#pragma once
#include "HashJoin.hpp"

namespace p2c {

// hash join operator
struct LeftSemiJoin : public HashJoin {

    
    std::unique_ptr<Exp> joinCond;
    
    // constructor
    LeftSemiJoin(std::unique_ptr<Operator> left,
        std::unique_ptr<Operator> right,
        const std::vector<IU*>& leftKeyIUs,
        const std::vector<IU*>& rightKeyIUs,
        std::unique_ptr<Exp> joinCond)
: HashJoin(std::move(left), std::move(right), leftKeyIUs, rightKeyIUs), joinCond(std::move(joinCond)) {}

    // destructor
    ~LeftSemiJoin() {}

    void produce(const IUSet& required, ConsumerFn consume, MorselInitFn init) override {
        // Step 1: Figure out which IUs are required from left
        IUSet joinCondLeftIUs;
        IUSet joinCondRightIUs;

        if (joinCond) {
            joinCondLeftIUs = joinCond->iusUsed() & left->availableIUs();
            joinCondRightIUs = joinCond->iusUsed() & right->availableIUs();
        }


        IUSet leftRequiredIUs = (required & left->availableIUs()) | IUSet(leftKeyIUs);
        if (joinCond) leftRequiredIUs = leftRequiredIUs | joinCondLeftIUs;
        IUSet leftPayloadIUs = leftRequiredIUs - IUSet(leftKeyIUs);

        IUSet rightRequiredIUs = (required & right->availableIUs()) | IUSet(rightKeyIUs);
        if (joinCond) rightRequiredIUs = rightRequiredIUs | joinCondRightIUs;
        

        
    
        // Step 2: Build hash table (with marker in payload)
        fmt::print("unordered_multimap<tuple<{}>, tuple<{}, bool>> {};\n", 
                   formatTypes(leftKeyIUs), 
                   formatTypes(leftPayloadIUs.v), 
                   ht.varname);
    
        left->produce(leftRequiredIUs, [&]() {
            fmt::print("{}.insert({{{{{}}}, {{{}, false}}}});\n", 
                       ht.varname, 
                       formatVarnames(leftKeyIUs), 
                       formatVarnames(leftPayloadIUs.v));
        },init );
    
        right->produce(rightRequiredIUs, [&]() {
            genBlock(
                fmt::format("for (auto range = {}.equal_range({{{}}}); range.first!=range.second; range.first++)",
                            ht.varname, formatVarnames(rightKeyIUs)),
                [&]() {
        
                    // check marker flag
                    fmt::print("if (!get<{}>(range.first->second)) {{\n", leftPayloadIUs.size());

                    // unpack left payload 
                    unsigned countP = 0;
                    for (IU* iu : leftPayloadIUs)
                        provideIU(iu, fmt::format("get<{}>(range.first->second)", countP++));

                   

                    // unpack keys if needed
                    for (unsigned i = 0; i < leftKeyIUs.size(); i++) {
                        IU* iu = leftKeyIUs[i];
                        if (required.contains(iu))
                            provideIU(iu, fmt::format("get<{}>(range.first->first)", i));
                    }

                    // CASE 1 → joinCond exists
                    if (joinCond) {
                        genBlock(fmt::format("if ({})", joinCond->compile()), [&]() {
                            // set marker flag
                            fmt::print("get<{}>(range.first->second) = true;\n", leftPayloadIUs.size());
                            consume();
                        });
                    } else {
                        // CASE 2 → no joinCond → always emit
                        fmt::print("get<{}>(range.first->second) = true;\n", leftPayloadIUs.size());
                        consume();
                    }

                    fmt::print("}}\n"); // end marker flag if
                });
        },init);
        
    }
    
    

    IUSet availableIUs() override { return left->availableIUs(); }
};

}  // namespace p2c