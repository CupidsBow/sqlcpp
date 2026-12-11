#pragma once

// 文件：dialect/postgresql.hpp
//
// 内容：
//   - postgresql_dialect
//   - postgresql 常量
//
// 作用：
//   提供 PostgreSQL 的双引号标识符、$n 占位符和 LIMIT/OFFSET。
//
// 示例：
//   db_t custom_db{postgresql};
//   auto q = custom_db.to_sql(custom_db.select());


// PostgreSQL dialect.

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "../serialize/writer.hpp"
#include "dialect.hpp"

namespace sqlcpp {

class postgresql_dialect final : public dialect {
 public:
  std::string quote_identifier(std::string_view name) const override {
    std::string out;
    out.reserve(name.size() + 2);
    out += '"';
    for (char c : name) {
      if (c == '"') {
        out += "\"\"";
      } else {
        out += c;
      }
    }
    out += '"';
    return out;
  }

  std::string placeholder(std::size_t index) const override {
    return "$" + std::to_string(index);
  }

  void write_limit_offset(write_context& ctx, const std::int64_t* limit,
                          const std::int64_t* offset) const override {
    if (limit != nullptr) {
      ctx.sql += " LIMIT ";
      ctx.add_parameter(*limit);
    }
    if (offset != nullptr) {
      ctx.sql += " OFFSET ";
      ctx.add_parameter(*offset);
    }
  }
};

inline const postgresql_dialect postgresql{};

}  // namespace sqlcpp
