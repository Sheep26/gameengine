#!/usr/bin/bash

get_ini_value() {
    local file="$1"
    local section="$2"
    local key="$3"

    awk -F '=' -v sec="[$section]" -v k="$key" '$0 == sec { in_sec=1; next } /^\[/ { in_sec=0 } in_sec && $1 ~ "^[[:space:]]*" k "[[:space:]]*$" { sub(/^[[:space:]]+/, "", $2); sub(/[[:space:]]+$/, "", $2); print $2; exit }' "$file"
}

APPNAME=$(get_ini_value "project_settings.ini" "global" "appname")

shopt -s globstar
mkdir -p build

rm -f build/$APPNAME

gcc ./**/*.c -L$COREDIR/core -I$COREDIR/include -lcore -lglfw -Wl,-rpath,'$ORIGIN' -o build/$APPNAME

rm -f ./libcore.so
cp $COREDIR/core/libcore.so build

cd shaders
rm *.spv

glslc shader.vert -o vert.spv
glslc shader.frag -o frag.spv
cd ../