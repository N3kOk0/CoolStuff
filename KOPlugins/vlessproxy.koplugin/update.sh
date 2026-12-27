#!/bin/sh
# 拉取订阅 -> 只取「新加坡高速03」Reality 节点 -> 生成最小 config.json
# 不负责启动/停止 xray，启停由插件（或你自己）控制
DIR=$(dirname "$0")
# 订阅地址不写在脚本里：优先读环境变量 VLESS_SUB_URL，否则读插件目录下的 sub_url.txt
SUB_URL="${VLESS_SUB_URL:-}"
if [ -z "$SUB_URL" ] && [ -f "$DIR/sub_url.txt" ]; then
  SUB_URL=$(head -n1 "$DIR/sub_url.txt" | tr -d '\r\n')
fi
if [ -z "$SUB_URL" ]; then
  echo "缺少订阅地址：请把订阅链接写入 $DIR/sub_url.txt，或设置环境变量 VLESS_SUB_URL" >&2
  exit 1
fi
TMP=$DIR/sub.txt

if command -v curl >/dev/null 2>&1; then
  curl -fsSL --max-time 30 -A "v2rayN/6.0" -o "$TMP" "$SUB_URL" || exit 1
else
  wget -q -T 30 -O "$TMP" "$SUB_URL" || exit 1
fi

if grep -q '^vless://' "$TMP"; then
  cp "$TMP" "$TMP.dec"
else
  tr -d '\r\n ' < "$TMP" | base64 -d > "$TMP.dec" 2>/dev/null || exit 1
fi

# 节点名在订阅里是 URL 编码的：%E6%96%B0%E5%8A%A0%E5%9D%A1%E9%AB%98%E9%80%9F03 = 新加坡高速03
LINK=$(grep '^vless://' "$TMP.dec" | grep 'security=reality' | grep '%E6%96%B0%E5%8A%A0%E5%9D%A1%E9%AB%98%E9%80%9F03' | head -n1)
[ -n "$LINK" ] || { echo "订阅里没找到 新加坡高速03（Reality）节点"; exit 1; }

BODY=${LINK#vless://}
UUID=${BODY%%@*}
REST=${BODY#*@}
HOST=${REST%%[:?]*}
PORT=$(echo "$REST" | sed 's/^[^:]*:\([0-9]*\).*/\1/')
QUERY=$(echo "$REST" | sed 's/^[^?]*?//; s/#.*//')
p() { echo "$QUERY" | tr '&' '\n' | sed -n "s/^$1=//p" | head -n1; }
SNI=$(p sni); PBK=$(p pbk); SID=$(p sid); FP=$(p fp); SPX=$(p spx); FLOW=$(p flow)
SNI=$(echo "$SNI" | sed 's/%2F/\//g; s/%3A/:/g')
SPX=$(echo "${SPX:-/}" | sed 's/%2F/\//g')
FLOW=${FLOW:-xtls-rprx-vision}

cat > "$DIR/config.json" <<EOF
{
  "log": { "loglevel": "warning" },
  "inbounds": [
    { "listen": "127.0.0.1", "port": 1080, "protocol": "socks", "settings": { "udp": true } },
    { "listen": "127.0.0.1", "port": 12345, "protocol": "dokodemo-door",
      "settings": { "network": "tcp", "followRedirect": true },
      "sniffing": { "enabled": true, "destOverride": ["http", "tls"] } }
  ],
  "outbounds": [
    {
      "protocol": "vless",
      "settings": {
        "vnext": [{ "address": "$HOST", "port": $PORT,
          "users": [{ "id": "$UUID", "flow": "$FLOW", "encryption": "none" }] }]
      },
      "streamSettings": {
        "network": "tcp", "security": "reality",
        "realitySettings": { "serverName": "$SNI", "fingerprint": "${FP:-ios}",
          "publicKey": "$PBK", "shortId": "$SID", "spiderX": "$SPX" }
      }
    }
  ]
}
EOF

echo "已更新：$HOST:$PORT  SNI=$SNI"