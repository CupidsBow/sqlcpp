// 文件：offset_duplicate.cpp
//
// 内容：
//   compile_fail 用例：OFFSET, 重复设置
//
// 作用：
//   验证该错误在编译期被拦截。
//
// 示例：
//   见下方函数；该函数应导致编译失败。

// ---- 特征: OFFSET, 重复设置 ----
#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
using namespace sqlcpp;
using namespace sqlcpp::schema;
auto test_offset_duplicate_1() -> void {
  auto q = db.select(data_sources::id)
               .from(data_sources{})
               .offset(1)
               .offset(2);
  (void)q;
}
