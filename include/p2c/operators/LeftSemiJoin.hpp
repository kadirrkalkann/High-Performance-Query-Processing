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


            fmt::print("auto probe_semi_key = std::make_tuple({});\n", formatVarnames(rightKeyIUs));
            
            
            fmt::print("size_t pos_semi_probe = std::hash<std::tuple<{}>>()({}) % (1 << 20);\n",
                formatTypes(rightKeyIUs), "probe_semi_key");
                
            
    
                genBlock(fmt::format("for (auto* entryprobe = {}[pos_semi_probe].load(); entryprobe != nullptr; entryprobe = entryprobe->next.load())", ht.varname), [&]() {
                    
                    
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
                   // 3. Use atomic CAS to set the marker
                    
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
                            fmt::print("bool expected = false;\n");
                            fmt::print("if (entryprobe->marked.compare_exchange_strong(expected, true, std::memory_order_acq_rel)) {{\n");

                            
                           

                            consume();
                        });
                    } else {
                            fmt::print("bool expected = false;\n");
                            fmt::print("if (entryprobe->marked.compare_exchange_strong(expected, true, std::memory_order_acq_rel)) {{\n");
        
                            
                            

                            consume();
                    }
                    fmt::print("}}\n"); // end if
                    fmt::print("}}\n");    // close keyMatch check
            });
        }, init);
    
        
    
    }
    
    
    

    IUSet availableIUs() override { return left->availableIUs(); }
};

}  // namespace p2c