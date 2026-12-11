// 文件：arithmetic_non_numeric.cpp
//
// 内容：
//   compile_fail 用例：算术运算, 非数值操作数
//
// 作用：
//   验证该错误在编译期被拦截。
//
// 示例：
//   见下方函数；该函数应导致编译失败。

// ---- 特征: 算术运算, 非数值操作数 ----
#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
using namespace sqlcpp;
using namespace sqlcpp::schema;
auto test_arithmetic_non_numeric_1() -> void {
  auto q = db.select(data_sources::name + 1).from(data_sources{});
  (void)q;
}
