-- transfer_keys：上传数据时使用的临时传输凭证。
-- 依赖 001_create_data_sources.sql 中的 data_sources。

BEGIN;

CREATE TABLE IF NOT EXISTS transfer_keys (
    id                 UUID          PRIMARY KEY,
    name               VARCHAR(255)  NOT NULL,
    expired_time       BIGINT        NOT NULL,
    data_source_id     UUID          NOT NULL,
    physics_key_prefix VARCHAR(1024) NOT NULL DEFAULT '',
    CONSTRAINT fk_transfer_keys_data_source
        FOREIGN KEY (data_source_id)
        REFERENCES data_sources (id)
        ON DELETE CASCADE
);

CREATE INDEX IF NOT EXISTS idx_transfer_keys_expired_time
    ON transfer_keys (expired_time);

CREATE INDEX IF NOT EXISTS idx_transfer_keys_data_source_id
    ON transfer_keys (data_source_id);

COMMIT;
