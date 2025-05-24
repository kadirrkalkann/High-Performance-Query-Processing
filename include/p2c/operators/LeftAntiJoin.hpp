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
    
        auto tupleValues = leftPayloadIUs.v.empty()
            ? formatVarnames(leftKeyIUs)
            : fmt::format("{}, {}", formatVarnames(leftKeyIUs), formatVarnames(leftPayloadIUs.v));

        auto tupleTypes = leftPayloadIUs.v.empty()
            ? formatTypes(leftKeyIUs)
            : fmt::format("{}, {}", formatTypes(leftKeyIUs), formatTypes(leftPayloadIUs.v));

    
        auto tupleBufVar = genVar("tupleBuffer");
        auto localBufVar = genVar("localBuf");

        auto HashEntry = genVar("HashEntry");

        // Define HashEntry struct with atomic marker
        fmt::print("struct {} {{\n", HashEntry);
        fmt::print("  std::tuple<{}> data;\n", tupleTypes); // key + payload
        fmt::print("  std::atomic<bool> marked;\n");
        fmt::print("  std::atomic<{}*> next;\n", HashEntry);
        fmt::print("}};\n");
        
   


    
        fmt::print("ParallelTupleBuffer<{}> {};\n", 
            HashEntry, tupleBufVar);

        
           // Left side → produce and store tuples
        left->produce(leftRequiredIUs, [&]() {
            // Allocate raw memory slot from local buffer
            fmt::print("auto* raw = {}.storeTuple();\n", localBufVar);

            // Placement new → construct tuple in-place (safe + correct!)
            fmt::print("new (raw) {} {{ std::tuple{{{}}},false, nullptr }};\n", HashEntry, tupleValues);



        }, [&]() {
                fmt::print("auto& {} = {}.local();\n", localBufVar, tupleBufVar);
            } );


         // Finalize tuple buffer
        fmt::print("{}.finalize();\n", tupleBufVar);
    
        auto entrypointersVec = genVar("entrypointersVec");
        fmt::print("std::vector<{}*> {};\n", HashEntry,entrypointersVec);

        genBlock(fmt::format("for (const auto& threadBuffer : {})", tupleBufVar), [&]() {
            genBlock("for (const auto& buf : threadBuffer.buffers())", [&]() {
                fmt::print("const hpqp::Buffer<{}>* buffer = buf.get();\n", HashEntry);
                fmt::print("{}* entries = reinterpret_cast<{}*>(const_cast<hpqp::Buffer<{}>*>(buffer) + 1);\n",
                        HashEntry, HashEntry, HashEntry);
                genBlock("for (size_t i = 0; i < buffer->count; ++i)", [&]() {
                    fmt::print("{}.push_back(&entries[i]);\n",entrypointersVec );
                });
            });
        });

        fmt::print("std::vector<std::atomic<{}*>> {}(1 << 20);\n", HashEntry, ht.varname);


        genBlock(fmt::format("parallel_for(BlockedRange{{0, {}.size()}}, [&](BlockedRange r)", entrypointersVec), [&]() {
            genBlock("for (size_t i = r.begin; i < r.end; ++i)", [&]() {
                fmt::print("{}* current = {}[i];\n", HashEntry, entrypointersVec);

                fmt::print("// Hash key from the tuple\n");

                for (unsigned i = 0; i < leftKeyIUs.size(); i++) {
                    IU* iu = leftKeyIUs[i];
                    provideIU(iu, fmt::format("std::get<{}>(current->data)", i));
                }

                

                fmt::print("auto keyinner = std::make_tuple({});\n", formatVarnames(leftKeyIUs));



                fmt::print("size_t bucket = std::hash<std::tuple<{}>>()({}) % (1 << 20);\n",
                       formatTypes(leftKeyIUs), "keyinner");

                fmt::print("// Atomic CAS loop\n");
                fmt::print("{}* oldPointer;\n", HashEntry);
                genBlock("do", [&]() {
                    fmt::print("oldPointer = {}[bucket].load(std::memory_order_relaxed);\n", ht.varname);
                    fmt::print("current->next.store(oldPointer, std::memory_order_relaxed);\n");
                });
                fmt::print("while (!{}[bucket].compare_exchange_strong(\n", ht.varname);
                fmt::print("    oldPointer, current,\n");
                fmt::print("    std::memory_order_release,\n");
                fmt::print("    std::memory_order_relaxed));\n");
            });
        });
        fmt::print(");\n");
    
        right->produce(rightRequiredIUs, [&]() {
            fmt::print("auto probe_anti_key = std::make_tuple({});\n", formatVarnames(rightKeyIUs));
            fmt::print("size_t pos_anti_probe = std::hash<std::tuple<{}>>()({}) % (1 << 20);\n",
                    formatTypes(rightKeyIUs), "probe_anti_key");

            genBlock(fmt::format("for (auto* entryanti = {}[pos_anti_probe].load(); entryanti != nullptr; entryanti = entryanti->next.load())", ht.varname), [&]() {
                // Compare key fields
                fmt::print("bool keyMatch = ");
                for (unsigned i = 0; i < rightKeyIUs.size(); ++i) {
                    auto cmp = fmt::format("get<{}>(entryanti->data) == {}", i, rightKeyIUs[i]->varname);
                    if (i == 0)
                        fmt::print("{}", cmp);
                    else
                        fmt::print(" && {}", cmp);
                }
                fmt::print(";\n");

                genBlock("if (keyMatch)", [&]() {
                    // Unpack payload early for later use
                    unsigned countP = 0;
                    for (IU* iu : leftPayloadIUs)
                        provideIU(iu, fmt::format("get<{}>(entryanti->data)", leftKeyIUs.size() + countP++));
                    for (unsigned i = 0; i < leftKeyIUs.size(); ++i) {
                        IU* iu = leftKeyIUs[i];
                        if (required.contains(iu))
                            provideIU(iu, fmt::format("get<{}>(entryanti->data)", i));
                    }

                    if (joinCond) {
                        genBlock(fmt::format("if ({})", joinCond->compile()), [&]() {
                            fmt::print("entryanti->marked.store(true, std::memory_order_release);\n");
                        });
                    } else {
                        fmt::print("entryanti->marked.store(true, std::memory_order_release);\n");
                    }
                });
            });
        }, init);


        auto entryVec = genVar("entryVec");


        fmt::print("std::vector<{}*> {};\n",HashEntry,entryVec);


        genBlock(fmt::format("for (auto& bucket : {})", ht.varname), [&]() {
            fmt::print("{}* entry = bucket.load();\n", HashEntry);

            genBlock("while (entry)", [&]() {
                fmt::print("{}.push_back(entry);\n", entryVec);
                fmt::print("entry = entry->next.load();\n");
            });
        });



       

        // Emit parallel for
        genBlock(fmt::format("parallel_for(BlockedRange{{0, {}.size()}}, [&](BlockedRange r)", entryVec), [&]() {

        init(); // morsel init inside thread
        auto iVar = genVar("i");
        genBlock(fmt::format("for (size_t {} = r.begin; {} < r.end; ++{})", iVar, iVar, iVar), [&]() {
        fmt::print("{}* entry = {}[{}];\n",HashEntry,entryVec, iVar);
        genBlock("if (!entry->marked.load(std::memory_order_acquire))", [&]() {
            unsigned payloadOffset = leftKeyIUs.size();
            unsigned count = 0;
            for (IU* iu : leftPayloadIUs)
                provideIU(iu, fmt::format("std::get<{}>(entry->data)", payloadOffset + count++));

            for (unsigned i = 0; i < leftKeyIUs.size(); ++i) {
                IU* iu = leftKeyIUs[i];
                if (required.contains(iu))
                    provideIU(iu, fmt::format("std::get<{}>(entry->data)", i));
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