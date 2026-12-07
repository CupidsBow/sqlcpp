#pragma once

// Hand-written schema for sql_example/001_create_data_sources.sql.
//
// PostgreSQL. All time fields are Unix milliseconds stored in BIGINT.
// Only columns are modelled; constraints and indexes are intentionally
// ignored until ddl2cpp supports them.

#include "../include/sqlcpp/schema_core.hpp"

#include <cstdint>
#include <string>

namespace sqlcpp::schema {

struct data_sources {
  static constexpr fixed_string table_name = "data_sources";

  static constexpr auto id =
      column<"data_sources", "id", types::uuid, 0, no_default>{};

  static constexpr auto name =
      column<"data_sources", "name", std::string, 128, no_default>{};

  static constexpr auto type =
      column<"data_sources", "type", std::string, 32, no_default>{};

  static constexpr auto endpoint =
      column<"data_sources", "endpoint", std::string, 256, no_default>{};

  static constexpr auto root_path =
      column<"data_sources", "root_path", std::string, 1024, no_default>{};

  static constexpr auto auth_type =
      column<"data_sources", "auth_type", std::string, 32, no_default>{};

  static constexpr auto config =
      column<"data_sources", "config", std::string, 0, no_default>{};

  static constexpr auto is_active =
      column<"data_sources", "is_active", bool, 0, default_bool<true>>{};

  static constexpr auto created_at =
      column<"data_sources", "created_at", std::int64_t, 0, no_default>{};

  static constexpr auto updated_at =
      column<"data_sources", "updated_at", std::int64_t, 0, no_default>{};

  static constexpr auto all_columns = std::tuple{
      id, name, type, endpoint, root_path,
      auth_type, config, is_active, created_at, updated_at};

  using column_types = column_list_of_t<decltype(all_columns)>;
};

static_assert(all_columns_belong_to_table<data_sources, data_sources::column_types>::value,
              "data_sources: a column declares a different table name");

}  // namespace sqlcpp::schema
