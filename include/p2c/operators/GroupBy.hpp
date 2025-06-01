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
    
     
    auto tupleTypes = groupKeyIUs.v.empty()
        ? formatTypes(groupKeyIUs.v)
        : fmt::format("{}, {}", formatTypes(groupKeyIUs.v), formatTypes(resultIUs()));


      //parallelpartitionbuffer
      auto parallelpartitionbuffer = genVar("parallelpartitionbuffer");
      auto localpartitionbuffer = genVar("localpartitionbuffer");

    auto partition_size = genVar("partition_size");
        
      fmt::print("constexpr size_t {} = 256;\n",partition_size);
      fmt::print("ParallelPartitionBuffer<std::tuple<{}>, {}> {};\n",
        tupleTypes,partition_size,  parallelpartitionbuffer);
  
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


    auto varname = genVar("localHT");
    fmt::print("enumerable_thread_specific<CustomHashTable<std::tuple<{}>, std::tuple<{}>,2>> {}([&]() {{\n",
           formatTypes(groupKeyIUs.v), formatTypes(resultIUs()), varname);
    fmt::print("    return CustomHashTable<std::tuple<{}>, std::tuple<{}>, 2 >{{}};\n", formatTypes(groupKeyIUs.v), formatTypes(resultIUs()));
    fmt::print("}});\n");

    // Generate the TupleType using formatTypes(orderedIUs)
     auto TupleTypeGroupBy = genVar("TupleTypeGroupBy");
    fmt::print("using {} = std::tuple<{}>;\n",TupleTypeGroupBy, formatTypes(orderedIUs));

    genBlock(fmt::format("for (auto& buf : {})", tupleBufVar), [&]() {

    genBlock(fmt::format("parallel_for(BlockedRange{{0, buf.getTupleCount()}}, [&](BlockedRange r)"), [&]() {
            
            fmt::print("auto& localHT = {}.local();\n", varname);
            genBlock("for (size_t i = r.begin; i < r.end; ++i)", [&]() {
                
                fmt::print("const {}& input = buf[i];\n", TupleTypeGroupBy);

                
                    
                    
                    
                    
                    genBlock("if (localHT.isFull())", [&]() {

                                  //fmt::print("std::cout << \"[Thread \" << std::this_thread::get_id() << \"] LOCAL HT FULL at entryCount = \"\n");
                            //fmt::print("          << localHT.entryCount << \", evicting...\" << std::endl;\n");
                        fmt::print("localHT.evict_to([&](const auto& k, const auto& v) {{\n");

                        fmt::print("size_t hash = std::hash<std::tuple<{}>>{{}}(k);\n", formatTypes(groupKeyIUs.v));
                        fmt::print("    size_t partitionId = hash >> (64-8); // 256 partitions 8 bits\n");
                        fmt::print("    auto& buf = {}.local(partitionId);\n", parallelpartitionbuffer);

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

                        fmt::print("auto* raw = buf.storeTuple();\n");
                        fmt::print("new (raw) std::tuple<{}>({});\n",
                            formatTypes(allresultIUs),
                            formatVarnames(allresultIUs));

                        
                       


                        fmt::print("}});\n");   // Closing evict_to lambda
                        
                    });



                    
                    
                    

                    std::vector<std::string> keyElems;
                    for (size_t i = 0; i < groupKeyIUs.v.size(); ++i)
                        keyElems.push_back(fmt::format("std::get<{}>(input)", i));
                    fmt::print("auto key = std::make_tuple({});\n", fmt::join(keyElems, ", "));

                    //fmt::print("std::cout << \"[insert] key = \" << std::get<0>(key) << \", \" << std::get<1>(key) << std::endl;\n");


                    fmt::print("auto* agg = localHT.find(key);\n");

                    genBlock("if (!agg)", [&]() {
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

                        fmt::print("localHT.insert(key, std::make_tuple({}));\n", fmt::join(initValues, ", "));
                    });

                genBlock("else", [&]() {
                    fmt::print("auto& aggRef = *agg;\n");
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

                            std::string oldVal = fmt::format("std::get<{}>(aggRef)", i);
                            std::string newVal = fmt::format("std::get<{}>(input)", fieldIndex);
                            updateExpr = agg->genUpdate(oldVal, newVal);
                        } else {
                            updateExpr = agg->genUpdate(fmt::format("std::get<{}>(aggRef)", i));
                        }

                        fmt::print("std::get<{}>(aggRef) = {};\n", i, updateExpr);
                    }




                    });
                 
            });

            fmt::print("localHT.evict_to([&](const auto& k, const auto& v) {{\n");

            fmt::print("size_t hash = std::hash<std::tuple<{}>>{{}}(k);\n", formatTypes(groupKeyIUs.v));
            fmt::print("    size_t partitionId = hash >> (64-8); // 256 partitions 8 bits\n");
            fmt::print("    auto& buf = {}.local(partitionId);\n", parallelpartitionbuffer);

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

            fmt::print("auto* raw = buf.storeTuple();\n");
            fmt::print("new (raw) std::tuple<{}>({});\n",
                formatTypes(allresultIUs),
                formatVarnames(allresultIUs));

            
            


            fmt::print("}});\n");   // Closing evict_to lambda


        });
        fmt::print(");\n");  // <-- Properly closes parallel_for_threadbuffers(...)
        });
       
        // Finalize materialization
        fmt::print("{}.finalize();\n", parallelpartitionbuffer);
        /*

        
        genBlock(fmt::format("for(auto& localHT : {})", varname), [&]() {
                    
                    
                    
                    
                   

                                  //fmt::print("std::cout << \"[Thread \" << std::this_thread::get_id() << \"] LOCAL HT FULL at entryCount = \"\n");
                            //fmt::print("          << localHT.entryCount << \", evicting...\" << std::endl;\n");
                        fmt::print("localHT.evict_to([&](const auto& k, const auto& v) {{\n");

                        fmt::print("size_t hash = std::hash<std::tuple<{}>>{{}}(k);\n", formatTypes(groupKeyIUs.v));
                        fmt::print("    size_t partitionId = hash >> (64-8); // 256 partitions 8 bits\n");
                        fmt::print("    auto& buf = {}.local(partitionId);\n", parallelpartitionbuffer);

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

                        fmt::print("auto* raw = buf.storeTuple();\n");
                        fmt::print("new (raw) std::tuple<{}>({});\n",
                            formatTypes(allresultIUs),
                            formatVarnames(allresultIUs));


                        
                        fmt::print("}});\n");   // Closing evict_to lambda
                        
                   




                  
                    

              
                });

                fmt::print("{}.finalize();\n", parallelpartitionbuffer);*/


                auto globalHT = genVar("globalHT");
        
        
        // Define hash table
        fmt::print("unordered_map<tuple<{}>, tuple<{}>> {};\n",
        formatTypes(groupKeyIUs.v),
        formatTypes(resultIUs()),
        globalHT);


        
        
        
      


         
            
            auto pidVar = genVar("pid");
            genBlock(fmt::format("for (size_t {} = 0; {} < 256; ++{})", pidVar, pidVar, pidVar), [&]() {
              genBlock(fmt::format("for (const auto& threadPartitionArray : {})",parallelpartitionbuffer), [&]() {
               
                   fmt::print("const auto& threadBuffer = threadPartitionArray[{}];\n",pidVar );
                    genBlock("for (auto& block : threadBuffer.buffers())", [&]() {


                        std::string tupleType;
                if (groupKeyIUs.v.empty())
                    tupleType = fmt::format("std::tuple<{}>", formatTypes(resultIUs()));
                else if (resultIUs().empty())
                    tupleType = fmt::format("std::tuple<{}>", formatTypes(groupKeyIUs.v));
                else
                    tupleType = fmt::format("std::tuple<{}, {}>", formatTypes(groupKeyIUs.v), formatTypes(resultIUs()));
          
                fmt::print("char* base = reinterpret_cast<char*>(block.get()) + sizeof(hpqp::Buffer<{}>);\n", tupleType);
                fmt::print("auto* tuples = reinterpret_cast<{}*>(base);\n", tupleType);

                
                

            // Loop over tuples
            genBlock("for (size_t i = 0; i < block->count; ++i)", [&]() {

              fmt::print("auto& input = tuples[i];\n");

                // Build key from input tuple (first N elements)
                std::vector<std::string> keyElems;
                for (size_t i = 0; i < groupKeyIUs.v.size(); i++)
                    keyElems.push_back(fmt::format("std::get<{}>(input)", i));
                fmt::print("auto key = std::make_tuple({});\n", fmt::join(keyElems, ", "));

                std::vector<std::string> resultElems;
                for (size_t i = groupKeyIUs.v.size(); i < allresultIUs.size(); i++)
                    resultElems.push_back(fmt::format("std::get<{}>(input)", i));
                fmt::print("auto aggregated = std::make_tuple({});\n", fmt::join(resultElems, ", "));
            
             
                fmt::print("auto it = {}.find(key);\n", globalHT);
                





                // if (it == ht.end()) // if key is not found then insert
                 genBlock(fmt::format("if (it == {}.end())", globalHT), [&]() {
                  std::vector<std::string> initValues;
                    for (unsigned i = 0; i < aggs.size(); i++) {
                        std::string val = fmt::format("std::get<{}>(input)", groupKeyIUs.size() + i);
                        initValues.push_back(val);
                    }

                    fmt::print("{}.insert({{key, std::make_tuple({})}});\n",
                    globalHT, fmt::join(initValues, ", "));
              });
              





                // else block- key is found then update for updating aggregates
                genBlock("else", [&]() {
                    fmt::print("auto& agg = it->second;\n");
                    for (unsigned i = 0; i < aggs.size(); i++) {
                        auto& agg = aggs[i];
                        std::string oldVal = fmt::format("std::get<{}>(agg)", i);
                        std::string newVal = fmt::format("std::get<{}>(input)", groupKeyIUs.size() + i);
                        std::string updateExpr = agg->genUpdate(oldVal, newVal);
                        fmt::print("std::get<{}>(agg) = {};\n", i, updateExpr);
                    }
                });



                            





                        });
                    });
                });
            });
    


                       // 1. Generate a unique variable name for the entries vector
