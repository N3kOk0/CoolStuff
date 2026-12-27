--[[--
SQLite 浏览器插件（sqlitebrowser.koplugin）for KOReader

功能：
  - 选择任意 SQLite 数据库文件（.db / .sqlite / .sqlite3，或通过“打开方式”）
  - 查看表 / 视图列表、建表语句和数据库信息
  - 分页浏览表数据，查看 BLOB 的十六进制内容
  - 编辑单元格、将单元格设为 NULL、删除整行
  - 内置 SQL 控制台：只读语句直接执行，写语句先确认

依赖 KOReader 自带的 lua-ljsqlite3（统计插件使用的同一套 SQLite 绑定）。
--]]--

local ButtonDialog = require("ui/widget/buttondialog")
local ConfirmBox = require("ui/widget/confirmbox")
local DataStorage = require("datastorage")
local Device = require("device")
local DocumentRegistry = require("document/documentregistry")
local InfoMessage = require("ui/widget/infomessage")
local InputDialog = require("ui/widget/inputdialog")
local LuaSettings = require("luasettings")
local Menu = require("ui/widget/menu")
local PathChooser = require("ui/widget/pathchooser")
local TextViewer = require("ui/widget/textviewer")
local UIManager = require("ui/uimanager")
local WidgetContainer = require("ui/widget/container/widgetcontainer")
local ffi = require("ffi")
local ffiUtil = require("ffi/util")
local lfs = require("libs/libkoreader-lfs")
local util = require("util")
local _ = require("gettext")
local T = ffiUtil.template
local Screen = Device.screen

local SQ3 = require("lua-ljsqlite3/init")

local PAGE_SIZE = 20          -- 表数据每页行数
local SQL_MAX_ROWS = 200      -- SQL 控制台最多显示的行数
local BLOB_VIEW_MAX = 8192    -- BLOB 查看最多显示的字节数

-- ===========================================================================
-- 通用小工具
-- ===========================================================================

local function clean_error(err)
    err = tostring(err or "未知错误")
    err = err:gsub("\nstack traceback:.*", "")
    -- 去掉 Lua 报错位置前缀和 ljsqlite3 的错误码前缀
    err = err:gsub("^.-ljsqlite3%[[^%]]*%]%s*", "")
    return err
end

local function toast(text, timeout)
    UIManager:show(InfoMessage:new{
        text = text,
        show_icon = false,
        timeout = timeout or 2,
    })
end

local function show_error(err)
    local text = _("SQLite 错误：") .. "\n" .. clean_error(err)
    local nl = select(2, text:gsub("\n", "\n"))
    UIManager:show(InfoMessage:new{
        text = text,
        show_icon = false,
        height = (nl + 1 > 12) and Screen:scaleBySize(400) or nil,
    })
end

local function quote_ident(name)
    return '"' .. tostring(name):gsub('"', '""') .. '"'
end

local function quote_str(s)
    return "'" .. tostring(s):gsub("'", "''") .. "'"
end

local function to_number(v)
    if v == nil then return 0 end
    if type(v) == "cdata" then -- ljsqlite3 的整数是 int64 cdata
        return tonumber((tostring(v):gsub("U?LL$", ""))) or 0
    end
    local n = tonumber(v)
    return n or 0
end

-- ljsqlite3 返回的 BLOB 是 {ptr, size}，这个指针在下一次 step/reset 后就会失效。
-- 取到一行后立刻把字节复制成 Lua 字符串，避免多行结果或翻页后读到野指针。
local BLOB_MT = {}
local function copy_blob(v)
    local size = tonumber(v[2]) or 0
    local data = ""
    if size > 0 and v[1] ~= nil then
        data = ffi.string(ffi.cast("const char *", v[1]), size)
    end
    return setmetatable({ size = size, data = data }, BLOB_MT)
end
local function is_blob(v)
    return type(v) == "table" and getmetatable(v) == BLOB_MT
end
local function normalize_row(row)
    if not row then return row end
    for i = 1, #row do
        if type(row[i]) == "table" then
            row[i] = copy_blob(row[i])
        end
    end
    return row
end

--- 把 SQLite 返回的单个标量值转成显示用字符串（不加引号）
local function format_scalar(v)
    if v == nil then return "NULL" end
    local t = type(v)
    if t == "number" then
        return tostring(v)
    elseif t == "cdata" then -- int64
        return (tostring(v):gsub("U?LL$", ""))
    elseif t == "string" then
        return v
    elseif is_blob(v) then
        return string.format("BLOB(%d)", v.size)
    end
    return tostring(v)
end

--- 取 BLOB 前 max_bytes 字节并转成十六进制字符串
local function blob_hex(v, max_bytes)
    local size = v.size or 0
    local n = math.min(size, max_bytes or size)
    if n <= 0 then return "" end
    local raw = v.data:sub(1, n)
    return (raw:gsub(".", function(ch)
        return string.format("%02X", ch:byte())
    end))
end

--- 值的显示文本；quote=true 时给字符串加引号并转义控制字符
local function value_to_text(v, quote)
    if v == nil then return "NULL" end
    local t = type(v)
    if t == "string" then
        if quote then
            local s = v:gsub("\\", "\\\\")
                :gsub("\n", "\\n")
                :gsub("\r", "\\r")
                :gsub("\t", "\\t")
                :gsub('"', '\\"')
            return '"' .. s .. '"'
        end
        return v
    elseif t == "number" or t == "cdata" then
        return format_scalar(v)
    elseif is_blob(v) then
        local size = v.size or 0
        local hex = blob_hex(v, 8)
        if size > 8 then hex = hex .. "…" end
        return string.format("BLOB(%d字节) 0x%s", size, hex)
    end
    return tostring(v)
