#!/bin/sh
set -eu

export PATH="/usr/lib/postgresql/15/bin:$PATH"

: "${POSTGRES_USER:=admin}"
: "${POSTGRES_PASSWORD:=admin}"
: "${DB_NAME:=app_db}"
: "${POSTGRES_DB:=$DB_NAME}"
: "${PGDATA:=/var/lib/postgresql/data}"

export POSTGRES_USER POSTGRES_PASSWORD POSTGRES_DB PGDATA
postgres_start_options="-c listen_addresses=127.0.0.1"
server_path_file="/app/.application_server_path"
postgres_started_for_init=0

mkdir -p "$PGDATA" /var/run/postgresql
chown -R postgres:postgres "$PGDATA" /var/run/postgresql
chmod 3775 /var/run/postgresql

if [ ! -s "$PGDATA/PG_VERSION" ]; then
    password_file="$(mktemp)"
    printf '%s\n' "$POSTGRES_PASSWORD" > "$password_file"
    chown postgres:postgres "$password_file"
    chmod 600 "$password_file"

    runuser -u postgres -- initdb \
        -D "$PGDATA" \
        --username="$POSTGRES_USER" \
        --pwfile="$password_file" \
        --auth-local=trust \
        --auth-host=scram-sha-256
    rm -f "$password_file"

    printf "\nlisten_addresses = '127.0.0.1'\n" >> "$PGDATA/postgresql.conf"
    printf "host all all 127.0.0.1/32 scram-sha-256\n" >> "$PGDATA/pg_hba.conf"

    runuser -u postgres -- pg_ctl -D "$PGDATA" -o "$postgres_start_options" -w start
    postgres_started_for_init=1

    if [ "$POSTGRES_DB" != "postgres" ]; then
        createdb -U "$POSTGRES_USER" "$POSTGRES_DB"
    fi

    for init_file in /docker-entrypoint-initdb.d/*; do
        [ -e "$init_file" ] || continue
        case "$init_file" in
            *.sh)
                sh "$init_file"
                ;;
            *.sql)
                psql -v ON_ERROR_STOP=1 -U "$POSTGRES_USER" -d "$POSTGRES_DB" -f "$init_file"
                ;;
        esac
    done
fi

if [ "$postgres_started_for_init" -eq 1 ]; then
    runuser -u postgres -- pg_ctl -D "$PGDATA" -m fast -w stop
fi

if [ -s "$server_path_file" ]; then
    APP_SERVER_SCRIPT="$(cat "$server_path_file")"
    if [ ! -f "$APP_SERVER_SCRIPT" ]; then
        echo "Randomized application server is missing: $APP_SERVER_SCRIPT" >&2
        exit 1
    fi
else
    if [ ! -f /app/application_server.py ]; then
        echo "No application server source or randomized copy found" >&2
        exit 1
    fi

    APP_SERVER_SCRIPT="$(mktemp -u /app/.application_server.XXXXXX.py)"
    cp /app/application_server.py "$APP_SERVER_SCRIPT"
    printf '%s\n' "$APP_SERVER_SCRIPT" > "$server_path_file"
fi

chown nobody:postgres "$APP_SERVER_SCRIPT"
chmod 540 "$APP_SERVER_SCRIPT"
chown root:root "$server_path_file"
chmod 600 "$server_path_file"
rm -f /app/application_server.py

export APP_SERVER_SCRIPT

exec "$@"
