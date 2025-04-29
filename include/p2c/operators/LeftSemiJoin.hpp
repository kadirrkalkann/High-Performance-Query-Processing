#pragma once
#include "HashJoin.hpp"

namespace p2c {

// hash join operator
struct LeftSemiJoin : public HashJoin {

    // constructor
    LeftSemiJoin(std::unique_ptr<Operator> left,
        std::unique_ptr<Operator> right,
        const std::vector<IU*>& leftKeyIUs,
        const std::vector<IU*>& rightKeyIUs,
        std::unique_ptr<Exp> joinCond)
: HashJoin(std::move(left), std::move(right), leftKeyIUs, rightKeyIUs) {}

    // destructor
    ~LeftSemiJoin() {}

    void produce(const IUSet& required, ConsumerFn consume) override {
        
        IUSet leftRequiredIUs = (required & left->availableIUs()) | IUSet(leftKeyIUs); // we want both key and value to store
        IUSet rightRequiredIUs =  IUSet(rightKeyIUs); // we only need keys because it is leftsemijoin
        IUSet leftPayloadIUs =
            leftRequiredIUs - IUSet(leftKeyIUs);  // these we need to store in hash table as payload
        
        // build hash table as in innerjoin
        fmt::print("unordered_multimap<tuple<{}>, tuple<{}>> {};\n", formatTypes(leftKeyIUs),
                   formatTypes(leftPayloadIUs.v), ht.varname);
        left->produce(leftRequiredIUs, [&]() {
            // insert tuple into hash table
            fmt::print("{}.insert({{{{{}}}, {{{}}}}});\n", ht.varname, formatVarnames(leftKeyIUs),
                       formatVarnames(leftPayloadIUs.v));
        });

        // probe hash table
        right->produce(rightRequiredIUs, [&]() {
            // iterate over matches
            genBlock(
                fmt::format("auto range = {}.equal_range({{{}}});\nif (range.first != range.second)",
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
        });


    }

    IUSet availableIUs() override { return left->availableIUs(); }
};

}  // namespace p2c