#pragma once

// Dialect strategy interface.  PostgreSQL is the only implementation for now.

#include <cstddef>
#include <string>
#include <string_view>

namespace sqlcpp {

struct write_context;
class expression;

class dialect {
 public:
  virtual ~dialect() = default;

  virtual std::string quote_identifier(std::string_view name) const = 0;
  virtual std::string placeholder(std::size_t index) const = 0;

  virtual void write_limit_offset(write_context& ctx,
                                  const expression* limit,
                                  const expression* offset) const = 0;
};

}  // namespace sqlcpp
