#pragma once

// 文件：value.hpp
//
// 内容：
//   - parameter 变体
//   - query{sql, params}
//   - C++ 值到 parameter 的归一化
//
// 作用：
//   保存最终生成的 SQL 文本和绑定参数；不负责执行 SQL。
//
// 示例：
//   query q{"SELECT * FROM t WHERE id = $1", {std::int64_t{1}}};


// Bound parameter values and the generated query container.

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <variant>
#include <vector>

#include "schema_core.hpp"

namespace sqlcpp {

using parameter = std::variant<std::nullptr_t, bool, std::int64_t,
                               std::uint64_t, double, std::string,
                               types::uuid, types::jsonb>;

struct query {
  std::string sql;
  std::vector<parameter> params;
};

namespace detail {

inline parameter make_parameter(std::nullptr_t) { return nullptr; }
inline parameter make_parameter(const std::string& v) { return v; }
inline parameter make_parameter(std::string&& v) { return std::move(v); }
inline parameter make_parameter(std::string_view v) {
  return std::string(v);
}
inline parameter make_parameter(const char* v) { return std::string(v); }
inline parameter make_parameter(const types::uuid& v) { return v; }
inline parameter make_parameter(const types::jsonb& v) { return v; }

template <typename T>
  requires std::is_same_v<std::remove_cvref_t<T>, bool>
parameter make_parameter(T v) {
  return static_cast<bool>(v);
}

template <typename T>
  requires(std::is_integral_v<std::remove_cvref_t<T>> &&
           !std::is_same_v<std::remove_cvref_t<T>, bool>)
parameter make_parameter(T v) {
  if constexpr (std::is_signed_v<std::remove_cvref_t<T>>) {
    return static_cast<std::int64_t>(v);
  } else {
    return static_cast<std::uint64_t>(v);
  }
}

template <typename T>
  requires std::is_floating_point_v<std::remove_cvref_t<T>>
parameter make_parameter(T v) {
  return static_cast<double>(v);
}

template <typename T>
parameter make_optional_parameter(const std::optional<T>& v) {
  if (!v.has_value()) {
    return nullptr;
  }
  return make_parameter(*v);
}

template <typename T>
parameter make_parameter(const std::optional<T>& v) {
  return make_optional_parameter(v);
}

}  // namespace detail

}  // namespace sqlcpp
