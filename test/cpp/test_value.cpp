// 文件：test_value.cpp
//
// 内容：
//   - 字面量转参数
//   - bool、整数、浮点、字符串、UUID、JSONB、optional 参数
//
// 作用：
//   compile_succeed 测试：验证 parameter 归一化和 $n 占位符输出。
//
// 示例：
//   auto q = db.select(expression(42), expression("x"));


#include "sqlcpp/db.hpp"
#include "test_support.hpp"

#include <cstdint>
#include <optional>
#include <string>

using namespace sqlcpp;
using sqlcpp_test::check_query;

// ---- 特征: 字面量转参数 ----
auto test_literal_1() -> void {
  check_query(
      "literal-parameters",
      db.to_sql(db.select(expression(nullptr), expression(true),
                          expression(42), expression("x"))),
      R"q(SELECT $1, $2, $3, $4)q",
      R"q(NULL, TRUE, 42, 'x')q");
}

// ---- 特征: 参数类型 ----
auto test_parameter_types_1() -> void {
  types::uuid id{};
  types::jsonb doc{"{\"a\":1}"};
  std::optional<std::int64_t> none;
  std::optional<std::int64_t> some = 7;

  check_query(
      "parameter-types",
      db.to_sql(db.select(expression(1.5), expression(id), expression(doc),
                          expression(none), expression(some))),
      R"q(SELECT $1, $2, $3, $4, $5)q",
      R"q(1.500000, 00000000-0000-0000-0000-000000000000, '{"a":1}'::jsonb, NULL, 7)q");
}

auto test_parameter_types_2() -> void {
  std::int16_t small = 3;
  float real = 1.25f;
  std::uint64_t big = 9;

  check_query(
      "parameter-numeric-types",
      db.to_sql(db.select(expression(small), expression(real),
                          expression(big))),
      R"q(SELECT $1, $2, $3)q",
      R"q(3, 1.250000, 9)q");
}

int main() {
  test_literal_1();
  test_parameter_types_1();
  test_parameter_types_2();
  return sqlcpp_test::finish("test_value");
}
