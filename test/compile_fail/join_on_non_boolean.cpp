// 文件：join_on_non_boolean.cpp
//
// 内容：
//   compile_fail 用例：JOIN ON, 非布尔条件
//
// 作用：
//   验证该错误在编译期被拦截。
//
// 示例：
//   见下方函数；该函数应导致编译失败。

// ---- 特征: JOIN ON, 非布尔条件 ----
#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
#include "files.hpp"
using namespace sqlcpp;
using namespace sqlcpp::schema;
auto test_join_on_non_boolean_1() -> void {
  auto q = db.select(data_sources::id)
               .from(data_sources{})
               .join(files{})
               .on(data_sources::id);
  (void)q;
}
