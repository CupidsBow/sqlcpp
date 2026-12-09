#pragma once

// PostgreSQL dialect.

#include <cstddef>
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

  void write_limit_offset(write_context& ctx, const expression* limit,
                          const expression* offset) const override {
    if (limit != nullptr) {
      ctx.sql += " LIMIT ";
      to_sql(ctx, *limit);
    }
    if (offset != nullptr) {
      ctx.sql += " OFFSET ";
      to_sql(ctx, *offset);
    }
  }
};

inline const postgresql_dialect postgresql{};

}  // namespace sqlcpp
