# sqlcpp

## 概述

`sqlcpp` 是一个 header-only 的 C++20 SQL 生成库，只负责把链式调用生成：

```cpp
struct query {
  std::string sql;
  std::vector<parameter> params;
};
```

不包含数据库连接、执行、结果行映射和事务。当前方言为 PostgreSQL。

主要能力：

- SELECT 查询构建
- INSERT / UPDATE / DELETE 最小 DML
- 参数化输出 `$1`, `$2`, ...
- 模板化表达式树
- 表集合、布尔条件和基础类型检查
- 编译失败测试

## Quick Start

### 1. 准备表头

可以直接使用 `example/` 下的示例表头，或者从 DDL 生成：

```bash
python3 scripts/ddl2cpp.py schema.sql \
    --output-dir generated \
    --include-path "sqlcpp/schema_core.hpp"
```

### 2. 构建查询

```cpp
#include "sqlcpp/db.hpp"
#include "data_sources.hpp"

#include <iostream>

using namespace sqlcpp;
using namespace sqlcpp::schema;

int main() {
  auto t = table(data_sources{}).as("t");

  auto q = db.select(t[data_sources::id], t[data_sources::name])
               .from(t)
               .where(t[data_sources::is_active] == true)
               .order_by(desc(t[data_sources::created_at]))
               .limit(10);

  query result = db.to_sql(q);

  std::cout << result.sql << '\n';
  // result.params 中是按 $1, $2, ... 顺序绑定的参数
}
```

生成结果类似：

```sql
SELECT "t"."id", "t"."name"
FROM "data_sources" AS "t"
WHERE ("t"."is_active" = $1)
ORDER BY "t"."created_at" DESC
LIMIT $2
```

### 3. INSERT / UPDATE / DELETE

```cpp
auto t = table(data_sources{});

db.insert_into(t)
    .columns(data_sources::name, data_sources::is_active)
    .values("example", true);

db.update(t)
    .set(assign(data_sources::name, "new name"))
    .where(data_sources::id == types::uuid{});

db.delete_from(t)
    .where(data_sources::is_active == false);
```

### 4. 编译

```bash
g++ -std=c++20 -Iinclude -Iexample main.cpp
```

如果表头生成在 `generated/`，则加上 `-Igenerated`。

SDK 只输出 SQL 和参数，不负责连接数据库；执行时需要按 `result.params` 的顺序绑定 `result.sql` 中的 `$n` 占位符。

## 项目模块结构

```mermaid
graph TD
  A[schema_core.hpp<br/>表/列元数据] --> B[type_list.hpp<br/>类型集合]
  B --> C[expression/<br/>表达式包装与 traits]
  C --> D[node/<br/>表达式节点]
  D --> E[builders/expression.hpp<br/>表达式构建函数]
  E --> F[builders/select.hpp<br/>SELECT / 集合操作]
  E --> G[builders/insert.hpp<br/>INSERT]
  E --> H[builders/update.hpp<br/>UPDATE]
  E --> I[builders/delete.hpp<br/>DELETE]
  A --> J[table_ref.hpp<br/>表引用]
  J --> F
  F --> K[serialize/writer.hpp<br/>SQL 序列化]
  G --> K
  H --> K
  I --> K
  K --> L[dialect/<br/>方言策略]
  K --> M[db.hpp<br/>公共门面]
```

### 模块1：Schema 与类型元数据

**作用**

定义表、列、默认值、可空性、表身份和类型集合。它是编译期校验的基础。

**依赖模块**

无。

**涉及到的文件**

- `include/sqlcpp/schema_core.hpp`
- `include/sqlcpp/type_list.hpp`

### 模块2：表达式节点

**作用**

定义列、字面量、一元/二元运算、谓词、函数、CAST、关键字和子查询等表达式节点。

**依赖模块**

- 模块1

**涉及到的文件**

