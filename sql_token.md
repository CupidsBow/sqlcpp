# PostgreSQL 查询语法最小子集

只保留生成 `SELECT` 查询所需的语法；不包含 `INSERT/UPDATE/DELETE`、DDL、权限、事务和管理命令。

## 1. SELECT 基本结构

| 关键词/符号 | 作用 | sql语句中的用法示例 |
|---|---|---|
| `SELECT` | 查询入口与投影 | `SELECT id, name FROM t;` |
| `*` / `table.*` | 所有列 / 指定表所有列 | `SELECT t.* FROM t;` |
| `AS` | 列别名或表别名 | `SELECT id AS user_id FROM t AS u;` |
| `DISTINCT` | 结果去重 | `SELECT DISTINCT type FROM t;` |
| `FROM` | 指定数据源 | `SELECT * FROM t;` |
| `WHERE` | 行过滤 | `SELECT * FROM t WHERE id > 10;` |
| 省略 `FROM` | 常量/表达式查询 | `SELECT 1 + 1;` |

## 2. FROM、表来源与 JOIN

| 关键词/符号 | 作用 | sql语句中的用法示例 |
|---|---|---|
| `table` / `schema.table` | 表引用 | `FROM public.users` |
| 表别名 | 给表起短名 | `FROM users u` |
| `(SELECT ...) AS x` | 派生表/子查询表 | `FROM (SELECT * FROM t) AS x` |
| `LATERAL` | 允许子查询引用前面的 FROM 项 | `FROM a, LATERAL (SELECT * FROM b WHERE b.id=a.id) AS x` |
| `,`（FROM 列表） | 多表笛卡尔积 | `FROM a, b` |
| `JOIN` / `INNER JOIN` / `LEFT [OUTER] JOIN` / `RIGHT [OUTER] JOIN` / `FULL [OUTER] JOIN` / `CROSS JOIN` / `NATURAL JOIN` | 连接类型 | `FROM a LEFT JOIN b ON a.id=b.a_id` |
| `ON` | 连接条件 | `JOIN b ON a.id=b.a_id` |
| `USING (...)` | 按同名列连接 | `JOIN b USING (id)` |

## 3. 条件与表达式

| 关键词/符号 | 作用 | sql语句中的用法示例 |
|---|---|---|
| `=` `<>` `!=` `<` `<=` `>` `>=` | 比较运算 | `WHERE id <> 0` |
| `AND` / `OR` / `NOT` | 逻辑运算 | `WHERE active AND NOT deleted` |
| `IS NULL` / `IS NOT NULL` | 空值判断 | `WHERE note IS NULL` |
| `IS TRUE` / `IS FALSE` / `IS UNKNOWN` | 布尔值判断 | `WHERE flag IS UNKNOWN` |
| `IS DISTINCT FROM` / `IS NOT DISTINCT FROM` | 空值安全比较 | `WHERE a IS DISTINCT FROM b` |
| `BETWEEN` / `NOT BETWEEN` | 闭区间判断 | `WHERE x BETWEEN 1 AND 10` |
| `IN (...)` | 列表成员判断 | `WHERE id IN (1,2,3)` |
| `IN (subquery)` | 子查询成员判断 | `WHERE id IN (SELECT id FROM t2)` |
| `EXISTS` / `NOT EXISTS` | 子查询存在性判断 | `WHERE EXISTS (SELECT 1 FROM t2 WHERE t2.id=t.id)` |
| `LIKE` / `ILIKE` / `NOT LIKE` / `NOT ILIKE` / `ESCAPE` | 模式匹配 | `WHERE name ILIKE 'x%'` |
| `+ - * / %` | 算术运算 | `SELECT price * 2 + tax FROM t;` |
| `\|\|` | 字符串连接 | `SELECT first_name \|\| ' ' \|\| last_name FROM t;` |
| `CAST(expr AS type)` / `::` | 类型转换 | `CAST(x AS bigint)` / `x::bigint` |
| `COALESCE` / `NULLIF` | 空值处理 | `COALESCE(note,'')`, `NULLIF(x,0)` |
| 函数调用 | 普通函数/内置函数 | `lower(name)`, `length(name)` |
| 聚合函数 | 分组聚合 | `count(*)`, `sum(amount)` |
| `(SELECT ...)` | 标量子查询 | `WHERE x = (SELECT max(y) FROM t2)` |
| `CURRENT_DATE` / `CURRENT_TIMESTAMP` | 当前日期/时间 | `WHERE created_at < CURRENT_TIMESTAMP` |

