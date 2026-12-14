#!/usr/bin/env bash
(
    set -euo pipefail
    export MEDIAACCESS_ROLE_PASSWORD
    MEDIAACCESS_ROLE_PASSWORD=$(cat /run/secrets/app-password)
    psql --set ON_ERROR_STOP=1 --username "$POSTGRES_USER" --dbname "$POSTGRES_DB" <<'SQL'
\getenv app_password MEDIAACCESS_ROLE_PASSWORD
CREATE ROLE mediaaccess LOGIN PASSWORD :'app_password';
REVOKE ALL ON DATABASE mediaaccess FROM PUBLIC;
GRANT CONNECT ON DATABASE mediaaccess TO mediaaccess;
SQL
)
