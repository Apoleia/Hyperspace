#!/usr/bin/env bash
set -euo pipefail
# Avoid cmd.exe quoting and MozillaBuild's interactive shell launcher.
cd "$(cygpath -u "$GITHUB_WORKSPACE")"
export MOZILLABUILD="$(cygpath -w /c/mozilla-build)\\"
export PATH="/c/mozilla-build/bin:/c/mozilla-build/python3:/c/mozilla-build/python3/Scripts:$PATH"
echo "HyperSpace build checkout: $(pwd)"
python3 --version
./mach --no-interactive bootstrap --application-choice=browser --no-system-changes --no-agentic-tools
./mach build
