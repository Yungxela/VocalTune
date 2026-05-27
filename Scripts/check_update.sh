#!/bin/bash
# VocalTune Update Checker
# Checks GitHub releases for newer versions

REPO="Yungxela/VocalTune"
CURRENT_VERSION=$(cat "$(dirname "$0")/../VERSION" 2>/dev/null || echo "0.0.0")

echo "VocalTune Update Checker"
echo "Current version: $CURRENT_VERSION"
echo "Checking for updates..."

LATEST=$(curl -s "https://api.github.com/repos/$REPO/releases/latest" 2>/dev/null)
if [ $? -ne 0 ]; then
    echo "  Failed to check for updates (no internet?)"
    exit 1
fi

TAG=$(echo "$LATEST" | python3 -c "import sys,json; print(json.load(sys.stdin).get('tag_name',''))" 2>/dev/null)
DOWNLOAD_URL=$(echo "$LATEST" | python3 -c "import sys,json; assets=json.load(sys.stdin).get('assets',[]); print(assets[0].get('browser_download_url','') if assets else '')" 2>/dev/null)
NOTES=$(echo "$LATEST" | python3 -c "import sys,json; print(json.load(sys.stdin).get('body','')[:500] if json.load(sys.stdin).get('body') else 'No release notes')" 2>/dev/null)

if [ -z "$TAG" ]; then
    echo "  No releases found on GitHub."
    exit 0
fi

LATEST_VERSION=$(echo "$TAG" | sed 's/^v//')

echo "  Latest: $TAG"

if [ "$LATEST_VERSION" != "$CURRENT_VERSION" ]; then
    echo ""
    echo "  >>> UPDATE AVAILABLE: v$CURRENT_VERSION -> v$LATEST_VERSION <<<"
    echo ""
    echo "  Release notes:"
    echo "  $NOTES" | while IFS= read -r line; do echo "    $line"; done
    echo ""
    if [ -n "$DOWNLOAD_URL" ]; then
        echo "  Download: $DOWNLOAD_URL"
    fi
    echo ""
    echo "  To update, download the latest DMG from GitHub and run the installer."
else
    echo "  You're up to date!"
fi
