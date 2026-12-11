// 文件：having_non_boolean.cpp
//
// 内容：
//   compile_fail 用例：HAVING, 非布尔条件
//
// 作用：
//   验证该错误在编译期被拦截。
//
// 示例：
//   见下方函数；该函数应导致编译失败。

// ---- 特征: HAVING, 非布尔条件 ----
#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
using namespace sqlcpp;
using namespace sqlcpp::schema;
auto test_having_non_boolean_1() -> void {
  auto q = db.select(data_sources::type)
               .from(data_sources{})
               .group_by(data_sources::type)
               .having(data_sources::id);
  (void)q;
}
