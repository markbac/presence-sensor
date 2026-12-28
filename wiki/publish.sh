#!/usr/bin/env bash
# Builds the wiki and publishes it, with the settings page, on the gh-pages branch.
# The build stops on a broken link, or on a diagram that cannot be drawn.
set -euo pipefail
cd "$(dirname "$0")/.."
if [ -n "$(git status --porcelain)" ]; then echo "Commit your changes first."; exit 1; fi
git fetch origin gh-pages:gh-pages
python -m mkdocs gh-deploy -f wiki/mkdocs.yml -m "Wiki from {sha}"
