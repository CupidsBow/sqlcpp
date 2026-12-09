#!/usr/bin/env python3
"""ddl2cpp: turn PostgreSQL CREATE TABLE statements into sqlcpp schema headers.

The generated header matches the table-header vocabulary under include/:

    struct <table> {
      static constexpr fixed_string table_name = "<table>";
      static constexpr auto <column> =
          column<"<table>", "<column>", <cpp-type>, <max-length>, <default>>{};
      ...
      static constexpr auto all_columns = std::tuple{...};
      using column_types = column_list_of_t<decltype(all_columns)>;
    };

Only columns are modelled.  Table-level constraints and indexes are parsed
just far enough to be skipped (they do not affect the generated type) and to
select the explanatory comment.

Usage:
    python3 scripts/ddl2cpp.py sql_example/001_create_data_sources.sql \
        --output-dir example
    python3 scripts/ddl2cpp.py sql_example/*.sql --output-dir example --check

Standard library only, Python 3.10+.
"""

from __future__ import annotations

import argparse
import dataclasses
import difflib
import pathlib
import re
import sys
import textwrap
from typing import Sequence

DEFAULT_NAMESPACE = "sqlcpp::schema"
DEFAULT_INCLUDE_PATH = "../include/sqlcpp/schema_core.hpp"

COLUMN_LINE_WIDTH = 90
ALL_COLUMNS_LINE_WIDTH = 66
COMMENT_WIDTH = 80


class DdlError(Exception):
    """Raised for DDL that we understand well enough to reject."""


# ---------------------------------------------------------------------------
# Tokenizer
# ---------------------------------------------------------------------------

@dataclasses.dataclass(frozen=True)
class Token:
    kind: str  # word | qident | string | number | symbol | eof
    text: str  # decoded text (identifiers unquoted, strings unescaped)
    pos: int

    @property
    def lower(self) -> str:
        return self.text.lower()


def tokenize(source: str) -> list[Token]:
    tokens: list[Token] = []
    i, n = 0, len(source)
    while i < n:
        c = source[i]
        if c.isspace():
            i += 1
            continue
        if source.startswith("--", i):
            j = source.find("\n", i)
            i = n if j < 0 else j + 1
            continue
        if source.startswith("/*", i):
            j = source.find("*/", i + 2)
            if j < 0:
                raise DdlError(f"unterminated block comment at offset {i}")
            i = j + 2
            continue
        if c == "'":
            value, i = _read_quoted(source, i, "'", doubled_escape=True)
            tokens.append(Token("string", value, i))
            continue
        if c == '"':
            value, i = _read_quoted(source, i, '"', doubled_escape=True)
            tokens.append(Token("qident", value, i))
            continue
        if c == "`":
            # MySQL-style identifier; harmless to accept in PostgreSQL input.
            value, i = _read_quoted(source, i, "`", doubled_escape=True)
            tokens.append(Token("qident", value, i))
            continue
        if c.isalpha() or c == "_":
            j = i + 1
            while j < n and (source[j].isalnum() or source[j] in "_$"):
                j += 1
            tokens.append(Token("word", source[i:j], i))
            i = j
            continue
        if c.isdigit() or (c == "." and i + 1 < n and source[i + 1].isdigit()):
            j = i + 1
            while j < n and (source[j].isdigit() or source[j] in ".eE+-"):
                # Stop the exponent/sign scan from swallowing following tokens.
                if source[j] in "+-" and source[j - 1] not in "eE":
                    break
                j += 1
            tokens.append(Token("number", source[i:j], i))
            i = j
            continue
        tokens.append(Token("symbol", c, i))
        i += 1

    tokens.append(Token("eof", "", n))
    return tokens


def _read_quoted(source: str, start: int, quote: str,
                 doubled_escape: bool) -> tuple[str, int]:
    out: list[str] = []
    i = start + 1
    n = len(source)
    while i < n:
        c = source[i]
        if c == quote:
            if doubled_escape and i + 1 < n and source[i + 1] == quote:
                out.append(quote)
                i += 2
                continue
            return "".join(out), i + 1
        out.append(c)
        i += 1
    raise DdlError(f"unterminated {quote!r}-quoted text at offset {start}")


