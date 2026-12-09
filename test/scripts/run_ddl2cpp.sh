#!/usr/bin/env bash
# Verify scripts/ddl2cpp.py: generate all example headers, compile them, check an edge
# DDL and the --check mode.
set -euo pipefail

cd "$(dirname "$0")/../.."

CXX="${CXX:-g++}"
PYTHON="${PYTHON:-python3}"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
include_path="$PWD/include/sqlcpp/schema_core.hpp"

"$PYTHON" scripts/ddl2cpp.py sql_example/*.sql \
  --output-dir "$tmp" --include-path "$include_path" --quiet

cat > "$tmp/smoke.cpp" <<'CPP'
#include "data_sources.hpp"
#include "file_mappers.hpp"
#include "files.hpp"
#include "transfer_keys.hpp"

#include <cstdint>
#include <optional>
#include <type_traits>

using namespace sqlcpp;
using namespace sqlcpp::schema;

static_assert(data_sources::column_types::size == 10);
static_assert(files::column_types::size == 12);
static_assert(file_mappers::column_types::size == 6);
static_assert(transfer_keys::column_types::size == 5);

static_assert(std::is_same_v<decltype(data_sources::id)::value_type, types::uuid>);
static_assert(std::is_same_v<decltype(files::version_id)::value_type, std::int32_t>);
static_assert(std::is_same_v<decltype(files::size_bytes)::value_type, std::int64_t>);
static_assert(std::is_same_v<decltype(files::meta_data)::value_type,
                             std::optional<types::jsonb>>);
static_assert(std::is_same_v<decltype(files::deleted_at)::value_type,
                             std::optional<std::int64_t>>);
static_assert(std::is_same_v<decltype(file_mappers::index_status)::default_type,
                             default_text<"healthy">>);
static_assert(std::is_same_v<decltype(transfer_keys::physics_key_prefix)::default_type,
                             default_text<"">>);
static_assert(std::is_same_v<decltype(data_sources::is_active)::default_type,
                             default_bool<true>>);
static_assert(std::is_same_v<decltype(files::is_deleted)::default_type,
                             default_bool<false>>);

int main() { return 0; }
CPP
"$CXX" -std=c++20 -I"$tmp" -fsyntax-only "$tmp/smoke.cpp"

cat > "$tmp/edge.sql" <<'SQL'
CREATE TABLE public."Thing" (
    "Id"    UUID PRIMARY KEY,
    note    VARCHAR(10) DEFAULT 'hi'::text,
    ratio   NUMERIC(4, 2) NOT NULL DEFAULT 1.5,
    payload JSONB DEFAULT '{}'::jsonb,
    active  BOOLEAN NOT NULL DEFAULT TRUE
);
SQL
"$PYTHON" scripts/ddl2cpp.py "$tmp/edge.sql" \
  --output-dir "$tmp/edge" --include-path "$include_path" --quiet

grep -Fq 'table_name = "public.Thing"' "$tmp/edge/Thing.hpp"
grep -Fq 'column<"public.Thing", "Id", types::uuid, 0, no_default>' "$tmp/edge/Thing.hpp"
grep -Fq 'default_text<"hi">' "$tmp/edge/Thing.hpp"
grep -Fq 'default_floating<1.5>' "$tmp/edge/Thing.hpp"
grep -Fq 'default_jsonb<"{}">' "$tmp/edge/Thing.hpp"
grep -Fq 'default_bool<true>' "$tmp/edge/Thing.hpp"
printf '#include "Thing.hpp"\nint main() { return 0; }\n' > "$tmp/edge/main.cpp"
"$CXX" -std=c++20 -I"$tmp/edge" -fsyntax-only "$tmp/edge/main.cpp"

printf 'CREATE TABLE bad (value DATE);\n' > "$tmp/bad.sql"
if "$PYTHON" scripts/ddl2cpp.py "$tmp/bad.sql" --output-dir "$tmp/bad" \
     --include-path "$include_path" --quiet 2>"$tmp/bad.err"; then
  echo "ddl2cpp: expected DATE to be rejected" >&2
  exit 1
fi
grep -Fq 'DATE is not supported' "$tmp/bad.err"

"$PYTHON" scripts/ddl2cpp.py sql_example/*.sql --output-dir example --check --quiet
echo "ddl2cpp: OK"
