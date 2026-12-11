#pragma once

// 文件：table_ref.hpp
//
// 内容：
//   - table_ref<Table>
//   - table()、lateral()、table_star()
//   - 列引用 operator[]
//
// 作用：
//   表示表、schema 限定表、别名、派生表和 LATERAL，并保留表身份。
//
// 示例：
//   auto t = table(data_sources{}).as("t");
//   auto id = t[data_sources::id];
//   auto q = db.select(id).from(t);


// Typed table references: base tables, named tables, aliases and LATERAL.

#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#include "expression/expression.hpp"
#include "node/column.hpp"
#include "schema_core.hpp"

namespace sqlcpp {

struct named_table {};

template <typename Builder>
struct derived_table {
  using builder_type = Builder;
  Builder builder;

  explicit derived_table(Builder b) : builder(std::move(b)) {}
};

template <typename Table>
struct table_identity;

template <table_spec T>
struct table_identity<T> {
  using type = table_type_of_t<T>;
};

template <>
struct table_identity<named_table> {
  using type = named_table;
};

template <typename Builder>
struct table_identity<derived_table<Builder>> {
  using type = derived_table<Builder>;
};

template <typename Table>
struct table_ref {
  using table_type = Table;
  using identity = typename table_identity<Table>::type;

  Table table{};
  std::string name;
  std::string alias;
  bool lateral = false;

  table_ref() = default;
  table_ref(Table t, std::string n)
      : table(std::move(t)), name(std::move(n)) {}

  std::string qualifier() const {
    return alias.empty() ? name : alias;
  }

  table_ref as(std::string a) const {
    table_ref copy = *this;
    copy.alias = std::move(a);
    return copy;
  }

  expression<unknown_column_node<table_ref>> operator[](
      std::string column_name) const {
    auto copy = *this;
    return expression<unknown_column_node<table_ref>>(
        unknown_column_node<table_ref>(std::move(copy), qualifier(),
                                       std::move(column_name)));
  }

  template <typename Column>
    requires is_column_v<Column>
  expression<column_ref_node<table_ref, Column>> operator[](
      const Column&) const {
    auto copy = *this;
    return expression<column_ref_node<table_ref, Column>>(
        column_ref_node<table_ref, Column>(
            std::move(copy), qualifier(),
            std::string(std::string_view(column_name_v<Column>))));
  }
};

template <typename T>
  requires table_spec<T>
inline auto table(const T&) {
  return table_ref<T>(T{},
                      std::string(std::string_view(T::table_name)));
}

inline auto table(std::string name) {
  return table_ref<named_table>(named_table{}, std::move(name));
}

template <typename Table>
inline auto lateral(table_ref<Table> ref) {
  ref.lateral = true;
  return ref;
}

template <typename Table>
inline star_item table_star(const table_ref<Table>& ref) {
  return star_item{ref.qualifier()};
}

}  // namespace sqlcpp
