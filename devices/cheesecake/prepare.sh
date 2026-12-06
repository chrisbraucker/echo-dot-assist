#!/system/bin/sh
B=/data/local/hassmic
STATE=$B/state
WIFI=$B/wifi
LOG=$B/boot.log

say() { echo "boot+$(cut -d' ' -f1 /proc/uptime) prepare: $*" >> "$LOG"; }
fail() { say "!! $*"; setprop hassmic.debug.stock 1; exit 1; }

[ ! -L "$B" ] || fail "$B is a symlink"
mkdir -p "$B/ota" "$STATE" "$WIFI" || fail "cannot create state directories"
chown 0:0 "$B" "$B/ota" "$WIFI" && chmod 755 "$B" "$B/ota" "$WIFI" || fail "cannot secure root directories"
chown puffin:aipc "$STATE" && chmod 700 "$STATE" || fail "cannot secure Hassmic state"
links=$(find "$STATE" -type l -prune -o -type f -exec sh -c 'set -- $(ls -ld "$1" 2>/dev/null); [ "$2" = 1 ] || echo unsafe' sh {} \;) || fail "cannot inspect Hassmic state"
[ -z "$links" ] || fail "refusing state ownership change because a regular file has multiple hard links"
find "$STATE" -type l -prune -o -exec chown puffin:aipc {} \; || fail "cannot assign Hassmic state ownership"
find "$STATE" -type l -prune -o -exec chcon u:object_r:system_data_file:s0 {} \; || fail "cannot normalize Hassmic state labels"

if [ ! -f "$B/cannoli-initialized" ]; then
    [ -f "$B/hassmic.conf" ] || printf 'ARGS=""\n' > "$B/hassmic.conf" || fail "cannot create Hassmic config"
    chmod 600 "$B/hassmic.conf" && touch "$B/cannoli-initialized" || fail "cannot secure first-boot state"
fi

if [ ! -f "$B/hassmic.conf" ] || [ -L "$B/hassmic.conf" ]; then
    setprop hassmic.debug.stock 1 || fail "cannot restore stock startup"
    say "Hassmic disabled by missing config; stock services enabled"
    exit 0
fi
sh -n "$B/hassmic.conf" || fail "Hassmic config does not parse"
chown 0:0 "$B/hassmic.conf" && chmod 600 "$B/hassmic.conf" || fail "cannot secure Hassmic config"
mode=$( . "$B/hassmic.conf"; printf '%s' "${MODE:-}" ) || fail "Hassmic config does not parse"

if [ "$mode" = stock-online ]; then
    timeout -k 5 60 sh /hassmic/lockdown.sh ota-only >> "$LOG" 2>&1 || fail "stock-online firewall setup failed"
    setprop hassmic.debug.stock 1 || fail "cannot enable stock services"
else
    timeout -k 5 60 sh /hassmic/lockdown.sh >> "$LOG" 2>&1 || fail "firewall setup failed"
fi

setprop hassmic.storage.ready 1 || fail "cannot signal storage readiness"
