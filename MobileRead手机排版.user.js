// ==UserScript==
// @name         MobileRead 手机排版
// @namespace    https://mobileread.com/mobile-reader
// @version      1.0
// @description  把 MobileRead 老论坛改成手机单列排版：大字号、不横向溢出、堆叠楼层布局、去广告、隐藏访客登录框
// @match        https://www.mobileread.com/*
// @match        https://mobileread.com/*
// @run-at       document-end
// @grant        none
// ==/UserScript==

(function(){
  if(window.__mrMobile)return;
  window.__mrMobile=1;
  var d=document;
  var v=d.querySelector('meta[name=viewport]');
  if(!v){v=d.createElement('meta');v.setAttribute('name','viewport');(d.head||d.documentElement).appendChild(v);}
  v.setAttribute('content','width=device-width,initial-scale=1,viewport-fit=cover');
  var css=[
  'html{-webkit-text-size-adjust:100%}',
  'html,body{max-width:100%!important;min-width:0!important;width:auto!important;overflow-x:hidden!important}',
  'body{font-size:15px!important;line-height:1.55!important;background:#fff!important}',
  '*{box-sizing:border-box}',
  '.page{width:auto!important;max-width:100%!important}',
  '.page>div{padding-left:8px!important;padding-right:8px!important}',
  '.header>a{display:none!important}',
  '.header{display:block!important;padding:4px 4px 8px!important;height:auto!important;position:static!important}',
  '.top_menu_left,.top_menu_right{position:static!important;display:flex!important;flex-wrap:wrap!important;align-items:center!important;gap:4px 6px!important;margin:0!important;padding:0!important;list-style:none!important;float:none!important}',
  '.top_menu_right{margin-top:6px!important}',
  '.top_menu_left li,.top_menu_right li{display:inline-block!important;padding:0!important;border:0!important;margin:0!important}',
  '.top_menu_left a,.top_menu_right a{font-size:13px!important;padding:4px 6px!important;display:inline-block!important}',
  '[id^="collapseobj_forumbit"] tr{padding:6px 2px!important;border-bottom:1px solid #e6e6e6!important}',
  '[id^="collapseobj_forumbit"] td{padding:0!important;background:transparent!important;border:0!important}',
  '[id^="collapseobj_forumbit"] td.thead{display:none!important}',
  '[id^="collapseobj_forumbit"] tr>td:first-child{display:none!important}',
  '[id^="collapseobj_forumbit"] td.smaller{display:none!important}',
  '[id^="collapseobj_forumbit"] td.alt2[width="225"]{margin-top:2px!important}',
  '[id^="collapseobj_forumbit"] td.alt2[width="225"] .smallfont{font-size:12px!important;color:#666!important}',
  '[id^="collapseobj_forumbit"] td.alt2[width="225"] div[align="right"]{text-align:left!important}',
  '[id^="collapseobj_forumbit"] .forumlink h3{display:inline!important;font-size:16px!important;margin:0 4px 0 0!important}',
  '.pagenav{text-align:left!important}',
  '.pagenav table{display:flex!important;flex-wrap:wrap!important;gap:4px!important;border:0!important;background:none!important;padding:0!important}',
  '.pagenav td{display:inline-block!important;width:auto!important;padding:3px 9px!important;border:1px solid #ccd3dd!important;border-radius:4px!important;background:#f4f6f9!important;font-size:13px!important}',
  '#notices{display:none!important}',
  '.header_container>table{display:none!important}',
  'ins.adsbygoogle,[id^="amzn-assoc-ad"],iframe[src*="doubleclick"],iframe[src*="googlesyndication"],iframe[src*="adservice"],img[src*="doubleclick"]{display:none!important}',
  '.navbar_notice{display:none!important}',
  'table,tbody,thead,tfoot,tr,td,th{display:block!important;width:auto!important;max-width:100%!important}',
  'img{max-width:100%!important;height:auto!important}',
  'input,select,textarea,button{max-width:100%!important}',
  '.smallfont,.button,select,option,optgroup,.navbar,.thead,.tcat,.tfoot,td,th,div,p,li{font-size:14px!important;line-height:1.55!important}',
  'h1,h2{font-size:18px!important;line-height:1.35!important}',
  '.bigusername{font-size:16px!important}',
  '.vbmenu_control{display:inline-block!important;padding:8px 10px!important}',
  '#logo_image img{max-height:52px!important;width:auto!important}',
  'table[id^="post"]{margin-bottom:12px!important;border:0!important}',
  'table[id^="post"] td{padding:0!important}',
  'table[id^="post"] td.alt2{display:flex!important;align-items:center!important;flex-wrap:wrap!important;gap:4px 8px!important;padding:6px 10px!important}',
  'table[id^="post"] td.alt2>div{display:none!important}',
  'table[id^="post"] td.alt2>div:first-child{display:inline-block!important}',
  'table[id^="post"] td.alt1{padding:8px 10px 14px!important}',
  'table[id^="post"] td.thead{padding:4px 10px!important}',
  '.vb_postbit{font-size:15px!important;line-height:1.65!important;overflow-x:auto!important}',
  'blockquote.postcontent{max-width:100%!important;overflow-x:auto!important}',
  'iframe{max-width:100%!important}',
  '[id^="threadbits_forum"] tr{padding:8px 10px!important;border-bottom:1px solid #ddd!important}',
  '[id^="threadbits_forum"] td{padding:0!important;background:transparent!important;text-align:left!important}',
  '[id^="threadbits_forum"] td[id^="td_threadstatusicon"]{display:none!important}',
  '[id^="threadbits_forum"] td.alt2:not([title]){display:none!important}',
  '[id^="threadbits_forum"] td[align="center"]{display:none!important}',
  '[id^="threadbits_forum"] td.alt2[title]{margin-top:4px!important}',
  '[id^="threadbits_forum"] td.alt2[title] .smallfont{font-size:12px!important;text-align:left!important;white-space:normal!important;line-height:1.5!important}',
  '[id^="threadbits_forum"] .threadlink{font-size:15px!important;line-height:1.5!important}',
  '[id^="threadbits_forum"] .threadlink span[style*="float"]{float:none!important}',
  '[id^="threadbits_forum"] td[id^="td_threadtitle"] .smallfont{font-size:12px!important}'
  ].join('\n');
  var s=d.createElement('style');s.id='mr-mobile-css';s.textContent=css;(d.head||d.documentElement).appendChild(s);
  var u=d.getElementById('navbar_username');
  if(u){var f=u;while(f&&f.tagName!=='FORM'&&f.tagName!=='BODY'){f=f.parentNode;}var c=(f&&f.tagName==='FORM')?f.parentNode:null;if(c&&c.tagName==='TD'){c.style.setProperty('display','none','important');}}
  var ads=d.querySelectorAll('ins.adsbygoogle');
  for(var j=0;j<ads.length;j++){var par=ads[j].parentNode;if(par&&par.tagName==='DIV'){par.style.setProperty('display','none','important');}else{ads[j].style.setProperty('display','none','important');}}
  var tds=d.querySelectorAll('td.alt1');
  for(var k=0;k<tds.length;k++){
    if(tds[k].textContent&&tds[k].textContent.indexOf('viewing our boards as a guest')>-1){
      var tb=tds[k];while(tb&&tb.tagName!=='TABLE'&&tb.tagName!=='BODY'){tb=tb.parentNode;}
      if(tb&&tb.tagName==='TABLE'){tb.style.setProperty('display','none','important');}
    }
  }
  var els=d.querySelectorAll('.page,[style*="920px"],[style*="900px"]');
  for(var i=0;i<els.length;i++){els[i].style.width='auto';els[i].style.maxWidth='100%';}
})();
//（注：内容由AI生成）
