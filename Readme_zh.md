# Touchpad Pattern Login (Windows 触控板九宫格锁屏登录)
<img width="100" height="30" alt="{B61196CF-53B7-4217-B5BD-121A2C9FBD70}" src="https://github.com/user-attachments/assets/ecf01579-e384-4852-b152-3fe09ce8ff73" /> [![Latest Version](https://img.shields.io/badge/LatestVersion-v2.2-Green)](https://github.com/simonchen/TouchpadPatternLogin/releases) [![VirusTotal](https://img.shields.io/badge/Virustotal-Clean-Green)](https://www.virustotal.com/gui/file/15de9ba704e08770f6d42ca73fed11735617ed507d4a9820e36e581ead9ed23d/detection) ![Zero Network](https://img.shields.io/badge/Zero-network-Green)

<img width="474" height="280" alt="{160B7459-62BE-48C5-A0A5-4AC1F87CC6A8}" src="https://github.com/user-attachments/assets/96b4e601-5135-4337-87ef-edc30805c7d2" /> <img width="225" height="186" alt="{A766D70C-0356-447D-8141-8B4B7763FAE9}" src="https://github.com/user-attachments/assets/d09d33c8-e7d4-4dd0-9877-1ba51c695d71" />

[English](https://github.com/simonchen/TouchpadPatternLogin/tree/main) | [简体中文](Readme_zh.md)

---

一款轻量、纯粹、纯绿色免安装的原生 Windows 凭据提供程序（Credential Provider），支持在 Windows 锁屏界面直接通过**精密触控板**划出 3×3 九宫格图案解锁电脑（可选支持鼠标与触屏绘制）。

### 为什么选择 TouchpadPatternLogin？
- **原生图片密码替代方案**：填补 Windows 移除内置图片密码后的空白，让没有指纹或红外摄像头的笔记本也能使用手势解锁。
- **真正的系统级凭据提供程序**：原生 `ICredentialProvider` DLL，运行在 Windows 安全桌面（`LogonUI`）中，冷启动、睡眠唤醒及 `Win + L` 锁屏均可无缝使用（绝非用户态假遮罩）。
- **专为精密触控板打造**：通过 Windows Raw Input 直接捕获多点触控原始坐标，无需移动光标即可盲画 3×3 九宫格图案，并可选支持鼠标与触摸屏。
- **零依赖与本地 DPAPI 加密**：纯静态链接 Win32 C++ 编写，无任何外部运行库与后台服务，零联网，凭据经系统 `CryptProtectData` 本地加密存储。

### 支持的 Windows 版本与硬件要求
- **操作系统**：Windows 10（1809 及以上版本）/ Windows 11（**64 位 / x64**）
- **硬件要求**：配备 **Windows 精密触控板（Precision Touchpad）** 的笔记本电脑；勾选 **支持非触控绘图** 后亦可直接使用普通鼠标或触屏设备。

### 安全与 VirusTotal 查杀验证

- **零联网访问**：经沙箱动态行为分析验证，本软件不建立任何网络连接（`Network comms: NOT FOUND`），无任何遥测数据收集，绝不会向任何外部发送你的凭据信息。
- **本地 DPAPI 硬件级加密**：所有九宫格图案与 Windows 账户凭据均通过系统原生 `CryptProtectData`（`CRYPTPROTECT_LOCAL_MACHINE`）加密后，仅保存在本机 `HKLM` 注册表中。
- **Windows SmartScreen 拦截提示**：首次运行 `TouchpadPatternConfig.exe` 时，可能会触发 Microsoft Defender SmartScreen 的“已保护你的电脑 / 未知发布者”提示（因个人独立免费软件未购买昂贵的商业 EV 代码签名证书）。只需点击 **更多信息（More info）** -> **仍要运行（Run anyway）** 即可正常启动。
- **VirusTotal 查杀报告**：[查看完整 VirusTotal 分析报告](https://www.virustotal.com/gui/file/15de9ba704e08770f6d42ca73fed11735617ed507d4a9820e36e581ead9ed23d/detection)
  *说明：在全部 62 款主流杀毒引擎（Microsoft Defender、卡巴斯基、Bitdefender、ESET 等）中均显示纯净无毒。DeepInstinct 的单一启发式标记（1/63）以及 Sigma 提示（"Unsigned DLL Loaded by Windows Utility"）属于正常预期误报，因为本独立免费工具未购买商业签名证书且需向系统注册 Windows 凭据提供程序 DLL。*

### 发布包文件说明
- `TouchpadPatternConfig.exe` — 图形化配置与锁屏插件安装工具（需管理员权限运行）。
- `TouchpadPatternCP.dll` — 供系统锁屏进程 `LogonUI.exe` 加载的凭据提供程序核心组件。

> **注意**：请将两个文件放在同一个固定目录中（例如 `C:\Program Files\TouchpadPatternLogin\`）。点击 **安装锁屏插件** 后请勿随意移动或重命名该文件夹（如需迁移目录，请先点击 **卸载锁屏插件**，移动后再重新安装）。

### 快速使用指南
1. 将 `TouchpadPatternConfig.exe` 与 `TouchpadPatternCP.dll` 放入固定文件夹，右键以 **管理员身份运行** `TouchpadPatternConfig.exe`。
2. **录入九宫格图案**：保持 **录入新图案** 模式，在触控板上连续划出两次相同图案（至少连接 4 个点），线条变绿即表示录入锁定成功。*(如需重设，点击下方 **重置新图案** 即可。)*
3. **填写 Windows 账户信息**：
   - **Windows 用户名**：填写本机用户名（如 `888`）或微软账户邮箱。
   - **Windows 登录密码**：填写对应的系统登录密码（用于解锁后向 Windows LSA 提交系统会话认证）。
4. **按需勾选增强选项**：
   - **默认首选登录方式**：锁屏时自动首选九宫格登录并弹出大绘图窗口。
   - **支持非触控绘图**：允许在触控板之外使用鼠标或触屏划出解锁图案。
5. 点击 **保存加密配置**，随后点击 **安装锁屏插件**。
6. 按下 `Win + L` 锁屏即可体验触控板划动解锁！*(锁屏时按 `ESC` 可临时收起大绘图框，点击屏幕中央九宫格图标可重新唤醒，也可随时在左下角切换回传统密码登录。)*

### 核心特性
- **首创类 Android 绘图手势解锁**：将手机上流畅直观的 3×3 九宫格手势解锁体验原生带入 Windows `LogonUI` 锁屏安全桌面（`Win + L`）。
- **纯绿色安全无毒**：纯原生 C++ Win32 静态编译，**零外部运行库依赖**（无需安装 .NET 或 VC++ 运行库），无常驻后台进程、无任何联网行为、无捆绑插件，支持一键彻底卸载。
- **精密触控板与多指针支持**：基于 Windows Raw Input (`HID`) 底层捕获精密触控板手势；勾选 **支持非触控绘图** 后亦可直接使用鼠标或触屏绘制。
- **系统级 DPAPI 加密存储**：图案与 Windows 登录凭据通过 `CryptProtectData`（`CRYPTPROTECT_LOCAL_MACHINE`）加密后存入 `HKLM` 注册表，杜绝明文泄露。
- **自定义手感与实时测试**：支持自由调节节点 **吸附半径倍率 (`1.5–4.0`)** 与 **复原超时 (`ms`)**，并可在配置界面随时切换至 **验证测试模式** 检验手感。
- **中英双语界面**：右上角一键切换 **中文 / English**，配置工具与锁屏界面实时同步生效。

### 定制锁屏小组件与插件开发（Plugin SDK）
<img width="280" height="270" alt="{80764D72-319E-4E06-BC4C-A617F761E2A8}" src="https://github.com/user-attachments/assets/0d6e9312-ba3f-4cb0-b46f-017e1f125aa9" />    <img width="280" height="267" alt="{EDBE038E-F0C0-46DA-842C-9FD5CC751F59}" src="https://github.com/user-attachments/assets/281933d4-dd8a-4ac7-9838-4dcb2d28d789" />

**TouchpadPatternLogin** 支持通过轻量级纯 C 风格 ABI 接口（`PatternWidgetSDK.h`）在锁屏界面加载原生 C/C++ 扩展小组件（`plugins\*.dll`），插件数据与系统凭据完全隔离，独立保存在 `%ProgramData%\TouchpadPatternLogin\widgets\`。
- **官方开源示例插件**：参见 [`extension_CalWidget/`](https://github.com/simonchen/TouchpadPatternLogin/tree/main/extension_CalWidget) 目录，查看内置 **日历与待办 TODO** 小组件（`CalendarWidget.dll`）的完整源码与独立编译工程。
- **插件开发文档**：查阅 **[插件开发指南（Widget Plugin Development Guide）](https://github.com/simonchen/TouchpadPatternLogin/wiki)**，快速开发并部署自定义锁屏微件。

### 应急恢复与卸载
- **忘记图案或临时使用密码**：在 Windows 锁屏界面直接点击左下角的 **密码 / PIN** 登录选项，即可使用原系统密码正常进入桌面。
- **标准卸载**：打开 `TouchpadPatternConfig.exe` 点击 **卸载锁屏插件** 即可彻底移除系统注册。
- **手动清理注册表**（若未卸载直接删除了文件）：
  删除注册表 `HKLM\SOFTWARE\Microsoft\Windows\CurrentVersion\Authentication\Credential Providers\{8A7B9C12-4E3D-4F5A-9B8C-1D2E3F4A5B6C}` 及 `HKCR\CLSID\{8A7B9C12-4E3D-4F5A-9B8C-1D2E3F4A5B6C}` 项即可（如需彻底清除配置还可删除 `HKLM\SOFTWARE\TouchpadPatternLogin`）。

## 免责声明与版权许可

### 免责声明
本软件按“现状”（AS IS）提供，不附带任何明示或暗示的担保，包括但不限于适销性、特定用途适用性及不侵权的担保。由于本工具深度集成于 Windows 身份验证子系统（`LogonUI`），请在安装前务必牢记您的标准 Windows 账户密码或 PIN 码作为备用登录方式。在任何情况下，作者均不对因使用、修改或无法使用本软件而导致的任何数据丢失、系统锁定、安全风险或任何直接/间接损失承担责任。

### 版权与使用许可 
版权所有 © 2026 simonchen (Envy Chen)。保留所有权利。

1. **允许的使用范围**
   特此授予您非排他性、不可转让的许可，仅限出于**个人、学习及非商业目的**免费下载、安装和使用本软件。

2. **再分发规则**
   在完整保留本版权声明、免责声明及原作者署名的前提下，允许以非商业方式再分发未经修改的原始发布包。

3. **禁止事项**  
   未经作者事先书面许可，严禁将本软件用于任何商业用途、收费分发、捆绑至第三方安装器或软件中，亦严禁对预编译二进制文件进行逆向工程、反编译或反汇编。

4. **权利保留**  
   本许可中未明确授予的一切其他权利均由版权所有者保留。