## 4. 分组与聚合

| 关键词/符号 | 作用 | sql语句中的用法示例 |
|---|---|---|
| `GROUP BY` | 分组 | `SELECT type, count(*) FROM t GROUP BY type;` |
| `HAVING` | 分组后过滤 | `SELECT type, count(*) FROM t GROUP BY type HAVING count(*) > 1;` |
| `ROLLUP` | 层次汇总 | `SELECT a,b,count(*) FROM t GROUP BY ROLLUP (a,b);` |
| `CUBE` | 多维汇总 | `SELECT a,b,count(*) FROM t GROUP BY CUBE (a,b);` |
| `DISTINCT`（聚合内） | 聚合前去重 | `SELECT count(DISTINCT x) FROM t;` |
| `FILTER (WHERE ...)` | 聚合条件过滤 | `SELECT count(*) FILTER (WHERE active) FROM t;` |

## 5. 集合操作

| 关键词/符号 | 作用 | sql语句中的用法示例 |
|---|---|---|
| `UNION` / `UNION ALL` | 并集，去重/保留重复 | `SELECT a FROM t1 UNION ALL SELECT a FROM t2;` |
| `INTERSECT` / `INTERSECT ALL` | 交集，去重/保留重复 | `SELECT a FROM t1 INTERSECT SELECT a FROM t2;` |
| `EXCEPT` / `EXCEPT ALL` | 差集，去重/保留重复 | `SELECT a FROM t1 EXCEPT SELECT a FROM t2;` |
| 集合操作后的 `ORDER BY` / `LIMIT` | 对最终结果排序/分页 | `SELECT a FROM t1 UNION SELECT a FROM t2 ORDER BY 1 LIMIT 10;` |

## 6. 排序与分页

| 关键词/符号 | 作用 | sql语句中的用法示例 |
|---|---|---|
| `ORDER BY` | 结果排序 | `SELECT * FROM t ORDER BY type, id;` |
| `ASC` / `DESC` | 升序/降序 | `ORDER BY created_at DESC` |
| `NULLS FIRST` / `NULLS LAST` | NULL 的排序位置 | `ORDER BY a DESC NULLS LAST` |
| `LIMIT` | 限制返回行数 | `SELECT * FROM t LIMIT 10;` |
| `OFFSET` | 跳过前若干行 | `SELECT * FROM t OFFSET 20;` |

## 7. 字面量、参数与常用类型

| 关键词/符号 | 作用 | sql语句中的用法示例 |
|---|---|---|
| `NULL` | 空值 | `SELECT NULL;` |
| `TRUE` / `FALSE` | 布尔字面量 | `SELECT TRUE;` |
| 数字字面量 | 整数/小数 | `SELECT 1, 1.5;` |
| `'...'` | 字符串字面量 | `SELECT 'abc';` |
| `$1`, `$2`, ... | 参数占位符 | `WHERE id = $1` |
| `BOOLEAN` | 布尔类型 | `flag boolean` |
| `SMALLINT` / `INTEGER` / `BIGINT` | 整数类型 | `id bigint` |
| `NUMERIC` / `DECIMAL` | 精确数值类型 | `amount numeric(10,2)` |
| `REAL` / `DOUBLE PRECISION` | 浮点类型 | `score double precision` |
| `TEXT` / `VARCHAR(n)` | 字符串类型 | `name text` |
| `UUID` | UUID 类型 | `id uuid` |
| `JSONB` | 二进制 JSON 类型 | `doc jsonb` |
