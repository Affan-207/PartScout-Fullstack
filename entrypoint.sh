#!/bin/sh
set -eu

mkdir -p /app/data

for seed_file in /app/seed_data/*.bin; do
    [ -f "$seed_file" ] || continue
    data_file="/app/data/${seed_file##*/}"
    if [ ! -e "$data_file" ]; then
        cp "$seed_file" "$data_file"
    fi
done

if [ ! -e /app/data/leaked_passwords.txt ] &&
   [ -f /app/seed_data/leaked_passwords.txt ]; then
    cp /app/seed_data/leaked_passwords.txt /app/data/leaked_passwords.txt
fi

exec /app/PartScoutServer "$@"
