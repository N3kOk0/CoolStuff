Kindle 篡改猴式用户脚本注入测试（PW5 / 5.18.5.0.1）
====================================================

安装
----
把 zip 解压到 /mnt/us/extensions/，得到目录：

  /mnt/us/extensions/userscript-demo/
    config.xml  menu.json
    bin/start.sh
    bin/chromium-5183.sqsh   自带旧版 Chromium（5.18.3，36MB）
    bin/chromewrap           静态启动器
    bin/userscript-host      CDP 注入客户端（ARM）
    bin/libkcx11mode.so      X11 override_redirect 补丁
    bin/user.js              测试用户脚本
    bin/demo.html            本地测试页

从 KUAL 菜单「Kindle 用户脚本注入测试」启动。

退出：页面顶部黑色横幅的右侧有「退出演示」按钮，点一下会通过本机
127.0.0.1:9223 的 exitd 执行停止脚本（杀掉 Chromium / 注入客户端 /
winfit 并卸载旧 Chromium 镜像），不需要返回 KUAL 菜单。

测试项
------
1. 「打开本地测试页」：不依赖网络。页面顶部应出现黑底白字
   「用户脚本已注入（document_start）」，页面里那行应显示
   「window.__userscript = tamper-demo → 注入成功」。
2. 「打开远程页面（example.com）」：加载 https://example.com/，
   页面顶部同样出现黑底白字横幅，标题变成「[已注入] Example Domain」。
   如果网络访问不了 example.com，可在扩展目录建 url.txt，第一行写
   完整 URL（例如 https://www.baidu.com/），然后用「使用 url.txt 里的地址」。
3. 也可在 SSH 里直接跑：
   /mnt/us/extensions/userscript-demo/bin/start.sh --local
   /mnt/us/extensions/userscript-demo/bin/start.sh --stop

原理
----
- 用 loop 挂载自带的 5.18.3 chromium.sqsh 到 chroot 内的
  /tmp/oldchromium；旧的 kindle_browser 仍带 DevTools 远程调试，
  不改系统的 /usr/bin/chromium。
- chromewrap 静态启动器在 chroot 内设置旧库路径并直接 exec
  kindle_browser（保证 /proc/self/exe 正确，能找到 icudtl.dat）。
- userscript-host 连 127.0.0.1:9222，调用 Page.enable +
  Page.addScriptToEvaluateOnNewDocument 注册 user.js，然后让当前页
  reload 一次；之后保持 WebSocket 连接，这样后续导航也会注入。
- libkcx11mode.so 让 Chromium 窗口 override_redirect，避免 5.18.5
  的 awesome 给窗口加 Button1 抓取导致触摸冻结。

日志
----
设备 SSH 上看：
  /tmp/chroot/tmp/ut-demo/chrome.log
  /tmp/chroot/tmp/ut-demo/host.log
  /tmp/chroot/tmp/ut-demo/error.log

限制
----
这是验证“旧 Chromium + CDP 页面加载前注入”的 demo，不是完整篡改猴：
- 只支持一个当前页面/一个 user.js，每次切换页面/重启需重新走 start.sh；
- 没有 @match 路由、GM_* API、脚本存储、更新、@require 等；
- 依赖自带旧版 5.18.3 Chromium，仅用于本机测试；窗口尺寸按 PW5
  1236x1648 写死，其他机型可能显示不全。
