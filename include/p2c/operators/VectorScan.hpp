#pragma once
#include <string>
#include <vector>

#include "Operator.hpp"
#include "tpch.hpp"

namespace p2c {

// table scan operator
struct VectorScan : public Operator {
    // IU storage for all available attributes
    std::vector<IU> attributes;
    // relation name
    std::string relName;

    // constructor
    explicit VectorScan(const std::string& relName) : relName(relName) {
        // get relation info from schema
        auto it = TPCH::schema.find(relName);
        assert(it != TPCH::schema.end());
        auto& rel = it->second;
        // create IUs for all available attributes
        attributes.reserve(rel.size());
        for (auto& att : rel) attributes.emplace_back(IU{att.first, att.second});
    }

    // destructor
    ~VectorScan() {}

    IUSet availableIUs() override {
        IUSet result;
        for (auto& iu : attributes) result.add(&iu);
        return result;
    }
    
    
    void produce(const IUSet& required, ConsumerFn consume, MorselInitFn init) override {

        

        auto globalStringBuffer = genVar("globalStringBuffer");

        fmt::print("ParallelTupleBuffer<std::tuple<char>> {};\n",
        globalStringBuffer);



        genBlock(fmt::format("parallel_for(BlockedRange{{0, db.num_rowgroups(\"{}\")}}, [&](BlockedRange rowgroups)", relName), [&] {
             

              fmt::print("auto& localStringBuffer = {}.local();\n", globalStringBuffer);
        
        fmt::print("PQLScan scan(db, \"{}\");\n", relName);
        init();  // downstream init

        genBlock("for (size_t rgid = rowgroups.begin; rgid < rowgroups.end; ++rgid)", [&] {
            // Load columns
            for (IU* iu : required) {

                std::string type = tname(iu->type);
                   

                   
                      fmt::print("auto col_{} = scan.get_column_chunk<{}>(rgid, {});\n",
                        iu->varname, tname(iu->type), getColumnIndexExpr(*iu));
                    
                
            }

            fmt::print("size_t rowCount = scan.rows_in_rowgroup(rgid);\n");

            // Loop over rows in the row group
            genBlock("for (size_t i = 0; i < rowCount; ++i)", [&] {


               



                for (IU* iu : required) {

                    std::string type = tname(iu->type);
                    if (type == "std::string_view") {
                         auto original = genVar("original");
                         auto stable_ptr = genVar("stable_ptr");


                        
                        

                        fmt::print("std::string_view {} = col_{}[i];\n", original, iu->varname);
                         fmt::print("char* {} = localStringBuffer.storeBytes({}.size());\n",stable_ptr, original);
                         fmt::print("std::memcpy({}, {}.data(), {}.size());\n",stable_ptr, original, original);
                         fmt::print("std::string_view {}({}, {}.size());\n", iu->varname, stable_ptr, original);
                        
                    }

                    else {
                       provideIU(iu, fmt::format("col_{}[i]", iu->varname));
                    }
                    
                }
                consume();  // downstream consume
            });
        });
    });
    fmt::print(");\n");  // end of parallel_for
    fmt::print("{}.finalize();\n", globalStringBuffer);

   

    }

     IU* getIU(const std::string& attName) {
        for (IU& iu : attributes)
            if (iu.name == attName) return &iu;
        throw;
    }

    private:
    int getColumnIndex(const std::string& column_name) const {
        int idx = 0;
        for (const auto& col : TPCH::schema.at(relName)) {
            if (col.first == column_name) return idx;
            ++idx;
        }
        throw std::runtime_error("Column not found in schema");
    }

    std::string getColumnIndexExpr(const IU& iu) const {
        return std::to_string(getColumnIndex(iu.name));
    }

    

   
};

} // namespace p2c
