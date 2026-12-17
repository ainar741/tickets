#!/bin/bash
# Build the kiosk app from the git branch checked out now (uncommitted changes
# included) and open it in a window against the local API (dev/go-api.sh up).
#
#   dev/kiosk.sh       the kiosk of Agence Centrale (bank branch 1)
#   dev/kiosk.sh 2     the kiosk of Agence Est (bank branch 2)
#
# The number is the id of the bank branch, not a git branch.
# SERVER=http://host:port to use another API. Printed tickets (ESC/POS bytes) go
# to apps/ticket-reservation/build/dev/ticket-<branch>.bin, or to PRINTER=/dev/...
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
SERVER=${SERVER:-http://localhost:8080}
branch_id=${1:-1}
[[ $branch_id =~ ^[0-9]+$ ]] || { sed -n '2,10p' "$0"; exit 1; }

curl -sS -f -m 5 -o /dev/null "$SERVER/live?client=kiosk&branch_id=$branch_id" || {
    echo "The API at $SERVER does not serve bank branch $branch_id. Is it running? dev/go-api.sh up"
    exit 1
}

app=$ROOT/apps/ticket-reservation
echo "kiosk from git branch $(git -C "$ROOT" branch --show-current), bank branch $branch_id"
cmake -S "$app" -B "$app/build" -DCMAKE_BUILD_TYPE=Release > /dev/null
cmake --build "$app/build" -j "$(nproc)" --target ticket-reservation

# Configuration and saved state of this bank branch, in the (ignored) build folder.
dev_dir=$app/build/dev
mkdir -p "$dev_dir/state-$branch_id"
printf '[kiosk]\nserver=%s\nbranch_id=%s\nprinter=%s\n' \
    "$SERVER" "$branch_id" "${PRINTER:-$dev_dir/ticket-$branch_id.bin}" > "$dev_dir/kiosk-$branch_id.conf"
export BQ_KIOSK_CONFIG=$dev_dir/kiosk-$branch_id.conf BQ_KIOSK_DATA=$dev_dir/state-$branch_id
export BQ_SKIP_WIZARD=1 BQ_WINDOWED=1
exec "$app/build/ticket-reservation"
