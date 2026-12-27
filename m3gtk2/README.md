# m3gtk2 — Material 3 风格的 GTK+ 2 控件库

一套从零实现的 Material Design 3（Material You）控件库，面向 **GTK+ 2.24**（C / GObject）。
不依赖任何第三方主题引擎，颜色、形状、动效、图标全部由 cairo + Pango 自绘，可在老式 GTK2 桌面上得到统一的现代观感。

- 公开 API：**216 个函数 / 194 个枚举与常量**
- 代码量：约 **10,200 行**（12 个公开头文件 + 12 个实现文件 + 1 个演示程序）
- 构建产物：静态库 `libm3gtk2.a`、共享库 `libm3gtk2.so.1.0.0`、演示程序 `m3-demo`
- 已在 Ubuntu + GTK 2.24.33 上编译（`-Wall -Wextra` 零警告）并通过 Xvfb 截图逐像素验证

![总览](docs/01-overview.png)

## 特性

**完整的 M3 色彩系统**

- sRGB ↔ CIE Lab/LCh 转换，`M3TonalPalette` 以「色相 + 彩度」描述色板
- `m3_palette_tone()` 用二分法做色域裁剪（18 次迭代），按 M3 规范取 0/10/20/…/100 的 tone
- 34 个语义色彩角色（primary / secondary / tertiary / error / surface 系列 / outline / inverse / scrim…），light 与 dark 两套映射
- 任意种子色一键换肤：secondary 彩度 16、tertiary 色相 +60、neutral 彩度 4、neutral-variant 8、error 固定色相 25（彩度 84）
- 15 级 type scale（display / headline / title / body / label），字号以 sp 存储、按 pt = sp × 0.75 渲染

**自绘渲染层**

- 圆角矩形（四角可不同半径）、描边、1–5 级 elevation 阴影（A8 遮罩 + 三次 box blur）
- Pango 文字绘制、换行块、二分法 ellipsize、宽度测量
- 内置 **30 个矢量图标**（home / search / menu / add / close / check / settings / info / edit / delete / refresh / play_arrow / arrow_forward / arrow_back / person / mail / more_vert / favorite / warning / folder / palette / dark_mode / light_mode / visibility / visibility_off / star / download / share / lock / calendar），并兼容 `gtk-*` stock 名称别名，不依赖图标主题

**统一交互模型**

- 状态层：hover 8%、press 10%、focus 10%，全部为动画过渡
- 点击涟漪：450 ms 半径扩张 + alpha 衰减，16 ms ticker 驱动
- 键盘可达：Space/Enter 激活、方向键切换、Esc 取消、Tab 焦点环
- 主题切换时所有控件通过 `changed` 信号自动重绘

**完整控件集（26 类）**

| 分类 | 控件 | 主要能力 |
| --- | --- | --- |
| 按钮 | `M3Button` | 5 种变体（filled / tonal / elevated / outlined / text）、icon、compact、toggle + 选中勾选动画、disabled |
| | `M3IconButton` | 4 种变体、3 种尺寸、toggle |
| | `M3Fab` | small / regular / large / extended、4 种变体、lowered、图标+文字 |
| 选择 | `M3Switch` | 轨道+滑块动画、键盘切换 |
| | `M3Checkbox` | 勾选路径绘制动画、indeterminate、标签 |
| | `M3Radio` | 组内互斥（group token）、选中圆点动画 |
| | `M3Slider` | 连续/离散、刻度 stops、拖动值气泡、键盘步进 |
| 输入 | `M3Entry` | filled / outlined、浮动标签动画、真 GtkEntry（输入法/选区/密码）、前后置图标、密码可见切换、错误态、辅助文字、字数计数 |
| 展示 | `M3Progress` | linear / circular × determinate / indeterminate，自带 ticker |
| | `M3Card` | elevated / filled / outlined、padding、可点击 |
| | `M3Chip` | assist / filter / input / suggestion、选中勾选、可删除、头像 |
| | `M3Divider` | 水平/垂直、inset |
| | `M3Badge` | 数字/圆点徽标 |
| 导航 | `M3AppBar` | 前导图标命中区、标题、右侧 actions 容器 |
| | `M3Tabs` | 均分页签、3 px 指示条、键盘左右切换 |
| | `M3NavigationBar` | 80 px 高、64×32 指示 pill、3–5 项 |
| | `M3NavigationRail` | 80/220 px 宽、FAB 槽、extended 模式 |
| | `M3List` / `M3ListItem` | 56/72 px 行高、leading 图标/头像、trailing 文本/图标、分隔线 |
| 反馈 | `M3Dialog` | 无边框卡片、图标/标题/正文、动作按钮、Esc 取消、Enter 主操作、`m3_dialog_run()` 嵌套循环取返回值 |
| | `M3Snackbar` | 反色 surface、动作按钮、4 s 自动隐藏 |