- `include/sqlcpp/node/column.hpp`
- `include/sqlcpp/node/literal.hpp`
- `include/sqlcpp/node/unary.hpp`
- `include/sqlcpp/node/binary.hpp`
- `include/sqlcpp/node/predicates.hpp`
- `include/sqlcpp/node/function.hpp`
- `include/sqlcpp/node/cast.hpp`
- `include/sqlcpp/node/keyword.hpp`
- `include/sqlcpp/node/subquery.hpp`
- `include/sqlcpp/node/nodes.hpp`

### 模块3：表达式包装与构建

**作用**

提供 `expression<Node>`、`select_item`、`order_item`，以及 `to_expr`、运算符、LIKE、IN、BETWEEN、聚合、CAST 等构建函数。

**依赖模块**

- 模块1
- 模块2

**涉及到的文件**

- `include/sqlcpp/expression/traits.hpp`
- `include/sqlcpp/expression/expression.hpp`
- `include/sqlcpp/expression/expressions.hpp`
- `include/sqlcpp/builders/expression.hpp`

### 模块4：表引用

**作用**

表示普通表、schema 限定表、别名、派生表和 `LATERAL`，并提供列引用。

**依赖模块**

- 模块1
- 模块3

**涉及到的文件**

- `include/sqlcpp/table_ref.hpp`

### 模块5：查询构建器

**作用**

构建 SELECT、JOIN、GROUP BY、ORDER BY、LIMIT/OFFSET 和集合操作。

**依赖模块**

- 模块3
- 模块4

**涉及到的文件**

- `include/sqlcpp/builders/select.hpp`
- `include/sqlcpp/builders/set.hpp`

### 模块6：DML 构建器

**作用**

构建最小 INSERT / UPDATE / DELETE。

**依赖模块**

- 模块3
- 模块4

**涉及到的文件**

- `include/sqlcpp/builders/dml_common.hpp`
- `include/sqlcpp/builders/insert.hpp`
- `include/sqlcpp/builders/update.hpp`
- `include/sqlcpp/builders/delete.hpp`

### 模块7：序列化、方言与门面

**作用**

把 builder/expression 序列化为 SQL 和参数，并提供 PostgreSQL 方言和 `db` 门面。

**依赖模块**

- 模块3
- 模块4
- 模块5
- 模块6

**涉及到的文件**

- `include/sqlcpp/serialize/writer.hpp`
- `include/sqlcpp/dialect/dialect.hpp`
- `include/sqlcpp/dialect/postgresql.hpp`
- `include/sqlcpp/db.hpp`

## 目前支持的 sql 语法特征

