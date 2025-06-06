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
    auto hll = genVar("hll");
        
    
    fmt::print("constexpr size_t {} = 1024;\n",num_partitions);  
    fmt::print("HyperLogLog {};\n",hll);

    fmt::print("ParallelPartitionBuffer<std::tuple<{}>, {}> {};\n",
    formatTypes(allresultIUs),num_partitions,  parallelpartitionbuffer);
  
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



    auto varname = genVar("localHT");
    fmt::print("enumerable_thread_specific<CustomHashTable<std::tuple<{}>, std::tuple<{}>,1024>> {}([&]() {{\n",
           formatTypes(groupKeyIUs.v), formatTypes(resultIUs()), varname);
    fmt::print("    return CustomHashTable<std::tuple<{}>, std::tuple<{}>, 1024 >{{}};\n", formatTypes(groupKeyIUs.v), formatTypes(resultIUs()));
    fmt::print("}});\n");

    // Generate the TupleType using formatTypes(orderedIUs)
     auto TupleTypeGroupBy = genVar("TupleTypeGroupBy");
    fmt::print("using {} = std::tuple<{}>;\n",TupleTypeGroupBy, formatTypes(orderedIUs));

    genBlock(fmt::format("for (auto& buf : {})", tupleBufVar), [&]() {

    genBlock(fmt::format("parallel_for(BlockedRange{{0, buf.getTupleCount()}}, [&](BlockedRange r)"), [&]() {
            
            fmt::print("auto& localHT = {}.local();\n", varname);
            fmt::print("auto& localHLLs = {}.local();\n", threadLocalHLLs);




            genBlock("for (size_t i = r.begin; i < r.end; ++i)", [&]() {
                
                fmt::print("const {}& input = buf[i];\n", TupleTypeGroupBy);

                
                    
                    
                    
                    
                    genBlock("if (localHT.isFull())", [&]() {

                                 
                        fmt::print("localHT.evict_to([&](const auto& k, const auto& v) {{\n");

                        
                        
                       
                        
                        
                        

                        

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

                       
                                                
                        
                        
                        fmt::print("size_t partitionId = hash & ({}-1); // q02 and q03 always put into partition0 ( with top bits ) so get low 8 bits for partitioning\n", num_partitions);
                        //fmt::print("uint64_t randomized1 = hll_hash(hash);\n");
                        
                        fmt::print("localHLLs[partitionId].add(hash);\n");
                        //fmt::print("{}[partitionId].insert(k);\n", unordered_set);
                        fmt::print("auto& buf = {}.local(partitionId);\n", parallelpartitionbuffer);

                        auto Output1 = genVar("Output1");
                        fmt::print("using {} = std::tuple<{}>;\n",Output1, formatTypes(allresultIUs)); // key + payload
                        fmt::print("auto* raw = ({}*) buf.storeTuple();\n",Output1);
                        fmt::print("*raw = {}{{{}}};\n",Output1, formatVarnames(allresultIUs));

                    

                        
                       


                        fmt::print("}});\n");   // Closing evict_to lambda
                        
                    });

                     // Emit group keys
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
                        fmt::print("size_t hashlocal = 0x517cc1b727220a95ul;\n");  // fallback constant seed
                    } else {
                        fmt::print("size_t hashlocal = p2c::combineHashes({});\n", fmt::join(hashNames, ", "));
                    }



                    
                    
                    

                    std::vector<std::string> keyElems;
                    for (size_t i = 0; i < groupKeyIUs.v.size(); ++i)
                        keyElems.push_back(fmt::format("std::get<{}>(input)", i));
                    fmt::print("auto key = std::make_tuple({});\n", fmt::join(keyElems, ", "));


                    //fmt::print("std::cout << \"[insert] key = \" << std::get<0>(key) << \", \" << std::get<1>(key) << std::endl;\n");


                    fmt::print("auto* agg = localHT.find(hashlocal, key);\n");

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

                        fmt::print("localHT.insert(hashlocal,key, std::make_tuple({}));\n", fmt::join(initValues, ", "));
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

             // hash parameters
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

            
            fmt::print("size_t partitionId = hash & ({}-1); // q02 and q03 always put into partition0 ( with top bits ) so get low 8 bits for partitioning\n", num_partitions);
             //fmt::print("uint64_t randomized = hll_hash(hash);\n");       
            fmt::print("localHLLs[partitionId].add(hash);\n");
            //fmt::print("{}[partitionId].insert(k);\n", unordered_set);
             fmt::print("    auto& buf = {}.local(partitionId);\n", parallelpartitionbuffer);

             auto Output2 = genVar("Output2");
            fmt::print("using {} = std::tuple<{}>;\n",Output2, formatTypes(allresultIUs)); // key + payload
            fmt::print("auto* raw = ({}*) buf.storeTuple();\n",Output2);
            fmt::print("*raw = {}{{{}}};\n",Output2, formatVarnames(allresultIUs));

            
            


            fmt::print("}});\n");   // Closing evict_to lambda


        });
        fmt::print(");\n");  // endparal_for
        });
       
        // Finalize materialization
        fmt::print("{}.finalize();\n", parallelpartitionbuffer);

         
        
        
        
        
        
        
       /* genBlock(fmt::format("for (size_t pid = 0; pid < 256; ++pid)"), [&]() {

                       fmt::print("std::cout << \"Partition = \" << pid <<  \"count = \" <<  {}[pid].size() << std::endl;\n",unordered_set);

                    });*/

             /*genBlock(fmt::format("for (const auto& localHLLs : {})", threadLocalHLLs), [&]() {

                genBlock(fmt::format("for (size_t pid = 0; pid < 256; ++pid)"), [&]() {


                       fmt::print("std::cout << \"Partition = \" << pid <<  \"count = \" << localHLLs[pid].estimate() << std::endl;\n");

                       
                    });  });*/


                    auto mergedHLLs = genVar("mergedHLLs");
                    fmt::print(" std::vector<HyperLogLog> {}({});\n",mergedHLLs,num_partitions);

                    auto estimated_cardinality = genVar("estimated_cardinality");
                    //fmt::print(" size_t {} = 0;\n",estimated_cardinality);

                    genBlock(fmt::format("for (const auto& localHLLs : {})", threadLocalHLLs), [&]() {

                            genBlock(fmt::format("for (size_t pid = 0; pid < {}; ++pid)", num_partitions), [&]() {


                                    fmt::print(" {}[pid].merge(localHLLs[pid]);\n",mergedHLLs,num_partitions);
                        
                        });


                       
                    });

                    auto estimated_cardinalities = genVar("estimated_cardinalities");
                    fmt::print(" std::vector<size_t> {}({});\n",estimated_cardinalities,num_partitions);

                    

                    

                            genBlock(fmt::format("for (size_t pid = 0; pid < {}; ++pid)", num_partitions), [&]() {


                                    fmt::print(" {}[pid] = std::bit_ceil({}[pid].estimate());\n",estimated_cardinalities,mergedHLLs);
                                    

                        
                        });


                        auto total_table_size = genVar("total_table_size");
                         fmt::print("size_t {} = 0;\n",total_table_size);
                        genBlock(fmt::format("for (size_t pid = 0; pid < {}; ++pid)", num_partitions), [&]() {

                                  
                                  fmt::print("std::cout << \"estimated_cardinality pid= = \" << pid << \"estimated_cardinality\" << {}[pid] <<  std::endl;\n", estimated_cardinalities);


                                    fmt::print("{} += {}[pid];\n",total_table_size,estimated_cardinalities);
                                    

                        
                        });


                       
                    




                    /*genBlock(fmt::format("for (const auto& localHLLs : {})", threadLocalHLLs), [&]() {

                            genBlock(fmt::format("for (size_t pid = 0; pid < {}; ++pid)", num_partitions), [&]() {


                                    fmt::print(" size_t estimate = localHLLs[pid].estimate();\n");
                                    genBlock(fmt::format("if (estimate > {})",estimated_cardinality ), [&]() {
                                        fmt::print(" {} = estimate;\n",estimated_cardinality);




                            });
                        
                        });


                       
                    });*/


                    
                    



       
       



            
            




              // 2. Create global hash table
        // This is the hash table that will be used to store the final results
            
            
            
            auto no_distinct_keysin_p0 = genVar("no_distinct_keysin_p0");
            fmt::print(" size_t {} = 0;\n",no_distinct_keysin_p0);

            fmt::print(" size_t {} = *std::max_element({}.begin(), {}.end());\n",estimated_cardinality, estimated_cardinalities,estimated_cardinalities);

            
            
            
            auto capacity = genVar("capacity");
            fmt::print("size_t {} = 0;\n",capacity);
            fmt::print("{} = {}*{};\n",capacity,estimated_cardinality, num_partitions);
                    

        
  
            
            
            //mt::print("{} = std::bit_ceil({});\n",estimated_cardinality, estimated_cardinality);
            //fmt::print("std::cout << \"estimated_cardinality = \" << {} <<  std::endl;\n", estimated_cardinality);
            
            //fmt::print("std::cout << \"num_partitions = \" << {} <<  std::endl;\n", num_partitions);

             /*auto globalHT = genVar("globalHT");

            fmt::print("CustomHLLHashTable<tuple<{}>, tuple<{}>>{}({});\n",
                formatTypes(groupKeyIUs.v),
                formatTypes(resultIUs()), globalHT,
            capacity);*/

                auto HTarray = genVar("HTarray");
            fmt::print("std::vector<PartitionHashTable<tuple<{}>, tuple<{}>>> {};\n",
                formatTypes(groupKeyIUs.v),
                formatTypes(resultIUs()),
            HTarray);

            fmt::print("{}.reserve({});\n",HTarray, num_partitions);
            

            genBlock(fmt::format("for (size_t i = 0; i < {}; ++i)", num_partitions), [&]() {

                fmt::print("{}.emplace_back({});\n",HTarray, estimated_cardinality);

                


                
            });



          



        genBlock(fmt::format("parallel_for(BlockedRange{{0, {}}}, [&](BlockedRange r)", num_partitions), [&]() {
            
            
            fmt::print("size_t shift = std::countr_zero({});\n", num_partitions);  // fallback constant seed
            
            
            auto pidVar = genVar("pid");
            genBlock(fmt::format("for (size_t {} = r.begin; {} < r.end; ++{})", pidVar, pidVar, pidVar), [&]() {
                fmt::print("auto& hashTable = {}[{}];\n",HTarray,pidVar );
                //fmt::print(" size_t {} = {}[{}];\n",estimated_cardinality, estimated_cardinalities,pidVar);



              genBlock(fmt::format("for (const auto& threadPartitionArray : {})",parallelpartitionbuffer), [&]() {
                   fmt::print("const auto& buf = threadPartitionArray[{}];\n",pidVar );
                   auto iVar = genVar("i");
                   genBlock(fmt::format("for (size_t {} = 0; {} < buf.getTupleCount(); ++{})", iVar, iVar, iVar), [&]() {
                    


                         std::string tupleType;
                        if (groupKeyIUs.v.empty())
                            tupleType = fmt::format("std::tuple<{}>", formatTypes(resultIUs()));
                        else if (resultIUs().empty())
                            tupleType = fmt::format("std::tuple<{}>", formatTypes(groupKeyIUs.v));
                        else
                            tupleType = fmt::format("std::tuple<{}, {}>", formatTypes(groupKeyIUs.v), formatTypes(resultIUs()));
                        fmt::print("const std::tuple<{}>& entry = buf[{}];\n", formatTypes(allresultIUs),iVar );



                       
                        
                        
                        

                            std::vector<std::string> keyElems;
                            for (size_t i = 0; i < groupKeyIUs.v.size(); ++i)
                                keyElems.push_back(fmt::format("std::get<{}>(entry)", i));
                            fmt::print("auto key = std::make_tuple({});\n", fmt::join(keyElems, ", "));
                            //fmt::print("std::cout << \"Key = (\" << std::get<0>(key) << \", \" << std::get<1>(key) << \")\\n\";\n");

                            // Emit group keys
                            for (unsigned i = 0; i < groupKeyIUs.v.size(); i++) {
                                IU* iu = groupKeyIUs.v[i];
                                std::string type = tname(iu->type);  // e.g., "int64_t", "std::string_view", "char"

                                if (type == "std::string_view") {
                                    fmt::print("std::string tmp{}(get<{}>(entry));\n", i, i);
                                    fmt::print("auto h{} = murmur::murmurHash(tmp{}.data(), tmp{}.size());\n", i, i, i);
                                } else {
                                    fmt::print("auto h{} = murmur::hash64bit(get<{}>(entry));\n", i, i);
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


                            
                           
                            
                            fmt::print("auto* agg = hashTable.find(shift,hash,key);\n");

                            // if (it == ht.end()) // if key is not found then insert
                            genBlock("if (!agg)", [&]() {
                                
                            std::vector<std::string> initValues;
                                for (unsigned i = 0; i < aggs.size(); i++) {
                                    std::string val = fmt::format("std::get<{}>(entry)", groupKeyIUs.size() + i);
                                    initValues.push_back(val);
                                }

                                genBlock(fmt::format("if ({}== 0)",pidVar), [&]() {
                                            fmt::print(" {} = {}+ 1;\n",no_distinct_keysin_p0,no_distinct_keysin_p0);

                                                //fmt::print("std::cout << \"not inserted = \"  << \"it is tried to inserted into \" << bucket   << \" pid \"  <<  {}  <<std::endl;\n", pidVar);


                                });

                                
                                //fmt::print("hashTable.insert(shift,hash, key, std::make_tuple({}));\n", fmt::join(initValues, ", "));

                                
                                
                                fmt::print("bool inserted= hashTable.insert(shift,hash,key, std::make_tuple({}));\n",fmt::join(initValues, ", "));
                                 
                                
                                genBlock("if (!inserted)", [&]() {

                                        //fmt::print(" size_t pid1 = (hash & ({}-1));\n", num_partitions); // Use full hash for global table

                                        
                                        fmt::print(" size_t bucket = (hash >> shift) & ({} - 1);\n" ,estimated_cardinality); // Use full hash for global table
                                        
                                        //fmt::print("std::cout << \" = \"  << hashTable.capacity<<  \"pid1  \" << pid1 << std::endl;\n",pidVar );
                                        

                                         /*genBlock(fmt::format("if ({}== 0)",pidVar), [&]() {
                                            fmt::print(" {} = {}+ 1;\n",no_distinct_keysin_p0,no_distinct_keysin_p0);

                                                fmt::print("std::cout << \"not inserted = \"  << \"it is tried to inserted into \" << bucket   << \" pid \"  <<  {}  <<std::endl;\n", pidVar);


                                              });*/
                                        

                                         
                                        /*fmt::print("std::cout << \"not inserted = \"  <<  std::endl;\n");
                                        fmt::print(" size_t estimated_cardinality = {};\n", estimated_cardinality); // Use full hash for global table
                                        
                                        fmt::print(" size_t base = (hash & ({}-1))*{};\n", num_partitions, estimated_cardinality); // Use full hash for global table
                                        fmt::print(" size_t bucket = hash & (({} * {}) -1);\n", estimated_cardinality, num_partitions); // Use full hash for global table
                                        fmt::print(" size_t shift = static_cast<size_t>(std::log2({}));\n",  num_partitions); // Use full hash for global table
                                        fmt::print(" size_t local_bucket = (hash >> shift) & ({} - 1);\n",num_partitions, estimated_cardinality); // Use full hash for global table
                                        
                                        
                                        fmt::print("std::cout <<  \" local_bucket = \"  << local_bucket  <<\" base = \"  << base <<  \" bucket = \"  << bucket  << \" pid = \"  << pid  << \" estimated_cardinality = \"  << estimated_cardinality  << std::endl;\n");*/

                                });


                        

                                


                        });
                        





                            // else block- key is found then update for updating aggregates
                            genBlock("else", [&]() {
                                fmt::print("auto& aggRef = *agg;\n");
                                for (unsigned i = 0; i < aggs.size(); i++) {
                                    auto& agg = aggs[i];

                                    // Use unified logic: always call 2-argument genUpdate
                                    std::string oldVal = fmt::format("std::get<{}>(aggRef)", i);
                                    std::string newVal = fmt::format("std::get<{}>(entry)", groupKeyIUs.size() + i);
                                    std::string updateExpr = agg->genUpdate(oldVal, newVal);

                                    fmt::print("std::get<{}>(aggRef) = {};\n", i, updateExpr);
                                }
                            });





                        });
                    });
               
            });
        });
fmt::print(");\n");

fmt::print("std::cout << \"no_distinct_keysin_p0 = \" << {} <<  std::endl;\n", no_distinct_keysin_p0);


    // 3. Parallel emit logic
    genBlock(fmt::format("parallel_for(BlockedRange{{0,{}}}, [&](BlockedRange r)", capacity), [&]() {
        init();  // thread-local init block

        auto iVar = genVar("i");

        genBlock(fmt::format("for (size_t {} = r.begin; {} < r.end; ++{})", iVar, iVar, iVar), [&]() {

             fmt::print("size_t pid = {} / {};\n",iVar, estimated_cardinality);
              fmt::print("size_t local_idx = {} % {};\n", iVar, estimated_cardinality);
              fmt::print("const auto& hashTable = {}[pid];\n", HTarray);

          


            fmt::print("if (!hashTable.is_valid(local_idx)) continue;\n");
            
            fmt::print("const auto& entry = hashTable.entry_at(local_idx);\n");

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