#!/bin/sh
set -eu

project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$project_dir"
exec ./build/8080-computer --altair-cpm altsw/altcpm.dsk
