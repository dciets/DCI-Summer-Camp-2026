INSERT INTO nanobots (id, status, creation_time)
VALUES
    (nextval('nanobots_id_seq'), 'active', CURRENT_TIMESTAMP - INTERVAL '1 day'),
    (nextval('nanobots_id_seq'), 'active', CURRENT_TIMESTAMP - INTERVAL '1 day'),
    (nextval('nanobots_id_seq'), 'active', CURRENT_TIMESTAMP - INTERVAL '2 days'),
    (nextval('nanobots_id_seq'), 'active', CURRENT_TIMESTAMP - INTERVAL '3 days'),
    (nextval('nanobots_id_seq'), 'active', CURRENT_TIMESTAMP - INTERVAL '3 days'),
    (nextval('nanobots_id_seq'), 'active', CURRENT_TIMESTAMP - INTERVAL '4 days'),
    (nextval('nanobots_id_seq'), 'sleeping', CURRENT_TIMESTAMP - INTERVAL '1 day'),
    (nextval('nanobots_id_seq'), 'sleeping', CURRENT_TIMESTAMP - INTERVAL '2 days'),
    (nextval('nanobots_id_seq'), 'sleeping', CURRENT_TIMESTAMP - INTERVAL '3 days'),
    (nextval('nanobots_id_seq'), 'sleeping', CURRENT_TIMESTAMP - INTERVAL '4 days'),
    (nextval('nanobots_id_seq'), 'sleeping', CURRENT_TIMESTAMP - INTERVAL '6 days'),
    (nextval('nanobots_id_seq'), 'sleeping', CURRENT_TIMESTAMP - INTERVAL '6 days'),
    (nextval('nanobots_id_seq'), 'sleeping', CURRENT_TIMESTAMP - INTERVAL '6 days'),
    (nextval('nanobots_id_seq'), 'sleeping', CURRENT_TIMESTAMP - INTERVAL '7 days'),
    (nextval('nanobots_id_seq'), 'decommissioned', CURRENT_TIMESTAMP - INTERVAL '12 day'); 

INSERT INTO settings (id, setting_key, setting_value)
VALUES
    (nextval('settings_id_seq'), 'in_maintenance', 'false'),
    (nextval('settings_id_seq'), 'hashing_alg', 'sha256'),
    (nextval('settings_id_seq'), 'environement', 'meow'),
    (nextval('settings_id_seq'), 'session_secret', 'secret'),
    (nextval('settings_id_seq'), 'rate_limit', '100'),
    (nextval('settings_id_seq'), 'log_level', 'none'),
    (nextval('settings_id_seq'), 'db.secure', 'true');

INSERT INTO hives
VALUES
    (nextval('hives_id_seq'), 'ALICE', 5),
    (nextval('hives_id_seq'), 'FABRICE', 3),
    (nextval('hives_id_seq'), 'CLAMY', 7);

INSERT INTO hives_nanobots (hive_id, nanobot_id)
VALUES
    (1, 1),
    (1, 2),
    (1, 3),
    (1, 4),
    (1, 5),
    (2, 6),
    (2, 7),
    (2, 8),
    (3, 9),
    (3, 10),
    (3, 11),
    (3, 12),
    (3, 13),
    (3, 14),
    (3, 15);

INSERT INTO users (id, username, password_hash, is_admin)
VALUES
    (nextval('users_id_seq'), 'admin', '8c6976e5b5410415bde908bd4dee15dfb167a9c873fc4bb8a81f6f2ab448a918', FALSE), 
    (nextval('users_id_seq'), 'nanocontrol_user', '82d5955849186bb5382d9cf879788fc055cbae9786a94f010228e51238d8ded5', TRUE),
    (nextval('users_id_seq'), 'guest', '84983c60f7daadc1cb8698621f802c0d9f9a3c3c295c810748fb048115c186ec', FALSE),
    (nextval('users_id_seq'), 'claude_gerard_poitras_tremblay', '69290537883dbd87ed5dc52bef64ee5e1949c285cdd090f08d27ed740715f142', TRUE);
