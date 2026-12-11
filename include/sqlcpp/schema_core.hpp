#pragma once

// 文件：schema_core.hpp
//
// 内容：
//   - fixed_string、table_tag、column、column_traits
//   - 默认值标签、可空性、表/列类型 traits
//
// 作用：
//   为生成或手写的表结构提供编译期元数据。查询层通过 column 的类型、
//   table_type、value_type 等做列归属和类型校验。
//
// 示例：
//   struct data_sources {
//     static constexpr fixed_string table_name = "data_sources";
//     static constexpr auto id =
//         column<"data_sources", "id", types::uuid, 0, no_default>{};
//     using column_types = column_list_of_t<decltype(all_columns)>;
//   };


// Minimal schema vocabulary for hand-written (or generated) table headers.
//
// Scope: column/table descriptors only.  Query building lives in node/,
// expression/, builders/ and serialize/.
//
// Type mapping:
//   bool          -> BOOLEAN
//   std::int32_t  -> INT
//   std::int64_t  -> BIGINT
//   std::string   -> VARCHAR(n) when max_length > 0, TEXT otherwise
//   types::uuid   -> UUID
//   types::jsonb  -> JSONB
//
// std::optional<T> marks a nullable column.  DEFAULT values are encoded in the
// column type.

#include <array>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>

namespace sqlcpp {

// ---------------------------------------------------------------------------
// Compile-time string usable as a non-type template parameter (C++20).
// ---------------------------------------------------------------------------
template <std::size_t N>
struct fixed_string {
  char data[N]{};

  constexpr fixed_string(const char (&s)[N]) {
    for (std::size_t i = 0; i < N; ++i) {
      data[i] = s[i];
    }
  }

  constexpr operator std::string_view() const { return {data, N - 1}; }
};

template <std::size_t N>
fixed_string(const char (&)[N]) -> fixed_string<N>;

// ---------------------------------------------------------------------------
// Table identity
// ---------------------------------------------------------------------------
template <fixed_string Name>
struct table_tag {
  static constexpr auto name = Name;
};

// ---------------------------------------------------------------------------
// Strong value types
// ---------------------------------------------------------------------------
namespace types {

struct uuid {
  std::array<std::uint8_t, 16> bytes{};

  friend constexpr bool operator==(const uuid&, const uuid&) = default;
  friend constexpr auto operator<=>(const uuid&, const uuid&) = default;
};

struct jsonb {
  std::string text;

  friend bool operator==(const jsonb&, const jsonb&) = default;
  friend auto operator<=>(const jsonb&, const jsonb&) = default;
};

}  // namespace types

// ---------------------------------------------------------------------------
// Nullability
// ---------------------------------------------------------------------------
template <typename T>
struct is_optional : std::false_type {};

template <typename T>
struct is_optional<std::optional<T>> : std::true_type {};

template <typename T>
inline constexpr bool is_optional_v = is_optional<std::remove_cv_t<T>>::value;

template <typename T>
struct unwrap_optional {
  using type = T;
};

template <typename T>
struct unwrap_optional<std::optional<T>> {
  using type = T;
};

template <typename T>
using unwrap_optional_t =
    typename unwrap_optional<std::remove_cv_t<T>>::type;

// ---------------------------------------------------------------------------
// DEFAULT values
// ---------------------------------------------------------------------------
struct no_default {};
struct default_null {};

template <bool V>
struct default_bool {
  static constexpr bool value = V;
};

template <std::int64_t V>
struct default_integer {
  static constexpr std::int64_t value = V;
};

template <double V>
struct default_floating {
  static constexpr double value = V;
};

template <fixed_string V>
struct default_text {
  static constexpr auto value = V;
};

template <fixed_string V>
struct default_uuid {
  static constexpr auto value = V;
};

template <fixed_string V>
struct default_jsonb {
  static constexpr auto value = V;
};

// Any other SQL expression, e.g. CURRENT_TIMESTAMP or gen_random_uuid().
template <fixed_string V>
struct default_expression {
  static constexpr auto value = V;
};

template <typename Default>
inline constexpr bool is_no_default_v = std::is_same_v<Default, no_default>;

// ---------------------------------------------------------------------------
// Column lists
// ---------------------------------------------------------------------------
template <typename... Columns>
struct column_list {
  static constexpr std::size_t size = sizeof...(Columns);
  using tuple_type = std::tuple<Columns...>;
};

template <typename... Columns>
using column_list_t = column_list<std::remove_cv_t<Columns>...>;

template <typename Tuple>
struct column_list_of;

template <typename... Columns>
struct column_list_of<std::tuple<Columns...>> {
  using type = column_list<std::remove_cv_t<Columns>...>;
};

template <typename T>
using column_list_of_t = typename column_list_of<std::remove_cv_t<T>>::type;

// ---------------------------------------------------------------------------
// Column
//
//   Table      SQL table name
//   Name       SQL column name
//   T          C++ value type; std::optional<T> means nullable
//   MaxLength  VARCHAR length (0 = TEXT / not applicable)
//   Default    one of the default_* tags, or no_default
// ---------------------------------------------------------------------------
template <fixed_string Table, fixed_string Name, typename T,
          std::size_t MaxLength, typename Default>
struct column {
  using value_type = T;
  using default_type = Default;
  using table_type = table_tag<Table>;