| 特征 | 作用 | sqlcpp 语句示例 | sql 语句示例 |
| --- | --- | --- | --- |
| SELECT 投影 | 选择结果列 | `db.select(t.id, t.name).from(t)` | `SELECT id, name FROM t` |
| `*` | 选择所有列 | `db.select().from(t)` | `SELECT * FROM t` |
| `table.*` | 选择指定表所有列 | `db.select(table_star(t)).from(t)` | `SELECT t.* FROM t` |
| 列/表别名 | 给结果列或表起别名 | `db.select(data_sources::name.as("n")).from(table(data_sources{}).as("t"))` | `SELECT name AS n FROM data_sources AS t` |
| DISTINCT | 结果去重 | `db.select(t.type).distinct().from(t)` | `SELECT DISTINCT type FROM t` |
| FROM | 指定数据源 | `db.select(t.id).from(t)` | `SELECT id FROM t` |
| 省略 FROM | 常量/表达式查询 | `db.select(ordinal(1))` | `SELECT 1` |
| schema 限定表 | 指定 schema | `db.select(things::id).from(things{})` | `SELECT public.things.id FROM public.things` |
| 派生表 | 子查询作为表 | `db.select(d["n"]).from(d)` | `SELECT d.n FROM (SELECT ...) AS d` |
| 多表 FROM | 笛卡尔积 | `db.select(a.id, b.id).from(a).from(b)` | `SELECT a.id, b.id FROM a, b` |
| JOIN 系列 | 内/左/右/全/交叉/自然连接 | `db.select().from(a).left_join(b).on(a.id == b.id)` | `SELECT * FROM a LEFT JOIN b ON a.id = b.id` |
| ON | 连接条件 | `.join(b).on(a.id == b.id)` | `JOIN b ON a.id = b.id` |
| USING | 同名列连接 | `.join(b).using_("id")` | `JOIN b USING (id)` |
| LATERAL | 相关派生表 | `db.select().from(a).left_join(lateral(...))` | `LEFT JOIN LATERAL (...) AS l` |
| 比较运算 | 比较值 | `t.id == 1`、`t.id < 10` | `id = 1`、`id < 10` |
| AND / OR / NOT | 逻辑组合 | `(t.a == 1) && !(t.b == 2)` | `a = 1 AND NOT (b = 2)` |
| IS NULL / IS NOT NULL | 空值判断 | `is_null(t.auth_type)` | `auth_type IS NULL` |
| IS TRUE / IS FALSE / IS UNKNOWN | 布尔值判断 | `is_true(t.is_active)` | `is_active IS TRUE` |
| IS DISTINCT FROM | 空值安全比较 | `is_distinct_from(t.a, t.b)` | `a IS DISTINCT FROM b` |
| BETWEEN | 区间判断 | `between(t.created_at, 1, 10)` | `created_at BETWEEN 1 AND 10` |
| IN 列表 | 列表成员判断 | `in(t.id, 1, 2, 3)` | `id IN (1, 2, 3)` |
| IN 子查询 | 子查询成员判断 | `in_subquery(t.id, db.select(...))` | `id IN (SELECT ...)` |
| EXISTS | 子查询存在性 | `exists(db.select(...))` | `EXISTS (SELECT ...)` |
| LIKE / ILIKE / ESCAPE | 模式匹配 | `like(t.name, "a!_%", "!")` | `name LIKE 'a!_%' ESCAPE '!'` |
| 算术运算 | 数值计算 | `t.price * 2 + t.tax` | `price * 2 + tax` |
| 字符串连接 | 连接文本 | `concat(t.first_name, " ", t.last_name)` | `first_name \|\| ' ' \|\| last_name` |
| CAST / `::` | 类型转换 | `cast<"BIGINT">(t.id)`、`cast_operator(t.id, "TEXT")` | `CAST(id AS BIGINT)`、`id::TEXT` |
| COALESCE / NULLIF | 空值处理 | `coalesce(t.note, "")` | `COALESCE(note, '')` |
| 普通函数 | 调用内置函数 | `fn("lower", t.name)` | `lower(name)` |
| 聚合函数 | 分组聚合 | `count()`、`sum(t.amount)` | `COUNT(*)`、`SUM(amount)` |
| 标量子查询 | 单值子查询 | `subquery(db.select(max(t.id)).from(t))` | `(SELECT MAX(id) FROM t)` |
| CURRENT_DATE / CURRENT_TIMESTAMP | 当前日期时间 | `current_timestamp()` | `CURRENT_TIMESTAMP` |
| GROUP BY | 分组 | `db.select(t.type).from(t).group_by(t.type)` | `GROUP BY type` |
| HAVING | 分组后过滤 | `.group_by(t.type).having(count() > 1)` | `HAVING COUNT(*) > 1` |
| ROLLUP / CUBE | 层次/多维汇总 | `.rollup(t.a, t.b)`、`.cube(t.a, t.b)` | `GROUP BY ROLLUP (a, b)` |
| 聚合内 DISTINCT | 聚合前去重 | `distinct(count(t.id))` | `COUNT(DISTINCT id)` |
| FILTER | 聚合条件过滤 | `filter(count(), t.is_active == true)` | `COUNT(*) FILTER (WHERE is_active = TRUE)` |
| UNION / UNION ALL | 并集 | `union_all(a, b)` | `... UNION ALL ...` |
| INTERSECT / INTERSECT ALL | 交集 | `intersect_all(a, b)` | `... INTERSECT ALL ...` |
| EXCEPT / EXCEPT ALL | 差集 | `except_all(a, b)` | `... EXCEPT ALL ...` |
| ORDER BY | 结果排序 | `.order_by(desc(t.created_at))` | `ORDER BY created_at DESC` |
| NULLS FIRST / NULLS LAST | NULL 排序位置 | `.order_by(nulls_last(desc(t.a)))` | `ORDER BY a DESC NULLS LAST` |
| LIMIT / OFFSET | 分页 | `.limit(10).offset(20)` | `LIMIT 10 OFFSET 20` |
| 字面量与参数 | 参数化查询 | `t.id == 1` | `id = $1` |
| INSERT VALUES | 单行/多行插入 | `db.insert_into(t).columns(t.id, t.name).values(1, "a")` | `INSERT INTO t (id, name) VALUES (1, 'a')` |
| INSERT SELECT | 查询结果插入 | `.columns(t.id, t.name).select(db.select(...))` | `INSERT INTO t (id, name) SELECT ...` |
| DEFAULT VALUES | 全部默认值 | `db.insert_into(t).default_values()` | `INSERT INTO t DEFAULT VALUES` |
| DEFAULT 标记 | 单列默认值 | `.columns(t.id, t.name).values(default_value, "a")` | `VALUES (DEFAULT, 'a')` |
| UPDATE SET | 单列/多列更新 | `db.update(t).set(assign(t.name, "a"))` | `UPDATE t SET name = 'a'` |
| UPDATE DEFAULT | 恢复默认值 | `.set(assign(t.name, default_value))` | `UPDATE t SET name = DEFAULT` |
| UPDATE WHERE | 限定更新行 | `.where(t.id == 1)` | `UPDATE t SET ... WHERE id = 1` |
| DELETE WHERE | 限定删除行 | `db.delete_from(t).where(t.id == 1)` | `DELETE FROM t WHERE id = 1` |
| DELETE 全部 | 删除全部行 | `db.delete_from(t)` | `DELETE FROM t` |

