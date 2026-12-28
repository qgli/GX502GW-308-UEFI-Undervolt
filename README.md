# GX502GW-308-UEFI-Undervolt

> [!CAUTION]
> **已经在用 308？如果你想保留本项目的降压功能，请先别升级 BIOS。**
>
> **仅限 ASUS GX502GW · BIOS 308。升级到 310 / 312 后，请按可能无法退回 308 来做决定。**
> 华硕的 [EZ Flash 官方说明](https://www.asus.com/support/faq/1008859/) 明确不允许降级。下载到 308 文件也不能保证能刷回去。请先核对 Windows Update 和华硕工具中的固件更新。保留旧版会错过后续安全修复，请自行权衡。
>
> **Already on 308? An update may be irreversible.** This project requires GX502GW.308. Do not assume that 310 or 312 can be rolled back. Keeping old firmware can mean missing security fixes.
>
> **308 をお使いの方へ。更新後に 308 へ戻せない可能性があります。** 対象は GX502GW の BIOS 308 のみです。旧版を使い続ける場合はセキュリティ更新との兼ね合いもご検討ください。

> [!IMPORTANT]
> **已知显示问题 · 任务管理器可能看不到睿频。** 在参考机上，任务管理器的 CPU 速度看起来停在基础频率附近，同一负载下 HWiNFO 和 Armoury Crate 仍显示睿频。仅凭任务管理器无法判断睿频是否失效。尚未证实该现象由降压引起。
>
> **Known issue · Task Manager may miss Turbo Boost.** Compare the same workload in HWiNFO or Performance Monitor. This observation alone does not establish a loss of boost or a GXBoot regression.
>
> **既知の表示問題** · タスク マネージャーにターボ時のクロックが表示されない場合があります。同じ負荷で HWiNFO などの値も確認してください。
>
> [Microsoft guidance / 微软说明](https://learn.microsoft.com/en-us/troubleshoot/windows-client/performance/task-manager-shows-incorrect-cpu-speed) · [Check actual clocks / 核对方法](docs/VALIDATION.md#turbo-boost)

**ASUS ROG Zephyrus S GX502GW · BIOS GX502GW.308 only · Intel Core i7-9750H**

A pre-OS voltage-offset menu with English, Simplified Chinese and Japanese UI, a separate read-only diagnostic, and a searchable firmware research toolkit. The menu identifies the machine, checks the firmware and loader, verifies Core and Cache offsets, then hands off to Windows Boot Manager.

Other BIOS versions are unsupported. Never force a downgrade or flash the GX502GW capsule onto another GX502 model.

[Original 308 and dependencies](docs/DOWNLOADS.md) · [Build and recovery](docs/BUILD.md) · [Firmware research](analysis/README.md) · [Tests](docs/VALIDATION.md) · [AI handoff](AGENTS.md)

## 先确认型号与版本

**仅支持 GX502GW 的 308 BIOS。** GX502 是一个系列，型号后缀必须一致。310、312 需要先回到 308 才可能满足条件，但华硕的通用说明不允许降级。没有对应机型的官方支持路径就请停在这里。306 低于目标版本，同样不能直接使用。获取原版 308 只为本地提取启动图和研究菜单，运行本项目不会自动刷写 BIOS。

| 检查项 | 当前要求 |
| --- | --- |
| 主板 / 固件日期 | GX502GW / GX502GW.308 / 2020-02-15 |
| 处理器 | i7-9750H，CPUID 0x906EA，OC 锁未置位且核心与缓存支持偏移 |
| 内部引导 | Windows Boot Manager，NVMe GPT，逻辑扇区 512 字节，系统分区为第 1 分区，起始 LBA 4096，大小 300 MiB |
| 固件核对 | 329 个参考模块中至少 316 个匹配，前五个必须匹配，不能有差异 |
| 其他机器 | 可用离线工具做研究。不同机型、CPU、固件版本或分区布局都需要单独适配 |

在 Windows PowerShell 中先查看型号，无需安装任何驱动。

    (Get-CimInstance Win32_BaseBoard).Product
    (Get-CimInstance Win32_BIOS).SMBIOSBIOSVersion
    (Get-CimInstance Win32_Processor).Name

磁盘布局可用 [Inspect-Target.ps1](tools/Inspect-Target.ps1) 核对。默认只读，不输出分区 GUID。**严禁上传个人 target.json、引导器、绑定后的 EFI 或固件变量。**

## Quick start · 快速开始

[Download source](https://github.com/qgli/GX502GW-308-UEFI-Undervolt/archive/refs/heads/main.zip) or clone the project on x86-64 Linux / WSL. Install the [listed dependencies](docs/DOWNLOADS.md) first.

    git clone https://github.com/qgli/GX502GW-308-UEFI-Undervolt.git
    cd GX502GW-308-UEFI-Undervolt
    make verify test
    make probe
    make prepare
    make unbound
    make vm

- **Read-only check** · make probe builds a separate diagnostic. It needs no firmware download or personal target. Its output is build/probe/BOOTX64.EFI.
- **Original components** · make prepare retrieves the [Microsoft-hosted original 308 CAB](https://catalog.s.download.windowsupdate.com/c/msdownload/update/driver/drvs/2020/04/catcab_89e8bef7518fa9a8d4f1f355eb05cac8de4aaafb.cab), checks the CAB and capsule hashes and extracts the original boot art locally. [Catalog entry](https://www.catalog.update.microsoft.com/ScopedViewInline.aspx?updateid=ba9416a4-6d8c-4fda-9c33-f64ecd862024).
- **Offline research** · make research generates analysis/index.html and analysis/forms.jsonl locally. Search 217 forms, 5,713 question records and 329 module references.
- **Private build** · make unbound cannot match a real Windows installation. Read [the enrollment and recovery guide](docs/BUILD.md) before using make local. The project does not install a boot entry, ship a universal EFI or sign images for Secure Boot.

## 操作与档位

| 档位 | Core + Cache | 用途 |
| --- | ---: | --- |
| 0 | 0.00 mV | 默认原压和手动恢复 |
| 1 | −30.27 mV | 轻度 |
| 2 | −49.80 mV | 参考设备上的日常档 |
| 3 | −59.57 mV | 较大偏移，风险更高 |

每颗 CPU 的稳定范围不同。[profiles.json](profiles.json) 控制三个非零档位，初始选择为 0。负偏移可能导致计算错误、崩溃和数据损坏。读回一致不能证明长期稳定。做好备份，保留原生 Windows Boot Manager 和恢复密钥，不要用重要数据测试。

上下选档，Enter 保存并启动。默认等待 10 秒后尝试已保存档位。任意键暂停倒计时。恢复原压请按 **0 再按 Enter**。EFI 看不到 Windows 接管后的崩溃。保留偏移不一致时应完全关机再冷启动。

| Key | Action | 操作 |
| --- | --- | --- |
| L | English → 简体中文 → 日本語 | 本次启动切换语言 |
| I / P / V | Locks / limits / verify loader | 锁项、功耗及温度、引导校验 |
| F / T | Aspect / text | 屏幕比例、文本视图 |
| F8 | One-time boot at stock voltage | 单次启动内置系统或可信 U 盘，不改已存档位 |
| F12 | Restart to BIOS setup | 重启进入 BIOS |
| Q | Exit to firmware | 退出菜单，先尝试恢复已核对的保留偏移 |

## 日本語

対象は **GX502GW、BIOS 308、Core i7-9750H** のみです。310・312 や別機種では使用できません。ASUS が正式に対応していないダウングレードは行わないでください。電圧の変更にはデータ破損や起動失敗のリスクがあります。初期値は 0 mV です。L で日本語に切り替え、0 と Enter で定格に戻します。異常時のメッセージは英語です。

## Contributing

For other GX502 variants, open an issue with the exact board suffix, BIOS version, CPU and non-identifying layout details. Never post serial numbers, full disk identifiers, keys or raw private firmware dumps. Start new ports with read-only checks and independent fixtures.

Original code is [MIT licensed](LICENSE). See [third-party notices](NOTICE.md). Independent community project, unaffiliated with ASUS, Intel or Microsoft.
