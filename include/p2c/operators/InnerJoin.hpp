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

        auto tupleValues = leftPayloadIUs.v.empty()
            ? formatVarnames(leftKeyIUs)
            : fmt::format("{}, {}", formatVarnames(leftKeyIUs), formatVarnames(leftPayloadIUs.v));

        auto tupleTypes = leftPayloadIUs.v.empty()
            ? formatTypes(leftKeyIUs)
            : fmt::format("{}, {}", formatTypes(leftKeyIUs), formatTypes(leftPayloadIUs.v));


        auto HashEntry = genVar("HashEntry");

    
        // Define HashEntry struct
        fmt::print("struct {} {{\n",HashEntry);
        fmt::print("  std::tuple<{}> data;\n", tupleTypes);
        fmt::print("  std::atomic<{}*> next;\n", HashEntry);
        fmt::print("}};\n");
    
        fmt::print("std::vector<std::atomic<{}*>> {}(1 << 20);\n", HashEntry, ht.varname);

    
        // Emit parallel hash table build from left input
        left->produce(leftRequiredIUs, [&]() {
            // Compose key
            fmt::print("auto keyinner = std::make_tuple({});\n", formatVarnames(leftKeyIUs));
            fmt::print("auto datainner = std::make_tuple({});\n", tupleValues);
    
            
    
            fmt::print("size_t pos = std::hash<std::tuple<{}>>()({}) % (1 << 20);\n",
                       formatTypes(leftKeyIUs), "keyinner");
    
            fmt::print("auto* entry = new {}{{ datainner, nullptr }};\n", HashEntry);
            fmt::print("{}* oldHead = {}[pos].load(std::memory_order_relaxed);\n", HashEntry,ht.varname);
            fmt::print("do {{\n");
            fmt::print("  entry->next.store(oldHead, std::memory_order_relaxed);\n");
            fmt::print("}} while (!{}[pos].compare_exchange_weak(\n", ht.varname);
            fmt::print("  oldHead, entry, std::memory_order_release, std::memory_order_relaxed));\n");
        }, init);
    
        // Right side probing
        right->produce(rightRequiredIUs, [&]() {

            fmt::print("auto probeinnerkey = std::make_tuple({});\n", formatVarnames(rightKeyIUs));
            
            
            fmt::print("size_t pos_inner_probe = std::hash<std::tuple<{}>>()({}) % (1 << 20);\n",
                formatTypes(rightKeyIUs), "probeinnerkey");
    
            genBlock(fmt::format("for (auto* entryprobe = {}[pos_inner_probe].load(); entryprobe != nullptr; entryprobe = entryprobe->next.load())", ht.varname), [&]() {
                
                // Compare key fields // farklı anahtarlar aynı bucketta olabilir
                fmt::print("bool keyMatch = ");
                for (unsigned i = 0; i < rightKeyIUs.size(); ++i) {
                    auto keyCmp = fmt::format("get<{}>(entryprobe->data) == {}", i, rightKeyIUs[i]->varname);
                    if (i == 0)
                        fmt::print("{}", keyCmp);
                    else
                        fmt::print(" && {}", keyCmp);
                }
                fmt::print(";\n");


                fmt::print("if (keyMatch) {{\n");


                unsigned payloadCount = 0;
                for (IU* iu : leftPayloadIUs)
                    provideIU(iu, fmt::format("get<{}>(entryprobe->data)", leftKeyIUs.size() + payloadCount++));
    
                for (unsigned i = 0; i < leftKeyIUs.size(); i++) {
                    IU* iu = leftKeyIUs[i];
                    if (required.contains(iu))
                        provideIU(iu, fmt::format("get<{}>(entryprobe->data)", i));
                }
    
                if (joinCond) {
                    genBlock(fmt::format("if ({})", joinCond->compile()), [&]() {
                        consume();
                    });
                } else {
                    consume();
                }
                fmt::print("}}\n");    // close keyMatch check
            });
        }, init);



        // Cleanup// Cleanup: Free all hash table entries
        fmt::print("for (auto& head : {}) {{\n", ht.varname);
        fmt::print("  auto* entry = head.load();\n");
        fmt::print("  while (entry) {{\n");
        fmt::print("    auto* next = entry->next.load();\n");
        fmt::print("    delete entry;\n");
        fmt::print("    entry = next;\n");
        fmt::print("  }}\n");
        fmt::print("}}\n");
    }
    
};

}  // namespace p2c
