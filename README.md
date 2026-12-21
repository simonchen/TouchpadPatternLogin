# Touchpad Pattern Login (Windows 触控板九宫格锁屏登录)
<img width="100" height="30" alt="{B61196CF-53B7-4217-B5BD-121A2C9FBD70}" src="https://github.com/user-attachments/assets/ecf01579-e384-4852-b152-3fe09ce8ff73" /> [![Latest Version](https://img.shields.io/badge/LatestVersion-v1.2-Green)](https://github.com/simonchen/TouchpadPatternLogin/releases) [![VirusTotal](https://img.shields.io/badge/Virustotal-Clean-Green)](https://www.virustotal.com/gui/file/53140c7a7b72d31485289e5a6ad3b0a04e93987d27ee3c09f31a6f130e5e6f1a/detection) ![Zero Network](https://img.shields.io/badge/Zero-network-Green)

> **The first Android-style 3×3 gesture pattern unlock for Windows 10/11 Precision Touchpad—clean, fast, and portable.**

<img width="474" height="280" alt="{160B7459-62BE-48C5-A0A5-4AC1F87CC6A8}" src="https://github.com/user-attachments/assets/96b4e601-5135-4337-87ef-edc30805c7d2" /> <img width="225" height="186" alt="{A766D70C-0356-447D-8141-8B4B7763FAE9}" src="https://github.com/user-attachments/assets/d09d33c8-e7d4-4dd0-9877-1ba51c695d71" />

[English](#en) | [简体中文](#zh)

---

<a id="en"></a>

**The world's first Android-style 3×3 gesture pattern unlock utility for Windows!**  
A lightweight, clean, green (portable) native Windows Credential Provider that allows you to unlock your Windows PC by drawing a 3×3 pattern on your Precision Touchpad (with optional mouse & touchscreen support).


## Why TouchpadPatternLogin?

- A True Native Replacement After Picture Password's Removal: With Microsoft phasing out built-in Picture Password in recent Windows 11/10 updates—and many laptops lacking a fingerprint reader or Windows Hello IR camera—there has been no native gesture-based sign-in option left on Windows. TouchpadPatternLogin fills that gap.
- True System-Level Credential Provider (Not a Fake Screen Overlay): Unlike legacy desktop screen-locker utilities (such as 9Locker or WinForms overlays) that merely cover your desktop in user mode, this is a native Windows ICredentialProvider DLL running inside LogonUI on the Windows Secure Desktop. It works seamlessly at cold boot, after sleep/hibernate, and on Win + L lock screens.
- Built Specifically for Precision Touchpads: Captures raw multi-touch coordinates directly via Windows Raw Input so you can draw your 3×3 Android-style pattern blindly on the touchpad without moving the cursor—with optional mouse and touchscreen support.
- Zero Bloat, Zero Network, Hardware-Backed Encryption: Written in pure Win32 C++ with static linking (just two standalone binaries, zero .NET or VC++ runtime dependencies, no background services). Credentials are encrypted locally using Windows DPAPI (CryptProtectData) and never leave your machine.

### 🖥 System Requirements
- **OS**: Windows 10 (version 1809 or later) / Windows 11 (`64-bit / x64`)
- **Hardware**: A laptop with a `Windows Precision Touchpad` (recommended), or any PC with a mouse / touchscreen when Allow `Mouse/Touch Draw` is enabled.

### ✨ Key Features
- **First-of-Its-Kind Android-Style Pattern Lock for Windows**: Brings intuitive mobile-style 3×3 gesture pattern unlocking natively to the Windows `LogonUI` lock screen (`Win + L`).
- **Clean, Portable & Virus-Free**: 100% pure native C++ Win32 implementation with zero external runtime dependencies (no .NET or Visual C++ Redistributable needed), no background resident services, no telemetry/network access, and clean one-click uninstallation.
- **Precision Touchpad & Pointer Support**: Captures Precision Touchpad gestures directly via Windows Raw Input (`HID`), or optionally enables `Allow Mouse/Touch Draw` for mouse and touchscreen devices.
- **Hardware-Backed Security (DPAPI)**: Your pattern and Windows account credentials are encrypted via Windows `CryptProtectData` (`CRYPTPROTECT_LOCAL_MACHINE`) and stored securely in `HKLM`.
- **Customizable Feel**: Adjust node Snap Ratio (`1.5–4.0`) and Reset Delay (ms), and test your pattern accuracy in real time before locking.
- **Bilingual UI**: Built-in instant toggle between English and Simplified Chinese (`中文 / English`).

### 📦 Package Contents
- `TouchpadPatternConfig.exe` — Configuration & Credential Provider installer utility (Administrator privileges required).
- `TouchpadPatternCP.dll` — Windows Credential Provider COM DLL loaded by `LogonUI.exe`.

> **Important**: Keep both files in the same permanent folder (e.g., `C:\Program Files\TouchpadPatternLogin\`). Do not move or rename the folder after clicking **Install Plugin**, as Windows registers the DLL's absolute path.

### 🚀 Quick Start
1. Place `TouchpadPatternConfig.exe` and `TouchpadPatternCP.dll` in a permanent folder and run `TouchpadPatternConfig.exe` as Administrator.
2. **Record Pattern**: In `Record New` mode, draw your unlock pattern twice on your touchpad (at least 4 nodes) until it turns green and confirms a match. *(Click **Reset Pattern** anytime to clear and draw a new one.)*
3. **Enter Windows Credentials**:
   - **Windows User**: Enter your local username (e.g., `888` or `.\Username`) or Microsoft account email.
   - **Password**: Enter your Windows account password (used by Windows LSA to unlock your session).
4. **Optional Settings**:
   - **Set as Default Sign-in**: Automatically opens the 3×3 pattern overlay when locking your PC.
   - **Allow Mouse/Touch Draw**: Enables drawing patterns with a mouse or touchscreen in addition to the touchpad.
5. Click **Save Encrypted Config**, then click `Install Plugin`.
6. Press `Win + L` to test unlocking on the lock screen! *(Press `ESC` on the lock screen to hide the overlay, click the center pattern icon to bring it back, or switch to standard Password sign-in anytime.)*

### 🛠 Troubleshooting & Safe Recovery
- **Forgot pattern or need standard password**: On the Windows lock screen, select `Sign-in options` (or click the `Password` tile in the bottom-left corner) to sign in with your normal Windows password/PIN.
- **Uninstall**: Run `TouchpadPatternConfig.exe` and click `Uninstall Plugin`.
- **Manual Registry Removal** (if files were deleted before uninstalling):
  Remove the CLSID `{8A7B9C12-4E3D-4F5A-9B8C-1D2E3F4A5B6C}` under `HKLM\SOFTWARE\Microsoft\Windows\CurrentVersion\Authentication\Credential Providers` and `HKCR\CLSID` (also optionally remove `HKLM\SOFTWARE\TouchpadPatternLogin`).

### 🛡️ Security & VirusTotal Verification

- **Zero Network Access**: Verified by sandbox dynamic analysis—this software makes zero network connections (`Network comms: NOT FOUND`), contains no telemetry, and never transmits your credentials anywhere.
- **Local DPAPI Encryption**: All pattern data and Windows credentials are encrypted locally using Windows native `CryptProtectData` (`CRYPTPROTECT_LOCAL_MACHINE`) and stored exclusively in your local `HKLM` registry.
- **VirusTotal Scan Report**: [View Full VirusTotal Analysis](https://www.virustotal.com/gui/file/53140c7a7b72d31485289e5a6ad3b0a04e93987d27ee3c09f31a6f130e5e6f1a/detection)
  *Note: Clean across all 62 major antivirus engines (Microsoft Defender, Kaspersky, Bitdefender, ESET, etc.). The single heuristic flag from DeepInstinct (1/63) and the Sigma notice ("Unsigned DLL Loaded by Windows Utility") are expected false positives because this independent freeware binary is unsigned and registers a Windows Credential Provider DLL.*

### ⚠️ Disclaimer & Copyright (免责声明与版权)

**Disclaimer (English)**  
This software is provided **"AS IS"**, without warranty of any kind, express or implied. Because this tool integrates with the Windows authentication subsystem (`LogonUI`), please ensure you always remember your standard Windows account password or PIN as a backup sign-in method before installing. The author shall not be held liable for any data loss, system lockout, or damages arising from the use or misuse of this software.

**Copyright**  
Copyright © 2026 **simonchen (Envy Chen)**. All Rights Reserved.  
*Free for personal and non-commercial use. Redistribution without modification is permitted with attribution.*

<hr />

<a id="zh"></a>

**全球首个类似 Android 手机的 Windows 九宫格绘图手势解锁软件！**  
一款轻量、纯粹、纯绿色免安装的原生 Windows 凭据提供程序（Credential Provider），支持在 Windows 锁屏界面直接通过**精密触控板**划出 3×3 九宫格图案解锁电脑（可选支持鼠标与触屏绘制）。

### 🖥 支持的 Windows 版本与硬件要求
- **操作系统**：Windows 10（1809 及以上版本）/ Windows 11（**64 位 / x64**）
- **硬件要求**：配备 **Windows 精密触控板（Precision Touchpad）** 的笔记本电脑；勾选 **支持非触控绘图** 后亦可直接使用普通鼠标或触屏设备。

### ✨ 核心特性
- **首创类 Android 绘图手势解锁**：将手机上流畅直观的 3×3 九宫格手势解锁体验原生带入 Windows `LogonUI` 锁屏安全桌面（`Win + L`）。
- **纯绿色安全无毒**：纯原生 C++ Win32 静态编译，**零外部运行库依赖**（无需安装 .NET 或 VC++ 运行库），无常驻后台进程、无任何联网行为、无捆绑插件，支持一键彻底卸载。
- **精密触控板与多指针支持**：基于 Windows Raw Input (`HID`) 底层捕获精密触控板手势；勾选 **支持非触控绘图** 后亦可直接使用鼠标或触屏绘制。
- **系统级 DPAPI 加密存储**：图案与 Windows 登录凭据通过 `CryptProtectData`（`CRYPTPROTECT_LOCAL_MACHINE`）加密后存入 `HKLM` 注册表，杜绝明文泄露。
- **自定义手感与实时测试**：支持自由调节节点 **吸附半径倍率 (`1.5–4.0`)** 与 **复原超时 (`ms`)**，并可在配置界面随时切换至 **验证测试模式** 检验手感。
- **中英双语界面**：右上角一键切换 **中文 / English**，配置工具与锁屏界面实时同步生效。

### 📦 发布包文件说明
- `TouchpadPatternConfig.exe` — 图形化配置与锁屏插件安装工具（需管理员权限运行）。
- `TouchpadPatternCP.dll` — 供系统锁屏进程 `LogonUI.exe` 加载的凭据提供程序核心组件。

> **注意**：请将两个文件放在同一个固定目录中（例如 `C:\Program Files\TouchpadPatternLogin\`）。点击 **安装锁屏插件** 后请勿随意移动或重命名该文件夹（如需迁移目录，请先点击 **卸载锁屏插件**，移动后再重新安装）。

### 🚀 快速使用指南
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

### 🛠 应急恢复与卸载
- **忘记图案或临时使用密码**：在 Windows 锁屏界面直接点击左下角的 **密码 / PIN** 登录选项，即可使用原系统密码正常进入桌面。
- **标准卸载**：打开 `TouchpadPatternConfig.exe` 点击 **卸载锁屏插件** 即可彻底移除系统注册。
- **手动清理注册表**（若未卸载直接删除了文件）：
  删除注册表 `HKLM\SOFTWARE\Microsoft\Windows\CurrentVersion\Authentication\Credential Providers\{8A7B9C12-4E3D-4F5A-9B8C-1D2E3F4A5B6C}` 及 `HKCR\CLSID\{8A7B9C12-4E3D-4F5A-9B8C-1D2E3F4A5B6C}` 项即可（如需彻底清除配置还可删除 `HKLM\SOFTWARE\TouchpadPatternLogin`）。

### 🛡️ 安全与无毒验证
- **零联网行为**：经沙箱动态行为实测，本软件**无任何网络连接**（`Network comms: NOT FOUND`），无数据遥测，绝不会将您的密码上传至任何服务器。
- **本地系统级加密**：所有九宫格图案与登录凭据均通过 Windows 原生 `CryptProtectData`（`CRYPTPROTECT_LOCAL_MACHINE`）加密后仅保存在本机 `HKLM` 注册表中。
- **VirusTotal 公开查杀报告**：[点击查看完整 VirusTotal 检测报告](https://www.virustotal.com/gui/file/53140c7a7b72d31485289e5a6ad3b0a04e93987d27ee3c09f31a6f130e5e6f1a/detection)  
  *说明：Microsoft Defender、卡巴斯基、Bitdefender、ESET 等全部 62 款主流杀毒引擎均为绿灯通过。仅 DeepInstinct 的 1 项 AI 启发式提示（1/63）及沙箱的“加载未签名 DLL”提示，均因本个人免费工具未购买商业数字签名、且需注册系统锁屏插件 DLL 所致，属正常误报，可放心使用。*

**免责声明（简体中文）**  
本软件按**“现状”（AS IS）**免费提供，不附带任何明示或暗示的担保。由于本软件涉及 Windows 系统锁屏身份验证组件（`LogonUI`），在安装前请务必确保您牢记原 Windows 账户密码或 PIN 码作为备用解锁方式。因用户操作不当、遗忘密码或特殊系统环境兼容性导致的无法登录、数据丢失或其他损失，作者不承担任何法律或赔偿责任。
