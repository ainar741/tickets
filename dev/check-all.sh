#!/bin/bash
# Every automated test of the repo:
#
#   go      vet + build of the Go API
#   admin   type check, unit tests, offline build + size budget, Playwright e2e
#   tv      build of bq-tv, unit tests (ctest)
#   kiosk   build of ticket-reservation (wizard + kiosk), unit tests (ctest)
#
#   dev/check-all.sh                 all four
#   dev/check-all.sh admin tv        only those parts
#   E2E='us0[4-9] us1' dev/check-all.sh admin    only the e2e specs whose file names match
#
# The e2e tests run against the Go API on :8080: start it first (dev/go-api.sh up).
# They put its database back to the demo data. To keep yours, run another API and
# name it: BQ_API_URL=http://127.0.0.1:8090 dev/check-all.sh (with no dev server on :5173).
# The shared look rules (qt-look, tst_look) are tested with the TV and the kiosk.
# Needs: Go, node >= 22 with `npm install` done in admin/, Playwright's chromium,
# cmake + Qt 6 for the TV and the kiosk (see tv-display/README.md and
# apps/ticket-reservation/README.md).
set -u
ROOT=$(cd "$(dirname "$0")/.." && pwd)
PARTS=${*:-go admin tv kiosk}
results=()
fail=0

step() { # name, command...
    local name=$1; shift
    echo; echo "=== $name"
    if "$@"; then results+=("ok    $name"); else results+=("FAIL  $name"); fail=1; fi
}

for part in $PARTS; do
    case $part in
    go)
        step "go: vet" go -C "$ROOT/golang" vet ./...
        step "go: build" go -C "$ROOT/golang" build ./... ;;
    admin)
        step "admin: type check" bash -c "cd '$ROOT/admin' && npm run --silent check"
        step "admin: unit tests" bash -c "cd '$ROOT/admin' && npm test --silent"
        step "admin: build + size" bash -c "cd '$ROOT/admin' && npm run --silent build:check"
        # shellcheck disable=SC2086
        step "admin: e2e ${E2E:-(all)}" bash -c "curl -sf -o /dev/null '${BQ_API_URL:-http://127.0.0.1:8080}/health' || { echo 'start the Go API first: dev/go-api.sh up'; exit 1; }; cd '$ROOT/admin' && npx playwright test ${E2E:-}" ;;
    tv)
        step "tv: build" bash -c "cmake -S '$ROOT/tv-display' -B '$ROOT/tv-display/build' -DCMAKE_BUILD_TYPE=Release > /dev/null && cmake --build '$ROOT/tv-display/build' -j"
        step "tv: unit tests" bash -c "QT_QPA_PLATFORM=offscreen ctest --test-dir '$ROOT/tv-display/build' --output-on-failure" ;;
    kiosk)
        k=$ROOT/apps/ticket-reservation
        step "kiosk: build" bash -c "cmake -S '$k' -B '$k/build' -DCMAKE_BUILD_TYPE=Release > /dev/null && cmake --build '$k/build' -j"
        step "kiosk: unit tests" bash -c "QT_QPA_PLATFORM=offscreen ctest --test-dir '$k/build' --output-on-failure" ;;
    *) sed -n '2,19p' "$0"; exit 2 ;;
    esac
done

echo; echo "=== summary"
printf '  %s\n' "${results[@]}"
exit $fail
