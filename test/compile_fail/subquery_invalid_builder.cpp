// 文件：subquery_invalid_builder.cpp
//
// 内容：
//   compile_fail 用例：子查询, 非查询 builder
//
// 作用：
//   验证该错误在编译期被拦截。
//
// 示例：
//   见下方函数；该函数应导致编译失败。

// ---- 特征: 子查询, 非查询 builder ----
#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
using namespace sqlcpp;
using namespace sqlcpp::schema;
auto test_subquery_invalid_builder_1() -> void {
  auto q = db.select(subquery(42)).from(data_sources{});
  (void)q;
}
