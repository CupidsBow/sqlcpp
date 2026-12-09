// Dialect strategy tests.

#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
#include "test_support.hpp"

#include <cstddef>
#include <string>
#include <string_view>

using namespace sqlcpp;
using namespace sqlcpp::schema;
using sqlcpp_test::check_query;

struct bracket_dialect final : dialect {
  std::string quote_identifier(std::string_view name) const override {
    return "[" + std::string(name) + "]";
  }

  std::string placeholder(std::size_t index) const override {
    return ":" + std::to_string(index);
  }

  void write_limit_offset(write_context& ctx, const expression* limit,
                          const expression* offset) const override {
    if (limit != nullptr) {
      ctx.sql += " LIMIT ";
      to_sql(ctx, *limit);
    }
    if (offset != nullptr) {
      ctx.sql += " OFFSET ";
      to_sql(ctx, *offset);
    }
  }
};

// ---- 特征: 方言策略 ----
auto test_dialect_1() -> void {
  bracket_dialect custom_dialect;
  db_t custom_db{custom_dialect};

  check_query(
      "custom-dialect",
      custom_db.to_sql(db.select(data_sources::id)
                           .from(data_sources{})
                           .where(data_sources::is_active == true)
                           .order_by(desc(data_sources::created_at))
                           .limit(2)
                           .offset(1)),
      R"q(SELECT [data_sources].[id] FROM [data_sources] WHERE ([data_sources].[is_active] = :1) ORDER BY [data_sources].[created_at] DESC LIMIT :2 OFFSET :3)q",
      R"q(TRUE, 2, 1)q");
}

int main() {
  test_dialect_1();
  return sqlcpp_test::finish("test_dialect");
}