  static constexpr auto table = Table;
  static constexpr auto name = Name;
  static constexpr bool nullable = is_optional_v<T>;
  static constexpr bool has_default = !is_no_default_v<Default>;
  static constexpr std::size_t max_length = MaxLength;
};

// Traits to inspect a column (always well-formed, even for non-columns).
template <typename C>
struct column_traits {
  using value_type = void;
  using default_type = no_default;
  using table_type = void;
  static constexpr auto table = fixed_string<1>{""};
  static constexpr auto name = fixed_string<1>{""};
  static constexpr bool nullable = false;
  static constexpr bool has_default = false;
  static constexpr std::size_t max_length = 0;
};

template <fixed_string Table, fixed_string Name, typename T,
          std::size_t MaxLength, typename Default>
struct column_traits<column<Table, Name, T, MaxLength, Default>> {
  using value_type = T;
  using default_type = Default;
  using table_type = table_tag<Table>;
  static constexpr auto table = Table;
  static constexpr auto name = Name;
  static constexpr bool nullable = is_optional_v<T>;
  static constexpr bool has_default = !is_no_default_v<Default>;
  static constexpr std::size_t max_length = MaxLength;
};

template <typename C>
using column_traits_t = column_traits<std::remove_cv_t<C>>;

template <typename C>
using value_type_of_t = typename column_traits_t<C>::value_type;

template <typename C>
using default_type_of_t = typename column_traits_t<C>::default_type;

template <typename C>
inline constexpr std::string_view column_table_v = column_traits_t<C>::table;

template <typename C>
using column_table_type_t = typename column_traits_t<C>::table_type;

template <typename C>
inline constexpr std::string_view column_name_v = column_traits_t<C>::name;

template <typename C>
inline constexpr bool is_nullable_v = column_traits_t<C>::nullable;

template <typename C>
inline constexpr bool has_default_v = column_traits_t<C>::has_default;

template <typename C>
inline constexpr std::size_t max_length_v = column_traits_t<C>::max_length;

template <typename C>
struct is_column : std::false_type {};

template <fixed_string Table, fixed_string Name, typename T,
          std::size_t MaxLength, typename Default>
struct is_column<column<Table, Name, T, MaxLength, Default>> : std::true_type {
};

template <typename C>
inline constexpr bool is_column_v = is_column<std::remove_cv_t<C>>::value;

// INSERT may omit this column: it is nullable or has an explicit default.
template <typename C>
inline constexpr bool is_omittable_v =
    column_traits_t<C>::nullable || column_traits_t<C>::has_default;

// INSERT must provide this column explicitly.
template <typename C>
inline constexpr bool is_required_v = !is_omittable_v<C>;

// ---------------------------------------------------------------------------
// Table helpers
// ---------------------------------------------------------------------------
template <typename Table, typename List>
struct all_columns_belong_to_table;

template <typename Table, typename... Cs>
struct all_columns_belong_to_table<Table, column_list<Cs...>>
    : std::bool_constant<
          ((column_table_v<Cs> ==
            std::string_view(Table::table_name)) && ...)> {};

template <typename T>
inline constexpr std::string_view table_name_v = T::table_name;

template <typename T>
using column_types_of_t = typename T::column_types;

template <typename T>
inline constexpr std::size_t column_count_v = column_types_of_t<T>::size;

template <typename T>
concept table_spec = requires {
  T::table_name;
  typename T::column_types;
};

template <table_spec T>
using table_type_of_t = table_tag<T::table_name>;

}  // namespace sqlcpp
