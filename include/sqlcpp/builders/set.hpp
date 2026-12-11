#pragma once

// 文件：builders/set.hpp
//
// 内容：
//   - set_builder<Left, Right, Op, All>
//   - UNION / INTERSECT / EXCEPT 及其 ALL 版本
//
// 作用：
//   构建集合操作，并支持最终 ORDER BY / LIMIT / OFFSET。
//
// 示例：
//   auto q = union_all(left_query, right_query).limit(10);


// Typed set operation builder: UNION / INTERSECT / EXCEPT [ALL].

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "../builders/expression.hpp"
#include "../expression/expressions.hpp"
#include "../serialize/writer.hpp"
#include "../table_ref.hpp"
#include "select.hpp"

namespace sqlcpp {

enum class set_operator { union_, intersect, except };

inline std::string_view set_operator_keyword(set_operator op) {
  switch (op) {
    case set_operator::union_: return "UNION";
    case set_operator::intersect: return "INTERSECT";
    case set_operator::except: return "EXCEPT";
  }
  return "UNION";
}

template <typename Left, typename Right, set_operator Op, bool All>
class set_builder {
 public:
  using tables = type_union_t<typename Left::tables, typename Right::tables>;

  set_builder(Left left, Right right)
      : left_(std::move(left)), right_(std::move(right)) {}

  template <typename... Items>
  auto order_by(Items&&... items) const {
    auto copy = *this;
    auto add = [&copy](auto&& item) {
      copy.order_by_.push_back(
          [item = std::forward<decltype(item)>(item)](write_context& ctx) {
            to_sql(ctx, item);
          });
    };
    (add(std::forward<Items>(items)), ...);
    return copy;
  }

  template <typename N>
    requires std::is_integral_v<std::remove_cvref_t<N>>
  auto limit(N n) const {
    auto copy = *this;
    copy.limit_ = static_cast<std::int64_t>(n);
    return copy;
  }

  template <typename N>
    requires std::is_integral_v<std::remove_cvref_t<N>>
  auto offset(N n) const {
    auto copy = *this;
    copy.offset_ = static_cast<std::int64_t>(n);
    return copy;
  }

  auto as(std::string alias) const {
    using derived = derived_table<set_builder>;
    table_ref<derived> ref(derived(*this), "");
    ref.alias = std::move(alias);
    return ref;
  }

  void write(write_context& ctx) const {
    ctx.sql += '(';
    left_.write(ctx);
    ctx.sql += ") ";
    ctx.sql += set_operator_keyword(Op);
    if (All) {
      ctx.sql += " ALL";
    }
    ctx.sql += " (";
    right_.write(ctx);
    ctx.sql += ')';
    if (!order_by_.empty()) {
      ctx.sql += " ORDER BY ";
      bool first = true;
      for (const auto& o : order_by_) {
        if (!first) ctx.sql += ", ";
        o(ctx);
        first = false;
      }
    }
    ctx.dialect_.write_limit_offset(
        ctx, limit_ ? &*limit_ : nullptr, offset_ ? &*offset_ : nullptr);
  }

  template <typename Right2>
  auto union_all(Right2 right) const {
    return set_builder<set_builder, Right2, set_operator::union_, true>(
        *this, std::move(right));
  }
  template <typename Right2>
  auto union_distinct(Right2 right) const {
    return set_builder<set_builder, Right2, set_operator::union_, false>(
        *this, std::move(right));
  }
  template <typename Right2>
  auto intersect_all(Right2 right) const {
    return set_builder<set_builder, Right2, set_operator::intersect, true>(
        *this, std::move(right));
  }
  template <typename Right2>
  auto intersect_distinct(Right2 right) const {
    return set_builder<set_builder, Right2, set_operator::intersect, false>(
        *this, std::move(right));
  }
  template <typename Right2>
  auto except_all(Right2 right) const {
    return set_builder<set_builder, Right2, set_operator::except, true>(
        *this, std::move(right));
  }
  template <typename Right2>
  auto except_distinct(Right2 right) const {
    return set_builder<set_builder, Right2, set_operator::except, false>(
        *this, std::move(right));
  }

 private:
  Left left_;
  Right right_;
  std::vector<write_fn> order_by_;
  std::optional<std::int64_t> limit_;
  std::optional<std::int64_t> offset_;
};

template <typename Left, typename Right>
auto union_all(Left left, Right right) {
  return set_builder<Left, Right, set_operator::union_, true>(
      std::move(left), std::move(right));
}
template <typename Left, typename Right>
auto union_distinct(Left left, Right right) {
  return set_builder<Left, Right, set_operator::union_, false>(
      std::move(left), std::move(right));
}
template <typename Left, typename Right>
auto intersect_all(Left left, Right right) {
  return set_builder<Left, Right, set_operator::intersect, true>(
      std::move(left), std::move(right));
}
template <typename Left, typename Right>
auto intersect_distinct(Left left, Right right) {
  return set_builder<Left, Right, set_operator::intersect, false>(
      std::move(left), std::move(right));
}
template <typename Left, typename Right>
auto except_all(Left left, Right right) {
  return set_builder<Left, Right, set_operator::except, true>(
      std::move(left), std::move(right));
}
template <typename Left, typename Right>
auto except_distinct(Left left, Right right) {
  return set_builder<Left, Right, set_operator::except, false>(
      std::move(left), std::move(right));
}

}  // namespace sqlcpp
