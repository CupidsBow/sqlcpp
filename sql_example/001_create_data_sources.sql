-- data_sources：数据源注册信息。
-- PostgreSQL；时间字段统一为 Unix 毫秒 BIGINT。

BEGIN;

CREATE TABLE IF NOT EXISTS data_sources (
    id          UUID          PRIMARY KEY,
    name        VARCHAR(128)  NOT NULL,
    type        VARCHAR(32)   NOT NULL,
    endpoint    VARCHAR(256)  NOT NULL,
    root_path   VARCHAR(1024) NOT NULL,
    auth_type   VARCHAR(32)   NOT NULL,
    config      TEXT          NOT NULL,
    is_active   BOOLEAN       NOT NULL DEFAULT TRUE,
    created_at  BIGINT        NOT NULL,
    updated_at  BIGINT        NOT NULL
);

CREATE UNIQUE INDEX IF NOT EXISTS idx_data_sources_name
    ON data_sources (name);

COMMIT;
