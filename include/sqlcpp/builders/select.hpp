#pragma once

// 文件：builders/select.hpp
//
// 内容：
//   - select_builder<From, Projections, HasWhere, ...>
//   - FROM / JOIN / WHERE / GROUP BY / HAVING / ORDER BY / LIMIT / OFFSET
//   - select_data 和运行时序列化闭包
//
// 作用：
//   以模板状态保留表集合、投影类型和子句状态，构建 SELECT 查询。
//
// 示例：
//   auto q = db.select(t.id, t.name)
//                .from(t)
//                .where(t.is_active == true)
//                .order_by(desc(t.created_at))
//                .limit(10);


// Typed SELECT builder over a compile-time table/projection state.

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "expression.hpp"
#include "../expression/expressions.hpp"
#include "../serialize/writer.hpp"
#include "../table_ref.hpp"

namespace sqlcpp {

enum class join_kind { inner, left, right, full, cross };

using write_fn = std::function<void(write_context&)>;

struct join_data {
  join_kind kind = join_kind::inner;
  bool natural = false;
  write_fn table;
  write_fn condition;
};

struct from_data {
  write_fn table;
  std::vector<join_data> joins;
};

struct select_data {
  std::vector<write_fn> projections;
  std::vector<from_data> from;
  std::optional<write_fn> where;
  std::vector<write_fn> group_by;
  std::optional<write_fn> having;
  std::vector<write_fn> order_by;
  std::optional<std::int64_t> limit;
  std::optional<std::int64_t> offset;
  bool distinct = false;
  bool rollup = false;
  bool cube = false;
};

template <typename Table>
inline write_fn make_table_writer(table_ref<Table> ref) {
  return [ref](write_context& ctx) { to_sql(ctx, ref); };
}

inline std::string_view join_keyword(join_kind kind) {
  switch (kind) {
    case join_kind::inner: return " JOIN ";
    case join_kind::left: return " LEFT JOIN ";
    case join_kind::right: return " RIGHT JOIN ";
    case join_kind::full: return " FULL JOIN ";
    case join_kind::cross: return " CROSS JOIN ";
  }
  return " JOIN ";
}

template <typename From = type_list<>, typename Projections = type_list<>,
          bool HasWhere = false, bool HasGroup = false,
          bool HasHaving = false, bool HasOrder = false,
          bool HasLimit = false, bool HasOffset = false>
class select_builder {
 public:
  using tables = From;
  using projection_types = Projections;

  select_builder() = default;
  explicit select_builder(select_data data) : data_(std::move(data)) {}

  select_builder& distinct() & {
    data_.distinct = true;
    return *this;
  }
  select_builder&& distinct() && {
    data_.distinct = true;
    return std::move(*this);
  }

  template <typename Table>
    requires(!HasWhere && !HasGroup && !HasHaving && !HasOrder)
  auto from(table_ref<Table> table) const {
    using new_from = append_unique_t<From, typename table_ref<Table>::identity>;
    auto data = data_;
    from_data item;
    item.table = make_table_writer(std::move(table));
    data.from.push_back(std::move(item));
    return select_builder<new_from, Projections, HasWhere, HasGroup,
                          HasHaving, HasOrder, HasLimit, HasOffset>(
        std::move(data));
  }

  template <typename T>
    requires(table_spec<T> && !HasWhere && !HasGroup && !HasHaving && !HasOrder)
  auto from(const T& t) const {
    return from(sqlcpp::table(t));
  }

  template <join_kind Kind = join_kind::inner, typename Table>
    requires(!HasWhere && !HasGroup && !HasHaving && !HasOrder)
  auto join(table_ref<Table> table) const {
    using new_from = append_unique_t<From, typename table_ref<Table>::identity>;
    auto data = data_;
    if (data.from.empty()) {
      data.from.push_back(from_data{});
    }
    join_data j;
    j.kind = Kind;
    j.table = make_table_writer(std::move(table));
    data.from.back().joins.push_back(std::move(j));
    return select_builder<new_from, Projections, HasWhere, HasGroup,
                          HasHaving, HasOrder, HasLimit, HasOffset>(
        std::move(data));
  }

