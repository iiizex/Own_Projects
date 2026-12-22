#!/bin/sh
# Ubuntu/Debian VPS:  sudo sh install_vps.sh   (kay-t7t 3la /opt/7aba/server)
set -e
[ "$(id -u)" = 0 ] || { echo "dir: sudo sh install_vps.sh"; exit 1; }
HERE="$(cd "$(dirname "$0")" && pwd)"
apt-get update -y && apt-get install -y python3
id arena >/dev/null 2>&1 || useradd -r -m -s /usr/sbin/nologin arena
mkdir -p /opt/7aba/server
cp "$HERE/arena_server.py" /opt/7aba/server/
[ -f "$HERE/config.json" ] && cp "$HERE/config.json" /opt/7aba/server/ || true
chown -R arena:arena /opt/7aba
chmod 600 /opt/7aba/server/config.json 2>/dev/null || true
cp "$HERE/arena.service" /etc/systemd/system/arena.service
# firewall dyal Ubuntu (Oracle images): iptables kay-bloki 7878 par défaut
if command -v iptables >/dev/null 2>&1; then
  iptables -C INPUT -p tcp --dport 7878 -j ACCEPT 2>/dev/null || iptables -I INPUT 6 -p tcp --dport 7878 -j ACCEPT
  command -v netfilter-persistent >/dev/null 2>&1 && netfilter-persistent save || true
fi
systemctl daemon-reload
systemctl enable --now arena
sleep 1
systemctl --no-pager status arena | head -12
echo; echo "OK. Logs:  journalctl -u arena -f     |  Test mail:  sudo -u arena python3 /opt/7aba/server/arena_server.py --testmail TON@gmail.com"
