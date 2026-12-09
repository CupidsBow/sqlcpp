# scripts/ddl2cpp.py

`scripts/ddl2cpp.py` is a single-file, standard-library-only generator that turns
PostgreSQL `CREATE TABLE` statements into sqlcpp table headers.

## Usage

```bash
# generate one header per table
python3 scripts/ddl2cpp.py sql_example/*.sql --output-dir example

# verify checked-in headers are up to date (exit 1 on drift)
python3 scripts/ddl2cpp.py sql_example/*.sql --output-dir example --check
```

| Option | Default | Meaning |
|---|---|---|
| positional `DDL...` / `--path-to-ddl DDL...` | required | input SQL files |
| `--output-dir`, `--path-to-header-directory`, `-o` | `.` | output directory |
| `--namespace` | `sqlcpp::schema` | generated C++ namespace |
| `--include-path` | `../include/sqlcpp/schema_core.hpp` | schema_core include path |
| `--check` | off | compare instead of write; print a diff |
| `--quiet`, `-q` | off | suppress progress output |

One table produces `<last-name-part>.hpp`; a file with several tables produces
several headers.  Schema-qualified SQL names are preserved in `table_name` and
in every column's table parameter, while the C++ struct/file use the last part:

```cpp
// CREATE TABLE public.things (...)
struct things {
  static constexpr fixed_string table_name = "public.things";
  static constexpr auto id = column<"public.things", "id", ...>{};
};
```

## Generated shape

```cpp
struct files {
  static constexpr fixed_string table_name = "files";

  static constexpr auto id =
      column<"files", "id", types::uuid, 0, no_default>{};

  static constexpr auto meta_data =
      column<"files", "meta_data", std::optional<types::jsonb>, 0, no_default>{};

  static constexpr auto is_deleted =
      column<"files", "is_deleted", bool, 0, default_bool<false>>{};

  static constexpr auto all_columns = std::tuple{...};
  using column_types = column_list_of_t<decltype(all_columns)>;
};

static_assert(all_columns_belong_to_table<files, files::column_types>::value, ...);
```

## Parsed SQL

- `CREATE [UNLOGGED|TEMP|TEMPORARY] TABLE [IF NOT EXISTS] [schema.]name (...)`.
- Quoted identifiers, `--` / `/* ... */` comments, `BEGIN`/`COMMIT`.
- `NOT NULL`, `NULL`, inline `PRIMARY KEY`, `DEFAULT`.
- Table-level constraints and `CREATE INDEX` are parsed only far enough to be
  skipped; they are not modelled.
- Column `REFERENCES`, `CHECK`, `COLLATE`, `GENERATED` are ignored.

## Type mapping

| PostgreSQL | C++ |
|---|---|
| `BOOLEAN` / `BOOL` | `bool` |
| `SMALLINT` / `INT2` | `std::int16_t` |
| `INT` / `INTEGER` / `INT4` | `std::int32_t` |
| `BIGINT` / `INT8` | `std::int64_t` |
| `REAL` / `FLOAT4` | `float` |
| `FLOAT` / `FLOAT8` / `DOUBLE PRECISION` | `double` |
| `NUMERIC` / `DECIMAL` | `double` (lossy; not exact numeric) |
| `CHAR(n)` / `VARCHAR(n)` / `CHARACTER VARYING(n)` | `std::string`, max length `n` |
| `TEXT` / `CLOB` | `std::string` |
| `UUID` | `types::uuid` |
| `JSON` / `JSONB` | `types::jsonb` |

Nullable columns become `std::optional<T>`.

Unsupported types (`SERIAL`, date/time, `INTERVAL`, `BYTEA`, arrays, unknown
types) are rejected with a message instead of being guessed.

## DEFAULT mapping

| SQL | Tag |
|---|---|
| `NULL` | `default_null` |
| `TRUE` / `FALSE` | `default_bool<...>` |
| integer literal | `default_integer<...>` |
| floating literal | `default_floating<...>` |
| text literal on text | `default_text<"...">` |
| text literal on UUID | `default_uuid<"...">` |
| text literal on JSON/JSONB | `default_jsonb<"...">` |
| anything else | `default_expression<"...">` |

Simple top-level `::type` casts on literals are stripped before mapping.

## Test

`test/scripts/run_ddl2cpp.sh` (also called from `test/scripts/run_all.sh`):

- generates all `sql_example/*.sql` into a temp directory;
- compiles the generated headers and checks column metadata;
- generates a schema-qualified edge table;
- checks that an unsupported type is rejected;
- runs `--check` against `example/`.
