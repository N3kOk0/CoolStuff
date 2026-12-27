local WidgetContainer = require("ui/widget/container/widgetcontainer")
local UIManager = require("ui/uimanager")
local InfoMessage = require("ui/widget/infomessage")
local ConfirmBox = require("ui/widget/confirmbox")
local TextViewer = require("ui/widget/textviewer")
local _ = require("gettext")
local T = require("ffi/util").template

local Proxy = WidgetContainer:extend{
    name = "vlessproxy",
    is_doc_only = false,
}

local TRANS_PORT = 12345

local function run(cmd)
    local f = io.popen(cmd .. " 2>/dev/null")
    if not f then return "" end
    local out = f:read("*a")
    f:close()
    return out or ""
end

local function readFile(path)
    local f = io.open(path, "r")
    if not f then return "" end
    local s = f:read("*a") or ""
    f:close()
    return s
end

local function tail(text, n)
    local lines = {}
    for l in (text .. "\n"):gmatch("(.-)\n") do
        lines[#lines + 1] = l
    end
    if #lines <= n then return table.concat(lines, "\n") end
    local out = {}
    for i = #lines - n + 1, #lines do out[#out + 1] = lines[i] end
    return table.concat(out, "\n")
end

function Proxy:init()
    -- self.path 通常由插件加载器赋值；兜底给默认安装路径
    self.plugin_dir = self.path or "/mnt/us/koreader/plugins/vlessproxy.koplugin"
    self.ui.menu:registerToMainMenu(self)
    -- 随 KOReader 启动（默认开，可在菜单里关掉）
    if G_reader_settings:nilOrTrue("vlessproxy_autostart") then
        UIManager:scheduleIn(1, function()
            self:start()
        end)
    end
end

function Proxy:pid()
    return run("pidof xray"):match("%d+")
end

function Proxy:isRunning()
    return self:pid() ~= nil
end

function Proxy:rssKB()
    local pid = self:pid()
    if not pid then return nil end
    local s = readFile("/proc/" .. pid .. "/status")
    local kb = s:match("VmRSS:%s*(%d+)")
    return kb and tonumber(kb) or nil
end

function Proxy:statusText()
    if not self:isRunning() then
        return _("状态：未运行")
    end
    local rss = self:rssKB()
    if rss then
        return T(_("状态：运行中  PID %1  %2 MB"), self:pid(), string.format("%.1f", rss / 1024))
    end
    return _("状态：运行中")
end

-- ===== 全局代理（iptables 透明重定向，给系统浏览器等用）=====

function Proxy:globalEnabled()
    return run("iptables -t nat -S OUTPUT 2>/dev/null | grep -q 'VLESS' && echo yes") ~= ""
end

function Proxy:configHost()
    local cfg = readFile(self.plugin_dir .. "/config.json")
    return cfg:match('"address"%s*:%s*"([^"]+)"')
end

-- 返回去重后的 IPv4 列表；域名走 nslookup，只取 Name: 之后的结果，避开 DNS 服务器地址
function Proxy:resolveIPv4(host)
    local ips, seen = {}, {}
    if host:match("^%d+%.%d+%.%d+%.%d+$") then
        return { host }
    end
    local out = run(T('nslookup "%1"', host))
    local idx = out:find("Name:")
    local part = idx and out:sub(idx) or ""
    for ip in part:gmatch("(%d+%.%d+%.%d+%.%d+)") do
        if not seen[ip] then
            seen[ip] = true
            ips[#ips + 1] = ip
        end
    end
    return ips
end

-- 直接读 /proc/net/tcp 判断本地端口是否处于 LISTEN（0A）状态
function Proxy:portListening(port)
    local hex = string.format("%04X", port)
    for line in readFile("/proc/net/tcp"):gmatch("[^\n]+") do
        local lp, st = line:match("%x+:(%x+)%s+%x+:%x+%s+(%x+)")
        if lp == hex and st == "0A" then return true end
    end
    return false
end

function Proxy:applyGlobal()
    if not self:isRunning() then return false, _("xray 未运行") end
    if not self:portListening(TRANS_PORT) then
        return false, T(_("%1 透明入站未监听（xray 可能还是旧配置，重启代理即可）"), TRANS_PORT)
    end
    local host = self:configHost()
    if not host then return false, _("config.json 里没找到节点地址") end
    local ips = self:resolveIPv4(host)
    if #ips == 0 then
        return false, T(_("解析不到 %1 的 IP（Wi-Fi 连上了吗？）"), host)
    end
    local cmds = {
        "iptables -t nat -N VLESS 2>/dev/null",
        "iptables -t nat -F VLESS",
    }
    for _, ip in ipairs(ips) do
        cmds[#cmds + 1] = "iptables -t nat -A VLESS -d " .. ip .. " -j RETURN"
    end
    for _, net in ipairs({ "127.0.0.0/8", "10.0.0.0/8", "172.16.0.0/12", "192.168.0.0/16" }) do
        cmds[#cmds + 1] = "iptables -t nat -A VLESS -d " .. net .. " -j RETURN"
    end
    cmds[#cmds + 1] = "iptables -t nat -A VLESS -p tcp --dport 80 -j REDIRECT --to-ports " .. TRANS_PORT
    cmds[#cmds + 1] = "iptables -t nat -A VLESS -p tcp --dport 443 -j REDIRECT --to-ports " .. TRANS_PORT
    cmds[#cmds + 1] = "iptables -t nat -D OUTPUT -p tcp -j VLESS 2>/dev/null"
    cmds[#cmds + 1] = "iptables -t nat -A OUTPUT -p tcp -j VLESS"
    run(table.concat(cmds, " ; "))
    if not self:globalEnabled() then
        return false, _("iptables 规则写入失败")
    end
    -- 确认 REDIRECT 目标真的写进去了（个别精简版 iptables 没有 nat REDIRECT）
    local dump = run("iptables -t nat -S VLESS 2>/dev/null")
    local _, redirects = dump:gsub("REDIRECT", "")
    if redirects < 2 then
        self:clearGlobal()
        return false, _("内核 iptables 不支持 nat REDIRECT，透明代理不可用")
    end
    return true
end

function Proxy:clearGlobal()
    run("iptables -t nat -D OUTPUT -p tcp -j VLESS 2>/dev/null ; "
        .. "iptables -t nat -F VLESS 2>/dev/null ; "
        .. "iptables -t nat -X VLESS 2>/dev/null")
end

-- ===== 启停 =====

function Proxy:start()
    if not self:isRunning() then
        -- 后台启动；日志写到插件目录 xray.log，环境变量压住 Go 运行时内存
        run(T('cd "%1" && GOGC=20 GOMEMLIMIT=8MiB ./xray run -c config.json > xray.log 2>&1 &', self.plugin_dir))
        -- 等 1 秒看进程是否还活着（立刻退出说明配置/二进制有问题，错误在 xray.log）
        local pid = run("sleep 1; pidof xray"):match("%d+")
        if not pid then return false end
    end
    -- 如果之前开了全局代理：每次启动都按当前配置重新解析服务器 IP、刷新规则
    if G_reader_settings:isTrue("vlessproxy_global") then
        self:applyGlobal()
    end
    return true
end

function Proxy:stop()
    -- 先撤掉全局规则，否则停掉 xray 后整机 80/443 都会断
    if self:globalEnabled() then
        self:clearGlobal()
    end
    run("kill $(pidof xray)")
    run("sleep 1")
end

function Proxy:restart()
    self:stop()
    return self:start()
end

function Proxy:update()
    local out = run(T('sh "%1/update.sh"', self.plugin_dir))
    local f = io.open(self.plugin_dir .. "/last_update.txt", "w")
    if f then
        f:write(os.date("%Y-%m-%d %H:%M:%S  ") .. out .. "\n")
        f:close()
    end
    return out
end

function Proxy:detailText()
    local dir = self.plugin_dir
    local lines = {}
    local running = self:isRunning()
    lines[#lines + 1] = running and _("● 运行中") or _("○ 未运行")
    if running then
        lines[#lines + 1] = T(_("PID：%1"), self:pid())
        local rss = self:rssKB()
        if rss then
            lines[#lines + 1] = T(_("内存占用：%1 KB（%2 MB）"), rss, string.format("%.1f", rss / 1024))
        end
    end
    lines[#lines + 1] = _("监听：127.0.0.1:1080（SOCKS5） / 127.0.0.1:12345（透明）")
    lines[#lines + 1] = T(_("全局代理（系统浏览器）：%1"), self:globalEnabled() and _("开") or _("关"))
    lines[#lines + 1] = T(_("透明入站 %1：%2"), TRANS_PORT,
        self:portListening(TRANS_PORT) and _("监听中") or _("未监听"))
    local cfg = readFile(dir .. "/config.json")
    local addr = cfg:match('"address"%s*:%s*"([^"]+)"')
    local port = cfg:match('"port"%s*:%s*(%d+)')
    local sni = cfg:match('"serverName"%s*:%s*"([^"]+)"')
    local fp = cfg:match('"fingerprint"%s*:%s*"([^"]+)"')
    lines[#lines + 1] = T(_("节点：%1:%2"), addr or "?", port or "?")
    lines[#lines + 1] = T(_("SNI：%1    指纹：%2"), sni or "?", fp or "?")
    if addr then
        local ips = self:resolveIPv4(addr)
        lines[#lines + 1] = T(_("服务器 IP：%1"), #ips > 0 and table.concat(ips, ", ") or _("（解析失败）"))
    end
    lines[#lines + 1] = T(_("插件目录：%1"), dir)
    lines[#lines + 1] = ""
    lines[#lines + 1] = T(_("最近一次更新订阅：%1"), tail(readFile(dir .. "/last_update.txt"), 1))
    lines[#lines + 1] = ""
    lines[#lines + 1] = _("—— xray.log 末尾 40 行 ——")
    lines[#lines + 1] = tail(readFile(dir .. "/xray.log"), 40)
    return table.concat(lines, "\n")
end

function Proxy:showDetail()
    UIManager:show(TextViewer:new{
        title = _("VLESS 代理详情"),
        text = self:detailText(),
    })
end

function Proxy:addToMainMenu(menu_items)
    menu_items.vlessproxy = {
        text_func = function()
            return self:isRunning() and _("VLESS 代理（运行中）") or _("VLESS 代理")
        end,
        sorting_hint = "tools",
        sub_item_table_func = function()
            return {
                {
                    text_func = function() return self:statusText() end,
                    keep_menu_open = true,
                    callback = function() end,
                },
                {
                    text = _("启动代理"),
                    keep_menu_open = true,
                    enabled_func = function() return not self:isRunning() end,
                    callback = function(touchmenu_instance)
                        local ok = self:start()
                        touchmenu_instance:updateItems()
                        if ok then
                            UIManager:show(InfoMessage:new{
                                text = _("已启动：SOCKS5 127.0.0.1:1080"),
                                timeout = 2,
                            })
                        else
                            local log = tail(readFile(self.plugin_dir .. "/xray.log"), 8)
                            UIManager:show(InfoMessage:new{
                                text = _("启动失败，日志：\n") .. (log ~= "" and log or _("（空）")),
                                timeout = 5,
                            })
                        end
                    end,
                },
                {
                    text = _("停止代理"),
                    keep_menu_open = true,
                    enabled_func = function() return self:isRunning() end,
                    callback = function(touchmenu_instance)
                        self:stop()
                        touchmenu_instance:updateItems()
                        UIManager:show(InfoMessage:new{ text = _("已停止"), timeout = 2 })
                    end,
                },
                {
                    text = _("重启代理"),
                    keep_menu_open = true,
                    enabled_func = function() return self:isRunning() end,
                    callback = function(touchmenu_instance)
                        local ok = self:restart()
                        touchmenu_instance:updateItems()
                        UIManager:show(InfoMessage:new{
                            text = ok and _("已重启") or _("重启失败，看详情里的日志"),
                            timeout = 2,
                        })
                    end,
                },
                {
                    text = _("全局代理（系统浏览器）"),
                    keep_menu_open = true,
                    checked_func = function() return self:globalEnabled() end,
                    callback = function(touchmenu_instance)
                        if self:globalEnabled() then
                            self:clearGlobal()
                            G_reader_settings:makeFalse("vlessproxy_global")
                            touchmenu_instance:updateItems()
                            UIManager:show(InfoMessage:new{ text = _("已关闭全局代理"), timeout = 2 })
                        else
                            -- 不管当前是否在跑，都重启一次，确保加载的是带 12345 透明入站的新配置
                            local ok_start
                            if self:isRunning() then
                                ok_start = self:restart()
                            else
                                ok_start = self:start()
                            end
                            if not ok_start then
                                UIManager:show(InfoMessage:new{
                                    text = _("代理启动失败，看“查看详细信息”里的日志"),
                                    timeout = 3,
                                })
                                return
                            end
                            local ok, err = self:applyGlobal()
                            if ok then
                                G_reader_settings:makeTrue("vlessproxy_global")
                                touchmenu_instance:updateItems()
                                UIManager:show(InfoMessage:new{
                                    text = _("已开启：系统浏览器等所有 80/443 TCP 流量走代理"),
                                    timeout = 2,
                                })
                            else
                                self:clearGlobal()
                                UIManager:show(InfoMessage:new{
                                    text = T(_("开启失败：%1"), err or "?"),
                                    timeout = 4,
                                })
                            end
                        end
                    end,
                },
                {
                    text = _("查看详细信息"),
                    keep_menu_open = true,
                    callback = function(touchmenu_instance)
                        touchmenu_instance:updateItems()
                        self:showDetail()
                    end,
                },
                {
                    text = _("更新订阅（新加坡03）并重启"),
                    keep_menu_open = true,
                    callback = function(touchmenu_instance)
                        UIManager:show(ConfirmBox:new{
                            text = _("重新拉取订阅、只保留「新加坡高速03」并重启代理？"),
                            ok_text = _("更新"),
                            ok_callback = function()
                                local was_running = self:isRunning()
                                local out = self:update()
                                if was_running then
                                    self:restart()
                                end
                                touchmenu_instance:updateItems()
                                UIManager:show(InfoMessage:new{
                                    text = (out ~= "" and out or _("已更新"))
                                        .. (was_running and _("\n代理已重启") or ""),
                                    timeout = 3,
                                })
                            end,
                        })
                    end,
                },
                {
                    text = _("随 KOReader 启动"),
                    keep_menu_open = true,
                    checked_func = function()
                        return G_reader_settings:nilOrTrue("vlessproxy_autostart")
                    end,
                    callback = function(touchmenu_instance)
                        G_reader_settings:flipNilOrTrue("vlessproxy_autostart")
                        touchmenu_instance:updateItems()
                    end,
                },
            }
        end,
    }
end

return Proxy