def _word(tok: Token | None) -> str:
    if tok is None or tok.kind != "word":
        return ""
    return tok.lower


def _is_word(tok: Token | None, *values: str) -> bool:
    return tok is not None and tok.kind == "word" and tok.lower in values


def _is_symbol(tok: Token | None, value: str) -> bool:
    return tok is not None and tok.kind == "symbol" and tok.text == value


def _expect_symbol(tokens: Sequence[Token], i: int, value: str) -> None:
    if not _is_symbol(tokens[i] if i < len(tokens) else None, value):
        raise DdlError(
            f"expected {value!r} near offset "
            f"{tokens[i].pos if i < len(tokens) else 'EOF'}")


def _ident(tok: Token, what: str = "identifier") -> str:
    if tok.kind == "qident":
        return tok.text
    if tok.kind == "word":
        # PostgreSQL folds unquoted identifiers to lower case.
        return tok.text.lower()
    raise DdlError(f"expected {what}, got {tok.kind} {tok.text!r}")


# ---------------------------------------------------------------------------
# Model
# ---------------------------------------------------------------------------

@dataclasses.dataclass
class Column:
    name: str
    cpp_type: str
    max_length: int
    default: str
    nullable: bool

    def rendered_type(self) -> str:
        if self.nullable:
            return f"std::optional<{self.cpp_type}>"
        return self.cpp_type


@dataclasses.dataclass
class Table:
    name: str       # C++ struct / output file name (last SQL name part)
    sql_name: str   # possibly schema-qualified SQL name
    columns: list[Column]
    constraint_kinds: set[str]  # subset of {pk, unique, fk, check}


@dataclasses.dataclass
class ParsedFile:
    path: str
    tables: list[Table]


# ---------------------------------------------------------------------------
# Type mapping
# ---------------------------------------------------------------------------

# base type -> (C++ type, take length from VARCHAR(n))
TYPE_MAP: dict[str, tuple[str, bool]] = {
    "BOOL": ("bool", False),
    "BOOLEAN": ("bool", False),
    "SMALLINT": ("std::int16_t", False),
    "INT2": ("std::int16_t", False),
    "INT": ("std::int32_t", False),
    "INTEGER": ("std::int32_t", False),
    "INT4": ("std::int32_t", False),
    "BIGINT": ("std::int64_t", False),
    "INT8": ("std::int64_t", False),
    "REAL": ("float", False),
    "FLOAT4": ("float", False),
    "FLOAT": ("double", False),
    "FLOAT8": ("double", False),
    "DOUBLE": ("double", False),
    "DOUBLE PRECISION": ("double", False),
    "NUMERIC": ("double", False),
    "DECIMAL": ("double", False),
    "CHAR": ("std::string", True),
    "CHARACTER": ("std::string", True),
    "VARCHAR": ("std::string", True),
    "CHARACTER VARYING": ("std::string", True),
    "TEXT": ("std::string", False),
    "CLOB": ("std::string", False),
    "UUID": ("types::uuid", False),
    "JSON": ("types::jsonb", False),
    "JSONB": ("types::jsonb", False),
}

UNSUPPORTED_TYPES = {
    "SERIAL", "SMALLSERIAL", "BIGSERIAL", "SERIAL2", "SERIAL4", "SERIAL8",
    "DATE", "TIME", "TIMETZ", "TIMESTAMP", "TIMESTAMPTZ", "INTERVAL",
    "BYTEA", "BLOB", "BINARY", "VARBINARY",
}

# Keywords that terminate a type or a DEFAULT expression at depth 0.
CONSTRAINT_STARTERS = {
    "not", "null", "default", "primary", "unique", "references", "check",
    "constraint", "collate", "generated",
}

DEFAULT_STARTERS = CONSTRAINT_STARTERS - {"null"}


# ---------------------------------------------------------------------------
# Parser
# ---------------------------------------------------------------------------

def parse_file(path: str, source: str) -> ParsedFile:
    tokens = tokenize(source)
    tables: list[Table] = []
    i = 0
    while tokens[i].kind != "eof":
        if _is_word(tokens[i], "create"):
            table, i = _parse_create(tokens, i)
            if table is not None:
                tables.append(table)
            continue
        i += 1
    if not tables:
        raise DdlError(f"{path}: no CREATE TABLE statement found")
    return ParsedFile(path=path, tables=tables)


