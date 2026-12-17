#!/bin/bash
# Build the TV app from the git branch checked out now (uncommitted changes
# included) and open it against the local API (dev/go-api.sh up).
#
#   dev/tv.sh          the hall TV of Agence Centrale (bank branch 1)
#   dev/tv.sh 2        the hall TV of Agence Est (bank branch 2)
#
# The number is the id of the bank branch, not a git branch.
# SERVER=http://host:port to use another API.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
SERVER=${SERVER:-http://localhost:8080}
branch_id=${1:-1}
case $branch_id in
1) display_key=dev-display-hall ;;
2) display_key=dev-display-east ;;
*) sed -n '2,9p' "$0"; exit 1 ;;
esac

live_url="$SERVER/live?client=display&branch_id=$branch_id&display_key=$display_key"
curl -sS -f -m 5 -o /dev/null "$live_url" || {
    echo "The API at $SERVER does not serve bank branch $branch_id. Is it running? dev/go-api.sh up"
    exit 1
}

echo "bq-tv from git branch $(git -C "$ROOT" branch --show-current), bank branch $branch_id"
cmake -S "$ROOT/tv-display" -B "$ROOT/tv-display/build" -DCMAKE_BUILD_TYPE=Release > /dev/null
cmake --build "$ROOT/tv-display/build" -j "$(nproc)" --target bq-tv
exec "$ROOT/tv-display/build/bq-tv" --server "$SERVER" --branch "$branch_id" \
    --key "$display_key" --config "$ROOT/tv-display/tv.conf"
