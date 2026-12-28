# GX502GW-308-UEFI-Undervolt

**简体中文** · [English](README.en.md) · [日本語](README.ja.md) · [固件检索](analysis/README.md)　|　[项目网页与菜单预览](https://qgli.github.io/GX502GW-308-UEFI-Undervolt/?lang=zh)

这是一个为 **ROG Zephyrus S GX502GW（i7-9750H，BIOS 308）** 开发的 UEFI 降压工具。它在 Windows 启动前给 CPU 核心和缓存设置相同的负电压偏移，读回核对后进入 Windows。无需安装 Intel XTU 或常驻服务，也无需关闭 Hyper-V、WSL2 或 VT-d。

菜单记住上次选择的档位。每次开机时，程序都会重新检查并应用或确认该偏移。原厂 BIOS 和其中保存的电压设置保持不变。

> [!CAUTION]
> **仅支持 GX502GW.308。已在使用 308 的机主请注意，升级到 310 或 312 后可能无法降回。** [华硕 EZ Flash 说明](https://www.asus.com/support/faq/1008859/)明确不允许降级。能下载到 308 不代表可以刷回。保留旧固件也意味着可能错过安全更新。请勿强制降级或混刷其他 GX502 型号。

> [!IMPORTANT]
> **任务管理器可能看不到睿频。** 参考机上 HWiNFO 和 Armoury Crate 在相同负载下仍显示睿频。微软记录了 [Hyper-V 下的频率显示问题](https://learn.microsoft.com/en-us/troubleshoot/windows-client/performance/task-manager-shows-incorrect-cpu-speed)。请先[核对实际频率](docs/VALIDATION.md#turbo-boost)。

## 使用前检查

1. 在 Windows PowerShell 中运行下列命令，确认结果为 GX502GW、GX502GW.308 和 i7-9750H。
2. 用 [Inspect-Target.ps1](tools/Inspect-Target.ps1) 核对磁盘布局。当前仅支持内置 NVMe 的 GPT 第 1 分区作为系统分区，逻辑扇区 512 字节，起始 LBA 4096，大小 300 MiB。请勿为了适配而重分区。
3. 先备份数据，确认原生 Windows Boot Manager 可独立启动。处理器必须开放偏移功能，固件和引导器也要通过校验。项目不解除硬件锁。

~~~powershell
(Get-CimInstance Win32_BaseBoard).Product
(Get-CimInstance Win32_BIOS).SMBIOSBIOSVersion
(Get-CimInstance Win32_Processor).Name
~~~

## 获取和构建

[源码 ZIP](https://github.com/qgli/GX502GW-308-UEFI-Undervolt/archive/refs/heads/main.zip) · [原版 308 与依赖下载](docs/DOWNLOADS.md) · [构建、机器绑定和恢复](docs/BUILD.md)

在 x86-64 Linux 或 WSL 安装依赖后，从项目根目录运行。下面的命令不会改动启动项。

~~~sh
make verify test   # 校验模块清单，运行模拟测试
make probe         # 构建独立的只读检测工具
make prepare       # 从微软下载 308 并在本地提取启动图
make unbound       # 仅用于检查构建，不能直接部署
make vm            # 可选，在 QEMU 中测试
~~~

实际部署需要按构建文档在本机生成 private/target.json，再运行 make local。程序会检查本机 EFI 系统分区和 Windows 引导器，因此没有通用的可启动镜像。请勿分享个人配置、引导器或绑定后的 EFI。

## 按键和档位

默认原压，另外三档为 −30.27、−49.80 和 −59.57 mV。可在 [profiles.json](profiles.json) 修改步数后重新编译。首次使用请从原压开始。降压过多可能造成死机、计算错误或数据损坏。

| 按键 | 操作 |
| --- | --- |
| ↑ / ↓ 或 0–3 | 选择档位。按任意键暂停 10 秒倒计时 |
| Enter | 保存所选档位并启动。超时尝试上次保存的档位 |
| 0 或 Esc，再按 Enter | 保存原压并启动 |
| L | 切换英语、简体中文、日语 |
| I / P / V | 查看锁项、功耗与温度限制、校验 Windows 引导器 |
| F / T | 切换显示比例、文本视图 |
| F8 | 仅本次按原压进入内置 Windows 或可信 U 盘，不改已保存档位 |
| F12 / Q | 重启进入 BIOS 设置 / 退出到固件 |

**启动失败后**，在倒计时内按 0 再按 Enter。若出现停止警告，请完全关机后再冷启动。菜单无法检测进入 Windows 之后的蓝屏。无法进入菜单时使用原生 Windows Boot Manager。

## 固件检索

在项目根目录运行 `make research`，打开 `analysis/index.html`。可按名称、偏移量或 GUID 检索 308 的 217 个表单、5,713 个问题项和 329 个模块。脚本可直接读取 `analysis/forms.jsonl`。菜单中存在某个选项，不能证明它在本机可见或生效。

[固件分析](analysis/README.md) · [测试记录](docs/VALIDATION.md) · [开发指南](AGENTS.md) · [MIT](LICENSE) · [第三方声明](NOTICE.md)
