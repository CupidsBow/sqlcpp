#pragma once

// Table references: base table (optionally schema-qualified), aliases,
// derived tables and LATERAL.

#include <memory>
#include <string>
#include <string_view>
#include <utility>

#include "../schema_core.hpp"
#include "expression.hpp"

namespace sqlcpp {

class statement_base;

struct table_ref {
  std::string name;   // possibly schema-qualified, e.g. "public.things"
  std::string alias;
  std::shared_ptr<const statement_base> derived;
  bool lateral = false;

  table_ref() = default;

  template <typename T>
    requires table_spec<T>
  table_ref(const T&) : name(std::string(std::string_view(T::table_name))) {}

  explicit table_ref(std::string table_name)
      : name(std::move(table_name)) {}

  table_ref as(std::string a) const {
    table_ref copy = *this;
    copy.alias = std::move(a);
    return copy;
  }

  std::string qualifier() const {
    return alias.empty() ? name : alias;
  }

  expression operator[](std::string column_name) const {
    return expression(std::make_shared<column_expression_node>(
        qualifier(), std::move(column_name)));
  }

  template <fixed_string Table, fixed_string Name, typename T,
            std::size_t MaxLength, typename Default>
  expression operator[](const column<Table, Name, T, MaxLength, Default>&) const {
    return expression(std::make_shared<column_expression_node>(
        qualifier(), std::string(std::string_view(Name))));
  }
};

template <typename T>
  requires table_spec<T>
table_ref table(const T&) {
  table_ref ref;
  ref.name = std::string(std::string_view(T::table_name));
  return ref;
}

inline table_ref table(std::string name) {
  return table_ref{std::move(name)};
}

inline table_ref lateral(table_ref table) {
  table.lateral = true;
  return table;
}

}  // namespace sqlcpp