  template <join_kind Kind = join_kind::inner, typename T>
    requires(table_spec<T> && !HasWhere && !HasGroup && !HasHaving && !HasOrder)
  auto join(const T& t) const {
    return join<Kind>(sqlcpp::table(t));
  }

  template <typename T>
    requires(table_spec<T> && !HasWhere && !HasGroup && !HasHaving && !HasOrder)
  auto left_join(const T& t) const {
    return left_join(sqlcpp::table(t));
  }

  template <typename T>
    requires(table_spec<T> && !HasWhere && !HasGroup && !HasHaving && !HasOrder)
  auto right_join(const T& t) const {
    return right_join(sqlcpp::table(t));
  }

  template <typename T>
    requires(table_spec<T> && !HasWhere && !HasGroup && !HasHaving && !HasOrder)
  auto full_join(const T& t) const {
    return full_join(sqlcpp::table(t));
  }

  template <typename T>
    requires(table_spec<T> && !HasWhere && !HasGroup && !HasHaving && !HasOrder)
  auto cross_join(const T& t) const {
    return cross_join(sqlcpp::table(t));
  }

  template <typename T>
    requires(table_spec<T> && !HasWhere && !HasGroup && !HasHaving && !HasOrder)
  auto natural_join(const T& t) const {
    return natural_join(sqlcpp::table(t));
  }

  template <typename Table>
    requires(!HasWhere && !HasGroup && !HasHaving && !HasOrder)
  auto left_join(table_ref<Table> table) const {
    return join<join_kind::left>(std::move(table));
  }

  template <typename Table>
    requires(!HasWhere && !HasGroup && !HasHaving && !HasOrder)
  auto right_join(table_ref<Table> table) const {
    return join<join_kind::right>(std::move(table));
  }

  template <typename Table>
    requires(!HasWhere && !HasGroup && !HasHaving && !HasOrder)
  auto full_join(table_ref<Table> table) const {
    return join<join_kind::full>(std::move(table));
  }

  template <typename Table>
    requires(!HasWhere && !HasGroup && !HasHaving && !HasOrder)
  auto cross_join(table_ref<Table> table) const {
    auto result = join<join_kind::cross>(std::move(table));
    return result;
  }

  template <typename Table>
    requires(!HasWhere && !HasGroup && !HasHaving && !HasOrder)
  auto natural_join(table_ref<Table> table) const {
    using new_from = append_unique_t<From, typename table_ref<Table>::identity>;
    auto data = data_;
    if (data.from.empty()) {
      data.from.push_back(from_data{});
    }
    join_data j;
    j.kind = join_kind::inner;
    j.natural = true;
    j.table = make_table_writer(std::move(table));
    data.from.back().joins.push_back(std::move(j));
    return select_builder<new_from, Projections, HasWhere, HasGroup,
                          HasHaving, HasOrder, HasLimit, HasOffset>(
        std::move(data));
  }

  template <typename E>
  auto on(E&& expr) const {
    auto e = to_expr(std::forward<E>(expr));
    static_assert(is_boolean_v<typename decltype(e)::value_type>);
    static_assert(is_type_subset_v<typename decltype(e)::tables, From>);
    auto data = data_;
    if (!data.from.empty() && !data.from.back().joins.empty()) {
      data.from.back().joins.back().condition =
          [e = std::move(e)](write_context& ctx) {
            ctx.sql += " ON ";
            to_sql(ctx, e);
          };
    }
    return select_builder<From, Projections, HasWhere, HasGroup,
                          HasHaving, HasOrder, HasLimit, HasOffset>(
        std::move(data));
  }

