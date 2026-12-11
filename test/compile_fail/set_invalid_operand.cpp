// 文件：set_invalid_operand.cpp
//
// 内容：
//   compile_fail 用例：集合操作, 非查询操作数
//
// 作用：
//   验证该错误在编译期被拦截。
//
// 示例：
//   见下方函数；该函数应导致编译失败。

// ---- 特征: 集合操作, 非查询操作数 ----
#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
using namespace sqlcpp;
using namespace sqlcpp::schema;
auto test_set_invalid_operand_1() -> void {
  auto q = union_all(db.select(data_sources::id).from(data_sources{}), 42);
  (void)q;
}