def _skip_to_semicolon(tokens: list[Token], i: int) -> int:
    while tokens[i].kind != "eof" and not _is_symbol(tokens[i], ";"):
        i += 1
    if tokens[i].kind == "eof":
        return i
    return i + 1


def _parse_create(tokens: list[Token], i: int) -> tuple[Table | None, int]:
    start = i
    i += 1
    while _is_word(tokens[i], "or", "replace", "unlogged", "temp", "temporary",
                   "global", "local"):
        i += 1
    if not _is_word(tokens[i], "table"):
        return None, _skip_to_semicolon(tokens, start)
    i += 1
    if _is_word(tokens[i], "if"):
        i += 1
        if not _is_word(tokens[i], "not"):
            raise DdlError(f"expected NOT after IF near offset {tokens[i].pos}")
        i += 1
        if not _is_word(tokens[i], "exists"):
            raise DdlError(
                f"expected EXISTS after IF NOT near offset {tokens[i].pos}")
        i += 1

    sql_name, name, i = _parse_qualified_name(tokens, i)
    if not _is_symbol(tokens[i], "("):
        raise DdlError(
            f"expected '(' after table {sql_name!r} at offset {tokens[i].pos}")
    body, i = _collect_parenthesized(tokens, i)
    table = _parse_table_body(name, sql_name, body)
    return table, _skip_to_semicolon(tokens, i)


def _parse_qualified_name(
        tokens: list[Token], i: int) -> tuple[str, str, int]:
    parts = [_ident(tokens[i], "table name")]
    i += 1
    while _is_symbol(tokens[i], ".") and tokens[i + 1].kind in {"word", "qident"}:
        parts.append(_ident(tokens[i + 1], "identifier"))
        i += 2
    return ".".join(parts), parts[-1], i


def _collect_parenthesized(tokens: list[Token],
                           open_index: int) -> tuple[list[Token], int]:
    """Return tokens inside the parentheses and the index after the closing one."""
    assert _is_symbol(tokens[open_index], "(")
    depth = 0
    i = open_index
    while tokens[i].kind != "eof":
        if _is_symbol(tokens[i], "("):
            depth += 1
        elif _is_symbol(tokens[i], ")"):
            depth -= 1
            if depth == 0:
                return tokens[open_index + 1:i], i + 1
        i += 1
    raise DdlError(f"unterminated parenthesized block at offset {tokens[open_index].pos}")


def _split_top_level(tokens: Sequence[Token], separator: str = ",") -> list[list[Token]]:
    parts: list[list[Token]] = []
    current: list[Token] = []
    depth = 0
    for tok in tokens:
        if _is_symbol(tok, "("):
            depth += 1
        elif _is_symbol(tok, ")"):
            depth -= 1
        if _is_symbol(tok, separator) and depth == 0:
            parts.append(current)
            current = []
        else:
            current.append(tok)
    if current:
        parts.append(current)
    return parts


def _parse_table_body(name: str, sql_name: str,
                      body: Sequence[Token]) -> Table:
    columns: list[Column] = []
    kinds: set[str] = set()
    seen: set[str] = set()
    for element in _split_top_level(body):
        if not element:
            continue
        first = _word(element[0])
        if first in {"constraint", "primary", "unique", "foreign", "check",
                     "exclude", "like"}:
            kind = _table_constraint_kind(element)
            if kind:
                kinds.add(kind)
            continue
        column = _parse_column(element, name)
        if column.name in seen:
            raise DdlError(f"duplicate column {column.name!r} in table {name!r}")
        seen.add(column.name)
        columns.append(column)
    if not columns:
        raise DdlError(f"table {name!r} has no columns")
    return Table(name=name, sql_name=sql_name, columns=columns,
                 constraint_kinds=kinds)


