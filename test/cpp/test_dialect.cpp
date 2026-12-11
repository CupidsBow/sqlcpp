// 文件：test_dialect.cpp
//
// 内容：
//   - 自定义 dialect 实现
//   - 标识符引用、占位符、LIMIT/OFFSET 策略
//
// 作用：
//   compile_succeed 测试：验证 SQL 生成由 dialect 策略控制。
//
// 示例：
//   bracket_dialect custom_dialect;
//   db_t custom_db{custom_dialect};


#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
#include "test_support.hpp"

#include <cstddef>
#include <cstdint>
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

  void write_limit_offset(write_context& ctx, const std::int64_t* limit,
                          const std::int64_t* offset) const override {
    if (limit != nullptr) {
      ctx.sql += " LIMIT ";
      ctx.add_parameter(*limit);
    }
    if (offset != nullptr) {
      ctx.sql += " OFFSET ";
      ctx.add_parameter(*offset);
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
