#pragma once

// 文件：dialect/dialect.hpp
//
// 内容：
//   - dialect 抽象接口
//
// 作用：
//   定义标识符引用、占位符和 LIMIT/OFFSET 的方言策略。
//
// 示例：
//   struct my_dialect final : dialect {
//     std::string quote_identifier(std::string_view) const override;
//   };


// Dialect strategy interface. PostgreSQL is the only implementation for now.

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace sqlcpp {

struct write_context;

class dialect {
 public:
  virtual ~dialect() = default;

  virtual std::string quote_identifier(std::string_view name) const = 0;
  virtual std::string placeholder(std::size_t index) const = 0;

  virtual void write_limit_offset(write_context& ctx,
                                  const std::int64_t* limit,
                                  const std::int64_t* offset) const = 0;
};

}  // namespace sqlcpp
