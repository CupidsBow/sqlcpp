#pragma once

// 文件：node/predicates.hpp
//
// 内容：
//   - is_null_node、boolean_test_node
//   - like_node、between_node、in_list_node
//
// 作用：
//   表示 NULL 判断、布尔判断、LIKE、BETWEEN 和 IN 等谓词表达式。
//
// 示例：
//   where(is_null(t.note));
//   where(between(t.created_at, 1, 10));
//   where(in(t.id, 1, 2, 3));


#include <optional>
#include <tuple>
#include <utility>

#include "../expression/traits.hpp"
#include "../type_list.hpp"

namespace sqlcpp {

template <typename E>
struct is_null_node {
  using value_type = bool;
  using tables = typename E::tables;
  static constexpr bool nullable = false;
  static constexpr bool is_aggregate = E::is_aggregate;

  E operand;
  bool negated;

  is_null_node(E e, bool n) : operand(std::move(e)), negated(n) {}
};

enum class boolean_test_kind { is_true, is_false, is_unknown };

template <typename E>
struct boolean_test_node {
  using value_type = bool;
  using tables = typename E::tables;
  static constexpr bool nullable = false;
  static constexpr bool is_aggregate = E::is_aggregate;

  E operand;
  boolean_test_kind test;

  boolean_test_node(E e, boolean_test_kind t)
      : operand(std::move(e)), test(t) {}
};

enum class like_kind { like, ilike };

struct no_escape {};

template <typename E, typename P, typename Escape = no_escape>
struct like_node {
  using value_type = bool;
  using tables = type_union_t<typename E::tables, typename P::tables>;
  static constexpr bool nullable = false;
  static constexpr bool is_aggregate = E::is_aggregate || P::is_aggregate;

  E operand;
  P pattern;
  like_kind kind;
  bool negated;
  std::optional<Escape> escape;

  like_node(E e, P p, like_kind k, bool n)
      : operand(std::move(e)), pattern(std::move(p)), kind(k), negated(n) {}
  like_node(E e, P p, like_kind k, bool n, Escape esc)
      : operand(std::move(e)),
        pattern(std::move(p)),
        kind(k),
        negated(n),
        escape(std::move(esc)) {}
};

template <typename E, typename L, typename H>
struct between_node {
  using value_type = bool;
  using tables =
      type_union_all_t<typename E::tables, typename L::tables,
                       typename H::tables>;
  static constexpr bool nullable = false;
  static constexpr bool is_aggregate =
      E::is_aggregate || L::is_aggregate || H::is_aggregate;

  E operand;
  L low;
  H high;
  bool negated;

  between_node(E e, L l, H h, bool n)
      : operand(std::move(e)), low(std::move(l)), high(std::move(h)),
        negated(n) {}
};

template <typename E, typename... Values>
struct in_list_node {
  using value_type = bool;
  using tables = type_union_all_t<typename E::tables,
                                  typename Values::tables...>;
  static constexpr bool nullable = false;
  static constexpr bool is_aggregate = E::is_aggregate ||
      (Values::is_aggregate || ...);

  E operand;
  std::tuple<Values...> values;
  bool negated;

  in_list_node(E e, std::tuple<Values...> v, bool n)
      : operand(std::move(e)), values(std::move(v)), negated(n) {}
};

}  // namespace sqlcpp