## 构建与安装

依赖：`libgtk2.0-dev`（GTK+ ≥ 2.24）、`pkg-config`、`gcc`、`cairo`、`pango`（随 GTK 提供）。

```bash
make            # 静态库 + 共享库 + 演示程序，产物在 build/
make install    # 默认 PREFIX=/usr/local，可用 PREFIX=... DESTDIR=... 覆盖
make clean
```

`make install` 会安装头文件、两个库、`libm3gtk2.so` 符号链接，以及 `m3gtk2.pc`：

```bash
gcc app.c -o app $(pkg-config --cflags --libs m3gtk2)
```

## 快速开始

```c
#include <m3/m3.h>

int main (int argc, char **argv)
{
  gtk_init (&argc, &argv);
  m3_init ();                       /* 初始化默认主题（浅色、种子 #6750A4） */

  M3Theme *theme = m3_theme_get_default ();
  m3_theme_set_seed (theme, m3_color_hex (0x006A6A));
  m3_theme_set_scheme (theme, M3_SCHEME_DARK);
  m3_theme_apply_gtk (theme);       /* 让原生 GtkLabel/GtkEntry 也跟着换色 */

  GtkWidget *win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
  GtkWidget *box = gtk_vbox_new (FALSE, 16);
  gtk_container_set_border_width (GTK_CONTAINER (box), 24);

  GtkWidget *button = GTK_WIDGET (m3_button_new ("保存"));
  m3_button_set_variant (M3_BUTTON (button), M3_BUTTON_FILLED);

  GtkWidget *entry = GTK_WIDGET (m3_entry_new ("邮箱"));
  m3_entry_set_variant (M3_ENTRY (entry), M3_ENTRY_OUTLINED);
  m3_entry_set_leading_icon (M3_ENTRY (entry), "mail");

  gtk_box_pack_start (GTK_BOX (box), entry, FALSE, FALSE, 0);
  gtk_box_pack_start (GTK_BOX (box), button, FALSE, FALSE, 0);

  gtk_container_add (GTK_CONTAINER (win), box);
  g_signal_connect (win, "destroy", G_CALLBACK (gtk_main_quit), NULL);
  gtk_widget_show_all (win);
  gtk_main ();
  return 0;
}
```

### 演示程序

```bash
./build/m3-demo                 # 完整画廊
./build/m3-demo --dark          # 深色方案
./build/m3-demo --height=1990    # 指定窗口高度（可一屏容纳整个画廊）
./build/m3-demo --scroll=0.5    # 滚动到指定比例
./build/m3-demo --dialog        # 启动即弹出对话框
./build/m3-demo --snackbar      # 启动即显示 Snackbar
./build/m3-demo --screenshot=out.png [--root]
```

无头环境截图：

```bash
xvfb-run -a -s "-screen 0 1280x1000x24" ./build/m3-demo --screenshot=/tmp/shot.png
# 需要窗口管理器才能正确摆放对话框 / Snackbar：
xvfb-run -a -s "-screen 0 1280x1000x24" \
  sh -c 'openbox & sleep 1; ./build/m3-demo --dialog --screenshot=/tmp/d.png --root'
```

## 主题与色彩

```c
M3TonalPalette *p = m3_palette_new (258.0, 48.0);   /* 色相、彩度 */
M3Color c = m3_palette_tone (p, 40);                 /* M3 tone 40 */
M3Color primary = m3_theme_color (theme, M3_COLOR_PRIMARY);
gchar *hex = m3_color_to_string (primary);           /* "#6750A4" */
```

