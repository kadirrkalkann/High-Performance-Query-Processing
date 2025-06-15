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

        fmt::print("// spread threadlocalbuffers to available threads \n");

        
        auto table_size = genVar("table_size");
        fmt::print("size_t {} = std::bit_ceil({}.getTupleCount());\n",table_size, tupleBufVar);
        
        fmt::print("std::vector<std::atomic<{}*>> {}( {});\n", HashEntry, ht.varname,table_size);

        genBlock(fmt::format("for (auto& buf : {})", tupleBufVar), [&]() {
        genBlock(fmt::format("parallel_for(BlockedRange{{0, buf.getTupleCount()}}, [&](BlockedRange r)"), [&]() {

            genBlock("for (size_t i = r.begin; i < r.end; ++i)", [&]() {
           
                    fmt::print("{}* current = const_cast<{}*>(&buf[i]);\n", HashEntry,HashEntry);
                    fmt::print("// Hash key from the tuple\n");

                for (unsigned i = 0; i < leftKeyIUs.size(); i++) {
                    IU* iu = leftKeyIUs[i];
                    provideIU(iu, fmt::format("std::get<{}>(current->data)", i));
                }

                

                 for (unsigned i = 0; i < leftKeyIUs.size(); i++) {
                    IU* iu = leftKeyIUs[i];
                    std::string type = tname(iu->type);  // e.g., "int64_t", "std::string_view", "char"

                    if (type == "std::string_view") {
                        fmt::print("std::string tmp{}(get<{}>(current->data));\n", i, i);
                        fmt::print("auto h{} = murmur::murmurHash(tmp{}.data(), tmp{}.size());\n", i, i, i);
                    }
                    
                    else {
                        fmt::print("auto h{} = murmur::hash64bit(get<{}>(current->data));\n", i, i);
                    }
                }
                // Emit the combined hash using p2c::combineHashes
                std::vector<std::string> hashNames;
                for (unsigned i = 0; i < leftKeyIUs.size(); i++) {
                    hashNames.push_back(fmt::format("h{}", i));
                }
                if (hashNames.empty()) {
                    fmt::print("size_t hash = 0x517cc1b727220a95ul;\n");  // fallback constant seed
                } else {
                    fmt::print("size_t hash = p2c::combineHashes({});\n", fmt::join(hashNames, ", "));
                }
                    
                    
                    
                    
                    
                        fmt::print("size_t bucket = hash & ({} - 1);\n", table_size);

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
        fmt::print(");\n");  // <-- Properly closes parallel_for_threadbuffers(...)
    
       });


       
    
        right->produce(rightRequiredIUs, [&]() {
            
                   // hash parameters
                for (unsigned i = 0; i < rightKeyIUs.size(); i++) {
                    IU* iu = rightKeyIUs[i];
                    std::string type = tname(iu->type);  // e.g., "int64_t", "std::string_view", "char"
                    std::string name = iu->varname;

                    if (type == "std::string_view") {
                        fmt::print("std::string tmp{}({});\n", i, name);
                        fmt::print("auto h{} = murmur::murmurHash(tmp{}.data(), tmp{}.size());\n", i, i, i);
                    }  else {
                        fmt::print("auto h{} = murmur::hash64bit({});\n", i, name);
                    }
                }
                // Emit the combined hash using p2c::combineHashes
                std::vector<std::string> hashNames;
                for (unsigned i = 0; i < rightKeyIUs.size(); i++) {
                    hashNames.push_back(fmt::format("h{}", i));
                }
                if (hashNames.empty()) {
                    fmt::print("size_t hash = 0x517cc1b727220a95ul;\n");  // fallback constant seed
                } else {
                    fmt::print("size_t hash = p2c::combineHashes({});\n", fmt::join(hashNames, ", "));
                }
                    
                    
                    
                    
                    
                        fmt::print("size_t pos_anti_probe = hash & ({} - 1);\n", table_size);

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





       

        // Emit parallel for
        genBlock(fmt::format("parallel_for(BlockedRange{{0, {}.size()}}, [&](BlockedRange r)", ht.varname), [&]() {

        init(); // morsel init inside thread
        auto iVar = genVar("i");
        genBlock(fmt::format("for (size_t {} = r.begin; {} < r.end; ++{})", iVar, iVar, iVar), [&]() {
        fmt::print("{}* entry = {}[{}].load();\n",HashEntry,ht.varname, iVar);
        genBlock("while (entry)", [&]() {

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
                
                fmt::print("entry = entry->next.load();\n");
            });
        });
        });
        fmt::print(");\n");

    
        
        
    }
    
    

    IUSet availableIUs() override { return left->availableIUs(); }
};

}  // namespace p2c