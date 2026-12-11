#pragma once

// 文件：type_list.hpp
//
// 内容：
//   - type_list<T...>
//   - contains_type_v、is_type_subset_v、type_union_t
//   - type_list_size_v、append_type_t、unique_types_v
//
// 作用：
//   在编译期表达表集合、投影类型列表和表达式依赖集合。
//
// 示例：
//   using tables = type_list<table_type_of_t<data_sources>>;
//   static_assert(contains_type_v<tables, table_type_of_t<data_sources>>);


// Compile-time type lists used by the typed query layer.

#include <type_traits>

namespace sqlcpp {

template <typename... Ts>
struct type_list {};

template <typename List, typename T>
struct contains_type;

template <typename... Ts, typename T>
struct contains_type<type_list<Ts...>, T>
    : std::bool_constant<(std::is_same_v<T, Ts> || ...)> {};

template <typename List, typename T>
inline constexpr bool contains_type_v = contains_type<List, T>::value;

template <typename Subset, typename Superset>
struct is_type_subset;

template <typename... Superset>
struct is_type_subset<type_list<>, type_list<Superset...>> : std::true_type {};

template <typename T, typename... Rest, typename... Superset>
struct is_type_subset<type_list<T, Rest...>, type_list<Superset...>>
    : std::bool_constant<
          contains_type_v<type_list<Superset...>, T> &&
          is_type_subset<type_list<Rest...>, type_list<Superset...>>::value> {
};

template <typename Subset, typename Superset>
inline constexpr bool is_type_subset_v =
    is_type_subset<Subset, Superset>::value;

template <typename List, typename T>
struct append_unique;

template <typename... Ts, typename T>
struct append_unique<type_list<Ts...>, T> {
  using type = std::conditional_t<
      (std::is_same_v<T, Ts> || ...),
      type_list<Ts...>,
      type_list<Ts..., T>>;
};

template <typename List, typename T>
using append_unique_t = typename append_unique<List, T>::type;

template <typename List, typename... Ts>
struct append_all_types {
  using type = List;
};

template <typename List, typename T, typename... Rest>
struct append_all_types<List, T, Rest...> {
  using type = typename append_all_types<
      append_unique_t<List, T>, Rest...>::type;
};

template <typename A, typename B>
struct type_union;

template <typename... A, typename... B>
struct type_union<type_list<A...>, type_list<B...>> {
  using type = typename append_all_types<type_list<A...>, B...>::type;
};

template <typename A, typename B>
using type_union_t = typename type_union<A, B>::type;

template <typename List>
struct type_list_size;

template <typename... Ts>
struct type_list_size<type_list<Ts...>>
    : std::integral_constant<std::size_t, sizeof...(Ts)> {};

template <typename List>
inline constexpr std::size_t type_list_size_v = type_list_size<List>::value;

template <typename List, typename T>
struct append_type;

template <typename... Ts, typename T>
struct append_type<type_list<Ts...>, T> {
  using type = type_list<Ts..., T>;
};

template <typename List, typename T>
using append_type_t = typename append_type<List, T>::type;

template <typename... Ts>
struct unique_types;

template <>
struct unique_types<> : std::true_type {};

template <typename T, typename... Rest>
struct unique_types<T, Rest...>
    : std::bool_constant<
          !contains_type_v<type_list<Rest...>, T> &&
          unique_types<Rest...>::value> {};

template <typename... Ts>
inline constexpr bool unique_types_v = unique_types<Ts...>::value;

}  // namespace sqlcpp
