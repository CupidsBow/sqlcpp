// 文件：cast_invalid_type.cpp
//
// 内容：
//   compile_fail 用例：CAST, 非法类型参数
//
// 作用：
//   验证该错误在编译期被拦截。
//
// 示例：
//   见下方函数；该函数应导致编译失败。

// ---- 特征: CAST, 非法类型参数 ----
#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
using namespace sqlcpp;
using namespace sqlcpp::schema;
auto test_cast_invalid_type_1() -> void {
  auto q = db.select(cast(data_sources::id, 42)).from(data_sources{});
  (void)q;
}