  template <typename... Names>
  auto using_(Names... names) const {
    std::vector<std::string> columns{
        std::string(std::forward<Names>(names))...};
    auto data = data_;
    if (!data.from.empty() && !data.from.back().joins.empty()) {
      data.from.back().joins.back().condition =
          [columns = std::move(columns)](write_context& ctx) {
            ctx.sql += " USING (";
            bool first = true;
            for (const auto& c : columns) {
              if (!first) ctx.sql += ", ";
              ctx.sql += ctx.dialect_.quote_identifier(c);
              first = false;
            }
            ctx.sql += ')';
          };
    }
    return select_builder<From, Projections, HasWhere, HasGroup,
                          HasHaving, HasOrder, HasLimit, HasOffset>(
        std::move(data));
  }

  template <typename E>
    requires(!HasWhere && !HasGroup && !HasHaving && !HasOrder)
  auto where(E&& expr) const {
    auto e = to_expr(std::forward<E>(expr));
    static_assert(is_boolean_v<typename decltype(e)::value_type>);
    auto data = data_;
    data.where = [e = std::move(e)](write_context& ctx) {
      to_sql(ctx, e);
    };
    return select_builder<From, Projections, true, HasGroup, HasHaving,
                          HasOrder, HasLimit, HasOffset>(std::move(data));
  }

  template <typename... Args>
    requires(!HasHaving && !HasOrder)
  auto group_by(Args&&... args) const {
    auto data = data_;
    auto add = [&data](auto&& arg) {
      auto e = to_expr(std::forward<decltype(arg)>(arg));
      static_assert(is_type_subset_v<typename decltype(e)::tables, From>);
      data.group_by.push_back([e = std::move(e)](write_context& ctx) {
        to_sql(ctx, e);
      });
    };
    (add(std::forward<Args>(args)), ...);
    return select_builder<From, Projections, HasWhere, true, HasHaving,
                          HasOrder, HasLimit, HasOffset>(std::move(data));
  }

  template <typename... Args>
    requires(!HasHaving && !HasOrder)
  auto rollup(Args&&... args) const {
    auto data = data_;
    data.group_by.clear();
    auto add = [&data](auto&& arg) {
      auto e = to_expr(std::forward<decltype(arg)>(arg));
      static_assert(is_type_subset_v<typename decltype(e)::tables, From>);
      data.group_by.push_back([e = std::move(e)](write_context& ctx) {
        to_sql(ctx, e);
      });
    };
    (add(std::forward<Args>(args)), ...);
    data.rollup = true;
    return select_builder<From, Projections, HasWhere, true, HasHaving,
                          HasOrder, HasLimit, HasOffset>(std::move(data));
  }

  template <typename... Args>
    requires(!HasHaving && !HasOrder)
  auto cube(Args&&... args) const {
    auto data = data_;
    data.group_by.clear();
    auto add = [&data](auto&& arg) {
      auto e = to_expr(std::forward<decltype(arg)>(arg));
      static_assert(is_type_subset_v<typename decltype(e)::tables, From>);
      data.group_by.push_back([e = std::move(e)](write_context& ctx) {
        to_sql(ctx, e);
      });
    };
    (add(std::forward<Args>(args)), ...);
    data.cube = true;
    return select_builder<From, Projections, HasWhere, true, HasHaving,
                          HasOrder, HasLimit, HasOffset>(std::move(data));
  }

  template <typename E>
    requires(HasGroup && !HasHaving && !HasOrder)
  auto having(E&& expr) const {
    auto e = to_expr(std::forward<E>(expr));
    static_assert(is_boolean_v<typename decltype(e)::value_type>);
    auto data = data_;
    data.having = [e = std::move(e)](write_context& ctx) {
      to_sql(ctx, e);
    };
    return select_builder<From, Projections, HasWhere, HasGroup, true,
                          HasOrder, HasLimit, HasOffset>(std::move(data));
  }

