#pragma once

// Hand-written schema for the `file_mappers` table in
// sql_example/002_create_files_and_file_mappers.sql.
//
// PostgreSQL. All time fields are Unix milliseconds stored in BIGINT.
// Only columns are modelled; primary/unique/foreign-key/CHECK constraints and
// indexes are intentionally ignored until ddl2cpp supports them.

#include "../include/sqlcpp/schema_core.hpp"

#include <cstdint>
#include <string>

namespace sqlcpp::schema {

struct file_mappers {
  static constexpr fixed_string table_name = "file_mappers";

  static constexpr auto file_id =
      column<"file_mappers", "file_id", types::uuid, 0, no_default>{};

  static constexpr auto version_id =
      column<"file_mappers", "version_id", std::int32_t, 0, no_default>{};

  static constexpr auto data_source_id =
      column<"file_mappers", "data_source_id", types::uuid, 0, no_default>{};

  static constexpr auto physics_key =
      column<"file_mappers", "physics_key", std::string, 1024, no_default>{};

  static constexpr auto index_status =
      column<"file_mappers", "index_status", std::string, 16, default_text<"healthy">>{};

  static constexpr auto updated_at =
      column<"file_mappers", "updated_at", std::int64_t, 0, no_default>{};

  static constexpr auto all_columns = std::tuple{
      file_id, version_id, data_source_id, physics_key,
      index_status, updated_at};

  using column_types = column_list_of_t<decltype(all_columns)>;
};

static_assert(all_columns_belong_to_table<file_mappers, file_mappers::column_types>::value,
              "file_mappers: a column declares a different table name");

}  // namespace sqlcpp::schema
