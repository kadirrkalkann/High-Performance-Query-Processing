#pragma once
#include "Operator.hpp"

namespace p2c {


// Generic Aggregate function // genupdate is used for both parallel and classic aggregation because in parallel we get the value from tupple and cant directly access inputIU->varname 
struct Aggregate {
    IU* inputIU;  // IU to aggregate (nullptr for COUNT)
    IU resultIU;
  
    Aggregate(const std::string& name, IU* _inputIU)
        : inputIU(_inputIU), resultIU(std::move(name), _inputIU->type) {}
  
    Aggregate(std::string name, Type type)
        : inputIU(nullptr), resultIU(std::move(name), type) {}
  
    virtual std::string genInitValue() = 0;
  
    // Used in non-parallel (classic) aggregation
    virtual std::string genUpdate(std::string oldValueRef) = 0;
  
    // Used in parallel/materialized aggregation
    virtual std::string genUpdate(std::string oldValueRef, std::string newValueRef) {
      return genUpdate(oldValueRef);  // fallback to classic version
    }
  
    virtual ~Aggregate() = default;
  };
  
  // COUNT(*)
  struct CountAggregate : Aggregate {
    CountAggregate(std::string name)
        : Aggregate(std::move(name), Type::Integer) {}
  
    std::string genInitValue() override {
      return "1";
    }
  
    std::string genUpdate(std::string oldValueRef) override {
      return fmt::format("{} + 1", oldValueRef);
    }
    std::string genUpdate(std::string oldValueRef, std::string newValueRef) override {
        return fmt::format("{} + {}", oldValueRef, newValueRef);
    }
  
    // No need to override the 2-arg version: fallback works fine
  };
  
  // SUM(x)
  struct SumAggregate : Aggregate {
    SumAggregate(std::string name, IU* _inputIU)
        : Aggregate(std::move(name), _inputIU) {}
  
    std::string genInitValue() override {
      return fmt::format("{}", inputIU->varname);
    }
  
    std::string genUpdate(std::string oldValueRef) override {
      return fmt::format("{} + {}", oldValueRef, inputIU->varname);
    }
  
    std::string genUpdate(std::string oldValueRef, std::string newValueRef) override {
      return fmt::format("{} + {}", oldValueRef, newValueRef);
    }
  };
  
  // MAX(x)
  struct MaxAggregate : Aggregate {
    MaxAggregate(std::string name, IU* _inputIU)
        : Aggregate(std::move(name), _inputIU) {}
  
    std::string genInitValue() override {
      return fmt::format("{}", inputIU->varname);
    }
  
    std::string genUpdate(std::string oldValueRef) override {
      return fmt::format("std::max({}, {})", oldValueRef, inputIU->varname);
    }
  
    std::string genUpdate(std::string oldValueRef, std::string newValueRef) override {
      return fmt::format("std::max({}, {})", oldValueRef, newValueRef);
    }
  };
  
  // MIN(x)
  struct MinAggregate : Aggregate {
    MinAggregate(std::string name, IU* _inputIU)
        : Aggregate(std::move(name), _inputIU) {}
  
    std::string genInitValue() override {
      return fmt::format("{}", inputIU->varname);
    }
  
    std::string genUpdate(std::string oldValueRef) override {
      return fmt::format("std::min({}, {})", oldValueRef, inputIU->varname);
    }
  
    std::string genUpdate(std::string oldValueRef, std::string newValueRef) override {
      return fmt::format("std::min({}, {})", oldValueRef, newValueRef);
    }
  };
  
  // ANY(x) — return arbitrary representative value
  struct AnyAggregate : Aggregate {
    AnyAggregate(std::string name, IU* _inputIU)
        : Aggregate(std::move(name), _inputIU) {}
  
    std::string genInitValue() override {
      return fmt::format("{}", inputIU->varname);
    }
  
    std::string genUpdate(std::string oldValueRef) override {
      return oldValueRef;  // just keep current value
    }
  
    std::string genUpdate(std::string oldValueRef, std::string /*newValueRef*/) override {
      return oldValueRef;
    }
  };
  

// group by operator
struct GroupBy : public Operator {
    std::unique_ptr<Operator> input;
    IUSet groupKeyIUs;
    std::vector<std::unique_ptr<Aggregate>> aggs;
    IU ht{"aggHT", Type::Undefined};

    // constructor
    GroupBy(std::unique_ptr<Operator> input, const IUSet& groupKeyIUs)
        : input(std::move(input)), groupKeyIUs(groupKeyIUs) {}

