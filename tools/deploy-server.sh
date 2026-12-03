#!/usr/bin/env bash
# Put the matchmaking server online at https://brawl.luccie.dev from this machine.
# Uses its own Cloudflare tunnel and user-level services, so other tunnels and
# sites on the domain are not touched. Safe to run again after `make` to update.
#   tools/deploy-server.sh            install / update
#   tools/deploy-server.sh remove     stop and uninstall the services
set -euo pipefail
cd "$(dirname "$0")/.."

HOST=${BRAWL_HOST:-brawl.luccie.dev}
TUNNEL=${BRAWL_TUNNEL:-ironvow-brawl}
PORT=8791
UNITS="$HOME/.config/systemd/user"
DATA="$HOME/.local/share/ironvow-server"

if [ "${1:-}" = remove ]; then
  systemctl --user disable --now ironvow-tunnel ironvow-server || true
  rm -f "$UNITS"/ironvow-{server,tunnel}.service
  systemctl --user daemon-reload
  echo "Services removed. To delete the tunnel too: cloudflared tunnel delete $TUNNEL"
  echo "(and remove the $HOST record in the Cloudflare dashboard)"
  exit 0
fi

make dist/linux/ironvow-server
mkdir -p "$UNITS" "$DATA"
install -m 755 dist/linux/ironvow-server "$DATA/ironvow-server.new"
mv -f "$DATA/ironvow-server.new" "$DATA/ironvow-server"

if [ ! -f "$DATA/tunnel.json" ]; then
  cloudflared tunnel create --credentials-file "$DATA/tunnel.json" "$TUNNEL"
fi
ID=$(python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["TunnelID"])' "$DATA/tunnel.json")
cat > "$DATA/tunnel.yml" <<EOF
tunnel: $ID
credentials-file: $DATA/tunnel.json
ingress:
  - hostname: $HOST
    service: http://127.0.0.1:$PORT
  - service: http_status:404
EOF
# Fails instead of overwriting if the name is already used for something else.
cloudflared tunnel --config "$DATA/tunnel.yml" route dns "$ID" "$HOST"

cat > "$UNITS/ironvow-server.service" <<EOF
[Unit]
Description=Ironvow matchmaking server
[Service]
ExecStart=$DATA/ironvow-server $PORT 127.0.0.1
Restart=always
RestartSec=2
NoNewPrivileges=true
[Install]
WantedBy=default.target
EOF
cat > "$UNITS/ironvow-tunnel.service" <<EOF
[Unit]
Description=Cloudflare tunnel for $HOST
[Service]
ExecStart=$(command -v cloudflared) tunnel --no-autoupdate --config $DATA/tunnel.yml run
Restart=always
RestartSec=5
NoNewPrivileges=true
[Install]
WantedBy=default.target
EOF
systemctl --user daemon-reload
systemctl --user enable ironvow-server ironvow-tunnel
systemctl --user restart ironvow-server ironvow-tunnel
# Keep running while nobody is logged in.
loginctl enable-linger "$USER" || echo "note: run 'sudo loginctl enable-linger $USER' to keep the server up after logout"
echo "Online at https://$HOST (DNS can take a minute the first time)"
