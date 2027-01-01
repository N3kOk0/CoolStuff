#!/bin/sh
# Kindle 篡改猴式用户脚本注入 demo
# 用法：
#   start.sh            远程页面（默认 https://example.com/）
#   start.sh --local    本地测试页（file:///tmp/ut-demo/demo.html）
#   start.sh --file     读取扩展目录 url.txt 第一行作为 URL
#   start.sh --stop     停止并清理
# 也可传 URL：start.sh "https://example.com/"

DIR=$(cd "$(dirname "$0")/.." && pwd)
MODE="${1:-remote}"

if [ "$MODE" = "--stop" ] || [ "$MODE" = "stop" ]; then
  killall userscript-host winfit exitd 2>/dev/null
  killall kindle_browser 2>/dev/null
  sleep 1
  killall -9 userscript-host winfit exitd kindle_browser 2>/dev/null
  umount /tmp/chroot/tmp/oldchromium 2>/dev/null
  rm -rf /tmp/chroot/tmp/ut-demo
  exit 0
fi

# 没有 X 时兜底拉起（和 gtkmztheme 扩展一致；老机型 X 常驻）
if [ ! -e /tmp/.X11-unix/X0 ]; then
  /etc/upstart/makexconfig >/dev/null 2>&1
  start x >/dev/null 2>&1
  sleep 2
fi

# 等系统把 /chroot 准备好
i=0
while [ ! -d /tmp/chroot/usr/bin/chromium/bin ] && [ $i -lt 20 ]; do
  sleep 1
  i=$((i+1))
done
[ -d /tmp/chroot/tmp ] || mkdir -p /tmp/chroot/tmp

# 停掉上一次的 demo / 旧浏览器单实例（kindle_browser 是全局单实例）
killall userscript-host winfit exitd 2>/dev/null
killall kindle_browser 2>/dev/null
sleep 1
killall -9 userscript-host winfit exitd kindle_browser 2>/dev/null
umount /tmp/chroot/tmp/oldchromium 2>/dev/null

RUN=/tmp/chroot/tmp/ut-demo
OLD=/tmp/chroot/tmp/oldchromium
rm -rf "$RUN"
mkdir -p "$RUN/cfg" "$RUN/profile" "$RUN/cache" "$OLD"
chmod 0777 "$RUN" "$RUN/cfg" "$RUN/profile" "$RUN/cache"

# 可执行文件必须先落到 chroot 里的 tmpfs（/mnt/us 是 noexec）
cp "$DIR/bin/chromewrap" "$DIR/bin/userscript-host" "$DIR/bin/winfit" "$DIR/bin/exitd" \
   "$DIR/bin/libkcx11mode.so" "$DIR/bin/user.js" "$DIR/bin/demo.html" "$RUN/" || exit 1
chmod 0755 "$RUN/chromewrap" "$RUN/userscript-host" "$RUN/winfit" "$RUN/exitd" "$RUN/libkcx11mode.so"
chmod 0644 "$RUN/user.js" "$RUN/demo.html"

if ! mount -t squashfs -o loop,ro "$DIR/bin/chromium-5183.sqsh" "$OLD"; then
  echo "mount old chromium failed" > "$RUN/error.log"
  exit 1
fi

URL=https://example.com/
case "$MODE" in
  remote|--remote) URL=https://example.com/ ;;
  local|--local)   URL=file:///tmp/ut-demo/demo.html ;;
  file|--file)
    if [ -s "$DIR/url.txt" ]; then
      URL=$(head -n 1 "$DIR/url.txt" | tr -d '\r')
    fi
    ;;
  http://*|https://*|file://*) URL="$MODE" ;;
esac
echo "$URL" > "$RUN/url.txt"

# 1) 启动自带的旧版 Chromium（只在 chroot 的 /tmp/oldchromium 下，不改系统 /usr/bin/chromium）
env -u LD_LIBRARY_PATH \
    XDG_CONFIG_HOME=/tmp/ut-demo/cfg \
    LD_PRELOAD=/tmp/ut-demo/libkcx11mode.so \
    chroot /chroot /tmp/ut-demo/chromewrap \
      --no-zygote --no-sandbox --single-process \
      --skia-resource-cache-limit-mb=32 \
      --disable-gpu --in-process-gpu --disable-gpu-sandbox --disable-gpu-compositing \
      --content-shell-hide-toolbar \
      --force-gpu-mem-available-mb=32 --enable-low-end-device-mode \
      --enable-low-res-tiling --disable-site-isolation-trials --enable-grayscale-mode \
      --force-device-scale-factor=2 \
      --user-data-dir=/tmp/ut-demo/profile \
      --disk-cache-dir=/tmp/ut-demo/cache --disk-cache-size=4194304 \
      --remote-debugging-port=9222 \
      "$URL" >"$RUN/chrome.log" 2>&1 &

# 1.2) 页面里「退出演示」按钮的本地接听器（127.0.0.1:9223）
env -u LD_LIBRARY_PATH "$RUN/exitd" "$DIR/bin/start.sh" 9223 >"$RUN/exitd.log" 2>&1 &

# 1.5) Chromium 的 content_shell 无视 --window-size，用 winfit 拉满整屏
env -u LD_LIBRARY_PATH DISPLAY=:0 "$RUN/winfit" >"$RUN/winfit.log" 2>&1 &

# 2) 等 Chromium 的 DevTools 起来，注册用户脚本并 reload 当前页面，之后保持连接
env -u LD_LIBRARY_PATH \
    chroot /chroot /tmp/ut-demo/userscript-host 9222 /tmp/ut-demo/user.js \
    >"$RUN/host.log" 2>&1 &

exit 0
