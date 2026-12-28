#!/usr/bin/env bash
# Exports the C4 views for the wiki. Run it after a change to docs/architecture/workspace.dsl.
set -euo pipefail
cd "$(dirname "$0")/.."
out=build/c4
rm -rf "$out"
py-doc c4 export -f dot -o "$out" docs/architecture/workspace.dsl
rm -f wiki/c4/*.dot
for view in "$out"/dot/structurizr-*.dot; do
  name=$(basename "$view" .dot)
  cp "$view" "wiki/c4/${name#structurizr-}.dot"
done
# The wiki build compares this, so that an old drawing cannot be published.
tr -d '\r' < docs/architecture/workspace.dsl | sha256sum | cut -c1-64 > wiki/c4/source.sha256
