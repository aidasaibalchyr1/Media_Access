BEGIN;

CREATE SCHEMA IF NOT EXISTS mediaaccess;
SET LOCAL search_path TO mediaaccess, pg_catalog;

CREATE TABLE IF NOT EXISTS accounts (
    id smallint PRIMARY KEY CHECK (id > 0),
    login_tag bytea UNIQUE CHECK (octet_length(login_tag) = 32),
    salt bytea NOT NULL CHECK (octet_length(salt) = 16),
    verifier bytea NOT NULL CHECK (octet_length(verifier) = 32),
    payload bytea NOT NULL CHECK (
        (login_tag IS NULL AND octet_length(payload) BETWEEN 30 AND 93) OR
        (login_tag IS NOT NULL AND octet_length(payload) BETWEEN 62 AND 125)
    )
);

CREATE TABLE IF NOT EXISTS media_types (
    id bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    name_tag bytea NOT NULL UNIQUE CHECK (octet_length(name_tag) = 32),
    name_cipher bytea NOT NULL CHECK (octet_length(name_cipher) BETWEEN 29 AND 283)
);

CREATE TABLE IF NOT EXISTS storage_places (
    id bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    name_tag bytea NOT NULL UNIQUE CHECK (octet_length(name_tag) = 32),
    name_cipher bytea NOT NULL CHECK (octet_length(name_cipher) BETWEEN 29 AND 283)
);

CREATE TABLE IF NOT EXISTS media_statuses (
    id bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    name_tag bytea NOT NULL UNIQUE CHECK (octet_length(name_tag) = 32),
    name_cipher bytea NOT NULL CHECK (octet_length(name_cipher) BETWEEN 29 AND 283)
);

CREATE TABLE IF NOT EXISTS cards (
    id bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    number_tag bytea NOT NULL UNIQUE CHECK (octet_length(number_tag) = 32),
    number_cipher bytea NOT NULL CHECK (octet_length(number_cipher) BETWEEN 32 AND 283),
    name_cipher bytea NOT NULL CHECK (octet_length(name_cipher) BETWEEN 29 AND 283),
    date_cipher bytea NOT NULL CHECK (octet_length(date_cipher) = 38),
    level smallint NOT NULL CHECK (level BETWEEN 0 AND 2),
    type_id bigint NOT NULL REFERENCES media_types(id),
    place_id bigint NOT NULL REFERENCES storage_places(id),
    status_id bigint NOT NULL REFERENCES media_statuses(id)
);

CREATE INDEX IF NOT EXISTS cards_type_level ON cards (type_id, level);

CREATE TABLE IF NOT EXISTS saved_selection (
    id smallint PRIMARY KEY CHECK (id = 1)
);

CREATE TABLE IF NOT EXISTS selection_cards (
    id bigint PRIMARY KEY,
    selection_id smallint NOT NULL DEFAULT 1 REFERENCES saved_selection(id),
    number_tag bytea NOT NULL UNIQUE CHECK (octet_length(number_tag) = 32),
    number_cipher bytea NOT NULL CHECK (octet_length(number_cipher) BETWEEN 32 AND 283),
    name_cipher bytea NOT NULL CHECK (octet_length(name_cipher) BETWEEN 29 AND 283),
    date_cipher bytea NOT NULL CHECK (octet_length(date_cipher) = 38),
    level smallint NOT NULL CHECK (level BETWEEN 0 AND 2),
    type_id bigint NOT NULL REFERENCES media_types(id),
    place_id bigint NOT NULL REFERENCES storage_places(id),
    status_id bigint NOT NULL REFERENCES media_statuses(id)
);

CREATE OR REPLACE VIEW card_details AS
SELECT c.snapshot, c.id, c.level, c.type_id, c.place_id, c.status_id,
       c.number_tag,
       encode(c.number_cipher, 'hex') AS number_cipher,
       encode(c.name_cipher, 'hex') AS name_cipher,
       encode(c.date_cipher, 'hex') AS date_cipher,
       encode(t.name_tag, 'hex') AS type_tag,
       encode(t.name_cipher, 'hex') AS type_cipher,
       encode(p.name_tag, 'hex') AS place_tag,
       encode(p.name_cipher, 'hex') AS place_cipher,
       encode(s.name_tag, 'hex') AS status_tag,
       encode(s.name_cipher, 'hex') AS status_cipher
FROM (
    SELECT false AS snapshot, id, number_tag, number_cipher, name_cipher, date_cipher,
           level, type_id, place_id, status_id FROM cards
    UNION ALL
    SELECT true AS snapshot, id, number_tag, number_cipher, name_cipher, date_cipher,
           level, type_id, place_id, status_id FROM selection_cards
) AS c
JOIN media_types t ON t.id = c.type_id
JOIN storage_places p ON p.id = c.place_id
JOIN media_statuses s ON s.id = c.status_id;

REVOKE ALL ON SCHEMA mediaaccess FROM PUBLIC;
REVOKE ALL ON ALL TABLES IN SCHEMA mediaaccess FROM PUBLIC;
GRANT USAGE ON SCHEMA mediaaccess TO mediaaccess;
GRANT SELECT, INSERT ON accounts TO mediaaccess;
GRANT UPDATE (login_tag, salt, verifier, payload) ON accounts TO mediaaccess;
GRANT SELECT, INSERT ON media_types, storage_places, media_statuses TO mediaaccess;
GRANT UPDATE (name_tag) ON media_types, storage_places, media_statuses TO mediaaccess;
GRANT SELECT, INSERT, UPDATE, DELETE ON cards TO mediaaccess;
GRANT SELECT, INSERT ON saved_selection TO mediaaccess;
GRANT UPDATE (id) ON saved_selection TO mediaaccess;
GRANT SELECT, INSERT, DELETE ON selection_cards TO mediaaccess;
GRANT SELECT ON card_details TO mediaaccess;
GRANT USAGE ON ALL SEQUENCES IN SCHEMA mediaaccess TO mediaaccess;

COMMIT;