def _table_constraint_kind(tokens: Sequence[Token]) -> str | None:
    i = 0
    if _is_word(tokens[i], "constraint"):
        i += 1
        if i < len(tokens) and tokens[i].kind in {"word", "qident"}:
            i += 1
    if i >= len(tokens):
        return None
    first = _word(tokens[i])
    if first == "primary":
        return "pk"
    if first == "unique":
        return "unique"
    if first == "foreign":
        return "fk"
    if first == "check":
        return "check"
    return None


def _parse_column(tokens: Sequence[Token], table: str) -> Column:
    if tokens[0].kind not in {"word", "qident"}:
        raise DdlError(
            f"{table}: expected column name at offset {tokens[0].pos}, "
            f"got {tokens[0].text!r}")
    name = _ident(tokens[0], "column name")

    type_start = 1
    type_end = _find_type_end(tokens, type_start)
    cpp_type, max_length = _parse_type(tokens[type_start:type_end], table, name)

    nullable = True
    default_tokens: Sequence[Token] = ()
    i = type_end
    while i < len(tokens):
        tok = tokens[i]
        if _is_word(tok, "not") and _is_word(tokens[i + 1] if i + 1 < len(tokens) else None, "null"):
            nullable = False
            i += 2
        elif _is_word(tok, "null"):
            nullable = True
            i += 1
        elif _is_word(tok, "primary") and _is_word(tokens[i + 1] if i + 1 < len(tokens) else None, "key"):
            nullable = False
            i += 2
        elif _is_word(tok, "default"):
            default_tokens, i = _parse_default(tokens, i + 1)
        elif _is_word(tok, "check") and _is_symbol(tokens[i + 1] if i + 1 < len(tokens) else None, "("):
            _, i = _collect_parenthesized(tokens, i + 1)
        elif _is_word(tok, "references"):
            # Skip the reference clause; stop before a following column
            # constraint such as NOT NULL.
            i += 1
            while i < len(tokens) and not (
                    tokens[i].kind == "word"
                    and tokens[i].lower in CONSTRAINT_STARTERS
                    and tokens[i].lower != "null"):
                i += 1
        elif _is_word(tok, "collate"):
            i += 2
        elif _is_word(tok, "constraint"):
            i += 2
        elif _is_word(tok, "generated"):
            # IDENTITY / generated columns are not modelled yet.
            i += 1
            while i < len(tokens) and not (
                    tokens[i].kind == "word"
                    and tokens[i].lower in {"not", "null", "primary", "unique",
                                            "references", "check", "default"}):
                i += 1
        else:
            i += 1

    default = _render_default(default_tokens, cpp_type)
    return Column(name=name, cpp_type=cpp_type, max_length=max_length,
                  default=default, nullable=nullable)


def _find_type_end(tokens: Sequence[Token], start: int) -> int:
    depth = 0
    i = start
    while i < len(tokens):
        tok = tokens[i]
        if _is_symbol(tok, "("):
            depth += 1
        elif _is_symbol(tok, ")"):
            depth -= 1
        elif depth == 0 and tok.kind == "word" and i > start and tok.lower in CONSTRAINT_STARTERS:
            break
        i += 1
    if i == start:
        raise DdlError(f"missing column type at offset {tokens[start].pos}")
    return i


def _parse_type(tokens: Sequence[Token], table: str,
                column: str) -> tuple[str, int]:
    words: list[str] = []
    args: list[Token] = []
    i = 0
    while i < len(tokens) and not _is_symbol(tokens[i], "(") and not _is_symbol(tokens[i], "["):
        if tokens[i].kind != "word":
            raise DdlError(
                f"{table}.{column}: unexpected token {tokens[i].text!r} in type")
        words.append(tokens[i].text.upper())
        i += 1
    if _is_symbol(tokens[i] if i < len(tokens) else None, "("):
        depth = 0
        while i < len(tokens):
            if _is_symbol(tokens[i], "("):
                depth += 1
                i += 1
                continue
            if _is_symbol(tokens[i], ")"):
                depth -= 1
                i += 1
                if depth == 0:
                    break
                continue
            args.append(tokens[i])
            i += 1
    if _is_symbol(tokens[i] if i < len(tokens) else None, "["):
        raise DdlError(
            f"{table}.{column}: array types are not supported by the current "
            f"sqlcpp SDK")

    base = " ".join(words)
    if base in UNSUPPORTED_TYPES:
        raise DdlError(
            f"{table}.{column}: type {base} is not supported yet "
            f"(sqlcpp currently models BOOL/INT/BIGINT/FLOAT/VARCHAR/TEXT/UUID/JSONB)")
    if base not in TYPE_MAP:
        raise DdlError(f"{table}.{column}: unknown SQL type {base!r}")

    cpp_type, takes_length = TYPE_MAP[base]
    max_length = 0
    if takes_length:
        for tok in args:
            if tok.kind == "number":
                max_length = int(float(tok.text))
                break
    return cpp_type, max_length