  template <typename... Items>
    requires(!HasLimit && !HasOffset)
  auto order_by(Items&&... items) const {
    auto data = data_;
    auto add = [&data](auto&& item) {
      static_assert(requires { item.expr; });
      static_assert(is_type_subset_v<typename decltype(item.expr)::tables,
                                     From>);
      data.order_by.push_back([item = std::forward<decltype(item)>(item)](
                                  write_context& ctx) {
        to_sql(ctx, item);
      });
    };
    (add(std::forward<Items>(items)), ...);
    return select_builder<From, Projections, HasWhere, HasGroup, HasHaving,
                          true, HasLimit, HasOffset>(std::move(data));
  }

  template <typename N>
    requires(std::is_integral_v<std::remove_cvref_t<N>> && !HasLimit &&
             !HasOffset)
  auto limit(N n) const {
    auto data = data_;
    data.limit = static_cast<std::int64_t>(n);
    return select_builder<From, Projections, HasWhere, HasGroup, HasHaving,
                          HasOrder, true, HasOffset>(std::move(data));
  }

  template <typename N>
    requires(std::is_integral_v<std::remove_cvref_t<N>> && !HasOffset)
  auto offset(N n) const {
    auto data = data_;
    data.offset = static_cast<std::int64_t>(n);
    return select_builder<From, Projections, HasWhere, HasGroup, HasHaving,
                          HasOrder, HasLimit, true>(std::move(data));
  }

  auto as(std::string alias) const {
    using derived = derived_table<select_builder>;
    table_ref<derived> ref(derived(*this), "");
    ref.alias = std::move(alias);
    return ref;
  }

  void write(write_context& ctx) const {
    ctx.sql += "SELECT ";
    if (data_.distinct) {
      ctx.sql += "DISTINCT ";
    }
    bool first = true;
    for (const auto& p : data_.projections) {
      if (!first) ctx.sql += ", ";
      p(ctx);
      first = false;
    }
    if (!data_.from.empty()) {
      ctx.sql += " FROM ";
      bool first_from = true;
      for (const auto& item : data_.from) {
        if (!first_from) ctx.sql += ", ";
        item.table(ctx);
        for (const auto& j : item.joins) {
          if (j.natural) {
            ctx.sql += " NATURAL";
            ctx.sql += join_keyword(j.kind);
          } else {
            ctx.sql += join_keyword(j.kind);
          }
          j.table(ctx);
          if (j.condition) j.condition(ctx);
        }
        first_from = false;
      }
    }
    if (data_.where) {
      ctx.sql += " WHERE ";
      (*data_.where)(ctx);
    }
    if (!data_.group_by.empty()) {
      ctx.sql += " GROUP BY ";
      if (data_.rollup) ctx.sql += "ROLLUP (";
      else if (data_.cube) ctx.sql += "CUBE (";
      bool first_group = true;
      for (const auto& g : data_.group_by) {
        if (!first_group) ctx.sql += ", ";
        g(ctx);
        first_group = false;
      }
      if (data_.rollup || data_.cube) ctx.sql += ')';
    }
    if (data_.having) {
      ctx.sql += " HAVING ";
      (*data_.having)(ctx);
    }
    if (!data_.order_by.empty()) {
      ctx.sql += " ORDER BY ";
      bool first_order = true;
      for (const auto& o : data_.order_by) {
        if (!first_order) ctx.sql += ", ";
        o(ctx);
        first_order = false;
      }
    }
    ctx.dialect_.write_limit_offset(
        ctx, data_.limit ? &*data_.limit : nullptr,
        data_.offset ? &*data_.offset : nullptr);
  }

  const select_data& data() const { return data_; }

 private:
  select_data data_;
};

template <typename Expr>
inline select_item<Expr> to_select_item(select_item<Expr> item) {
  return item;
}

inline star_item to_select_item(star_item item) { return item; }

template <typename E>
inline auto to_select_item(E&& expr) {
  auto e = to_expr(std::forward<E>(expr));
  return select_item<decltype(e)>(std::move(e));
}

}  // namespace sqlcpp
