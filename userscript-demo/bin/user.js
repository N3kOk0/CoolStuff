// ==UserScript==
// @name         Kindle 篡改猴式注入测试
// @match        *://*/*
// @run-at       document-start
// ==/UserScript==
//
// 这个文件由 userscript-host 读取，注册到
// Page.addScriptToEvaluateOnNewDocument，在目标页面任何脚本之前执行。
window.__userscript = 'tamper-demo';

(function () {
  // 只给顶层页面加横幅，避免 iframe 里重复出现
  if (window.top !== window.self) return;

  function requestExit() {
    // 1) 先 ping 本机 exitd（普通图片 GET，不走 CORS）
    try {
      var img = new Image();
      img.src = 'http://127.0.0.1:9223/exit?' + Date.now();
      img.style.display = 'none';
      (document.documentElement || document.body).appendChild(img);
    } catch (e) {}
    // 2) 如果 https 页面把混合内容图片拦了，退化成顶层跳转到本机 exitd；
    //    顶层导航不受混合内容限制，exitd 收到请求后一样会执行停止脚本。
    setTimeout(function () {
      try { window.location.href = 'http://127.0.0.1:9223/exit?fallback=' + Date.now(); } catch (e) {}
    }, 700);
  }

  function apply() {
    if (document.getElementById('tm-demo-bar')) return;
    var bar = document.createElement('div');
    bar.id = 'tm-demo-bar';
    bar.style.cssText =
      'position:fixed;left:0;right:0;top:0;z-index:2147483647;' +
      'display:flex;align-items:center;justify-content:space-between;' +
      'background:#000;color:#fff;font:bold 20px sans-serif;line-height:1.3;' +
      'padding:10px 12px;text-align:left;box-sizing:border-box;';

    var label = document.createElement('span');
    label.textContent = '用户脚本已注入（document_start）';
    label.style.cssText = 'flex:1;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;';
    bar.appendChild(label);

    var btn = document.createElement('button');
    btn.id = 'tm-demo-exit';
    btn.type = 'button';
    btn.textContent = '退出演示';
    btn.style.cssText =
      'flex:none;margin-left:10px;padding:9px 14px;border:2px solid #fff;' +
      'border-radius:4px;background:#fff;color:#000;font:bold 20px sans-serif;' +
      'line-height:1;cursor:pointer;';
    btn.addEventListener('click', function (ev) {
      ev.preventDefault();
      ev.stopPropagation();
      btn.disabled = true;
      btn.textContent = '退出中…';
      label.textContent = '正在退出演示…';
      requestExit();
    });
    bar.appendChild(btn);

    var root = document.documentElement || document.body;
    root.appendChild(bar);

    // 给页面顶部让出横幅高度，避免盖住原页面标题
    if (document.body && document.body.style) {
      var cur = parseFloat(window.getComputedStyle(document.body).paddingTop) || 0;
      document.body.style.paddingTop = (cur + bar.offsetHeight + 8) + 'px';
    }

    document.title = '[已注入] ' + document.title;

    var check = document.getElementById('page-check');
    if (check) {
      check.textContent =
        '页面脚本加载时看到 window.__userscript = ' +
        (window.__pageSawUser || 'undefined') + ' → 注入成功';
    }
  }
  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', apply);
  } else {
    apply();
  }
})();