def _parse_default(tokens: Sequence[Token], start: int) -> tuple[Sequence[Token], int]:
    if start >= len(tokens):
        raise DdlError("DEFAULT without an expression")
    depth = 0
    i = start
    expression: list[Token] = []
    while i < len(tokens):
        tok = tokens[i]
        if _is_symbol(tok, "("):
            depth += 1
        elif _is_symbol(tok, ")"):
            depth -= 1
        if (depth == 0 and expression and tok.kind == "word"
                and tok.lower in DEFAULT_STARTERS):
            break
        expression.append(tok)
        i += 1
    if not expression:
        raise DdlError(f"DEFAULT without an expression near offset {tokens[start].pos}")
    return expression, i


# ---------------------------------------------------------------------------
# DEFAULT rendering
# ---------------------------------------------------------------------------

def _strip_cast(tokens: Sequence[Token]) -> Sequence[Token]:
    """Drop a top-level ::type cast from a literal DEFAULT."""
    depth = 0
    for i, tok in enumerate(tokens):
        if _is_symbol(tok, "("):
            depth += 1
        elif _is_symbol(tok, ")"):
            depth -= 1
        elif (depth == 0 and _is_symbol(tok, ":") and i + 1 < len(tokens)
              and _is_symbol(tokens[i + 1], ":")):
            return tokens[:i]
    return tokens


def _render_default(tokens: Sequence[Token], cpp_type: str) -> str:
    if not tokens:
        return "no_default"

    core = list(_strip_cast(tokens))
    if not core:
        return "no_default"

    if len(core) == 1:
        tok = core[0]
        if _is_word(tok, "null"):
            return "default_null"
        if _is_word(tok, "true"):
            return "default_bool<true>"
        if _is_word(tok, "false"):
            return "default_bool<false>"
        if tok.kind == "string":
            if cpp_type == "types::uuid":
                return f"default_uuid<{_cpp_string(tok.text)}>"
            if cpp_type == "types::jsonb":
                return f"default_jsonb<{_cpp_string(tok.text)}>"
            if cpp_type == "std::string":
                return f"default_text<{_cpp_string(tok.text)}>"
            return f"default_expression<{_cpp_string(_render_sql(tokens))}>"
        if tok.kind == "number":
            if cpp_type == "bool" or cpp_type.startswith("std::int") or \
                    cpp_type in {"float", "double"}:
                if any(c in tok.text for c in ".eE") or cpp_type in {
                        "float", "double"}:
                    return f"default_floating<{tok.text}>"
                return f"default_integer<{tok.text}>"
            return f"default_expression<{_cpp_string(_render_sql(tokens))}>"

    if (len(core) == 2 and core[0].kind == "symbol"
            and core[0].text in {"+", "-"} and core[1].kind == "number"):
        value = core[0].text + core[1].text
        if cpp_type == "bool" or cpp_type.startswith("std::int") or \
                cpp_type in {"float", "double"}:
            if any(c in value for c in ".eE") or cpp_type in {"float", "double"}:
                return f"default_floating<{value}>"
            return f"default_integer<{value}>"
        return f"default_expression<{_cpp_string(value)}>"

    # Anything else is kept as SQL text; sqlcpp does not evaluate defaults.
    return f"default_expression<{_cpp_string(_render_sql(tokens))}>"


def _cpp_string(value: str) -> str:
    escaped = (value.replace("\\", "\\\\")
                    .replace('"', '\\"')
                    .replace("\n", "\\n")
                    .replace("\r", "\\r")
                    .replace("\t", "\\t"))
    return f'"{escaped}"'


