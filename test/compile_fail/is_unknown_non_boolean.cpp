// 文件：is_unknown_non_boolean.cpp
//
// 内容：
//   compile_fail 用例：IS UNKNOWN, 非布尔操作数
//
// 作用：
//   验证该错误在编译期被拦截。
//
// 示例：
//   见下方函数；该函数应导致编译失败。

// ---- 特征: IS UNKNOWN, 非布尔操作数 ----
#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
using namespace sqlcpp;
using namespace sqlcpp::schema;
auto test_is_unknown_non_boolean_1() -> void {
  auto q = db.select(is_unknown(data_sources::id)).from(data_sources{});
  (void)q;
}
