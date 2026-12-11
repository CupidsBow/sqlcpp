// 文件：filter_non_aggregate.cpp
//
// 内容：
//   compile_fail 用例：FILTER, 非聚合表达式
//
// 作用：
//   验证该错误在编译期被拦截。
//
// 示例：
//   见下方函数；该函数应导致编译失败。

// ---- 特征: FILTER, 非聚合表达式 ----
#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
using namespace sqlcpp;
using namespace sqlcpp::schema;
auto test_filter_non_aggregate_1() -> void {
  auto q = db.select(filter(data_sources::id, data_sources::is_active == true))
               .from(data_sources{});
  (void)q;
}
