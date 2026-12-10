#!/usr/bin/env bash
# Run as root inside the disposable Linux build container.
set -euo pipefail

host_test=${1:?Usage: live-ssh.sh path/to/host-test}
work=$(mktemp -d)
account=palmssh$$
port=14229
created_user=
sshd_pid=
cleanup() {
    local status=$?
    if [[ -n $sshd_pid ]]; then
        kill "$sshd_pid" 2>/dev/null || true
        wait "$sshd_pid" 2>/dev/null || true
    fi
    if (( status != 0 )) && [[ -f $work/sshd.log ]]; then
        cat "$work/sshd.log" >&2
    fi
    rm -rf "$work"
    # The client can finish just before sshd's last session child exits.
    if [[ -n $created_user ]]; then userdel --force "$account"; fi
}
trap cleanup EXIT
trap 'exit 1' HUP INT TERM

umask 077
useradd --no-create-home --home-dir "$work/home" --shell /bin/sh "$account"
created_user=1
password=$(python3 -c 'import secrets; print(secrets.token_hex(16))')
printf '%s:%s\n' "$account" "$password" | chpasswd
ssh-keygen -q -t ed25519 -N '' -f "$work/host_key"
ssh-keygen -q -t ed25519 -N 'fixture-key-pass' -f "$work/client_key"
chmod 711 "$work"
install -d -m 700 -o "$account" "$work/home"
install -m 600 -o "$account" "$work/client_key.pub" "$work/home/authorized_keys"
install -d -m 755 /run/sshd

cat > "$work/sshd_config" <<EOF
ListenAddress 127.0.0.1
Port $port
PidFile "$work/sshd.pid"
HostKey "$work/host_key"
AllowUsers $account
AuthorizedKeysFile authorized_keys
PasswordAuthentication yes
PubkeyAuthentication yes
UsePAM no
RekeyLimit 64K
EOF
/usr/sbin/sshd -D -e -f "$work/sshd_config" > "$work/sshd.log" 2>&1 &
sshd_pid=$!
for (( i=0; i<50; i++ )); do
    [[ -s $work/sshd.pid ]] && break
    kill -0 "$sshd_pid" || exit 1
    sleep 0.1
done
[[ -s $work/sshd.pid ]] || { echo 'Timed out starting sshd' >&2; exit 1; }

echo 'Testing password authentication'
"$host_test" shell "$port" "$account" - "$password"
echo 'Testing encrypted Ed25519 key authentication'
"$host_test" shell "$port" "$account" "$work/client_key" fixture-key-pass
