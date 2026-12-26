# Touchpad Pattern Login (Windows 触控板九宫格锁屏登录)
<img width="100" height="30" alt="{B61196CF-53B7-4217-B5BD-121A2C9FBD70}" src="https://github.com/user-attachments/assets/ecf01579-e384-4852-b152-3fe09ce8ff73" /> [![Latest Version](https://img.shields.io/badge/LatestVersion-v2.2.1-Green)](https://github.com/simonchen/TouchpadPatternLogin/releases) [![VirusTotal](https://img.shields.io/badge/Virustotal-Clean-Green)](https://www.virustotal.com/gui/file/bf035eec9e413eb8e14f56658e2d8b4b2604a22ef2b01fa0fd020554ba703010/detection) ![Zero Network](https://img.shields.io/badge/Zero-network-Green)

<img width="474" height="280" alt="{160B7459-62BE-48C5-A0A5-4AC1F87CC6A8}" src="https://github.com/user-attachments/assets/96b4e601-5135-4337-87ef-edc30805c7d2" /> <img width="225" height="186" alt="{A766D70C-0356-447D-8141-8B4B7763FAE9}" src="https://github.com/user-attachments/assets/d09d33c8-e7d4-4dd0-9877-1ba51c695d71" />

[English](https://github.com/simonchen/TouchpadPatternLogin/tree/main) | [简体中文](Readme_zh.md)

---

<a id="en"></a>

A lightweight, clean, green (portable) native Windows Credential Provider that allows you to unlock your Windows PC by drawing a 3×3 pattern on your Precision Touchpad (with optional mouse & touchscreen support).

### Why TouchpadPatternLogin?
- **Native Replacement for Picture Password**: Fills the gap left by Windows removing Picture Password, offering gesture sign-in on laptops without fingerprint readers or Windows Hello cameras.
- **True System-Level Credential Provider**: A native `ICredentialProvider` DLL running inside `LogonUI` on the Windows Secure Desktop—working reliably at cold boot, sleep/hibernate, and `Win + L` lock screens (not a user-mode screen overlay).
- **Built for Precision Touchpads**: Captures raw multi-touch coordinates via Windows Raw Input for blind 3×3 pattern drawing without moving the cursor, with optional mouse and touchscreen support.
- **Zero Bloat & Local DPAPI Encryption**: Pure static Win32 C++ with zero runtime dependencies, no background services, zero network access, and local Windows `CryptProtectData` encryption.

### Security & VirusTotal Verification

- **Zero Network Access**: Verified by sandbox dynamic analysis—this software makes zero network connections (`Network comms: NOT FOUND`), contains no telemetry, and never transmits your credentials anywhere.
- **Local DPAPI Encryption**: All pattern data and Windows credentials are encrypted locally using Windows native `CryptProtectData` (`CRYPTPROTECT_LOCAL_MACHINE`) and stored exclusively in your local `HKLM` registry.
- **Windows SmartScreen Prompt**: When launching `TouchpadPatternConfig.exe` for the first time, Microsoft Defender SmartScreen may display an *"Unknown publisher"* warning (as it does not use an expensive commercial EV code-signing certificate). Click **More info** -> **Run anyway** to proceed.
- **VirusTotal Scan Report**: [View Full VirusTotal Analysis](https://www.virustotal.com/gui/file/bf035eec9e413eb8e14f56658e2d8b4b2604a22ef2b01fa0fd020554ba703010/detection)
  *Note: Clean across all 62 major antivirus engines (Microsoft Defender, Kaspersky, Bitdefender, ESET, etc.). The single heuristic flag from DeepInstinct (1/63) and the Sigma notice ("Unsigned DLL Loaded by Windows Utility") are expected false positives because this independent freeware binary is unsigned and registers a Windows Credential Provider DLL.*
  
### System Requirements
- **OS**: Windows 10 (version 1809 or later) / Windows 11 (`64-bit / x64`)
- **Hardware**: A laptop with a `Windows Precision Touchpad` (recommended), or any PC with a mouse / touchscreen when Allow `Mouse/Touch Draw` is enabled.

### Package Contents
- `TouchpadPatternConfig.exe` — Configuration & Credential Provider installer utility (Administrator privileges required).
- `TouchpadPatternCP.dll` — Windows Credential Provider COM DLL loaded by `LogonUI.exe`.

> **Important**: Keep both files in the same permanent folder (e.g., `C:\Program Files\TouchpadPatternLogin\`). Do not move or rename the folder after clicking **Install Plugin**, as Windows registers the DLL's absolute path.

### Quick Start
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

### Key Features
- **First-of-Its-Kind Android-Style Pattern Lock for Windows**: Brings intuitive mobile-style 3×3 gesture pattern unlocking natively to the Windows `LogonUI` lock screen (`Win + L`).
- **Clean, Portable & Virus-Free**: 100% pure native C++ Win32 implementation with zero external runtime dependencies (no .NET or Visual C++ Redistributable needed), no background resident services, no telemetry/network access, and clean one-click uninstallation.
- **Precision Touchpad & Pointer Support**: Captures Precision Touchpad gestures directly via Windows Raw Input (`HID`), or optionally enables `Allow Mouse/Touch Draw` for mouse and touchscreen devices.
- **Hardware-Backed Security (DPAPI)**: Your pattern and Windows account credentials are encrypted via Windows `CryptProtectData` (`CRYPTPROTECT_LOCAL_MACHINE`) and stored securely in `HKLM`.
- **Customizable Feel**: Adjust node Snap Ratio (`1.5–4.0`) and Reset Delay (ms), and test your pattern accuracy in real time before locking.
- **Bilingual UI**: Built-in instant toggle between English and Simplified Chinese (`中文 / English`).

### Custom Lock-Screen Widgets & Plugin SDK
<img width="280" height="270" alt="{80764D72-319E-4E06-BC4C-A617F761E2A8}" src="https://github.com/user-attachments/assets/0d6e9312-ba3f-4cb0-b46f-017e1f125aa9" />    <img width="280" height="267" alt="{EDBE038E-F0C0-46DA-842C-9FD5CC751F59}" src="https://github.com/user-attachments/assets/281933d4-dd8a-4ac7-9838-4dcb2d28d789" />

**TouchpadPatternLogin** supports native C/C++ lock-screen widget plugins (`plugins\*.dll`) through a lightweight, pure-C ABI contract (`PatternWidgetSDK.h`). Plugins run inside the lock-screen overlay with isolated storage under `%ProgramData%\TouchpadPatternLogin\widgets\`.

- **Official Reference Plugin**: Check out [`extension_CalWidget/`](https://github.com/simonchen/TouchpadPatternLogin/tree/main/extension_CalWidget) for the complete open-source implementation of the built-in **Calendar & TODO** widget (`CalendarWidget.dll`).
- **Build Your Own**: Read the **[Widget Plugin Development Guide](https://github.com/simonchen/TouchpadPatternLogin/wiki)** to create and deploy custom lock-screen widgets.

### Troubleshooting & Safe Recovery
- **Forgot pattern or need standard password**: On the Windows lock screen, select `Sign-in options` (or click the `Password` tile in the bottom-left corner) to sign in with your normal Windows password/PIN.
- **Uninstall**: Run `TouchpadPatternConfig.exe` and click `Uninstall Plugin`.
- **Manual Registry Removal** (if files were deleted before uninstalling):
  Remove the CLSID `{8A7B9C12-4E3D-4F5A-9B8C-1D2E3F4A5B6C}` under `HKLM\SOFTWARE\Microsoft\Windows\CurrentVersion\Authentication\Credential Providers` and `HKCR\CLSID` (also optionally remove `HKLM\SOFTWARE\TouchpadPatternLogin`).

## Disclaimer & Copyright

### Disclaimer
This software is provided "AS IS", without warranty of any kind, express or implied, including but not limited to the warranties of merchantability, fitness for a particular purpose, and non-infringement. Because this tool integrates with the Windows authentication subsystem (`LogonUI`), please ensure you always remember your standard Windows account password or PIN as a backup sign-in method before installing. In no event shall the author be held liable for any data loss, system lockout, security breach, or direct/indirect damages arising from the use, modification, or inability to use this software.

### Copyright & License
Copyright © 2026 simonchen (Envy Chen). All Rights Reserved.  

1. **Permitted Use**  
   You are granted a non-exclusive, non-transferable license to download, install, and use this software free of charge strictly for **personal, educational, and non-commercial purposes**.  

2. **Redistribution**  
   Unmodified copies of the original release packages may be redistributed non-commercially, provided that this copyright notice, disclaimer, and proper attribution to the original author are kept intact.  

3. **Restrictions**  
   Commercial use, paid distribution, bundling with third-party installers/software, and reverse engineering, decompiling, or disassembling the precompiled binaries are strictly prohibited without prior written permission from the author.  

4. **Reservation of Rights**  
   All rights not expressly granted herein are reserved by the copyright holder. 