## 目前支持的编译期间检查

| 检查内容 | 错误的 sqlcpp 语句示例 | 错误的 sql 语句示例 |
| --- | --- | --- |
| WHERE 必须是布尔表达式 | `where(42)` | `WHERE 42` |
| 比较类型必须兼容 | `where(t.id == "x")` | `WHERE id = 'x'` |
| AND / OR / NOT 必须是布尔表达式 | `where(t.id && true)` | `WHERE id AND TRUE` |
| 算术运算必须是数值 | `t.name + 1` | `name + 1` |
| 字符串连接必须是文本 | `concat(t.id, t.id)` | `id \|\| id` |
| LIKE 必须是文本 | `like(t.id, "x%")` | `id LIKE 'x%'` |
| BETWEEN 类型必须兼容 | `between(t.id, "a", "b")` | `id BETWEEN 'a' AND 'b'` |
| IN 类型必须兼容 | `in(t.id, "a")` | `id IN ('a')` |
| IS TRUE 必须是布尔 | `is_true(t.id)` | `id IS TRUE` |
| LIMIT / OFFSET 必须是整数 | `limit("10")` | `LIMIT '10'` |
| WHERE 不能重复 | `where(...).where(...)` | 多个 WHERE |
| HAVING 不能重复 | `having(...).having(...)` | 多个 HAVING |
| LIMIT / OFFSET 不能重复 | `limit(1).limit(2)` | 多个 LIMIT |
| 子句顺序 | `where(...).from(...)` | WHERE 在 FROM 前 |
| JOIN 条件必须是布尔 | `join(b).on(a.id)` | `ON a.id` |
| JOIN / GROUP BY / ROLLUP / CUBE / ORDER BY 只能引用 FROM 中的表 | `group_by(other::id)` | GROUP BY 未 FROM 的表 |
| HAVING 前必须有 GROUP BY | `.from(t).having(...)` | 无 GROUP BY 的 HAVING |
| CAST 类型参数必须合法 | `cast(t.id, 42)` | `CAST(id AS 42)` |
| FILTER 只能用于聚合 | `filter(t.id, ...)` | 非聚合 FILTER |
| 集合操作必须接受查询 builder | `union_all(query, 42)` | 非查询集合操作数 |
| 子查询必须接受查询 builder | `subquery(42)` | 非查询子查询 |
| INSERT 列必须属于目标表 | `.columns(other::id)` | 插入错误表的列 |
| INSERT 列不能重复 | `.columns(t.id, t.id)` | 重复插入列 |
| INSERT 值类型必须匹配列 | `.columns(t.id).values("x")` | 整数列插入字符串 |
| INSERT 行值数量必须匹配列数 | `.columns(t.id, t.name).values(1)` | 值数量不足 |
| VALUES 与 SELECT 不能混用 | `.values(...).select(...)` | 两种 source 混用 |
| INSERT SELECT 投影数量/类型必须匹配 | `.columns(t.id).select(db.select(t.name)...)` | SELECT 列不匹配 |
| DEFAULT VALUES 不能与显式列混用 | `.columns(t.id).default_values()` | 显式列 + DEFAULT VALUES |
| UPDATE 列必须属于目标表 | `.set(assign(other::name, "x"))` | 更新错误表的列 |
| UPDATE 列不能重复赋值 | `.set(assign(t.name, "a"), assign(t.name, "b"))` | 重复 SET 列 |
| UPDATE 值类型必须匹配列 | `.set(assign(t.name, 1))` | 文本列赋整数 |
| UPDATE 必须有赋值 | `.set()` | 空 SET |
| UPDATE / DELETE 的 WHERE 必须是布尔 | `.where(t.id)` | `WHERE id` |
| UPDATE / DELETE 的 WHERE 只能引用目标表 | `.where(other::id == 1)` | WHERE 引用其他表 |