auto entriesVec = genVar("entriesVec");

// 2. Materialize the hash table to a vector for parallel access
fmt::print("std::vector<std::pair<decltype({0}.begin()->first), decltype({0}.begin()->second)>> {1}({0}.begin(), {0}.end());\n",
           globalHT, entriesVec);

// 3. Parallel emit logic
genBlock(fmt::format("parallel_for( BlockedRange{{0, {}.size()}}, [&](BlockedRange r)",  entriesVec), [&]() {
    init();  // thread-local init block

    auto iVar = genVar("i");

    genBlock(fmt::format("for (size_t {} = r.begin; {} < r.end; ++{})", iVar, iVar, iVar), [&]() {
        fmt::print("auto& [key, agg] = {}[{}];\n", entriesVec, iVar);

        // Emit group keys
        for (unsigned i = 0; i < groupKeyIUs.v.size(); i++) {
            IU* iu = groupKeyIUs.v[i];
            provideIU(iu, fmt::format("get<{}>(key)", i));
        }

        // Emit aggregate values
        for (unsigned i = 0; i < aggs.size(); i++) {
            IU* iu = &aggs[i]->resultIU;
            provideIU(iu, fmt::format("get<{}>(agg)", i));
        }

        consume();
    });
});
fmt::print(");\n");  // End of parallel_for





  
        /*
        auto globalHT = genVar("globalHT");
        

        fmt::print("// partition_count* distinct_key\n");
        fmt::print("// (64-8-karekök(distinct_key))\n");
        fmt::print("// table size= 256* distinct key\n");
        
        fmt::print("constexpr size_t num_partitions = 256;\n");
        fmt::print("constexpr size_t region_size = 16;\n");
        fmt::print("const size_t table_size = (num_partitions*region_size);\n");
        // Define hash table
        fmt::print("CustomHashTable1<tuple<{}>, tuple<{}>,table_size> {};\n",
            formatTypes(groupKeyIUs.v),
            formatTypes(resultIUs()),
          globalHT);
          



          genBlock("parallel_for(BlockedRange{0, 256}, [&](BlockedRange r)", [&]() {
            
            
            auto pidVar = genVar("pid");
            genBlock(fmt::format("for (size_t {} = r.begin; {} < r.end; ++{})", pidVar, pidVar, pidVar), [&]() {
              genBlock(fmt::format("for (const auto& threadPartitionArray : {})",parallelpartitionbuffer), [&]() {
                auto tbufVar = genVar("threadBuffer");
                   fmt::print("const auto& {} = threadPartitionArray[{}];\n", tbufVar,pidVar );
                    auto bufVar = genVar("buf");
                    genBlock(fmt::format("for (const auto& {} : {}.buffers())", bufVar, tbufVar), [&]() {
                        fmt::print("const auto* buffer = {}.get();\n", bufVar);
                        fmt::print("using TupleType = std::tuple<char, char, double, double, double, double, double, double, double, int32_t>;\n");
                        fmt::print("const TupleType* entries = reinterpret_cast<const TupleType*>(buffer + 1);\n");
                        auto iVar = genVar("i");
                        genBlock(fmt::format("for (size_t {} = 0; {} < buffer->count; ++{})", iVar, iVar, iVar), [&]() {
                            fmt::print("const TupleType& entry = entries[{}];\n", iVar);

                            std::vector<std::string> keyElems;
                            for (size_t i = 0; i < groupKeyIUs.v.size(); ++i)
                                keyElems.push_back(fmt::format("std::get<{}>(entry)", i));
                            fmt::print("auto key = std::make_tuple({});\n", fmt::join(keyElems, ", "));
                            //fmt::print("std::cout << \"Key = (\" << std::get<0>(key) << \", \" << std::get<1>(key) << \")\\n\";\n");


                            fmt::print("size_t hash = std::hash<decltype(key)>{{}}(key);\n");
                            fmt::print("size_t partitionId = (hash >> (64-8));\n");
                             fmt::print("size_t bucket_start = partitionId * region_size;\n");
                            
                            fmt::print("auto* agg = {}.find_in_region(bucket_start, region_size, key);\n",globalHT);

                            genBlock("if (!agg)", [&]() {
                                std::vector<std::string> initValues;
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
                                            throw std::runtime_error("Could not find aggregate IU in entry.");
                                        initValues.push_back(fmt::format("std::get<{}>(entry)", fieldIndex));
                                    } else {
                                        initValues.push_back(agg->genInitValue());
                                    }
                                }
                                fmt::print("{}.insert_in_region(bucket_start, region_size, key, std::make_tuple({}));\n", globalHT,fmt::join(initValues, ", "));
                            });

                            genBlock("else", [&]() {
                                fmt::print("auto& aggRef = *agg;\n");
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
                                            throw std::runtime_error("Aggregate IU not found in entry.");
                                        std::string oldVal = fmt::format("std::get<{}>(aggRef)", i);
                                        std::string newVal = fmt::format("std::get<{}>(entry)", fieldIndex);
                                        updateExpr = agg->genUpdate(oldVal, newVal);
                                    } else {
                                        updateExpr = agg->genUpdate(fmt::format("std::get<{}>(aggRef)", i));
                                    }
                                    fmt::print("std::get<{}>(aggRef) = {};\n", i, updateExpr);
                                }
                            });
                        });
                    });
                });
            });
        });
fmt::print(");\n");


fmt::print("std::cout << \"==== Valid Entries in globalHT43 ====\\n\";\n");

genBlock("for (size_t i = 0; i < 1024; ++i)", [&]() {
    genBlock("if (globalHT43.is_valid(i))", [&]() {
        fmt::print("const auto& entry = globalHT43.entry_at(i);\n");
        fmt::print("const auto& key = entry.key;\n");
        fmt::print("const auto& val = entry.value;\n");
        fmt::print("std::cout << \"Bucket \" << i\n");
        fmt::print("          << \" | Key = (\" << std::get<0>(key) << \", \" << std::get<1>(key) << \")\"\n");
        fmt::print("          << \" | Count = \" << std::get<7>(val) << \"\\n\";\n");
    });
});

      

       






    

    
    

   

  

// 3. Parallel emit logic
genBlock(fmt::format("parallel_for(BlockedRange{{0,table_size}}, [&](BlockedRange r)", globalHT), [&]() {
    init();  // thread-local init block

    auto iVar = genVar("i");

    genBlock(fmt::format("for (size_t {} = r.begin; {} < r.end; ++{})", iVar, iVar, iVar), [&]() {

        fmt::print("if (!{}.is_valid({})) continue;\n", globalHT, iVar);
        
        
        fmt::print("auto& entry = {}.entry_at({});\n", globalHT, iVar);

        fmt::print("const auto& key = entry.key;\n");
        fmt::print("const auto& agg = entry.value;\n");

       



        // Emit group keys
        for (unsigned i = 0; i < groupKeyIUs.v.size(); i++) {
            IU* iu = groupKeyIUs.v[i];
            provideIU(iu, fmt::format("get<{}>(key)", i));
        }

        // Emit aggregate values
        for (unsigned i = 0; i < aggs.size(); i++) {
            IU* iu = &aggs[i]->resultIU;
            provideIU(iu, fmt::format("get<{}>(agg)", i));
        }

        consume();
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