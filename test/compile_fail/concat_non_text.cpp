// 文件：concat_non_text.cpp
//
// 内容：
//   compile_fail 用例：字符串连接, 非文本操作数
//
// 作用：
//   验证该错误在编译期被拦截。
//
// 示例：
//   见下方函数；该函数应导致编译失败。

// ---- 特征: 字符串连接, 非文本操作数 ----
#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
using namespace sqlcpp;
using namespace sqlcpp::schema;
auto test_concat_non_text_1() -> void {
  auto q = db.select(concat(data_sources::id, data_sources::id))
               .from(data_sources{});
  (void)q;
}
