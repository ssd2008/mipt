#!/bin/sh
set -eu
cd "$(dirname "$0")"
exec make -s -j4 demo
