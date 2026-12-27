# SQLite 浏览器（sqlitebrowser.koplugin）

一个 KOReader 插件：在阅读器上直接浏览和编辑 SQLite 数据库文件（`.db` / `.sqlite` / `.sqlite3` 等）。

## 安装

1. 把整个 `sqlitebrowser.koplugin` 文件夹复制到 KOReader 的 `plugins` 目录：
   - Kindle：`/mnt/us/koreader/plugins/`
   - Kobo：`.adds/koreader/plugins/`
   - Android：`/sdcard/koreader/plugins/`
   - PocketBook：`/applications/koreader/plugins/`
2. 重启 KOReader。
3. 在「更多工具」里就能看到「SQLite 浏览器」。也可以用「选择数据库文件…」直接选库（不受扩展名过滤影响）。
4. 想在文件管理器里长按 `.db` →「打开方式」→「SQLite 浏览器」，需要先在文件管理器菜单的「设置」里勾选「显示不支持的文件 / Show unsupported files」；否则 KOReader 默认会隐藏 `.db` 这类没有阅读引擎的文件。

## 功能

- **界面风格**：表列表、行列表使用 KOReader 原生全屏无边框菜单（与「云存储」插件一致），标题栏居中、右上角关闭，没有圆角弹窗边框。
- **表 / 视图列表**：列出数据库里的表和视图，显示「表」或「视图」标记。
- **分页浏览**：每页 20 行，顶部有「上一页 / 下一页」，行号显示在右侧；表格太大也不会一次读入内存。
- **查看行**：点击某一行，逐列显示「列名 [类型] = 值」。NULL 显示为 `NULL`，BLOB 显示为 `BLOB(N字节) 0x…`。
- **查看 BLOB**：点击 BLOB 列会打开十六进制转储（每行 16 字节 + ASCII；屏幕宽度小于 800px 时自动改为每行 8 字节，避免折行），最多显示前 8192 字节。
- **编辑单元格**：在有 rowid 或主键的表里，点击某列 → 输入新值 →「保存」。字符串按文本绑定，SQLite 会按列的亲和性（INTEGER / REAL / TEXT / BLOB / NUMERIC）自动转换。编辑框里也支持多行文本。
  - 「留空保存为空字符串」；要存 SQL 的 NULL，请点「设为 NULL」。
  - BLOB 列只读查看，不支持在界面里编辑。
- **删除行**：行详情里点「删除这一行…」，确认后删除。
- **执行 SQL**：支持一次输入多条语句（用 `;` 分隔，字符串和注释里的分号不会误拆）。
  - `SELECT` / `VALUES` / `EXPLAIN` / 纯查询类 PRAGMA（如 `PRAGMA table_info(books)`）直接执行并显示结果（最多显示前 200 行）。
  - 其他语句（INSERT / UPDATE / DELETE / CREATE / DROP / 可能改设置的 PRAGMA 如 `PRAGMA journal_mode(WAL)`、`PRAGMA user_version = 5` 等）会先弹出确认框。
  - 多条语句依次执行，不是原子事务；只显示最后一条语句的结果。需要事务可以自己写 `BEGIN; …; COMMIT;`。
- **查看建表语句**：显示 `sqlite_master` 里所有表、视图、索引、触发器的 SQL。
- **数据库信息**：文件路径、大小、是否可写、page_size、page_count、journal_mode、encoding、user_version、对象数量等。

## 限制与注意事项

- **已在真实 KOReader 中实测**：在 KOReader v2026.07.1（Linux x86_64 桌面版，600×800 窗口 + 虚拟显示，鼠标模拟触屏）中实际运行并逐项点过：插件加载和菜单入口、文件选择器（PathChooser）选库、输入路径打开、打开上次的文件、表/视图列表、分页、行详情、BLOB 十六进制查看、编辑单元格、设为 NULL、删除行、WITHOUT ROWID 表编辑、视图只读、SQL 查询、写确认与多语句执行、建表语句、数据库信息、只读库识别（标题「（只读）」、隐藏编辑/删除、写操作被拒绝）、文件管理器「打开方式」。还没有在实体电纸书/触屏真机上测过（按键映射和触屏手势可能有差异），建议装到设备后先拿一个测试库试一遍。
- **数据库信息里的 encoding**：KOReader 自带的 SQLite（3.53.3）里 `PRAGMA encoding` 不返回结果行，所以该项会显示「（未知）」，属正常现象。
- **视图、WITHOUT ROWID 且无主键的表**不能编辑 / 删除行（没有可靠的行定位方式）；有主键的 WITHOUT ROWID 表可以。
- **只读文件**会自动以只读方式打开，界面会标出「（只读）」，编辑和写操作会被拒绝。
- **修改前请备份数据库**。修改 `statistics.sqlite3` 等 KOReader 正在使用的数据库时，建议先退出阅读界面或至少接受最多 3 秒的锁等待；如果数据库正被写入，操作可能失败并提示 `database is locked`。
- **CREATE TRIGGER** 这类语句体内部带分号的 SQL 会被语句拆分器拆散，不能在 SQL 控制台里执行。
- **一次只操作一个数据库连接**：取消对话框、关闭菜单都不会留下锁；每次操作都会重新打开再关闭连接。
- 不重写任何 KOReader 原有文件；设置只保存在 `settings/sqlite_browser.lua`（上次目录 / 上次文件）。

## 文件

- `main.lua`：插件全部逻辑
- `_meta.lua`：插件名称与描述（`更多工具` 菜单和 `打开方式` 里显示用）
- `README.md`：本说明