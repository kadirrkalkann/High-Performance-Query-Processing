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

      // Still add them to IUSet for dependency tracking
      IUSet requiredIUs;
      for (IU* iu : orderedIUs) requiredIUs.add(iu);

     
    auto tupleTypes = groupKeyIUs.v.empty()
        ? formatTypes(groupKeyIUs.v)
        : fmt::format("{}, {}", formatTypes(groupKeyIUs.v), formatTypes(resultIUs()));


      //parallelpartitionbuffer
      auto parallelpartitionbuffer = genVar("parallelpartitionbuffer");
      auto localpartitionbuffer = genVar("localpartitionbuffer");


      fmt::print("ParallelPartitionBuffer<std::tuple<{}>> {};\n",
        tupleTypes, parallelpartitionbuffer);
  
      // Create tuple buffer → for materialization phase (flattened → only payload!)
      auto tupleBufVar = genVar("tupleBuffer");
      auto localBufVar = genVar("localBuf");


  
      fmt::print("ParallelTupleBuffer<std::tuple<{}>> {};\n",
        formatTypes(orderedIUs), tupleBufVar);

    
    input->produce(requiredIUs, [&]() {
        fmt::print("auto* raw = {}.storeTuple();\n", localBufVar);
        fmt::print("new (raw) std::tuple<{}>({});\n",
            formatTypes(orderedIUs),
            formatVarnames(orderedIUs));
    }, [&]() {
        fmt::print("auto& {} = {}.local();\n", localBufVar, tupleBufVar);


    });

      // Finalize materialization
    fmt::print("{}.finalize();\n", tupleBufVar);








    auto TupleType = genVar("TupleType");

    fmt::print("using {} = std::tuple<{}>;\n", TupleType,formatTypes(orderedIUs));


    fmt::print("std::vector<const {}*> tuplePointers;\n", TupleType);

    genBlock(fmt::format("for (const auto& threadBuf : {})", tupleBufVar), [&]() {
        genBlock("for (const auto& block : threadBuf.buffers())", [&]() {
            fmt::print("const char* base = reinterpret_cast<const char*>(block.get()) + sizeof(hpqp::Buffer<{}>);\n", TupleType);
            fmt::print("const {}* tuples = reinterpret_cast<const {}*>(base);\n", TupleType, TupleType);
            genBlock("for (size_t i = 0; i < block->count; ++i)", [&]() {
                fmt::print("tuplePointers.push_back(&tuples[i]);\n");
            });
        });
    });







    // Step 2: Declare the thread-local hash table
    auto varname = genVar("localHT");
    fmt::print("enumerable_thread_specific<LocalHashTable<std::tuple<{}>, std::tuple<{}>>> {}([&]() {{\n",
           formatTypes(groupKeyIUs.v), formatTypes(resultIUs()), varname);
    fmt::print("    return LocalHashTable<std::tuple<{}>, std::tuple<{}>>{{}};\n", formatTypes(groupKeyIUs.v), formatTypes(resultIUs()));
    fmt::print("}});\n");


    genBlock("parallel_for(BlockedRange{0, tuplePointers.size()}, [&](BlockedRange r)", [&]() {

        fmt::print("auto& localHT = {}.local();\n", varname);
        //fmt::print("std::cout << \"[debug] localHT is full, evicting...\" << std::endl;\n");

        // << tuplePointers.size() << std::endl;\n");
         


        auto iVar = genVar("i");

        genBlock(fmt::format("for (size_t {} = r.begin; {} < r.end; ++{})", iVar, iVar, iVar), [&]() {

            


            genBlock("if (localHT.isFull())", [&]() {

              //fmt::print("std::cout << \"[Thread \" << std::this_thread::get_id() << \"] LOCAL HT FULL at entryCount = \"\n");
        //fmt::print("          << localHT.entryCount << \", evicting...\" << std::endl;\n");
    fmt::print("localHT.evict_to([&](const auto& k, const auto& v) {{\n");

    fmt::print("size_t hash = std::hash<std::tuple<{}>>{{}}(k);\n", formatTypes(groupKeyIUs.v));
    fmt::print("    size_t partitionId = hash >> (64-8); // 256 partitions 8 bits\n");
    fmt::print("    auto& buf = {}.local(partitionId);\n", parallelpartitionbuffer);
    fmt::print("    char* raw = buf.storeTuple();\n");

    fmt::print("    new (raw) std::tuple<{}>(\n", tupleTypes);

    std::vector<std::string> args;
    args.emplace_back("std::get<0>(k)");
    args.emplace_back("std::get<1>(k)");
    for (int i = 0; i < 8; ++i)
        args.emplace_back(fmt::format("std::get<{}>(v)", i));

    for (size_t i = 0; i < args.size(); ++i) {
        fmt::print("        {}{}", args[i], i + 1 < args.size() ? ",\n" : "\n");
    }

    fmt::print("    );\n"); // Closing placement-new
    fmt::print("}});\n");   // Closing evict_to lambda
    
});




            fmt::print("const auto* tuple = tuplePointers[{}];\n", iVar);
            fmt::print("const auto& input = *tuple;\n");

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
    });
    fmt::print(");\n");


  // Finalize materialization
    fmt::print("{}.finalize();\n", parallelpartitionbuffer);

    fmt::print("// 256 * max(1, estimated_keys / 256)\n");

  
    

    
    

    // Define hash table
    fmt::print("unordered_map<tuple<{}>, tuple<{}>> {};\n",
        formatTypes(groupKeyIUs.v),
        formatTypes(resultIUs()),
        ht.varname);



    // Outer loop: for (auto& buf : tupleBufVar)
    genBlock(fmt::format("for (auto& buf : {})", tupleBufVar), [&]() {

        // Inner loop: for (auto& block : buf.buffers())
        genBlock("for (auto& block : buf.buffers())", [&]() {

            
            
              
        
            

                std::string tupleType;
                if (groupKeyIUs.v.empty())
                    tupleType = fmt::format("std::tuple<{}>", formatTypes(inputIUs().v));
                else if (inputIUs().v.empty())
                    tupleType = fmt::format("std::tuple<{}>", formatTypes(groupKeyIUs.v));
                else
                    tupleType = fmt::format("std::tuple<{}, {}>", formatTypes(groupKeyIUs.v), formatTypes(inputIUs().v));
          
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

                fmt::print("auto it = {}.find(key);\n", ht.varname);
                





                // if (it == ht.end()) // if key is not found then insert
                genBlock(fmt::format("if (it == {}.end())", ht.varname), [&]() {
                  std::vector<std::string> initValues;
                  unsigned tupleOffset = groupKeyIUs.size();  // keys come first

                  for (unsigned i = 0; i < aggs.size(); i++) {
                      auto& agg = aggs[i];
                      if (agg->inputIU) {
                          // Find its position in requiredIUs (after the group keys)
                          int fieldIndex = -1;
                          for (size_t j = 0; j < inputIUs().v.size(); j++) {
                              if (inputIUs().v[j] == agg->inputIU) {
                                  fieldIndex = static_cast<int>(groupKeyIUs.size() + j);
                                  break;
                              }
                          }
                          if (fieldIndex == -1)
                              throw std::runtime_error("Could not find aggregate IU in input tuple.");
                          initValues.push_back(fmt::format("std::get<{}>(input)", fieldIndex));
                      } else {
                          // No input → COUNT() or other constant-init aggregates
                          initValues.push_back(agg->genInitValue());
                      }
                  }

                  fmt::print("{}.insert({{key, std::make_tuple({})}});\n",
                            ht.varname, fmt::join(initValues, ", "));
              });
              





                // else block- key is found then update for updating aggregates
                genBlock("else", [&]() {
                  fmt::print("auto& agg = it->second;\n");
                  for (unsigned i = 0; i < aggs.size(); i++) {
                      auto& agg = aggs[i];
                      std::string updateExpr;
              
                      if (agg->inputIU) {
                          // Find the correct index in the tuple buffer (after keys)
                          int fieldIndex = -1;
                          for (size_t j = 0; j < inputIUs().v.size(); j++) {
                              if (inputIUs().v[j] == agg->inputIU) {
                                  fieldIndex = static_cast<int>(groupKeyIUs.size() + j);
                                  break;
                              }
                          }
                          if (fieldIndex == -1)
                            throw std::runtime_error("Aggregate IU not found in input tuple");

                            std::string oldVal = fmt::format("std::get<{}>(agg)", i);
                            std::string newVal = fmt::format("std::get<{}>(input)", fieldIndex);
                            updateExpr = agg->genUpdate(oldVal, newVal);

                      } else {
                          // COUNT or other aggregates with no input
                          updateExpr = agg->genUpdate(fmt::format("std::get<{}>(agg)", i));
                      }
              
                      fmt::print("std::get<{}>(agg) = {};\n", i, updateExpr);
                  }
              });






              
            });
        });
    });

  
            // 1. Generate a unique variable name for the entries vector
auto entriesVec = genVar("entriesVec");

// 2. Materialize the hash table to a vector for parallel access
fmt::print("std::vector<std::pair<decltype({0}.begin()->first), decltype({0}.begin()->second)>> {1}({0}.begin(), {0}.end());\n",
           ht.varname, entriesVec);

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