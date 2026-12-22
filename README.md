# Petrel 英文默认字体修复

在中文 Windows 上使用 Petrel 时，如果面板（Panel）里的英文单词被截断、按钮文字显示不全，可以用这个 [Windhawk](https://windhawk.net/) 模组单独调整 Petrel 的默认字体。**不必切换 Windows 显示语言、安装英文语言包或修改系统字体注册表。**

## 安装与使用

1. 安装并打开 [Windhawk](https://windhawk.net/)。
2. 点击右下角的 **Create a new mod（创建新模组）**。如果已安装本模组，直接编辑原模组即可。
3. 打开 [petrel-english-default-font.wh.cpp](./petrel-english-default-font.wh.cpp)，复制全部源码，替换编辑器中的原有内容。
4. 点击 **Compile mod（编译模组）**。编译成功后，点击 **Exit editing mode（退出编辑模式）**，确认模组已启用。
5. 保存工作，**完全退出并重新启动 Petrel**，打开之前缺字的面板对比效果。

要恢复原来的字体，停用模组并重启 Petrel 即可。

## 设置

在模组的 **设置（Settings）** 中调整，保存后重启 Petrel。

| 设置项 | 默认值 | 说明 |
| --- | --- | --- |
| 字体名称 `fontName` | `Microsoft Sans Serif` | 选择已安装的 TrueType 字体，也可试用 `Tahoma` 或 `Segoe UI`。请勿填写旧版点阵字体 `MS Sans Serif`，它与 `Microsoft Sans Serif` 不是同一款字体。 |
| 字号 `fontSizePt` | `8` | 以原字体为 9 pt 换算高度。填 `0` 只换字体，保留原始高度。 |

## 为什么会缺字？

在测试用的简体中文 Windows 上，传统 GDI 接口 `GetStockObject(DEFAULT_GUI_FONT)` 返回宋体（`SimSun`，9 pt），与注册表 `GRE_Initialize` 中的设置一致。宋体中的半角英文字母等宽，部分英文标签比用西文比例字体排版时更宽，放进固定尺寸的控件就可能被截断。切换整个 Windows 的显示语言不方便，而仅更改“非 Unicode 程序的语言”在该环境下并没有改变默认字体。

模组只针对 `Petrel.exe`，默认使用 `Microsoft Sans Serif` 8 pt，接近传统英文 Windows 界面的排版。它不替换控件明确指定的宋体，也不改变系统语言、路径编码或输入法。

- **字体替换**：拦截 `gdi32.dll` 和已加载的 `gdi32full.dll` 中的 `GetStockObject`，仅在请求 `DEFAULT_GUI_FONT` 时返回缓存的替代字体。
- **缩放**：依据系统报告的原始字体高度换算，适用于 100%、125%、150%、200% 等缩放比例。默认配置下，96 DPI 时高度从 `-12` 变为 `-11` 像素（折合 8.25 pt），192 DPI 时从 `-24` 变为 `-21` 像素。
- **资源管理**：拦截 `DeleteObject` 保护缓存的字体句柄。字体高度不变且没有旧句柄时，常用路径无需加锁，不需要后台轮询。

## 常见问题

**启用后没有变化？**  
在任务管理器的“详细信息”中核对主进程名称。如果不是 `Petrel.exe`，将源码头部的 `@include Petrel.exe` 改为实际进程名，重新编译并重启 Petrel。自行指定字体或使用其他渲染方式的控件可能不受影响。

**中文路径很短，却提示超过 160 个字符？**  
如果曾改过系统区域设置，遇到 `The project name and/or path is too long. Please limit this to 160 characters`，请检查“控制面板 → 区域 → 管理 → 更改系统区域设置”。在测试环境中，将“非 Unicode 程序的语言”恢复为**中文（简体，中国）**并重启 Windows 后，含中文路径的工区可以正常打开。模组本身不解除 Petrel 的路径长度限制。

**微软拼音输入英文时自动变成全角？**  
这是输入法问题，不是字体显示问题。如系统提供该选项，可在“微软拼音 → 常规 → 兼容性”中尝试开启“使用以前版本的微软拼音输入法”。也可以添加美式键盘，在“高级键盘设置”中勾选“允许我为每个应用窗口使用不同的输入法”，然后在 Petrel 中切换到美式键盘。

## 开源协议

[MIT License](./LICENSE) · 本项目是第三方社区模组，非 SLB 官方产品。
