#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

umask 077
secret_dir="$HOME/.config/mediaaccess-docker"
data_dir="${XDG_DATA_HOME:-$HOME/.local/share}/mediaaccess-docker"
mkdir -p "$secret_dir" "$data_dir"
chmod 700 "$secret_dir" "$data_dir"
display_key=$(mktemp)
backup_tmp=""
trap 'rm -f -- "$display_key"; if [[ -n "$backup_tmp" ]]; then rm -f -- "$backup_tmp"; fi' EXIT

compose() {
    sudo env "APP_UID=$(id -u)" "APP_GID=$(id -g)" "DISPLAY=${DISPLAY:-}" \
        "MEDIAACCESS_XAUTH=$display_key" "MEDIAACCESS_SECRET_DIR=$secret_dir" "MEDIAACCESS_DATA_DIR=$data_dir" \
        docker compose -p mediaaccess-pg "$@"
}

if [[ "${1:-}" == stop ]]; then
    compose down
    exit
fi

if [[ "${1:-}" == backup ]]; then
    if [[ ! -s "$secret_dir/admin-password" || ! -s "$secret_dir/app-password" ]]; then
        printf '%s\n' 'Сначала запустите MediaAccess и настройте базу.' >&2
        exit 1
    fi
    backup_dir="$data_dir/backups"
    mkdir -p "$backup_dir"
    chmod 700 "$backup_dir"
    backup_tmp=$(mktemp "$backup_dir/mediaaccess-$(date +%Y%m%d-%H%M%S)-XXXXXX.tmp")
    backup_file="${backup_tmp%.tmp}.dump"
    if compose exec -T db pg_dump -U postgres -Fc mediaaccess > "$backup_tmp" &&
        [[ -s "$backup_tmp" ]] &&
        compose exec -T db pg_restore --list < "$backup_tmp" > /dev/null; then
        mv -- "$backup_tmp" "$backup_file"
        printf 'Резервная копия сохранена: %s\n' "$backup_file"
    else
        printf '%s\n' 'Не удалось создать резервную копию. Убедитесь, что база запущена.' >&2
        exit 1
    fi
    exit
fi

if [[ -z "${DISPLAY:-}" || ! -d /tmp/.X11-unix ]]; then
    printf '%s\n' 'Откройте терминал в графическом сеансе Ubuntu.' >&2
    exit 1
fi

if ! command -v xauth >/dev/null || ! command -v openssl >/dev/null; then
    printf '%s\n' 'Установите xauth и openssl командой sudo apt install xauth openssl.' >&2
    exit 1
fi

for name in admin-password app-password; do
    if [[ ! -s "$secret_dir/$name" ]]; then
        openssl rand -hex 32 > "$secret_dir/$name"
    fi
done
chmod 644 "$secret_dir/app-password"

xauth nlist "$DISPLAY" | sed 's/^..../ffff/' | xauth -f "$display_key" nmerge -
if [[ ! -s "$display_key" ]]; then
    printf '%s\n' 'Не удалось получить разрешение на подключение к экрану Ubuntu.' >&2
    exit 1
fi

compose build app
compose up -d --wait db
compose exec -T db psql -U postgres -d mediaaccess -v ON_ERROR_STOP=1 < db/migrate-accounts.sql
compose run --rm --no-deps app
