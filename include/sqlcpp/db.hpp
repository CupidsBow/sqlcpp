#pragma once

// Public facade.  SQL generation only; no database connection.

#include <utility>

#include "builder/select.hpp"
#include "builder/set.hpp"
#include "dialect/postgresql.hpp"
#include "serialize/writer.hpp"

namespace sqlcpp {

class db_t {
 public:
  explicit db_t(const dialect& d) : dialect_(&d) {}

  select_builder select() const {
    select_statement statement;
    statement.projections.push_back(star());
    return select_builder(std::move(statement));
  }

  template <typename... Args>
    requires(sizeof...(Args) > 0)
  select_builder select(Args... args) const {
    select_statement statement;
    statement.projections.reserve(sizeof...(Args));
    (statement.projections.push_back(
         to_select_item(std::forward<Args>(args))),
     ...);
    return select_builder(std::move(statement));
  }

  query to_sql(const statement_base& statement) const {
    write_context ctx(*dialect_);
    sqlcpp::to_sql(ctx, statement);
    return {std::move(ctx.sql), std::move(ctx.params)};
  }

  template <typename Builder>
    requires requires(const Builder& b) { b.statement(); }
  query to_sql(const Builder& builder) const {
    return to_sql(static_cast<const statement_base&>(builder.statement()));
  }

 private:
  const dialect* dialect_;
};

inline const db_t db{postgresql};

}  // namespace sqlcpp
