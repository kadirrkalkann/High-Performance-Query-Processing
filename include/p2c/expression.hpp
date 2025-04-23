#pragma once
#include <algorithm>
#include <string>

#include "iu.hpp"

namespace p2c {

// abstract base class of all expressions
struct Exp {
    // compile expression to string
    virtual std::string compile() = 0;
    // set of all IUs used in this expression
    virtual IUSet iusUsed() = 0;
    // destructor
    virtual ~Exp() {};
};

// expression that simply references an IU
struct IUExp : public Exp {
    IU* iu;

    // constructor
    IUExp(IU* iu) : iu(iu) {}
    // destructor
    ~IUExp() {}

    std::string compile() override { return iu->varname; }
    IUSet iusUsed() override { return IUSet({iu}); }
};

// expression that represent a constant value
template<typename T>
    requires is_p2c_type<T>
struct ConstExp : public Exp {
    T x;

    // constructor
    ConstExp(T x) : x(x) {};
    // destructor
    ~ConstExp() {}

    std::string compile() override {
        if constexpr (type_tag<T>::tag == Type::String) {
            return fmt::format("\"{}\"", x);  // Add quotes for strings
        }else if constexpr (type_tag<T>::tag == Type::Char) {
            return fmt::format("\'{}\'", x); // Add single quotes for char
        }else if constexpr (type_tag<T>::tag == Type::Double){
            return fmt::format("{:.10f}", x);
        } else {
            return fmt::format("{}", x);
        }
    }
    IUSet iusUsed() override { return {}; }
};

// expression that represents a binary case statement
template <int ARGS>
struct CaseExp : public Exp {
    std::array<std::unique_ptr<Exp>, ARGS> conditions, conditionalValues; std::unique_ptr<Exp> defaultValue;
    p2c::Type type;

    // constructor
    CaseExp(std::array<std::unique_ptr<Exp>, ARGS>&& c, std::array<std::unique_ptr<Exp>, ARGS>&& cv, std::unique_ptr<Exp>&& dv, p2c::Type t) : 
        conditions(std::move(c)), conditionalValues(std::move(cv)), defaultValue(std::move(dv)), type(t) {
            assert(conditions.size() == conditionalValues.size() && conditions.size());
        }

    // destructor
    ~CaseExp() {}

    std::string compile() override { 
        std::string varName = "caseVar";
        fmt::print("{} {};\n", tname(type), varName);
        for (size_t i=0; i!=conditions.size(); i++){
            genBlock(fmt::format("{}if ({})", i == 0 ? "" : "else ", conditions[i]->compile()), [&](){
                fmt::print("{} = {};\n", varName, conditionalValues[i]->compile());
            });
        }
    
        genBlock("else", [&](){
            fmt::print("{} = {};\n", varName, defaultValue->compile());
        });
        return varName;
    }
    IUSet iusUsed() override { 
        IUSet used = defaultValue->iusUsed();
        for (const auto& condition : conditions) used = used | condition->iusUsed();
        for (const auto& value : conditionalValues) used = used | value->iusUsed();
        return used; 
    }
};

struct LikeExp : public Exp {
    std::unique_ptr<Exp> input;
    std::string pattern;

    // constructor
    LikeExp(std::unique_ptr<Exp> exp, std::string p) : input(std::move(exp)), pattern(p){}

    // destructor
    ~LikeExp(){}

    std::string compile() override {
        size_t count = std::ranges::count(pattern.begin(), pattern.end(), '%');
        if (count == 1){
            size_t pos = pattern.find('%');
            if (pos == 0){
                return fmt::format("{}.ends_with(\"{}\")", input->compile(), pattern.substr(1));
            }else if (pos == pattern.size() - 1){
                return fmt::format("{}.starts_with(\"{}\")", input->compile(), pattern.substr(0, pattern.size()-1));
            }
        }else if (count == 2){
            if (pattern[0] == '%' && pattern[pattern.size() - 1] == '%'){
                return fmt::format("{}.contains(\"{}\")", input->compile(), pattern.substr(1, pattern.size() - 2));
            }
        }
        
        throw std::runtime_error{"Generic like patterns not yet supported"};
    }

    IUSet iusUsed() override {
        return input->iusUsed();
    }
};

// expression that represents function all
struct FnExp : public Exp {
    // function name
    std::string fnName;
    // arguments
    std::vector<std::unique_ptr<Exp>> args;

    // constructor
    FnExp(std::string fnName, std::vector<std::unique_ptr<Exp>>&& v)
        : fnName(fnName), args(std::move(v)) {}
    // destructor
    ~FnExp() {}

    std::string compile() override {
        std::vector<std::string> strs;
        for (auto& e : args) strs.emplace_back(e->compile());
        return fmt::format("{}({})", fnName, fmt::join(strs, ","));
    }

    IUSet iusUsed() override {
        IUSet result;
        for (auto& exp : args)
            for (IU* iu : exp->iusUsed()) result.add(iu);
        return result;
    }
};

// create a function call expression (helper)
template<typename T>
    requires is_p2c_type<T>
std::unique_ptr<Exp> makeCallExp(const std::string& fn, IU* iu, const T& x) {
    std::vector<std::unique_ptr<Exp>> v;
    v.push_back(std::make_unique<IUExp>(iu));
    v.push_back(std::make_unique<ConstExp<T>>(x));
    return std::make_unique<FnExp>(fn, std::move(v));
}

template<typename... T>
std::unique_ptr<Exp> makeCallExp(const std::string& fn, std::unique_ptr<T>... args) {
    std::vector<std::unique_ptr<Exp>> v;
    (v.push_back(std::move(args)), ...);
    return make_unique<FnExp>(fn, std::move(v));
}

}  // namespace p2c