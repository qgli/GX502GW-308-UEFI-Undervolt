# 1.5.2 验证边界

| 项目 | 结果 |
| --- | --- |
| 物理 GX502GW · 1.5.1 | 用户确认 ROG 画面衔接。Windows 测量启动记录确认内置菜单与 Windows 引导器，BGRT Displayed=1 |
| 物理 GX502GW · 1.5.2 | 开发机的两次构建一致，内置盘回读通过。此处没有声明其他设备可直接运行 |
| 配置 | 穷举 35990 个三档组合的前缀，互不相同。非法次序、越界、类型错误以及错误的磁盘描述被拒绝 |
| 宿主模拟 | 823 个事务用例、924 个保留状态用例、16 个启动图用例 |
| QEMU 串口 | 23 个场景。包括原压与三档、超时、错误机型、配置损坏、引导文件改变、热重启和恢复失败 |
| QEMU 图形 | 7 组场景。三语页面、语言循环与即时交接、超时、诊断、外部设备、F12、4:3 与等比适配 |
| 308 图像交接 | 模拟原 BGRT 状态 0。独立测试加载器从 XSDT 核对表、坐标与像素。虚拟机未启动真实 Windows |
| 存档 | make verify 对照两套 C 清单与 329 个参考记录。make research 再核对 308 原始 IFR 哈希和全部 5930 条索引行号 |

英文为默认。L 循环切换，不保存语言。主页面、I、P、V、F8、F12 正常提示和 T 提供三语。英文本身可用 UEFI 控制台，中文和日语的 T 使用图形输出绘制简洁文本，避免依赖固件字库。无 GOP 时仅提供英语。早期诊断、异常停机、救援信息等保留英文。主板型号、产品名称、单位、寄存器缩写和 EFI 路径保留原样。设备卷标沿用 ASCII 显示限制。

图形用例使用模拟数字，截图不代表任何真实机器的功耗、温度或锁值。F12 验证固件界面路径，实际跳转前文案可能很短。1.5.2 保留 1.5.1 的 CPU 事务、固件清单、Windows 目标检查和 BGRT 实现。没有新机型硬件测试。

## Turbo Boost

**Known Windows display issue · 任务管理器可能漏报睿频 · ターボ時の周波数表示**

On the reference laptop, HWiNFO and Armoury Crate reported boost clocks while Task Manager appeared to show only base speed. Microsoft documents a [frequency reporting issue when Hyper-V is enabled](https://learn.microsoft.com/en-us/troubleshoot/windows-client/performance/task-manager-shows-incorrect-cpu-speed). The observation on this laptop is consistent with that issue. It does not establish a cause or prove that undervolting disabled Turbo Boost.

1. 接通电源，保持同一电源计划、风扇设置和负载。先核对 Windows 电源计划中是否设有处理器最大频率上限。
2. 在同一段有持续 CPU 活动的时间内，查看 [HWiNFO](https://www.hwinfo.com/download/) 的 Core Clocks 和 Core Effective Clocks，并对照 Armoury Crate。轻载或休眠核心的平均有效频率可能很低。
3. 已启用 Hyper-V 且有相应计数器时，可按微软建议运行 perfmon.exe，添加 **\Hyper-V Hypervisor Logical Processor\Frequency** 并选择活动逻辑处理器。非英文系统的计数器名可能已本地化。
4. 如果多个工具同时显示受限，再核对温度、功耗限制和频率上限。可在相同条件下选择 0 mV 复测。请勿仅因任务管理器的读数而禁用 WSL2、关闭系统防护或重新刷写固件。

This project does not patch Windows Task Manager. The firmware menu cannot control how Windows samples CPU speed.
