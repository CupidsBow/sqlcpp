#pragma once

// Hand-written schema for sql_example/003_create_transfer_keys.sql.
//
// PostgreSQL. All time fields are Unix milliseconds stored in BIGINT.
// Only columns are modelled; primary/foreign-key constraints and indexes are
// intentionally ignored until ddl2cpp supports them.

#include "../include/sqlcpp/schema_core.hpp"

#include <cstdint>
#include <string>

namespace sqlcpp::schema {

struct transfer_keys {
  static constexpr fixed_string table_name = "transfer_keys";

  static constexpr auto id =
      column<"transfer_keys", "id", types::uuid, 0, no_default>{};

  static constexpr auto name =
      column<"transfer_keys", "name", std::string, 255, no_default>{};

  static constexpr auto expired_time =
      column<"transfer_keys", "expired_time", std::int64_t, 0, no_default>{};

  static constexpr auto data_source_id =
      column<"transfer_keys", "data_source_id", types::uuid, 0, no_default>{};

  static constexpr auto physics_key_prefix =
      column<"transfer_keys", "physics_key_prefix", std::string, 1024,
             default_text<"">>{};

  static constexpr auto all_columns = std::tuple{
      id, name, expired_time, data_source_id, physics_key_prefix};

  using column_types = column_list_of_t<decltype(all_columns)>;
};

static_assert(all_columns_belong_to_table<transfer_keys, transfer_keys::column_types>::value,
              "transfer_keys: a column declares a different table name");

}  // namespace sqlcpp::schema