def _render_sql(tokens: Sequence[Token]) -> str:
    """Best-effort rendering of a DEFAULT expression as SQL text."""
    pieces: list[str] = []
    previous: Token | None = None
    i = 0
    while i < len(tokens):
        tok = tokens[i]
        if _is_symbol(tok, ":") and i + 1 < len(tokens) and _is_symbol(tokens[i + 1], ":"):
            text = "::"
            i += 2
        elif tok.kind == "string":
            text = "'" + tok.text.replace("'", "''") + "'"
            i += 1
        elif tok.kind == "qident":
            text = '"' + tok.text.replace('"', '""') + '"'
            i += 1
        else:
            text = tok.text
            i += 1

        if not pieces:
            pieces.append(text)
        else:
            prev_text = pieces[-1]
            no_space = (
                text in {")", ",", "::", ".", "]", ";"}
                or prev_text in {"(", "::", ".", "[", "::"}
                or (text in {"(", "["} and previous is not None
                    and previous.kind in {"word", "qident"})
            )
            pieces.append(("" if no_space else " ") + text)
        previous = tok
    return "".join(pieces)


# ---------------------------------------------------------------------------
# C++ emission
# ---------------------------------------------------------------------------

def _preamble(parsed: ParsedFile, table: Table) -> list[str]:
    relpath = parsed.path
    if len(parsed.tables) == 1:
        subject = f"// Generated by ddl2cpp from {relpath}."
    else:
        subject = (f"// Generated by ddl2cpp from {relpath} "
                   f"(table `{table.name}`).")
    lines = [subject, "//", "// PostgreSQL."]
    lines.extend(_constraint_comment(table))
    return lines


def _constraint_comment(table: Table) -> list[str]:
    kinds = table.constraint_kinds - {"pk"}
    if not kinds:
        return ["// Only columns are modelled; constraints and indexes are intentionally",
                "// ignored until ddl2cpp supports them."]

    names = ["primary"]
    if "unique" in kinds:
        names.append("unique")
    if "fk" in kinds:
        names.append("foreign-key")
    if "check" in kinds:
        names.append("CHECK")
    subject = "/".join(names) + " constraints"

    if {"unique", "fk", "check"} <= kinds:
        return [f"// Only columns are modelled; {subject} and",
                "// indexes are intentionally ignored until ddl2cpp supports them."]
    if kinds == {"fk"}:
        return [f"// Only columns are modelled; {subject} and indexes are",
                "// intentionally ignored until ddl2cpp supports them."]
    # Unknown combination: keep the line under the comment width.
    return textwrap.wrap(f"Only columns are modelled; {subject} and indexes are "
                         f"intentionally ignored until ddl2cpp supports them.",
                         width=COMMENT_WIDTH,
                         initial_indent="// ", subsequent_indent="// ")


def _std_includes(table: Table) -> list[str]:
    includes: set[str] = set()
    for column in table.columns:
        if "std::int" in column.cpp_type:
            includes.add("<cstdint>")
        if column.nullable:
            includes.add("<optional>")
        if "std::string" in column.cpp_type:
            includes.add("<string>")
    return sorted(includes)


def _header(parsed: ParsedFile, table: Table, namespace: str,
            include_path: str) -> str:
    lines: list[str] = ["#pragma once", ""]
    lines.extend(_preamble(parsed, table))
    lines.append("")
    lines.append(f'#include "{include_path}"')
    std_includes = _std_includes(table)
    if std_includes:
        lines.append("")
        lines.extend(f"#include {inc}" for inc in std_includes)
    lines.append("")
    lines.append(f"namespace {namespace} {{")
    lines.append("")
    lines.append(f"struct {table.name} {{")
    lines.append(
        f'  static constexpr fixed_string table_name = "{table.sql_name}";')
    lines.append("")
    for column in table.columns:
        lines.append(f"  static constexpr auto {column.name} =")
        lines.extend(_render_column(table.sql_name, column))
        lines.append("")
    lines.append("  static constexpr auto all_columns = std::tuple{")
    lines.extend(_render_all_columns(table))
    lines.append("")
    lines.append("  using column_types = column_list_of_t<decltype(all_columns)>;")
    lines.append("};")
    lines.append("")
    lines.append(
        f"static_assert(all_columns_belong_to_table<{table.name}, "
        f"{table.name}::column_types>::value,")
    lines.append(
        f'              "{table.name}: a column declares a different table name");')
    lines.append("")
    lines.append(f"}}  // namespace {namespace}")
    lines.append("")
    return "\n".join(lines)