    // destructor
    ~GroupBy() {}

    void addAggregate(std::unique_ptr<Aggregate> agg) { aggs.emplace_back(std::move(agg)); }

    std::vector<IU*> resultIUs() {
        std::vector<IU*> v;
        for (auto& agg : aggs) v.push_back(&agg->resultIU);
        return v;
    }

    IUSet inputIUs() {
        IUSet v;
        for (auto& agg : aggs)
            if (agg->inputIU) v.add(agg->inputIU);
        return v;
    }

    IUSet availableIUs() override { return groupKeyIUs | IUSet(resultIUs()); }

    void produce(const IUSet& required, ConsumerFn consume, MorselInitFn init) override {
      std::vector<IU*> orderedIUs;
      for (IU* iu : groupKeyIUs.v) orderedIUs.push_back(iu);
      for (IU* iu : inputIUs().v)  orderedIUs.push_back(iu);

      std::vector<IU*> allresultIUs;
      for (IU* iu : groupKeyIUs.v) allresultIUs.push_back(iu);
      for (IU* iu : resultIUs())  allresultIUs.push_back(iu);

      // Still add them to IUSet for dependency tracking
      IUSet requiredIUs;
      for (IU* iu : orderedIUs) requiredIUs.add(iu);
    
     
    


      //parallelpartitionbuffer
      auto parallelpartitionbuffer = genVar("parallelpartitionbuffer");
      auto localpartitionbuffer = genVar("localpartitionbuffer");

    auto num_partitions = genVar("num_partitions");
    auto thread_count = genVar("thread_count");
    auto hll = genVar("hll");
        
     auto localHTCapacity = genVar("localHTCapacity");
    fmt::print("constexpr size_t {} = 1024;\n",localHTCapacity);  
    fmt::print("constexpr size_t {} = 64;\n",num_partitions);  
    fmt::print("constexpr size_t {} = 16;\n",thread_count);  
    fmt::print("HyperLogLog {};\n",hll);

     auto HashEntry = genVar("HashEntry");
     // Define HashEntry struct with atomic marker
    fmt::print("struct {} {{\n", HashEntry);
    fmt::print("  std::tuple<{}> key;\n", formatTypes(groupKeyIUs.v)); // key + payload
    fmt::print("  std::tuple<{}> result;\n", formatTypes(resultIUs())); // key + payload
    fmt::print("  std::atomic<{}*> next;\n", HashEntry);
    fmt::print("}};\n");



    fmt::print("ParallelPartitionBuffer< {}, {}> {};\n",
    HashEntry,num_partitions,  parallelpartitionbuffer);
  
      // Create tuple buffer → for materialization phase (flattened → only payload!)
      auto tupleBufVar = genVar("tupleBuffer");
      auto localBufVar = genVar("localBuf");


  
      fmt::print("ParallelTupleBuffer<std::tuple<{}>> {};\n",
        formatTypes(orderedIUs), tupleBufVar);

   

    
    input->produce(requiredIUs, [&]() {
        
        
        auto Output = genVar("Output");
        fmt::print("using {} = std::tuple<{}>;\n",Output, formatTypes(orderedIUs)); // key + payload
        

        fmt::print("auto* raw = ({}*) {}.storeTuple();\n",Output, localBufVar);
        fmt::print("*raw = {}{{{}}};\n",Output, formatVarnames(orderedIUs));
    }, [&]() {
        fmt::print("auto& {} = {}.local();\n", localBufVar, tupleBufVar);


    });

      // Finalize materialization
    fmt::print("{}.finalize();\n", tupleBufVar);

    
    //auto unordered_set = genVar("unordered_set");   
    //fmt::print("std::array<std::unordered_set<std::tuple<{}> >,{} >{};\n",formatTypes(groupKeyIUs.v),num_partitions, unordered_set);

    
    auto threadLocalHLLs = genVar("threadLocalHLLs");
    fmt::print(" enumerable_thread_specific<std::array<HyperLogLog, {}>> {}([&]() {{\n",
           num_partitions, threadLocalHLLs);
    fmt::print("    return std::array<HyperLogLog, {}>{{}};\n", num_partitions);
    fmt::print("}});\n");


    auto threadLocalHLLs1 = genVar("threadLocalHLLs1");
    fmt::print(" enumerable_thread_specific<HyperLogLog> {}([&]() {{\n",
            threadLocalHLLs1);
    fmt::print("    return HyperLogLog{{}};\n");
    fmt::print("}});\n");


   

   

    auto varname = genVar("localHT");
    fmt::print("enumerable_thread_specific<unordered_map<std::tuple<{}>, std::tuple<{}>>> {}([&]() {{\n",
           formatTypes(groupKeyIUs.v), formatTypes(resultIUs()), varname);
    fmt::print("    return unordered_map<std::tuple<{}>, std::tuple<{}> >{{}};\n", formatTypes(groupKeyIUs.v), formatTypes(resultIUs()));
    fmt::print("}});\n");


     auto localHTEntryCount = genVar("localHTEntryCount");
    fmt::print("enumerable_thread_specific<size_t> {}([&]() {{\n",
           localHTEntryCount);
    fmt::print("    return 0;\n");
    fmt::print("}});\n");

     /*auto localHTEntryCount1 = genVar("localHTEntryCount1");
    fmt::print("enumerable_thread_specific<size_t> {}([&]() {{\n",
           localHTEntryCount1);
    fmt::print("    return 0;\n");
    fmt::print("}});\n");*/


    


   

    // Generate the TupleType using formatTypes(orderedIUs)
     auto TupleTypeGroupBy = genVar("TupleTypeGroupBy");
    fmt::print("using {} = std::tuple<{}>;\n",TupleTypeGroupBy, formatTypes(orderedIUs));


    auto capacity = genVar("capacity");
    fmt::print("size_t {} = (1 << 25);\n",capacity);
        fmt::print("std::cout << \"capacity = \" << {} <<  std::endl;\n", capacity);

    auto castable = genVar("castable");

    fmt::print("std::vector<std::atomic<{}*>> {}( {});\n", HashEntry, castable,capacity);

  
    /*auto start_time = genVar("start_time");
    fmt::print("auto {} = std::chrono::high_resolution_clock::now();\n",start_time);*/


    genBlock(fmt::format("for (auto& buf : {})", tupleBufVar), [&]() {
    
    //fmt::print("std::cout << \"bufcount = \" << buf.getTupleCount() <<  std::endl;\n");

    genBlock(fmt::format("parallel_for_phase_1(BlockedRange{{0, buf.getTupleCount()}}, [&](BlockedRange r)"), [&]() {

            
            
            fmt::print("auto& localHT = {}.local();\n", varname);
            fmt::print("auto& entryCount = {}.local();\n", localHTEntryCount);
            


            fmt::print("auto& localHLLs = {}.local();\n", threadLocalHLLs);
            fmt::print("auto& localHLLs1 = {}.local();\n", threadLocalHLLs1);




            genBlock("for (size_t i = r.begin; i < r.end; ++i)", [&]() {
                
                fmt::print("const {}& input = buf[i];\n", TupleTypeGroupBy);


                    std::vector<std::string> keyElems;
                    for (size_t i = 0; i < groupKeyIUs.v.size(); ++i)
                        keyElems.push_back(fmt::format("std::get<{}>(input)", i));
                    fmt::print("auto key = std::make_tuple({});\n", fmt::join(keyElems, ", "));




                         for (unsigned i = 0; i < groupKeyIUs.v.size(); i++) {
                            IU* iu = groupKeyIUs.v[i];
                            std::string type = tname(iu->type);  // e.g., "int64_t", "std::string_view", "char"

                            if (type == "std::string_view") {
                                fmt::print("std::string tmp{}(get<{}>(input));\n", i, i);
                                fmt::print("auto h{} = murmur::murmurHash(tmp{}.data(), tmp{}.size());\n", i, i, i);
                            } else {
                                fmt::print("auto h{} = murmur::hash64bit(get<{}>(input));\n", i, i);
                            }
                        }
                        // Emit the combined hash using p2c::combineHashes
                        std::vector<std::string> hashNames;
                        for (unsigned i = 0; i < groupKeyIUs.v.size(); i++) {
                            hashNames.push_back(fmt::format("h{}", i));
                        }
                        if (hashNames.empty()) {
                            fmt::print("size_t hash = 0x517cc1b727220a95ul;\n");  // fallback constant seed
                        } else {
                            fmt::print("size_t hash = p2c::combineHashes({});\n", fmt::join(hashNames, ", "));
                        }
                        fmt::print("localHLLs1.add(hash);\n");


                
                    fmt::print("auto it = localHT.find(key);\n" );

                    genBlock(" if (it == localHT.end())", [&]() {
                    
                    
                    
                    genBlock(fmt::format("if (entryCount >= {})", localHTCapacity), [&]() {

                        genBlock("for (const auto& [k, v] : localHT)", [&]() {

                                 
                        

                        
                        
                       
                        
                        
                        

                        

                        // Emit group keys
                        for (unsigned i = 0; i < groupKeyIUs.v.size(); i++) {
                            IU* iu = groupKeyIUs.v[i];
                            provideIU(iu, fmt::format("get<{}>(k)", i));
                        }

                        // Emit aggregate values
                        for (unsigned i = 0; i < aggs.size(); i++) {
                            IU* iu = &aggs[i]->resultIU;
                            provideIU(iu, fmt::format("get<{}>(v)", i));
                        }


                         for (unsigned i = 0; i < groupKeyIUs.v.size(); i++) {
                            IU* iu = groupKeyIUs.v[i];
                            std::string type = tname(iu->type);  // e.g., "int64_t", "std::string_view", "char"

                            if (type == "std::string_view") {
                                fmt::print("std::string tmp{}(get<{}>(k));\n", i, i);
                                fmt::print("auto h{} = murmur::murmurHash(tmp{}.data(), tmp{}.size());\n", i, i, i);
                            } else {
                                fmt::print("auto h{} = murmur::hash64bit(get<{}>(k));\n", i, i);
                            }
                        }
                        // Emit the combined hash using p2c::combineHashes
                        std::vector<std::string> hashNames;
                        for (unsigned i = 0; i < groupKeyIUs.v.size(); i++) {
                            hashNames.push_back(fmt::format("h{}", i));
                        }
                        if (hashNames.empty()) {
                            fmt::print("size_t hash = 0x517cc1b727220a95ul;\n");  // fallback constant seed
                        } else {
                            fmt::print("size_t hash = p2c::combineHashes({});\n", fmt::join(hashNames, ", "));
                        }

                        fmt::print("auto* current = new {} {{ std::tuple{{{}}},std::tuple{{{}}}, nullptr }};\n", HashEntry, formatVarnames(groupKeyIUs.v), formatVarnames(resultIUs()));

                       
                       
                       
                        fmt::print("size_t bucket = hash  & ({} - 1);\n", capacity);

                fmt::print(" {}* head = {}[bucket].load(std::memory_order_acquire);\n", HashEntry, castable);

                fmt::print("bool found = false;\n");


                genBlock(fmt::format("for ({}* entry = head; entry != nullptr; entry = entry->next.load(std::memory_order_relaxed))", HashEntry  ), [&]() {


                                 genBlock(fmt::format("if (entry->key == current->key)"), [&]() {

                                   fmt::print("auto& aggRef = {};\n", "*entry");  // Instead of `*agg`
                                    for (unsigned i = 0; i < aggs.size(); i++) {
                                        auto& agg = aggs[i];

                                        // lhs: target aggregate field inside aggRef.result
                                        std::string oldVal = fmt::format("std::get<{}>(aggRef.result)", i);

                                        // rhs: value from current->result
                                        std::string newVal = fmt::format("std::get<{}>(current->result)", i);

                                        std::string updateExpr = agg->genUpdate(oldVal, newVal);

                                        fmt::print("{} = {};\n", oldVal, updateExpr);
                                    }


                                    fmt::print("found = true;\n");
                                    fmt::print("break;\n");  // Exit loop if found


                                    


                                    
                                    

                        
                        });
                                    

                        
                        });

                         fmt::print("if (found) continue;\n");

                       

                    fmt::print("// Atomic CAS loop\n");
                    fmt::print("{}* oldPointer;\n", HashEntry);
                    genBlock("do", [&]() {
                        fmt::print("oldPointer = {}[bucket].load(std::memory_order_relaxed);\n",castable);
                        fmt::print("current->next.store(oldPointer, std::memory_order_relaxed);\n");
                    });
                    fmt::print("while (!{}[bucket].compare_exchange_strong(\n",castable);
                    fmt::print("    oldPointer, current,\n");
                    fmt::print("    std::memory_order_release,\n");
                    fmt::print("    std::memory_order_relaxed));\n");

                       
                                                
                        
                        
                       

                    

                        
                       


                        
                        
                        });

                        fmt::print("localHT.clear();\n");   // Closing evict_to lambda
                        fmt::print("entryCount = 0;\n");  // Reset entry count


                    
                    });

                    



                    
                    
                    

                    

                    //fmt::print("std::cout << \"[insert] key = \" << std::get<0>(key) << \", \" << std::get<1>(key) << std::endl;\n");


                    
                        std::vector<std::string> initValues;
                        unsigned tupleOffset = groupKeyIUs.size();

                        for (unsigned i = 0; i < aggs.size(); ++i) {
                            auto& agg = aggs[i];
                            if (agg->inputIU) {
                                int fieldIndex = -1;
                                for (size_t j = 0; j < inputIUs().v.size(); ++j) {
                                    if (inputIUs().v[j] == agg->inputIU) {
                                        fieldIndex = static_cast<int>(groupKeyIUs.size() + j);
                                        break;
                                    }
                                }
                                if (fieldIndex == -1)
                                    throw std::runtime_error("Could not find aggregate IU in input tuple.");
                                initValues.push_back(fmt::format("std::get<{}>(input)", fieldIndex));
                            } else {
                                initValues.push_back(agg->genInitValue());
                            }
                        }

                        fmt::print("localHT[key]= std::make_tuple({});\n", fmt::join(initValues, ", "));
                         fmt::print("entryCount += 1;\n");  // Reset entry count
                         
                    });

                genBlock("else", [&]() {
                    fmt::print("auto& agg = it->second;\n");
                   
                    for (unsigned i = 0; i < aggs.size(); ++i) {
                        auto& agg = aggs[i];
                        std::string updateExpr;

                        if (agg->inputIU) {
                            int fieldIndex = -1;
                            for (size_t j = 0; j < inputIUs().v.size(); ++j) {
                                if (inputIUs().v[j] == agg->inputIU) {
                                    fieldIndex = static_cast<int>(groupKeyIUs.size() + j);
                                    break;
                                }
                            }
                            if (fieldIndex == -1)
                                throw std::runtime_error("Aggregate IU not found in input tuple.");

                            std::string oldVal = fmt::format("std::get<{}>(agg)", i);
                            std::string newVal = fmt::format("std::get<{}>(input)", fieldIndex);
                            updateExpr = agg->genUpdate(oldVal, newVal);
                        } else {
                            updateExpr = agg->genUpdate(fmt::format("std::get<{}>(agg)", i));
                        }

                        fmt::print("std::get<{}>(agg) = {};\n", i, updateExpr);
                    }




                    });
                 
            });



            genBlock("for (const auto& [k, v] : localHT)", [&]() {

                                 
                        

                        
                        
                       
                        
                        
                        

                        

                        // Emit group keys
                        for (unsigned i = 0; i < groupKeyIUs.v.size(); i++) {
                            IU* iu = groupKeyIUs.v[i];
                            provideIU(iu, fmt::format("get<{}>(k)", i));
                        }

                        // Emit aggregate values
                        for (unsigned i = 0; i < aggs.size(); i++) {
                            IU* iu = &aggs[i]->resultIU;
                            provideIU(iu, fmt::format("get<{}>(v)", i));
                        }


                         for (unsigned i = 0; i < groupKeyIUs.v.size(); i++) {
                            IU* iu = groupKeyIUs.v[i];
                            std::string type = tname(iu->type);  // e.g., "int64_t", "std::string_view", "char"

                            if (type == "std::string_view") {
                                fmt::print("std::string tmp{}(get<{}>(k));\n", i, i);
                                fmt::print("auto h{} = murmur::murmurHash(tmp{}.data(), tmp{}.size());\n", i, i, i);
                            } else {
                                fmt::print("auto h{} = murmur::hash64bit(get<{}>(k));\n", i, i);
                            }
                        }
                        // Emit the combined hash using p2c::combineHashes
                        std::vector<std::string> hashNames;
                        for (unsigned i = 0; i < groupKeyIUs.v.size(); i++) {
                            hashNames.push_back(fmt::format("h{}", i));
                        }
                        if (hashNames.empty()) {
                            fmt::print("size_t hash = 0x517cc1b727220a95ul;\n");  // fallback constant seed
                        } else {
                            fmt::print("size_t hash = p2c::combineHashes({});\n", fmt::join(hashNames, ", "));
                        }

                       fmt::print("auto* current = new {} {{ std::tuple{{{}}},std::tuple{{{}}}, nullptr }};\n", HashEntry, formatVarnames(groupKeyIUs.v), formatVarnames(resultIUs()));

                        fmt::print("size_t bucket = hash   & ({} - 1);\n", capacity);

                fmt::print(" {}* head = {}[bucket].load(std::memory_order_acquire);\n", HashEntry, castable);

                fmt::print("bool found = false;\n");


                genBlock(fmt::format("for ({}* entry = head; entry != nullptr; entry = entry->next.load(std::memory_order_relaxed))", HashEntry  ), [&]() {


                                 genBlock(fmt::format("if (entry->key == current->key)"), [&]() {

                                   fmt::print("auto& aggRef = {};\n", "*entry");  // Instead of `*agg`
                                    for (unsigned i = 0; i < aggs.size(); i++) {
                                        auto& agg = aggs[i];

                                        // lhs: target aggregate field inside aggRef.result
                                        std::string oldVal = fmt::format("std::get<{}>(aggRef.result)", i);

                                        // rhs: value from current->result
                                        std::string newVal = fmt::format("std::get<{}>(current->result)", i);

                                        std::string updateExpr = agg->genUpdate(oldVal, newVal);

                                        fmt::print("{} = {};\n", oldVal, updateExpr);
                                    }


                                    fmt::print("found = true;\n");
                                    fmt::print("break;\n");  // Exit loop if found


                                    


                                    
                                    

                        
                        });
                                    

                        
                        });

                         fmt::print("if (found) continue;\n");

                       

                    fmt::print("// Atomic CAS loop\n");
                    fmt::print("{}* oldPointer;\n", HashEntry);
                    genBlock("do", [&]() {
                        fmt::print("oldPointer = {}[bucket].load(std::memory_order_relaxed);\n",castable);
                        fmt::print("current->next.store(oldPointer, std::memory_order_relaxed);\n");
                    });
                    fmt::print("while (!{}[bucket].compare_exchange_strong(\n",castable);
                    fmt::print("    oldPointer, current,\n");
                    fmt::print("    std::memory_order_release,\n");
                    fmt::print("    std::memory_order_relaxed));\n");

                       
                                                
                        
                        
                       

                    

                        
                       


                        
                        
                        });

                        fmt::print("localHT.clear();\n");   // Closing evict_to lambda
                        fmt::print("entryCount = 0;\n");  // Reset entry count


        });
        fmt::print(");\n");  // endparal_for
        });
       
        // Finalize materialization
        fmt::print("{}.finalize();\n", parallelpartitionbuffer);


       /* auto elapsed1 = genVar("elapsed1");
        fmt::print("std::chrono::duration<double> {} =  std::chrono::high_resolution_clock::now() - {};\n",elapsed1, start_time);
        //fmt::print("std::cout << \"GroupBy first took \" << {}.count() << \" seconds\" << std::endl;\n",elapsed1);*/

        


         
        
        
        
        
        
        
       


                    /*auto mergedHLLs = genVar("mergedHLLs");
                    fmt::print(" std::vector<HyperLogLog> {}({});\n",mergedHLLs,num_partitions);

                    auto estimated_cardinality = genVar("estimated_cardinality");
                    //fmt::print(" size_t {} = 0;\n",estimated_cardinality);

                    genBlock(fmt::format("for (const auto& localHLLs : {})", threadLocalHLLs), [&]() {

                            genBlock(fmt::format("for (size_t pid = 0; pid < {}; ++pid)", num_partitions), [&]() {


                                    fmt::print(" {}[pid].merge(localHLLs[pid]);\n",mergedHLLs,num_partitions);
                        
                        });


                       
                    });

                    genBlock(fmt::format("for (const auto& localHLLs : {})", threadLocalHLLs1), [&]() {

                            


                                    fmt::print("std::cout << \"localhll = \" << std::bit_ceil(localHLLs.estimate()) <<   std::endl;\n");
                        
                        


                       
                    });

                   


                    auto estimated_cardinalities = genVar("estimated_cardinalities");
                    fmt::print(" std::vector<size_t> {}({});\n",estimated_cardinalities,num_partitions);

                    

                    

                            genBlock(fmt::format("for (size_t pid = 0; pid < {}; ++pid)", num_partitions), [&]() {


                                    fmt::print(" {}[pid] = std::bit_ceil({}[pid].estimate());\n",estimated_cardinalities,mergedHLLs);
                                    

                        
                        });


                        auto total_table_size = genVar("total_table_size");
                         fmt::print("size_t {} = 0;\n",total_table_size);
                        genBlock(fmt::format("for (size_t pid = 0; pid < {}; ++pid)", num_partitions), [&]() {

                            //fmt::print("std::cout << \"estimated_cardinality = \" << {}[pid] << \" pid = \" << pid  <<  std::endl;\n", estimated_cardinalities);

                                  
                               


                                    fmt::print("{} += {}[pid];\n",total_table_size,estimated_cardinalities);
                                    

                        
                        });


                       
                    




                    
                    



       
       



            
            




              // 2. Create global hash table
        // This is the hash table that will be used to store the final results
            
            
            
            auto no_distinct_keysin_p0 = genVar("no_distinct_keysin_p0");
            fmt::print(" size_t {} = 0;\n",no_distinct_keysin_p0);

            //fmt::print(" size_t {} = *std::max_element({}.begin(), {}.end());\n",estimated_cardinality, estimated_cardinalities,estimated_cardinalities);

            
            
            
            auto capacity = genVar("capacity");
            fmt::print("size_t {} = {};\n",capacity,total_table_size);
             fmt::print("std::cout << \"capacity = \" << {} <<  std::endl;\n", capacity);
           
                    

        
  
            
            
            //mt::print("{} = std::bit_ceil({});\n",estimated_cardinality, estimated_cardinality);
            //fmt::print("std::cout << \"estimated_cardinality = \" << {} <<  std::endl;\n", estimated_cardinality);
            
            //fmt::print("std::cout << \"num_partitions = \" << {} <<  std::endl;\n", num_partitions);

             /*auto globalHT = genVar("globalHT");

            fmt::print("CustomHLLHashTable<tuple<{}>, tuple<{}>>{}({});\n",
                formatTypes(groupKeyIUs.v),
                formatTypes(resultIUs()), globalHT,
            capacity);*/

            

            /*auto castable = genVar("castable");

             fmt::print("std::vector<std::atomic<{}*>> {}( {});\n", HashEntry, castable, capacity);



               



          

        auto mu = genVar("mu");
        fmt::print("std::mutex {};\n",mu );  // fallback constant seed

        genBlock(fmt::format("parallel_for(BlockedRange{{0, {}}}, [&](BlockedRange r)", num_partitions), [&]() {
            
            
            fmt::print(" thread_local size_t local_count = 0;\n");  // fallback constant seed
            fmt::print("size_t shift = std::countr_zero({});\n", num_partitions);  // fallback constant seed
            
            
            auto pidVar = genVar("pid");
            genBlock(fmt::format("for (size_t {} = r.begin; {} < r.end; ++{})", pidVar, pidVar, pidVar), [&]() {

                fmt::print(" ++local_count;\n");  // fallback constant seed
                
                
                //fmt::print(" size_t {} = {}[{}];\n",estimated_cardinality, estimated_cardinalities,pidVar);



              genBlock(fmt::format("for (const auto& threadPartitionArray : {})",parallelpartitionbuffer), [&]() {

                
                   fmt::print("const auto& buf = threadPartitionArray[{}];\n",pidVar );
                   auto iVar = genVar("i");
                   genBlock(fmt::format("for (size_t {} = 0; {} < buf.getTupleCount(); ++{})", iVar, iVar, iVar), [&]() {

                    


                    fmt::print("{}* current = const_cast<{}*>(&buf[{}]);\n", HashEntry,HashEntry, iVar);
                    fmt::print("// Hash key from the tuple\n");

                       // hash parameters
                for (unsigned i = 0; i < groupKeyIUs.v.size(); i++) {
                    IU* iu = groupKeyIUs.v[i];
                    std::string type = tname(iu->type);  // e.g., "int64_t", "std::string_view", "char"

                    if (type == "std::string_view") {
                        fmt::print("std::string tmp{}(get<{}>(current->key));\n", i, i);
                        fmt::print("auto h{} = murmur::murmurHash(tmp{}.data(), tmp{}.size());\n", i, i, i);
                    }
                    
                    else {
                        fmt::print("auto h{} = murmur::hash64bit(get<{}>(current->key));\n", i, i);
                    }
                }
                // Emit the combined hash using p2c::combineHashes
                std::vector<std::string> hashNames;
                for (unsigned i = 0; i < groupKeyIUs.v.size(); i++) {
                    hashNames.push_back(fmt::format("h{}", i));
                }
                if (hashNames.empty()) {
                    fmt::print("size_t hash = 0x517cc1b727220a95ul;\n");  // fallback constant seed
                } else {
                    fmt::print("size_t hash = p2c::combineHashes({});\n", fmt::join(hashNames, ", "));
                }
                
                
                
                fmt::print("size_t bucket = (hash >> shift) & ({} - 1);\n", capacity);

                fmt::print(" {}* head = {}[bucket].load(std::memory_order_acquire);\n", HashEntry, castable);

                fmt::print("bool found = false;\n");


                genBlock(fmt::format("for ({}* entry = head; entry != nullptr; entry = entry->next.load(std::memory_order_relaxed))", HashEntry  ), [&]() {


                                 genBlock(fmt::format("if (entry->key == current->key)"), [&]() {

                                   fmt::print("auto& aggRef = {};\n", "*entry");  // Instead of `*agg`
                                    for (unsigned i = 0; i < aggs.size(); i++) {
                                        auto& agg = aggs[i];

                                        // lhs: target aggregate field inside aggRef.result
                                        std::string oldVal = fmt::format("std::get<{}>(aggRef.result)", i);

                                        // rhs: value from current->result
                                        std::string newVal = fmt::format("std::get<{}>(current->result)", i);

                                        std::string updateExpr = agg->genUpdate(oldVal, newVal);

                                        fmt::print("{} = {};\n", oldVal, updateExpr);
                                    }


                                    fmt::print("found = true;\n");
                                    fmt::print("break;\n");  // Exit loop if found


                                    


                                    
                                    

                        
                        });
                                    

                        
                        });

                         fmt::print("if (found) continue;\n");

                       

                    fmt::print("// Atomic CAS loop\n");
                    fmt::print("{}* oldPointer;\n", HashEntry);
                    genBlock("do", [&]() {
                        fmt::print("oldPointer = {}[bucket].load(std::memory_order_relaxed);\n",castable);
                        fmt::print("current->next.store(oldPointer, std::memory_order_relaxed);\n");
                    });
                    fmt::print("while (!{}[bucket].compare_exchange_strong(\n",castable);
                    fmt::print("    oldPointer, current,\n");
                    fmt::print("    std::memory_order_release,\n");
                    fmt::print("    std::memory_order_relaxed));\n");









                        });
                    });
               
            });

            //fmt::print(" std::lock_guard<std::mutex> lock({});\n", HashEntry);
            //fmt::print("std::cout << \" Thread \"  << std::this_thread::get_id()<<  \"handled  \" << local_count << std::endl;\n" );

           
        });
fmt::print(");\n");*/

 /*auto elapsed = genVar("elapsed");
        fmt::print("std::chrono::duration<double> {} =  std::chrono::high_resolution_clock::now() - {};\n",elapsed, start_time);
        //fmt::print("std::cout << \"GroupBy took \" << {}.count() << \" seconds\" << std::endl;\n",elapsed);*/

//fmt::print("std::cout << \"no_distinct_keysin_p0 = \" << {} <<  std::endl;\n", no_distinct_keysin_p0);


    // 3. Parallel emit logic
    genBlock(fmt::format("parallel_for(BlockedRange{{0,{}}}, [&](BlockedRange r)", capacity), [&]() {
        init();  // thread-local init block

        auto iVar = genVar("i");

        genBlock(fmt::format("for (size_t {} = r.begin; {} < r.end; ++{})", iVar, iVar, iVar), [&]() {
              fmt::print("auto* entry = {}[{}].load(std::memory_order_acquire);\n", castable, iVar);

           genBlock(fmt::format("while (entry)"), [&]() {
            
           

           
        



            // Emit group keys
            for (unsigned i = 0; i < groupKeyIUs.v.size(); i++) {
                IU* iu = groupKeyIUs.v[i];
                provideIU(iu, fmt::format("get<{}>(entry->key)", i));
            }

            // Emit aggregate values
            for (unsigned i = 0; i < aggs.size(); i++) {
                IU* iu = &aggs[i]->resultIU;
                provideIU(iu, fmt::format("get<{}>(entry->result)", i));
            }
            fmt::print("entry = entry->next.load(std::memory_order_relaxed);\n");

            consume();

            

 });
        });
    });
    fmt::print(");\n");  // End of parallel_for*/

}
  
  
  
  

  IU* getIU(const std::string& attName) {
    for (IU* iu : groupKeyIUs.v) {
        if (iu->name == attName)  
            return iu;
    }
    for (const auto& agg : aggs) {
        if (agg->resultIU.name == attName)  
            return &agg->resultIU;
    }
    throw std::runtime_error("Unknown IU requested in GroupBy: " + attName);
}
};

}  // namespace p2c