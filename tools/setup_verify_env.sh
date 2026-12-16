#!/bin/sh
# Used by the CI container and tools/verify.Dockerfile.
set -eu
export DEBIAN_FRONTEND=noninteractive
# A mirror can remove a package version between index refresh and download.
for attempt in 1 2 3; do
  if apt-get -o Acquire::http::No-Cache=true update -qq --error-on=any &&
     apt-get -o Acquire::http::No-Cache=true install -y --no-install-recommends ca-certificates git make g++ python3 python3-venv; then
    break
  else
    status=$?
  fi
  if [ "$attempt" -eq 3 ]; then
    exit "$status"
  fi
  echo "APT setup attempt $attempt failed. Refreshing package lists and retrying." >&2
  sleep "$((attempt * 10))"
done
python3 -m venv /opt/verify
/opt/verify/bin/python -m pip install -r "${1:-requirements-verify.txt}"
