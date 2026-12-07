-- files / file_mappers：文件索引与物理位置映射。
-- PostgreSQL；时间字段统一为 Unix 毫秒 BIGINT。

BEGIN;

-- files：每个 (id, version_id) 是一行；版本一直保留。
CREATE TABLE IF NOT EXISTS files (
    id           UUID         NOT NULL,
    version_id   INT          NOT NULL,
    name         VARCHAR(255) NOT NULL,
    mime_type    VARCHAR(127) NOT NULL,
    size_bytes   BIGINT       NOT NULL,
    checksum     VARCHAR(64)  NOT NULL,
    content_time BIGINT       NOT NULL,
    meta_data    JSONB,
    is_deleted   BOOLEAN      NOT NULL DEFAULT FALSE,
    updated_at   BIGINT       NOT NULL,
    created_at   BIGINT       NOT NULL,
    deleted_at   BIGINT,
    PRIMARY KEY (id, version_id)
);

CREATE INDEX IF NOT EXISTS idx_files_is_deleted_deleted_at
    ON files (is_deleted, deleted_at);

CREATE INDEX IF NOT EXISTS idx_files_content_time
    ON files (content_time);

-- 重建匹配 missing 候选时按 checksum 查询关联 File。
CREATE INDEX IF NOT EXISTS idx_files_checksum
    ON files (checksum);

-- file_mappers：一个文件版本对应一个物理位置。
-- data_source_id 不设外键：数据源被移除后，mapper 仍需保留并标为 missing。
CREATE TABLE IF NOT EXISTS file_mappers (
    file_id        UUID          NOT NULL,
    version_id     INT           NOT NULL,
    data_source_id UUID          NOT NULL,
    physics_key    VARCHAR(1024) NOT NULL,
    index_status   VARCHAR(16)   NOT NULL DEFAULT 'healthy',
    updated_at     BIGINT        NOT NULL,
    PRIMARY KEY (file_id, version_id),
    CONSTRAINT fk_file_mappers_file
        FOREIGN KEY (file_id, version_id)
        REFERENCES files (id, version_id)
        ON DELETE CASCADE,
    CONSTRAINT uq_file_mappers_object
        UNIQUE (data_source_id, physics_key),
    CONSTRAINT ck_file_mappers_index_status
        CHECK (index_status IN ('healthy', 'missing', 'mismatch'))
);

CREATE INDEX IF NOT EXISTS idx_file_mappers_index_status
    ON file_mappers (index_status);

-- ListFileMapper 的 cursor 分页顺序。
CREATE INDEX IF NOT EXISTS idx_file_mappers_updated_at
    ON file_mappers (updated_at, file_id, version_id);

COMMIT;
