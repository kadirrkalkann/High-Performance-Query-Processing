#pragma once

#include <variant>

#include "types.hpp"

namespace p2c {

struct VectorizedPredicateEvaluator;

namespace pred {
enum class Kind { LessThan, LessThanEqual, Equal, GreaterThan, GreaterThanEqual, NotEqual };

// compare something to a constant value
struct ConstVal {
  p2c::Type type;
  void* val;
};

// compare something to a column
struct ColRef {
  p2c::Type type;
  int index;
};

// comparisons support either constant values or column references on either side
struct Cmp;
class Leaf {
  std::variant<ConstVal, ColRef> value;

 public:
  // explicitly implicit
  Leaf(ConstVal val) : value(val) {}
  Leaf(ColRef ref) : value(ref) {}

  p2c::Type type(){
    if (std::holds_alternative<pred::ConstVal>(value)){
      return std::get<ConstVal>(value).type;
    }else{
      return std::get<ColRef>(value).type;
    }
  }

  bool is_column(){
    return std::holds_alternative<ColRef>(value);
  }

  bool is_constant(){
    return std::holds_alternative<ConstVal>(value);
  }

  friend VectorizedPredicateEvaluator;

  friend Cmp operator<(const Leaf& lhs, const Leaf& rhs);
  friend Cmp operator<=(const Leaf& lhs, const Leaf& rhs);

  friend Cmp operator==(const Leaf& lhs, const Leaf& rhs);
  friend Cmp operator!=(const Leaf& lhs, const Leaf& rhs);

  friend Cmp operator>(const Leaf& lhs, const Leaf& rhs);
  friend Cmp operator>=(const Leaf& lhs, const Leaf& rhs);
};

struct Cmp {
  Kind pred;
  Leaf lhs, rhs;
};

// clang-format off
inline Cmp operator<(const Leaf& lhs, const Leaf& rhs)  { return Cmp{Kind::LessThan,         lhs, rhs}; }
inline Cmp operator<=(const Leaf& lhs, const Leaf& rhs) { return Cmp{Kind::LessThanEqual,    lhs, rhs}; }
inline Cmp operator==(const Leaf& lhs, const Leaf& rhs) { return Cmp{Kind::Equal,            lhs, rhs}; }
inline Cmp operator!=(const Leaf& lhs, const Leaf& rhs) { return Cmp{Kind::NotEqual,         lhs, rhs}; }
inline Cmp operator>(const Leaf& lhs, const Leaf& rhs)  { return Cmp{Kind::GreaterThan,      lhs, rhs}; }
inline Cmp operator>=(const Leaf& lhs, const Leaf& rhs) { return Cmp{Kind::GreaterThanEqual, lhs, rhs}; }
// clang-format on
}  // namespace pred


struct TablePredicate {
  TablePredicate() = default;
  TablePredicate(std::initializer_list<pred::Cmp> restrictions) : restrictions(restrictions) {}
  friend VectorizedPredicateEvaluator;

 private:
  /// we don't support OR, predicates are implicitly ANDed
  std::vector<pred::Cmp> restrictions;
};


}  // namespace p2c