end

--- 取字符串前 max_bytes 字节，且不截断 UTF-8 字符
local function utf8_prefix(s, max_bytes)
    if #s <= max_bytes then return s end
    local cut = max_bytes
    while cut > 0 do
        local b = s:byte(cut)
        if b < 0x80 or b >= 0xC0 then break end
        cut = cut - 1
    end
    if cut > 0 then
        local b = s:byte(cut)
        local need = 1
        if b >= 0xF0 then need = 4
        elseif b >= 0xE0 then need = 3
        elseif b >= 0xC0 then need = 2 end
        if cut + need - 1 > max_bytes then cut = cut - 1 end
    end
    if cut < 1 then cut = 0 end
    return s:sub(1, cut)
end

--- 按字符数截断文本，超长加 “…”
local function truncate_text(s, max_chars)
    if not s or s == "" then return "" end
    local was_cut = #s > max_chars * 4
    local chars = util.splitToChars(was_cut and utf8_prefix(s, max_chars * 4) or s)
    if #chars <= max_chars and not was_cut then
        return s
    end
    return table.concat(chars, "", 1, math.min(max_chars, #chars)) .. "…"
end

local function one_line(s)
    return (s:gsub("[\r\n\t]", " "))
end

--- 表格一行的预览文本（取前几列）
local function row_preview(cols, values, max_cols, max_chars)
    max_cols = max_cols or 4
    max_chars = max_chars or 80
    local parts = {}
    for i = 1, math.min(#cols, max_cols) do
        local txt = one_line(value_to_text(values[i]))
        txt = truncate_text(txt, 24)
        parts[#parts + 1] = cols[i].name .. "=" .. txt
    end
    if #cols > max_cols then
        parts[#parts + 1] = "…"
    end
    return truncate_text(table.concat(parts, " | "), max_chars)
end

--- BLOB 的十六进制转储（16 字节一行 + ASCII）
local function hexdump(v, max_bytes)
    local size = v.size or 0
    local n = math.min(size, max_bytes or BLOB_VIEW_MAX)
    local raw = ""
    if n > 0 then
        raw = v.data:sub(1, n)
    end
    local lines = {}
    -- 窄屏（如 600px 宽）上 16 字节一行会被 TextViewer 折行，改用 8 字节一行
    local per_line = Screen:getWidth() >= 800 and 16 or 8
    for off = 1, #raw, per_line do
        local chunk = raw:sub(off, off + per_line - 1)
        local hex, ascii = {}, {}
        for j = 1, per_line do
            if j <= #chunk then
                local b = chunk:byte(j)
                hex[#hex + 1] = string.format("%02X", b)
                ascii[#ascii + 1] = (b >= 32 and b < 127) and string.char(b) or "."
            else
                hex[#hex + 1] = "  "
            end
        end
        lines[#lines + 1] = string.format("%08X  %s  %s", off - 1, table.concat(hex, " "), table.concat(ascii))
    end
    if size > n then
        lines[#lines + 1] = string.format("\n…（仅显示前 %d 字节，共 %d 字节）", n, size)
    end
    return table.concat(lines, "\n")
end

-- ===========================================================================
-- SQLite 访问辅助
-- ===========================================================================

--- 读取表/视图的列信息（PRAGMA table_info）
local function get_columns(conn, tbl)
    local cols = {}
    local stmt = conn:prepare("PRAGMA table_info(" .. quote_str(tbl) .. ")")
    local ok, err = pcall(function()
        while true do
            local row = stmt:step()
            if not row then break end
            cols[#cols + 1] = {
                name = tostring(row[2] or ""),
                type = row[3] ~= nil and tostring(row[3]) or "",
                pk = to_number(row[6]),
            }
        end
    end)
    stmt:close()
    if not ok then error(err, 0) end
    return cols
end

--- 该表是否有可用的 rowid（视图、WITHOUT ROWID 表没有）
local function has_rowid(conn, tbl)
    return pcall(function()
        local stmt = conn:prepare("SELECT _rowid_ FROM " .. quote_ident(tbl) .. " LIMIT 0")
        -- 真正执行一步，确保驱动在 prepare 阶段未报错时也能暴露列解析错误
        stmt:step()
        stmt:close()
    end)
end

--- 执行查询并取最多 max_rows 行；返回 header, rows, 列数
local function fetch_rows(conn, sql, max_rows)
    local stmt = conn:prepare(sql)
    local header = {}
    local ncols = 0
    local rows = {}
    local ok, err = pcall(function()
        if stmt._ncol then
            ncols = stmt:_ncol()
        end
        if stmt._header then
            stmt:_header(header)
        end
        while #rows < max_rows do
            local row = stmt:step(nil, header)
            if not row then break end
            rows[#rows + 1] = normalize_row(row)
        end
    end)
    stmt:close()
    if not ok then error(err, 0) end
    if ncols == 0 then ncols = #header end
    if ncols == 0 and #rows > 0 then ncols = #rows[1] end
    if #header == 0 and ncols > 0 then
        for i = 1, ncols do header[i] = "列" .. i end
    end
    return header, rows, ncols
end

--- 执行单条 SQL；返回 header, rows, ncols, truncated
local function execute_statement(conn, sql, max_rows)
    local stmt = conn:prepare(sql)
    local header = {}
    local ncols = 0
    local rows = {}
    local truncated = false
    local ok, err = pcall(function()
        if stmt._ncol then
            ncols = stmt:_ncol()
        end
        if stmt._header then
            stmt:_header(header)
        end
        while #rows < max_rows do
            local row = stmt:step(nil, header)
            if not row then break end
            rows[#rows + 1] = normalize_row(row)
        end
        if #rows >= max_rows then
            local extra = stmt:step()
            if extra then truncated = true end
        end
    end)
    stmt:close()
    if not ok then error(err, 0) end
    if ncols == 0 then ncols = #header end
    if ncols == 0 and #rows > 0 then ncols = #rows[1] end
    if #header == 0 and ncols > 0 then
        for i = 1, ncols do header[i] = "列" .. i end
    end
    return header, rows, ncols, truncated
end

--- 主键列下标（按主键顺序）
local function pk_columns(cols)
    local pk = {}
    for i, c in ipairs(cols) do
        if (c.pk or 0) > 0 then
            pk[#pk + 1] = i
        end
    end
    table.sort(pk, function(a, b) return cols[a].pk < cols[b].pk end)
    return pk
end

--- 生成 WHERE 条件与绑定参数；无法定位返回 nil
local function build_where(cols, has_rowid_col, row)
    if has_rowid_col and row.rowid ~= nil then
        return "_rowid_ = ?", { row.rowid }
    end
    local pk = pk_columns(cols)
    if #pk == 0 then return nil end
    local conds, params = {}, {}
    for _k, i in ipairs(pk) do
        local v = row.values[i]
        if v == nil then
            conds[#conds + 1] = quote_ident(cols[i].name) .. " IS NULL"
        else
            conds[#conds + 1] = quote_ident(cols[i].name) .. " = ?"
            params[#params + 1] = v
        end
    end
    return table.concat(conds, " AND "), params
end

-- ===========================================================================
-- SQL 文本处理（拆分多条语句、判断只读）
-- ===========================================================================

--- 按顶层分号拆成多条语句；忽略引号、注释里的分号，注释替换为空格
local function split_sql_statements(sql)
    local stmts = {}
    local buf = {}
    local i, n = 1, #sql
    local function flush()
        local s = table.concat(buf):gsub("^%s+", ""):gsub("%s+$", "")
        if s ~= "" then
            stmts[#stmts + 1] = s
        end
        buf = {}
    end
    while i <= n do
        local c = sql:sub(i, i)
        if c == "'" or c == '"' or c == "`" then
            local q = c
            buf[#buf + 1] = c
            i = i + 1
            while i <= n do
                local ch = sql:sub(i, i)
                buf[#buf + 1] = ch
                i = i + 1
                if ch == q then
                    if sql:sub(i, i) == q then
                        buf[#buf + 1] = q
                        i = i + 1
                    else
                        break
                    end
                end
            end
        elseif c == "[" then
            buf[#buf + 1] = c
            i = i + 1
            while i <= n do
                local ch = sql:sub(i, i)
                buf[#buf + 1] = ch
                i = i + 1
                if ch == "]" then break end
            end
        elseif c == "-" and sql:sub(i + 1, i + 1) == "-" then
            local nl = sql:find("\n", i, true)
            buf[#buf + 1] = " "
            if nl then i = nl + 1 else i = n + 1 end
        elseif c == "/" and sql:sub(i + 1, i + 1) == "*" then
            local e = sql:find("*/", i + 2, true)
            buf[#buf + 1] = " "
            if e then i = e + 2 else i = n + 1 end
        elseif c == ";" then
            flush()
            i = i + 1
        else
            buf[#buf + 1] = c
            i = i + 1
        end
    end
    flush()
    return stmts
end

local function first_keyword(stmt)
    local s = stmt:gsub("^%s+", "")
    return (s:match("^[%a_][%w_]*") or ""):lower()
end

-- 这些 PRAGMA 只查询信息，即使带括号参数也不会修改数据库
local PRAGMA_READONLY = {
    table_info = true, table_xinfo = true, table_list = true,
    index_list = true, index_info = true, index_xinfo = true,
    foreign_key_list = true, foreign_key_check = true,
    database_list = true, collation_list = true, function_list = true,
    module_list = true, pragma_list = true, compile_options = true,
    integrity_check = true, quick_check = true,
}

local function is_readonly_statement(stmt)
    local kw = first_keyword(stmt)
    if kw == "select" or kw == "values" or kw == "explain" then
        return true
    end
    if kw == "pragma" then
        local rest = stmt:gsub("^%s*[Pp][Rr][Aa][Gg][Mm][Aa]%s+", "")
        -- 去掉可选的 schema. 前缀
        local name = rest:match("^[%a_][%w_]*%.([%a_][%w_]*)") or rest:match("^([%a_][%w_]*)")
        name = (name or ""):lower()
        if rest:find("=", 1, true) then return false end
        if PRAGMA_READONLY[name] then return true end
        -- 其他 PRAGMA 只有不带括号参数时才视为查询（如 PRAGMA journal_mode;）
        return rest:find("(", 1, true) == nil
    end
    return false
end

--- 把查询结果排成多行文本
local function format_result_text(header, rows, truncated)
    local ncols = #header
    if #rows == 0 then
        return _("（语句执行成功，但没有返回任何行）")
    end
    local out = { string.format(_("返回 %d 行，%d 列"), #rows, ncols) }
    for i, row in ipairs(rows) do
        out[#out + 1] = ""
        out[#out + 1] = "[" .. i .. "]"
        for c = 1, ncols do
            local v = row[c]
            local txt
            if is_blob(v) then
                txt = value_to_text(v)
            else
                txt = truncate_text(one_line(value_to_text(v, true)), 200)
            end
            out[#out + 1] = "  " .. header[c] .. ": " .. txt
        end
    end
    if truncated then
        out[#out + 1] = ""
        out[#out + 1] = string.format(_("…（结果太多，仅显示前 %d 行）"), SQL_MAX_ROWS)
    end
    return table.concat(out, "\n")
end

-- ===========================================================================
-- 数据库浏览对象（每个打开的文件一个）
-- ===========================================================================

local SQLiteBrowser = {}
SQLiteBrowser.__index = SQLiteBrowser

function SQLiteBrowser:new(o)
    o = o or {}
    setmetatable(o, self)
    return o
end

--- 打开连接。for_write=true 时强制读写模式。
function SQLiteBrowser:open_conn(for_write)
    if for_write then
        local ok, conn = pcall(SQ3.open, self.path, "rw")
        if not ok then return nil, conn end
        pcall(conn.set_busy_timeout, conn, 3000)
        return conn
    end
    local modes = self.writable and { "rw", "ro" } or { "ro", "rw" }
    local last_err
    for _m, mode in ipairs(modes) do
        local ok, conn = pcall(SQ3.open, self.path, mode)
        if ok then
            pcall(conn.set_busy_timeout, conn, 3000)
            return conn
        end
        last_err = conn
    end
    return nil, last_err
end

--- 替换当前顶层菜单
function SQLiteBrowser:showMenu(menu)
    local old = self.menu
    self.menu = menu
    if old and old ~= menu then
        UIManager:close(old)
    end
    UIManager:show(menu)
end

--- 表 / 视图列表（首页）
function SQLiteBrowser:showTables()
    local conn, err = self:open_conn()
    if not conn then show_error(err) return end
    local ok, rows = pcall(function()
        local _hdr, r = fetch_rows(conn,
            "SELECT type, name FROM sqlite_master"
            .. " WHERE type IN ('table', 'view') AND substr(name, 1, 7) <> 'sqlite_'"
            .. " ORDER BY (type = 'view'), name COLLATE NOCASE", 100000)
        return r
    end)
    conn:close()
    if not ok then show_error(rows) return end

    local items = {}
    items[#items + 1] = {
        text = _("执行 SQL…"),
        mandatory = _("查询 / 修改"),
        callback = function() self:showSqlDialog() end,
    }
    items[#items + 1] = {
        text = _("查看建表语句"),
        mandatory = _("Schema"),
        callback = function() self:showSchema() end,
    }
    items[#items + 1] = {
        text = _("数据库信息"),
        mandatory = self.writable and _("可写") or _("只读"),
        callback = function() self:showDbInfo() end,
    }
    for _i, row in ipairs(rows) do
        local typ, name = tostring(row[1]), tostring(row[2])
        items[#items + 1] = {
            text = name,
            mandatory = typ == "view" and _("视图") or _("表"),
            callback = function() self:showTable(name, 0) end,
        }
    end

    self:showMenu(Menu:new{
        title = self.filename .. (self.writable and "" or _("（只读）")),
        subtitle = self.path,
        item_table = items,
        -- 与「云存储」等内置插件一致：全屏无边框菜单，而不是带圆角描边的小弹窗
        is_borderless = true,
        is_popout = false,
    })
end

--- 表数据（分页）
function SQLiteBrowser:showTable(table_name, page)
    page = page or 0
    if page < 0 then page = 0 end

    local conn, err = self:open_conn()
    if not conn then show_error(err) return end

    local ok, cols, is_view, rowid_ok, raw_rows = pcall(function()
        local cols = get_columns(conn, table_name)
        local is_view = false
        do
            local st = conn:prepare("SELECT type FROM sqlite_master WHERE name = ? LIMIT 1")
            local r = st:reset():bind(table_name):step()
            st:close()
            if r and tostring(r[1]) == "view" then
                is_view = true
            end
        end
        local rowid_ok = false
        if not is_view then
            rowid_ok = has_rowid(conn, table_name)
        end
        local sql
        if rowid_ok then
            sql = string.format("SELECT _rowid_ AS \"__rowid__\", * FROM %s LIMIT %d OFFSET %d",
                quote_ident(table_name), PAGE_SIZE + 1, page * PAGE_SIZE)
        else
            sql = string.format("SELECT * FROM %s LIMIT %d OFFSET %d",
                quote_ident(table_name), PAGE_SIZE + 1, page * PAGE_SIZE)
        end
        local _hdr, rows = fetch_rows(conn, sql, PAGE_SIZE + 1)
        return cols, is_view, rowid_ok, rows
    end)
    conn:close()
    if not ok then
        show_error(cols)
        return
    end
    if #cols == 0 then
        show_error(_("表不存在或没有列：") .. table_name)
        return
    end

    -- 当前页为空而页码 > 0：回退一页
    if #raw_rows == 0 and page > 0 then
        self:showTable(table_name, page - 1)
        return
    end
    local has_more = #raw_rows > PAGE_SIZE
    if has_more then
        raw_rows[#raw_rows] = nil
    end

    local rows = {}
    for i, raw in ipairs(raw_rows) do
        local vals = {}
        if rowid_ok then
            for c = 1, #cols do vals[c] = raw[c + 1] end
            rows[i] = { rowid = raw[1], values = vals }
        else
            for c = 1, #cols do vals[c] = raw[c] end
            rows[i] = { values = vals }
        end
    end

    local items = {}
    items[#items + 1] = {
        text = _("← 返回表列表"),
        callback = function() self:showTables() end,
    }
    if page > 0 then
        items[#items + 1] = {
            text = _("← 上一页"),
            mandatory = string.format("%d–%d", (page - 1) * PAGE_SIZE + 1, page * PAGE_SIZE),
            callback = function() self:showTable(table_name, page - 1) end,
        }
    end
    if has_more then
        items[#items + 1] = {
            text = _("下一页 →"),
            mandatory = string.format("%d–%d", (page + 1) * PAGE_SIZE + 1, (page + 2) * PAGE_SIZE),
            callback = function() self:showTable(table_name, page + 1) end,
        }
    end
    for i, row in ipairs(rows) do
        local ordinal = page * PAGE_SIZE + i
        local preview = row_preview(cols, row.values, 4, 80)
        if preview == "" then preview = "（空行）" end
        items[#items + 1] = {
            text = preview,
            mandatory = tostring(ordinal),
            callback = function()
                self:showRow(table_name, page, cols, is_view, rowid_ok, row, ordinal)
            end,
        }
    end

    local range_text
    if #rows == 0 then
        range_text = _("空表")
    else
        range_text = string.format("%d–%d", page * PAGE_SIZE + 1, page * PAGE_SIZE + #rows)
            .. (has_more and " →" or "")
    end
    self:showMenu(Menu:new{
        title = table_name .. (self.writable and "" or _("（只读）")),
        subtitle = range_text,
        item_table = items,
        is_borderless = true,
        is_popout = false,
    })
end

--- 一行数据详情：每个列一个按钮，点击可编辑 / 查看
function SQLiteBrowser:showRow(table_name, page, cols, is_view, rowid_ok, row, ordinal)
    local pk_idx = pk_columns(cols)
    local has_blob_pk = false
    if not rowid_ok then
        for _k, idx in ipairs(pk_idx) do
            if is_blob(row.values[idx]) then has_blob_pk = true end
        end
    end
    local editable = (not is_view) and (rowid_ok or (#pk_idx > 0 and not has_blob_pk))
    local title = string.format(_("第 %d 行"), ordinal)
    if row.rowid ~= nil then
        title = title .. " · rowid " .. format_scalar(row.rowid)
    end
    if not self.writable then
        title = title .. _("（只读）")
    end

    local buttons = {}
    local dialog
    for i, col in ipairs(cols) do
        local val = row.values[i]
        local type_str = col.type ~= "" and (" [" .. col.type .. "]") or ""
        local preview = truncate_text(one_line(value_to_text(val, true)), 50)
        buttons[#buttons + 1] = {{
            text = col.name .. type_str .. " = " .. preview,
            align = "left",
            callback = function()
                if is_blob(val) then
                    self:showBlob(col.name, val)
                elseif editable and self.writable then
                    UIManager:close(dialog)
                    self:editCell(table_name, page, cols, rowid_ok, row, i)
                else
                    self:showValue(col.name, val, col.type)
                end
            end,
        }}
    end
    if editable and self.writable then
        buttons[#buttons + 1] = {{
            text = _("删除这一行…"),
            callback = function()
                UIManager:close(dialog)
                self:confirmDelete(table_name, page, cols, rowid_ok, row, ordinal)
            end,
        }}
    end
    buttons[#buttons + 1] = {{
        text = _("关闭"),
        callback = function() UIManager:close(dialog) end,
    }}

    dialog = ButtonDialog:new{
        title = title,
        title_align = "left",
        buttons = buttons,
    }
    UIManager:show(dialog)
end

function SQLiteBrowser:showValue(col_name, val, col_type)
    local text = string.format("%s（%s）", col_name, (col_type ~= "" and col_type) or _("无类型"))
        .. "\n\n" .. value_to_text(val, true)
    UIManager:show(TextViewer:new{
        title = col_name,
        text = text,
        text_type = "code",
    })
end

function SQLiteBrowser:showBlob(col_name, val)
    local size = val.size or 0
    local text
    if size == 0 then
        text = _("（空 BLOB，0 字节）")
    else
        text = string.format(_("BLOB，共 %d 字节\n\n"), size) .. hexdump(val, BLOB_VIEW_MAX)
    end
    UIManager:show(TextViewer:new{
        title = col_name,
        text = text,
        text_type = "code",
    })
end

--- 编辑单元格：弹出输入框
function SQLiteBrowser:editCell(table_name, page, cols, rowid_ok, row, col_idx)
    local col = cols[col_idx]
    local cur = row.values[col_idx]
    if is_blob(cur) then -- BLOB 只读查看
        self:showBlob(col.name, cur)
        return
    end
    if not self.writable then
        toast(_("数据库是只读的，无法修改"))
        return
    end
    local input_dialog
    local function save(new_value)
        UIManager:close(input_dialog)
        self:updateCell(table_name, page, cols, rowid_ok, row, col_idx, new_value)
    end
    input_dialog = InputDialog:new{
        title = _("编辑：") .. tostring(col.name),
        description = string.format("%s%s · %s",
            tostring(col.name),
            col.type ~= "" and (" (" .. col.type .. ")") or "",
            _("留空保存为空字符串，要存 NULL 请点“设为 NULL”")),
        input = cur == nil and "" or value_to_text(cur),
        allow_newline = true,
        add_scroll_buttons = true,
        use_available_height = true,
        buttons = {{
            {
                text = _("取消"),
                id = "close",
                callback = function() UIManager:close(input_dialog) end,
            },
            {
                text = _("设为 NULL"),
                callback = function() save(nil) end,
            },
            {
                text = _("保存"),
                is_enter_default = true,
                callback = function()
                    save(input_dialog:getInputText())
                end,
            },
        }},
    }
    UIManager:show(input_dialog)
    input_dialog:onShowKeyboard()
end

--- 执行 UPDATE 并刷新表格
function SQLiteBrowser:updateCell(table_name, page, cols, rowid_ok, row, col_idx, new_value)
    local where, params = build_where(cols, rowid_ok, row)
    if not where then
        show_error(_("无法定位这一行：该表没有可用的 rowid 或主键"))
        return
    end
    local conn, err = self:open_conn(true)
    if not conn then show_error(err) return end
    local sql = string.format("UPDATE %s SET %s = ? WHERE %s",
        quote_ident(table_name), quote_ident(cols[col_idx].name), where)
    local ok, changed = pcall(function()
        local stmt = conn:prepare(sql)
        stmt:reset():bind(new_value, unpack(params))
        stmt:step()
        stmt:close()
        return to_number(conn:rowexec("SELECT changes()"))
    end)
    conn:close()
    if not ok then show_error(changed) return end
    if changed == 0 then
        toast(_("没有行被修改（记录可能已被删除）"), 3)
    else
        toast(_("已保存"))
    end
    self:showTable(table_name, page)
end

function SQLiteBrowser:confirmDelete(table_name, page, cols, rowid_ok, row, ordinal)
    UIManager:show(ConfirmBox:new{
        text = string.format(_("确定删除第 %d 行吗？\n\n此操作不可撤销。"), ordinal),
        ok_text = _("删除"),
        cancel_text = _("取消"),
        ok_callback = function()
            self:deleteRow(table_name, page, cols, rowid_ok, row)
        end,
    })
end

function SQLiteBrowser:deleteRow(table_name, page, cols, rowid_ok, row)
    local where, params = build_where(cols, rowid_ok, row)
    if not where then
        show_error(_("无法定位这一行：该表没有可用的 rowid 或主键"))
        return
    end
    local conn, err = self:open_conn(true)
    if not conn then show_error(err) return end
    local sql = string.format("DELETE FROM %s WHERE %s", quote_ident(table_name), where)
    local ok, changed = pcall(function()
        local stmt = conn:prepare(sql)
        stmt:reset():bind(unpack(params))
        stmt:step()
        stmt:close()
        return to_number(conn:rowexec("SELECT changes()"))
    end)
    conn:close()
    if not ok then show_error(changed) return end
    if changed == 0 then
        toast(_("没有行被删除（记录可能已被删除）"), 3)
    else
        toast(_("已删除"))
    end
    self:showTable(table_name, page)
end

--- 查看所有建表 / 索引语句
function SQLiteBrowser:showSchema()
    local conn, err = self:open_conn()
    if not conn then show_error(err) return end
    local ok, rows = pcall(function()
        local _hdr, r = fetch_rows(conn,
            "SELECT type, name, sql FROM sqlite_master WHERE sql IS NOT NULL"
            .. " ORDER BY CASE type WHEN 'table' THEN 0 WHEN 'view' THEN 1 ELSE 2 END, name COLLATE NOCASE",
            10000)
        return r
    end)
    conn:close()
    if not ok then show_error(rows) return end
    local parts = {}
    for _i, row in ipairs(rows) do
        parts[#parts + 1] = string.format("-- [%s] %s\n%s;",
            tostring(row[1]), tostring(row[2]), tostring(row[3]))
    end
    local text = #parts > 0 and table.concat(parts, "\n\n") or _("数据库里没有任何表、视图或索引。")
    UIManager:show(TextViewer:new{
        title = _("建表语句"),
        text = text,
        text_type = "code",
    })
end

function SQLiteBrowser:showDbInfo()
    local conn, err = self:open_conn()
    if not conn then show_error(err) return end
    local ok, info = pcall(function()
        local out = {}
        local size = lfs.attributes(self.path, "size")
        out[#out + 1] = string.format("%s: %s", _("文件"), self.path)
        out[#out + 1] = string.format("%s: %s", _("大小"), size and util.getFormattedSize(size) or "?")
        out[#out + 1] = string.format("%s: %s", _("可写"), self.writable and _("是") or _("否（只读）"))
        local function pragma(sql)
            local v = conn:rowexec(sql)
            -- 某些 SQLite 构建（如 KOReader 自带的 3.53）查 PRAGMA encoding 不返回行
            if v == nil then return _("（未知）") end
            return format_scalar(v)
        end
        out[#out + 1] = "page_size: " .. pragma("PRAGMA page_size")
        out[#out + 1] = "page_count: " .. pragma("PRAGMA page_count")
        out[#out + 1] = "journal_mode: " .. pragma("PRAGMA journal_mode")
        out[#out + 1] = "encoding: " .. pragma("PRAGMA encoding")
        out[#out + 1] = "user_version: " .. pragma("PRAGMA user_version")
        out[#out + 1] = "application_id: " .. pragma("PRAGMA application_id")
        out[#out + 1] = "foreign_keys: " .. pragma("PRAGMA foreign_keys")
        local _hdr2, tlist = fetch_rows(conn,
            "SELECT type, count(*) FROM sqlite_master GROUP BY type ORDER BY type", 20)
        local counts = {}
        for _j, r in ipairs(tlist) do
            counts[#counts + 1] = string.format("%s=%s", tostring(r[1]), format_scalar(r[2]))
        end
        if #counts > 0 then
            out[#out + 1] = _("对象数量: ") .. table.concat(counts, ", ")
        end
        return table.concat(out, "\n")
    end)
    conn:close()
    if not ok then show_error(info) return end
    UIManager:show(TextViewer:new{
        title = _("数据库信息"),
        text = info,
        text_type = "code",
    })
end

-- ---------------------------------------------------------------------------
-- SQL 控制台
-- ---------------------------------------------------------------------------

function SQLiteBrowser:showSqlDialog()
    local input_dialog
    input_dialog = InputDialog:new{
        title = _("执行 SQL"),
        description = _("输入一条或多条 SQL 语句，以 ; 分隔。多条语句会依次执行，只显示最后一条的结果。"),
        input = "",
        allow_newline = true,
        add_scroll_buttons = true,
        use_available_height = true,
        buttons = {{
            {
                text = _("取消"),
                id = "close",
                callback = function() UIManager:close(input_dialog) end,
            },
            {
                text = _("执行"),
                is_enter_default = true,
                callback = function()
                    local sql = input_dialog:getInputText()
                    UIManager:close(input_dialog)
                    self:handleSql(sql)
                end,
            },
        }},
    }
    UIManager:show(input_dialog)
    input_dialog:onShowKeyboard()
end

function SQLiteBrowser:handleSql(sql)
    local stmts = split_sql_statements(sql or "")
    if #stmts == 0 then
        toast(_("请输入 SQL 语句"))
        return
    end
    local needs_write = false
    for _s, stmt_sql in ipairs(stmts) do
        if not is_readonly_statement(stmt_sql) then
            needs_write = true
            break
        end
    end
    if needs_write then
        if not self.writable then
            toast(_("数据库是只读的，无法执行修改语句"), 3)
            return
        end
        UIManager:show(ConfirmBox:new{
            text = _("以下 SQL 可能修改数据库，确定执行吗？") .. "\n\n" .. truncate_text(sql, 300),
            ok_text = _("执行"),
            cancel_text = _("取消"),
            ok_callback = function()
                self:executeSqlList(stmts)
            end,
        })
    else
        self:executeSqlList(stmts)
    end
end

function SQLiteBrowser:executeSqlList(stmts)
    local conn, err = self:open_conn()
    if not conn then show_error(err) return end
    local last_header, last_rows, last_ncols, last_truncated
    local completed = 0
    local ok, err2 = pcall(function()
        for _s, stmt_sql in ipairs(stmts) do
            local header, rows, ncols, truncated = execute_statement(conn, stmt_sql, SQL_MAX_ROWS)
            completed = completed + 1
            last_header, last_rows, last_ncols, last_truncated = header, rows, ncols, truncated
        end
    end)
    conn:close()
    if not ok then
        show_error(err2)
        return
    end
    if last_ncols and last_ncols > 0 then
        local text = format_result_text(last_header, last_rows, last_truncated)
        if completed > 1 then
            text = string.format(_("共执行 %d 条语句，以下为最后一条语句的结果：\n\n"), completed) .. text
        end
        UIManager:show(TextViewer:new{
            title = _("SQL 结果"),
            text = text,
            text_type = "code",
        })
    else
        toast(string.format(_("执行完成，共 %d 条语句"), completed), 2)
    end
end

-- ===========================================================================
-- 插件主体
-- ===========================================================================

local SQLiteBrowserPlugin = WidgetContainer:extend{
    name = "sqlitebrowser",
    fullname = _("SQLite 浏览器"),
    is_doc_only = false,
}

local DB_EXTENSIONS = {
    db = true,
    db3 = true,
    sqlite = true,
    sqlite3 = true,
    sqlitedb = true,
}

function SQLiteBrowserPlugin:init()
    self.settings = LuaSettings:open(DataStorage:getSettingsDir() .. "/sqlite_browser.lua")
    self:registerDocumentRegistryAuxProvider()
    self.ui.menu:registerToMainMenu(self)
end

--- 注册到“打开方式”里，文件管理器长按文件即可用本插件打开
function SQLiteBrowserPlugin:registerDocumentRegistryAuxProvider()
    DocumentRegistry:addAuxProvider({
        provider_name = self.fullname,
        provider = self.name,
        order = 50,
        disable_file = true,
        disable_type = false,
    })
end

--- 是否像 SQLite 数据库：常见扩展名，或文件头是 "SQLite format 3\0"
function SQLiteBrowserPlugin:isFileTypeSupported(file)
    local suffix = util.getFileNameSuffix(file):lower()
    if DB_EXTENSIONS[suffix] then
        return true
    end
    local f = io.open(file, "rb")
    if not f then return false end
    local head = f:read(16)
    f:close()
    return head == "SQLite format 3\0"
end

--- AuxProvider 回调：在文件管理器里“打开方式 → SQLite 浏览器”
function SQLiteBrowserPlugin:openFile(file)
    self:openDatabase(file)
end

--- 探测文件是否真的可写。
--- 注意：对只读文件用 "rw" 模式打开时 SQLite 会自动降级为只读连接而不报错，
--- 所以必须实际尝试一次写事务（BEGIN IMMEDIATE）才能判断。
local function probe_writable(path)
    local ok, conn = pcall(SQ3.open, path, "rw")
    if not ok or not conn then return false end
    pcall(conn.set_busy_timeout, conn, 3000)
    -- 只读连接上 BEGIN IMMEDIATE 本身也会成功，必须在事务内真正尝试一次写操作，
    -- 随后立刻回滚（不会改动数据库文件内容）。
    local began, berr = pcall(function() conn:exec("BEGIN IMMEDIATE") end)
    local writable = false
    local err_msg = berr
    if began then
        local created, cerr = pcall(function()
            conn:exec("CREATE TABLE __sqlitebrowser_write_probe__(x)")
        end)
        if created then
            writable = true
        else
            err_msg = cerr
        end
        pcall(function() conn:exec("ROLLBACK") end)
    end
    pcall(conn.close, conn)
    if began and writable then return true end
    local msg = tostring(err_msg or ""):lower()
    if msg:find("readonly") or msg:find("read%-only") then
        return false
    end
    -- 其他错误（例如数据库被占用）：退回到文件权限位判断
    local perm = lfs.attributes(path, "permissions")
    return perm ~= nil and perm:find("w", 1, true) ~= nil
end

--- 打开数据库文件
function SQLiteBrowserPlugin:openDatabase(path)
    path = util.trim(path or "")
    if path == "" then return end
    local attr = lfs.attributes(path)
    if not attr or attr.mode ~= "file" then
        show_error(string.format(_("文件不存在：%s"), path))
        return
    end

    local writable = probe_writable(path)

    local browser = SQLiteBrowser:new{
        path = path,
        filename = select(2, util.splitFilePathName(path)),
        writable = writable,
    }

    -- 验证是不是有效的 SQLite 数据库
    local conn, err = browser:open_conn()
    if not conn then
        show_error(err)
        return
    end
    local ok, qerr = pcall(function()
        conn:rowexec("SELECT count(*) FROM sqlite_master")
    end)
    conn:close()
    if not ok then
        show_error(qerr)
        return
    end

    if self.browser and self.browser.menu then
        UIManager:close(self.browser.menu)
    end
    self.browser = browser

    local dir = path:match("(.*)/") or "/"
    if dir == "" then dir = "/" end
    self.settings:saveSetting("last_file", path)
    self.settings:saveSetting("last_dir", dir)
    self.settings:flush()

    browser:showTables()
end

function SQLiteBrowserPlugin:chooseFile()
    local last_dir = self.settings:readSetting("last_dir")
    if not last_dir or lfs.attributes(last_dir, "mode") ~= "directory" then
        last_dir = DataStorage:getDataDir()
    end
    local chooser = PathChooser:new{
        select_directory = false,
        select_file = true,
        path = last_dir,
        title = _("长按文件名以选择 SQLite 数据库"),
        onConfirm = function(file_path)
            self:openDatabase(file_path)
        end,
    }
    UIManager:show(chooser)
end

function SQLiteBrowserPlugin:inputPath()
    local input_dialog
    input_dialog = InputDialog:new{
        title = _("输入数据库文件路径"),
        description = _("例如：/mnt/us/statistics.sqlite3"),
        input = self.settings:readSetting("last_file") or "",
        buttons = {{
            {
                text = _("取消"),
                id = "close",
                callback = function() UIManager:close(input_dialog) end,
            },
            {
                text = _("打开"),
                is_enter_default = true,
                callback = function()
                    local path = util.trim(input_dialog:getInputText())
                    UIManager:close(input_dialog)
                    if path ~= "" then
                        self:openDatabase(path)
                    end
                end,
            },
        }},
    }
    UIManager:show(input_dialog)
    input_dialog:onShowKeyboard()
end

function SQLiteBrowserPlugin:openLastFile()
    local last = self.settings:readSetting("last_file")
    if not last or last == "" then
        toast(_("还没有打开过数据库文件"))
        return
    end
    self:openDatabase(last)
end

function SQLiteBrowserPlugin:addToMainMenu(menu_items)
    menu_items.sqlite_browser = {
        text = self.fullname,
        sorting_hint = "more_tools",
        sub_item_table = {
            {
                text = _("选择数据库文件…"),
                callback = function() self:chooseFile() end,
            },
            {
                text = _("输入文件路径…"),
                callback = function() self:inputPath() end,
            },
            {
                text = _("打开上次的文件"),
                callback = function() self:openLastFile() end,
            },
        },
    }
end

return SQLiteBrowserPlugin