## DDL 生成器 ddl2cpp.py

`scripts/ddl2cpp.py` 从 PostgreSQL `CREATE TABLE` 生成 sqlcpp 表头。

直接传入 DDL 文件即可运行：

```bash
python3 scripts/ddl2cpp.py sql_example/*.sql --output-dir example
```

只检查生成结果是否与现有文件一致，不写文件：

```bash
python3 scripts/ddl2cpp.py sql_example/*.sql --output-dir example --check
```

生成到指定目录和命名空间：

```bash
python3 scripts/ddl2cpp.py path/to/schema.sql \
    --output-dir include/generated \
    --namespace my::schema
```

查看全部选项：

```bash
python3 scripts/ddl2cpp.py --help
```

注意：脚本必须至少接收一个 DDL 文件；不带参数直接执行会报错：

```text
ddl2cpp.py: error: no input DDL files
```

详细类型映射和解析规则见 [docs/ddl2cpp.md](docs/ddl2cpp.md)。

## 项目目录结构

```text
sqlcpp/
├── include/
│   └── sqlcpp/
│       ├── db.hpp
│       ├── type_list.hpp
│       ├── value.hpp
│       ├── schema_core.hpp
│       ├── table_ref.hpp
│       ├── node/
│       │   ├── column.hpp
│       │   ├── literal.hpp
│       │   ├── unary.hpp
│       │   ├── binary.hpp
│       │   ├── predicates.hpp
│       │   ├── function.hpp
│       │   ├── cast.hpp
│       │   ├── keyword.hpp
│       │   ├── subquery.hpp
│       │   └── nodes.hpp
│       ├── expression/
│       │   ├── traits.hpp
│       │   ├── expression.hpp
│       │   └── expressions.hpp
│       ├── builders/
│       │   ├── expression.hpp
│       │   ├── select.hpp
│       │   ├── set.hpp
│       │   ├── dml_common.hpp
│       │   ├── insert.hpp
│       │   ├── update.hpp
│       │   └── delete.hpp
│       ├── dialect/
│       │   ├── dialect.hpp
│       │   └── postgresql.hpp
│       └── serialize/
│           └── writer.hpp
├── example/
├── sql_example/
├── scripts/
│   └── ddl2cpp.py
├── docs/
│   └── ddl2cpp.md
├── test/
│   ├── cpp/
│   ├── compile_fail/
│   └── scripts/
└── README.md
```