def _render_column(table: str, column: Column) -> list[str]:
    args = [
        _cpp_string(table),
        _cpp_string(column.name),
        column.rendered_type(),
        str(column.max_length),
        column.default,
    ]
    return _pack("      column<", args, ">{};", COLUMN_LINE_WIDTH)


def _render_all_columns(table: Table) -> list[str]:
    return _pack("      ", [c.name for c in table.columns], "};",
                 ALL_COLUMNS_LINE_WIDTH)


def _pack(prefix: str, args: Sequence[str], suffix: str,
          width: int) -> list[str]:
    continuation = " " * len(prefix)
    lines: list[str] = []
    current = prefix
    for index, arg in enumerate(args):
        last = index == len(args) - 1
        piece = arg + (suffix if last else ",")
        candidate = current + ("" if index == 0 else " ") + piece
        if index > 0 and len(candidate) > width:
            lines.append(current)
            current = continuation + piece
        else:
            current = candidate
    lines.append(current)
    return lines


# ---------------------------------------------------------------------------
# Driver
# ---------------------------------------------------------------------------

def generate(path: str, source: str, namespace: str,
             include_path: str) -> list[tuple[str, str]]:
    parsed = parse_file(path, source)
    return [(table.name + ".hpp",
             _header(parsed, table, namespace, include_path))
            for table in parsed.tables]


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Generate sqlcpp schema headers from PostgreSQL DDL.")
    parser.add_argument("ddl", nargs="*", metavar="DDL",
                        help="input .sql file(s)")
    parser.add_argument("--path-to-ddl", nargs="+", dest="ddl_option",
                        metavar="DDL", help="alternative spelling for input files")
    parser.add_argument("--output-dir", "--path-to-header-directory", "-o",
                        default=".",
                        help="directory for generated .hpp files (default: .)")
    parser.add_argument("--namespace", default=DEFAULT_NAMESPACE,
                        help=f"C++ namespace (default: {DEFAULT_NAMESPACE})")
    parser.add_argument("--include-path", default=DEFAULT_INCLUDE_PATH,
                        help="schema_core.hpp include path written into headers")
    parser.add_argument("--check", action="store_true",
                        help="do not write; fail if generated output differs")
    parser.add_argument("--quiet", "-q", action="store_true")
    args = parser.parse_args(argv)

    inputs = list(args.ddl) + list(args.ddl_option or [])
    if not inputs:
        parser.error("no input DDL files")
    if not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_:]*", args.namespace):
        parser.error(f"invalid C++ namespace: {args.namespace!r}")

    output_dir = pathlib.Path(args.output_dir)
    status = 0
    for ddl_path in inputs:
        try:
            source = pathlib.Path(ddl_path).read_text(encoding="utf-8")
        except OSError as exc:
            print(f"ddl2cpp: cannot read {ddl_path}: {exc}", file=sys.stderr)
            return 1
        try:
            outputs = generate(ddl_path, source, args.namespace,
                               args.include_path)
        except DdlError as exc:
            print(f"ddl2cpp: {exc}", file=sys.stderr)
            return 10

        for filename, text in outputs:
            target = output_dir / filename
            if args.check:
                try:
                    existing = target.read_text(encoding="utf-8")
                except OSError:
                    existing = None
                if existing != text:
                    status = 1
                    print(f"ddl2cpp: {target} is out of date", file=sys.stderr)
                    if existing is not None:
                        diff = difflib.unified_diff(
                            existing.splitlines(keepends=True),
                            text.splitlines(keepends=True),
                            fromfile=str(target), tofile="generated")
                        sys.stderr.writelines(diff)
            else:
                output_dir.mkdir(parents=True, exist_ok=True)
                target.write_text(text, encoding="utf-8")
                if not args.quiet:
                    print(f"generated {target}")
    return status


if __name__ == "__main__":
    sys.exit(main())
