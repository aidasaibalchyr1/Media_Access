BEGIN;
SET LOCAL search_path TO mediaaccess, pg_catalog;
-- Расширение старой схемы без удаления карточек и учётной записи.
DO $$
BEGIN
    IF NOT EXISTS (
        SELECT 1 FROM information_schema.columns
        WHERE table_schema = 'mediaaccess' AND table_name = 'accounts'
          AND column_name = 'login_tag'
    ) THEN
        ALTER TABLE accounts DROP CONSTRAINT accounts_id_check;
        ALTER TABLE accounts DROP CONSTRAINT accounts_payload_check;
        ALTER TABLE accounts ADD COLUMN login_tag bytea UNIQUE CHECK (octet_length(login_tag) = 32);
        ALTER TABLE accounts ADD CHECK (id > 0);
        ALTER TABLE accounts ADD CHECK (
            (login_tag IS NULL AND octet_length(payload) BETWEEN 30 AND 93) OR
            (login_tag IS NOT NULL AND octet_length(payload) BETWEEN 62 AND 125)
        );
    END IF;
END $$;
GRANT UPDATE (login_tag, salt, verifier, payload) ON accounts TO mediaaccess;
COMMIT;
