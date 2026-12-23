# Petrel 英文默认字体修复

在中文 Windows 上使用 Petrel 时，如果面板（Panel）里的英文单词被截断、按钮文字显示不全，可以用这个 [Windhawk](https://windhawk.net/) 模组单独调整 Petrel 的默认字体。**不必切换 Windows 显示语言、安装英文语言包或修改系统字体注册表，开箱即用，无需修改任何默认配置参数。**

## 测试环境

已在以下环境实测通过：
- **操作系统**：Windows 11 26H2（简体中文）
- **软件版本**：Petrel 2022

## 效果对比

### 对话框面板（Import multiple well paths）

启用前，红框中的标签与相邻控件重叠，底部的 `OK for all` 按钮只显示 `OK for`。启用后，标签和按钮文字都能完整显示。

| 启用前（默认宋体 9pt） | 启用后（Microsoft Sans Serif 8pt） |
| --- | --- |
| ![启用前-对话框](images/before-dialog.png) | ![启用后-对话框](images/after-dialog.png) |

### 侧边栏面板（Input / Models）

| 启用前（默认宋体 9pt） | 启用后（Microsoft Sans Serif 8pt） |
| --- | --- |
| ![启用前-侧边栏面板](images/before-panel.png) | ![启用后-侧边栏面板](images/after-panel.png) |

## 安装与使用

1. 安装并打开 [Windhawk](https://windhawk.net/)。
2. 点击右下角的 **Create a new mod（创建新模组）**。如果已安装本模组，直接编辑原模组即可。
3. 打开 [petrel-english-default-font.wh.cpp](./petrel-english-default-font.wh.cpp)，复制全部源码，替换编辑器中的原有内容。
4. 点击 **Compile mod（编译模组）**。编译成功后，点击 **Exit editing mode（退出编辑模式）**，确认模组已启用。
5. **无需修改模组的任何默认配置**，保存工作并**完全退出再重新启动 Petrel** 即可生效。

要恢复原来的字体，停用模组并重启 Petrel 即可。

## 设置（可选）

模组默认参数已按英文版 Windows 标准配置好，**开箱即用，通常不需要改动**。仅在有个性化偏好时，可在模组的 **设置（Settings）** 中调整并重启 Petrel：

| 设置项 | 默认值 | 说明 |
| --- | --- | --- |
| 字体名称 `fontName` | `Microsoft Sans Serif` | 选择已安装的 TrueType 字体，也可试用 `Tahoma` 或 `Segoe UI`。请勿填写旧版点阵字体 `MS Sans Serif`，它与 `Microsoft Sans Serif` 不是同一款字体。 |
| 字号 `fontSizePt` | `8` | 以原字体为 9 pt 换算高度。填 `0` 只换字体，保留原始高度。 |

## 为什么会缺字？

在简体中文 Windows 上，传统 GDI 接口 `GetStockObject(DEFAULT_GUI_FONT)` 返回宋体（`SimSun`，9 pt），与注册表 `GRE_Initialize` 中的设置一致。宋体中的半角英文字母等宽，部分英文标签比用西文比例字体排版时更宽，放进固定尺寸的控件就可能被截断。切换整个 Windows 的显示语言不方便，而仅更改“非 Unicode 程序的语言”在该环境下并没有改变默认字体。

模组只针对 `Petrel.exe`，默认使用 `Microsoft Sans Serif` 8 pt，接近传统英文 Windows 界面的排版。它不替换控件明确指定的宋体，也不改变系统语言、路径编码或输入法。

- **字体替换**：拦截 `gdi32.dll` 和已加载的 `gdi32full.dll` 中的 `GetStockObject`，仅在请求 `DEFAULT_GUI_FONT` 时返回缓存的替代字体。
- **缩放**：依据系统报告的原始字体高度换算，适用于 100%、125%、150%、200% 等缩放比例。默认配置下，96 DPI 时高度从 `-12` 变为 `-11` 像素（折合 8.25 pt），192 DPI 时从 `-24` 变为 `-21` 像素。
- **资源管理**：拦截 `DeleteObject` 保护缓存的字体句柄。字体高度不变且没有旧句柄时，常用路径无需加锁，不需要后台轮询。

## 开源协议

[MIT License](./LICENSE) · 本项目是第三方社区模组，非 SLB 官方产品。
