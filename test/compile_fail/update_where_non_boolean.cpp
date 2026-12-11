// 文件：update_where_non_boolean.cpp
//
// 内容：
//   compile_fail 用例：UPDATE WHERE, 非布尔条件
//
// 作用：
//   验证该错误在编译期被拦截。
//
// 示例：
//   见下方函数；该函数应导致编译失败。

// ---- 特征: UPDATE WHERE, 非布尔条件 ----
#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
using namespace sqlcpp;
using namespace sqlcpp::schema;
auto test_update_where_non_boolean_1() -> void {
  auto q = db.update(table(data_sources{}))
               .set(assign(data_sources::name, "a"))
               .where(data_sources::id);
  (void)q;
}