- 控件内部统一使用 `m3c (role)` / `m3c_a (role, alpha)` 取色，**不要在控件里写死颜色**，否则切换 light/dark 不会跟随。
- 自定义控件只需 `m3_theme_follow (widget)`，主题变更时自动 `queue_draw`。
- 通过 `m3_theme_set_font_family()` 可整体替换字体族。

## 技术要点（踩坑记录）

这些是 GTK2 上做自绘控件时最容易出问题的地方，库内部已经处理：

1. **无窗口控件的坐标**：`GtkAllocation` 是相对父控件所在 `GdkWindow` 的坐标；对 `gtk_widget_set_has_window(FALSE)` 的控件，它就是自身所在的窗口，因此绘制偏移直接取 `allocation.x/y`，不能逐级累加父控件坐标。
2. **容器的 `expose_event` 必须链上父类**：`M3Card` / `M3AppBar` 覆盖 `expose_event` 后要调用父类实现，否则 `GtkBin` 的子控件不会绘制（表现为"卡片里空空如也"）。
3. **cairo 路径会累积**：每画一个新形状前先 `cairo_new_path()`，否则上一次的路径会被一起 `stroke`/`fill`，出现横穿窗口的杂线。
4. **cairo `arc()` 会从当前点连线**：画圆角矩形要 `cairo_new_sub_path()` 后再逐角 `arc`，否则四个角会被直线连起来。
5. **`GtkEntry` 内嵌在无窗口父控件里**：其 `GdkWindow` 和内部 `text_area` 子窗口可能停留在 realize 时的 1 px 高度（文字被裁成一条线）。解决方法是给内嵌 entry 设置与分配一致的 `size_request`，让 GTK 在 realize 时就拿到正确尺寸。
6. **`gtk_widget_set_size_request()` 会覆盖类的 `size_request`**：控件里若写死宽度，带文字的 checkbox/radio 就会被 ellipsize 成"…"。宽度应由 `size_request` 按文字实测计算。
7. **X11 无合成器时不要用 ARGB 窗口**：`M3Dialog`/`M3Snackbar` 默认走不透明卡片 + 系统 colormap；需要真正圆角透明时再按 `gtk_widget_is_composited()` 分支处理。

## 截图

完整画廊（浅色，`--height=1990` 一屏放下全部控件）：

![总览](docs/01-overview.png)

深色方案（同一份种子色自动映射到暗色角色）：

![深色](docs/02-dark.png)

对话框（`M3Dialog`，无边框卡片 + 动作按钮 + Esc 取消）：

![对话框](docs/03-dialog.png)

Snackbar（反色 surface，带动作按钮与 4 秒自动隐藏）：

![Snackbar](docs/04-snackbar.png)

内置图标集（30 个纯矢量图标，不依赖图标主题）：

![图标](docs/05-icons.png)

## 目录结构

```
m3gtk2/
├── include/m3/        # 12 个公开头文件，m3.h 为伞头文件
├── src/               # 12 个实现文件 + m3-private.h
├── demo/m3-demo.c     # 全控件画廊（支持截图/深色/滚动/弹窗参数）
├── docs/              # 截图
├── build/             # 构建产物
├── Makefile
└── README.md
```

## 已知限制

- 目标平台是 **GTK+ 2.24 / X11**；Wayland 需经 XWayland。
- 阴影是软件 box blur，1–5 级 elevation 在低端机器上有一定 CPU 开销；静态界面无感。
- `M3Dialog` / `M3Snackbar` 是独立 `GtkWindow`，**需要窗口管理器**才能正确定位与堆叠（Xvfb 下请配合 `openbox`）；无合成器时对话框为不透明卡片，没有背景 scrim。
- 未实现：下拉菜单、日期选择器、Tooltip、TreeView 皮肤、RTL 镜像布局。
- 未做无障碍（ATK）语义标注，仅保证了键盘操作路径。

## 许可

示例代码可自由使用、修改与再分发（MIT 风格）。字体与图标均为系统字体或本项目自绘矢量，不含第三方素材。
