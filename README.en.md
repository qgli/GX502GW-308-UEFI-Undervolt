# GX502GW-308-UEFI-Undervolt

[简体中文](README.md) · **English** · [日本語](README.ja.md) · [Firmware search](analysis/README.md)　|　[Project page and menu preview](https://qgli.github.io/GX502GW-308-UEFI-Undervolt/?lang=en)

This UEFI application sets equal CPU core and cache voltage offsets on the **ROG Zephyrus S GX502GW with an i7-9750H and BIOS 308**. It checks the offset before starting Windows. It requires no Intel XTU or background service. Hyper-V, WSL2 and VT-d can stay enabled.

The menu saves the chosen profile. At each boot it applies the offset or verifies a retained value. It leaves the factory BIOS image and saved BIOS voltage settings unchanged.

> [!CAUTION]
> **GX502GW.308 only. Updating to 310 or 312 may be irreversible.** [ASUS EZ Flash guidance](https://www.asus.com/support/faq/1008859/) disallows downgrades. Access to a 308 download does not guarantee a rollback. Older firmware may lack security fixes. Do not force a downgrade or cross-flash another GX502 model.

> [!IMPORTANT]
> **Task Manager may miss Turbo Boost.** HWiNFO and Armoury Crate still showed boost under the same load. See [Microsoft's Hyper-V note](https://learn.microsoft.com/en-us/troubleshoot/windows-client/performance/task-manager-shows-incorrect-cpu-speed) and [how to check](docs/VALIDATION.md#turbo-boost).

## Check compatibility

Run these commands in Windows PowerShell. Expect GX502GW, GX502GW.308 and i7-9750H.

~~~powershell
(Get-CimInstance Win32_BaseBoard).Product
(Get-CimInstance Win32_BIOS).SMBIOSBIOSVersion
(Get-CimInstance Win32_Processor).Name
~~~

Run [Inspect-Target.ps1](tools/Inspect-Target.ps1) to check the disk. The system partition must be GPT partition 1 on the internal NVMe, with 512-byte logical sectors, start LBA 4096 and size 300 MiB. Do not repartition to fit. The firmware, loader and CPU offset support must pass the checks. The app cannot unlock a locked CPU.

Back up your data and verify that the original Windows Boot Manager starts independently before testing.

## Build

[Source ZIP](https://github.com/qgli/GX502GW-308-UEFI-Undervolt/archive/refs/heads/main.zip) · [Original 308 and dependencies](docs/DOWNLOADS.md) · [Local enrollment and recovery](docs/BUILD.md)

From the repository root on x86-64 Linux or WSL, after installing the dependencies, run the following. These steps do not change the boot order.

~~~sh
make verify test   # Check manifests and run simulations
make probe         # Build the separate read-only probe
make prepare       # Fetch 308 from Microsoft and extract boot art locally
make unbound       # Build check only. Do not deploy this output
make vm            # Optional QEMU tests
~~~

For a personal build, generate private/target.json on the target machine as described in the guide, then run make local. The program checks the exact EFI system partition and Windows loader. No universal boot image is supplied. Keep the target, loader and bound build private.

## Controls

The initial profile is stock. The other presets are −30.27, −49.80 and −59.57 mV. Change [profiles.json](profiles.json) and rebuild to adjust them. Start at stock. An excessive offset can cause crashes, incorrect calculations or data loss.

| Key | Action |
| --- | --- |
| ↑ / ↓ or 0–3 | Select a profile. Any key pauses the 10-second countdown |
| Enter | Save and boot. Timeout attempts the saved profile |
| 0 or Esc, then Enter | Save and boot at stock voltage |
| L | Cycle English, Simplified Chinese and Japanese |
| I / P / V | View locks, power and temperature limits, or check Windows loader |
| F / T | Toggle aspect ratio or text view |
| F8 | Boot internal Windows or trusted USB media once at stock voltage |
| F12 / Q | Restart into BIOS setup or exit to firmware |

**Recovery** — press 0 then Enter during the countdown. If the menu stops with a warning, power off completely before a cold boot. The menu cannot detect Windows crashes after handoff. Use the original Windows Boot Manager if the menu is unavailable.

## Firmware search

Run `make research` in the repository root and open `analysis/index.html`. Search 217 forms, 5,713 questions and 329 modules in BIOS 308 by name, offset or GUID. Scripts can read `analysis/forms.jsonl`. A listed option may be hidden or inactive.

[Research](analysis/README.md) · [Tests](docs/VALIDATION.md) · [Contributor guide](AGENTS.md) · [MIT](LICENSE) · [Notices](NOTICE.md)
