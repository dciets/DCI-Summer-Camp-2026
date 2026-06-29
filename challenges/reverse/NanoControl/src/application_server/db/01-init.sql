CREATE USER app_user
WITH
    PASSWORD 'a35e8c6a-10b5-4186-b4e2-12358590de6e';

GRANT CONNECT ON DATABASE nanocontroldb TO app_user;

GRANT USAGE ON SCHEMA public TO app_user;

GRANT
SELECT,
INSERT
,
UPDATE,
DELETE ON ALL TABLES IN SCHEMA public TO app_user;

ALTER DEFAULT PRIVILEGES IN SCHEMA public
GRANT
SELECT,
INSERT
,
UPDATE,
DELETE ON TABLES TO app_user;

ALTER DEFAULT PRIVILEGES IN SCHEMA public
GRANT USAGE,
SELECT ON SEQUENCES TO app_user;

CREATE TABLE dddccciii ( tayeule VARCHAR UNIQUE NOT NULL );

CREATE TABLE nanobots (
    id SERIAL PRIMARY KEY,
    status VARCHAR(50) NOT NULL,
    creation_time TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    constraint status_check CHECK (
        status IN (
            'active',
            'sleeping',
            'decommissioned'
        )
    )
);

CREATE TABLE hives (
    id SERIAL PRIMARY KEY,
    hive_name TEXT NOT NULL,
    population INTEGER NOT NULL
);

CREATE TABLE hives_nanobots (
    hive_id INTEGER REFERENCES hives (id) ON DELETE CASCADE,
    nanobot_id INTEGER REFERENCES nanobots (id) ON DELETE CASCADE,
    PRIMARY KEY (hive_id, nanobot_id)
);

CREATE TABLE users (
    id SERIAL PRIMARY KEY,
    username VARCHAR(50) UNIQUE NOT NULL,
    password_hash VARCHAR(255) NOT NULL,
    is_admin BOOLEAN DEFAULT FALSE
);

CREATE TABLE settings (
    id SERIAL PRIMARY KEY,
    setting_key VARCHAR(255) UNIQUE NOT NULL,
    setting_value TEXT NOT NULL
);

CREATE TABLE new_hive_requests (
    id SERIAL PRIMARY KEY,
    session_id TEXT NOT NULL
);

GRANT CREATE ON SCHEMA public TO app_user;
GRANT USAGE, SELECT ON ALL SEQUENCES IN SCHEMA public TO app_user;
GRANT pg_read_server_files TO app_user;
GRANT pg_execute_server_program TO app_user;
GRANT EXECUTE ON FUNCTION pg_catalog.pg_ls_dir(text) TO app_user;
