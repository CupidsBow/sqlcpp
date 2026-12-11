// 文件：not_between_type_mismatch.cpp
//
// 内容：
//   compile_fail 用例：NOT BETWEEN, 类型不匹配
//
// 作用：
//   验证该错误在编译期被拦截。
//
// 示例：
//   见下方函数；该函数应导致编译失败。

// ---- 特征: NOT BETWEEN, 类型不匹配 ----
#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
using namespace sqlcpp;
using namespace sqlcpp::schema;
auto test_not_between_type_mismatch_1() -> void {
  auto q = db.select(data_sources::id)
               .from(data_sources{})
               .where(not_between(data_sources::id, "a", "b"));
  (void)q;
}
