#!/bin/sh
# Copyright (c) Real Time Logic LLC, 2026.
# Run the generator with the xlua installed in this directory.
bindir=$(dirname "$0")
exec "$bindir/xlua" "$bindir/CspMakeGen.lua" "$@"
