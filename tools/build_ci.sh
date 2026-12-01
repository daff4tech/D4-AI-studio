#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
env=${1:?PlatformIO environment required}
mkdir -p artifacts
if pio run -e "$env" >"artifacts/$env-build.log" 2>&1; then
  cat "artifacts/$env-build.log"
  metrics=$(grep -E '^(RAM|Flash):' "artifacts/$env-build.log" | tr '\n' ' ')
  echo "::notice title=Memory $env::$metrics"
else
  cat "artifacts/$env-build.log"
  # Surface diagnostic evidence via the GitHub Checks API as well as the logs.
  # This is useful in environments that cannot fetch the external log CDN.
  python3 - "$env" <<'PY'
import pathlib,sys
name=sys.argv[1]
text='\n'.join(pathlib.Path(f'artifacts/{name}-build.log').read_text().splitlines()[-65:])
text=text.replace('%','%25').replace('\r','%0D').replace('\n','%0A')
print(f'::error title=Build {name} failed::{text}')
PY
  exit 1
fi
