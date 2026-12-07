#pragma once

// Hand-written schema for the `files` table in
// sql_example/002_create_files_and_file_mappers.sql.
//
// PostgreSQL. All time fields are Unix milliseconds stored in BIGINT.
// Only columns are modelled; constraints and indexes are intentionally
// ignored until ddl2cpp supports them.

#include "../include/sqlcpp/schema_core.hpp"

#include <cstdint>
#include <optional>
#include <string>

namespace sqlcpp::schema {

struct files {
  static constexpr fixed_string table_name = "files";

  static constexpr auto id =
      column<"files", "id", types::uuid, 0, no_default>{};

  static constexpr auto version_id =
      column<"files", "version_id", std::int32_t, 0, no_default>{};

  static constexpr auto name =
      column<"files", "name", std::string, 255, no_default>{};

  static constexpr auto mime_type =
      column<"files", "mime_type", std::string, 127, no_default>{};

  static constexpr auto size_bytes =
      column<"files", "size_bytes", std::int64_t, 0, no_default>{};

  static constexpr auto checksum =
      column<"files", "checksum", std::string, 64, no_default>{};

  static constexpr auto content_time =
      column<"files", "content_time", std::int64_t, 0, no_default>{};

  static constexpr auto meta_data =
      column<"files", "meta_data", std::optional<types::jsonb>, 0, no_default>{};

  static constexpr auto is_deleted =
      column<"files", "is_deleted", bool, 0, default_bool<false>>{};

  static constexpr auto updated_at =
      column<"files", "updated_at", std::int64_t, 0, no_default>{};

  static constexpr auto created_at =
      column<"files", "created_at", std::int64_t, 0, no_default>{};

  static constexpr auto deleted_at =
      column<"files", "deleted_at", std::optional<std::int64_t>, 0, no_default>{};

  static constexpr auto all_columns = std::tuple{
      id, version_id, name, mime_type, size_bytes, checksum,
      content_time, meta_data, is_deleted, updated_at, created_at,
      deleted_at};

  using column_types = column_list_of_t<decltype(all_columns)>;
};

static_assert(all_columns_belong_to_table<files, files::column_types>::value,
              "files: a column declares a different table name");

}  // namespace sqlcpp::schema
