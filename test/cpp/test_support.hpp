#pragma once

// 文件：test_support.hpp
//
// 内容：
//   - parameter/query 的可读格式化
//   - check_query 金标准断言
//   - finish 汇总测试结果
//
// 作用：
//   为 compile_succeed 测试提供公共断言和输出工具。
//
// 示例：
//   check_query("select", db.to_sql(q), "SELECT ...", "1, 'x'");


#include "sqlcpp/value.hpp"

#include <cstdio>
#include <string>
#include <string_view>
#include <type_traits>
#include <variant>

namespace sqlcpp_test {

inline std::string parameter_to_string(const sqlcpp::parameter& p) {
  return std::visit(
      [](const auto& v) -> std::string {
        using T = std::decay_t<decltype(v)>;
        if constexpr (std::is_same_v<T, std::nullptr_t>) {
          return "NULL";
        } else if constexpr (std::is_same_v<T, bool>) {
          return v ? "TRUE" : "FALSE";
        } else if constexpr (std::is_same_v<T, std::string>) {
          return "'" + v + "'";
        } else if constexpr (std::is_same_v<T, sqlcpp::types::uuid>) {
          static constexpr char hex[] = "0123456789abcdef";
          std::string out;
          for (std::size_t i = 0; i < v.bytes.size(); ++i) {
            if (i == 4 || i == 6 || i == 8 || i == 10) out += '-';
            out += hex[v.bytes[i] >> 4];
            out += hex[v.bytes[i] & 0x0f];
          }
          return out;
        } else if constexpr (std::is_same_v<T, sqlcpp::types::jsonb>) {
          return "'" + v.text + "'::jsonb";
        } else {
          return std::to_string(v);
        }
      },
      p);
}

inline std::string params_to_string(const sqlcpp::query& q) {
  std::string out;
  for (std::size_t i = 0; i < q.params.size(); ++i) {
    if (i != 0) {
      out += ", ";
    }
    out += parameter_to_string(q.params[i]);
  }
  return out;
}

inline int& failures() {
  static int count = 0;
  return count;
}

inline void check_query(const char* label, const sqlcpp::query& actual,
                        std::string_view expected_sql,
                        std::string_view expected_params) {
  const std::string params = params_to_string(actual);
  bool failed = false;
  if (actual.sql != expected_sql) {
    std::fprintf(stderr,
                 "[FAIL] %s\n  expected SQL: %.*s\n  actual SQL:   %s\n",
                 label, static_cast<int>(expected_sql.size()),
                 expected_sql.data(), actual.sql.c_str());
    failed = true;
  }
  if (params != expected_params) {
    std::fprintf(stderr,
                 "[FAIL] %s\n  expected params: %.*s\n  actual params:   %s\n",
                 label, static_cast<int>(expected_params.size()),
                 expected_params.data(), params.c_str());
    failed = true;
  }
  if (failed) {
    ++failures();
  }
}

inline int finish(const char* suite) {
  if (failures() == 0) {
    std::printf("%s: OK\n", suite);
    return 0;
  }
  std::fprintf(stderr, "%s: %d failure(s)\n", suite, failures());
  return 1;
}

}  // namespace sqlcpp_test
