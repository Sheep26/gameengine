#!/usr/bin/bash

get_ini_value() {
    local file="$1"
    local section="$2"
    local key="$3"

    awk -F '=' -v sec="[$section]" -v k="$key" '$0 == sec { in_sec=1; next } /^\[/ { in_sec=0 } in_sec && $1 ~ "^[[:space:]]*" k "[[:space:]]*$" { sub(/^[[:space:]]+/, "", $2); sub(/[[:space:]]+$/, "", $2); print $2; exit }' "$file"
}

PWD=$(pwd)
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

$SCRIPT_DIR/buildcore.sh
cd $(git rev-parse --show-toplevel)/testgame

APPNAME=$(get_ini_value "project_settings.ini" "global" "appname")
$SCRIPT_DIR/compile.sh
build/$APPNAME
cd $PWD