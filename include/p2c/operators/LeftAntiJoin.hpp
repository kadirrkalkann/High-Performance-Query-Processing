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
    
        // Step 3: Probe hash table (mark matching left tuples)
        right->produce(rightRequiredIUs, [&]() {
            genBlock(fmt::format("for (auto range = {}.equal_range({{{}}}); range.first!=range.second; range.first++)",
                                 ht.varname, formatVarnames(rightKeyIUs)),
                     [&]() {

                         // unpack left payload
                         unsigned countP = 0;
                         for (IU* iu : leftPayloadIUs)
                             provideIU(iu, fmt::format("get<{}>(range.first->second)", countP++));


                         // unpack left keys if needed
                         for (unsigned i = 0; i < leftKeyIUs.size(); i++) {
                             IU* iu = leftKeyIUs[i];
                             if (required.contains(iu))
                                 provideIU(iu, fmt::format("get<{}>(range.first->first)", i));
                         }

                         // Check join condition
                         if (joinCond) {
                             genBlock(fmt::format("if ({})", joinCond->compile()), [&]() {
                                 // mark → join found
                                 fmt::print("get<{}>(range.first->second) = true;\n", leftPayloadIUs.size());
                             });
                         } else {
                             // no joinCond → always mark
                             fmt::print("get<{}>(range.first->second) = true;\n", leftPayloadIUs.size());
                         }
                     });
        },init);
    
        // Step 4: Emit unmatched (unmarked) left tuples
        fmt::print("for (auto& entry : {}) {{\n", ht.varname);
        fmt::print("if (!get<{}>(entry.second)) {{\n", leftPayloadIUs.size());

        // unpack payload
        unsigned countP = 0;
        for (IU* iu : leftPayloadIUs)
            provideIU(iu, fmt::format("get<{}>(entry.second)", countP++));

        // unpack keys if needed
        for (unsigned i = 0; i < leftKeyIUs.size(); i++) {
            IU* iu = leftKeyIUs[i];
            if (required.contains(iu))
                provideIU(iu, fmt::format("get<{}>(entry.first)", i));
        }

        // emit unmatched tuple
        consume();

        fmt::print("}}\n"); // end if
        fmt::print("}}\n"); // end for
    }
    

    IUSet availableIUs() override { return left->availableIUs(); }
};

}  // namespace p2c