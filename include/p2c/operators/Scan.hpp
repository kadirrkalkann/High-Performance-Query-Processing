#pragma once
#include <string>
#include <vector>

#include "Operator.hpp"
#include "tpch.hpp"

namespace p2c {

// table scan operator
struct Scan : public Operator {
    // IU storage for all available attributes
    std::vector<IU> attributes;
    // relation name
    std::string relName;

    // constructor
    Scan(const std::string& relName) : relName(relName) {
        // get relation info from schema
        auto it = TPCH::schema.find(relName);
        assert(it != TPCH::schema.end());
        auto& rel = it->second;
        // create IUs for all available attributes
        attributes.reserve(rel.size());
        for (auto& att : rel) attributes.emplace_back(IU{att.first, att.second});
    }

    // destructor
    ~Scan() {}

    IUSet availableIUs() override {
        IUSet result;
        for (auto& iu : attributes) result.add(&iu);
        return result;
    }

    void produce(const IUSet& required, ConsumerFn consume, MorselInitFn init) override {
         /*auto start_time = genVar("start_time");
    fmt::print("auto {} = std::chrono::high_resolution_clock::now();\n",start_time);*/
     
        genBlock(fmt::format("parallel_for(BlockedRange{{0, db.{}.tupleCount}}, [&](BlockedRange r)",  relName), [&] {
            init(); // <-- downstream morsel initialization code
            auto tidvar = genVar("tid");
            genBlock(fmt::format("for (size_t {} = r.begin; {} < r.end; ++{})", tidvar, tidvar, tidvar), [&]() {
                for (IU *iu : required)provideIU(iu, fmt::format("db.{}.{}[{}]", relName, iu->name, tidvar));
                    consume(); // <-- downstream tuple consumption code
            });
        }
    
    );
    fmt::print(");\n");

   /* auto elapsed1 = genVar("elapsed1");
    fmt::print("std::chrono::duration<double> {} =  std::chrono::high_resolution_clock::now() - {};\n",elapsed1, start_time);
    fmt::print("std::cout << \"scan  took \" << {}.count() << \" seconds\" << std::endl;\n",elapsed1);*/

    
    
    }

    IU* getIU(const std::string& attName) {
        for (IU& iu : attributes)
            if (iu.name == attName) return &iu;
        throw;
    }
};

}  // namespace p2c
