# 构建、测试与恢复

**只支持 GX502GW.308 和 i7-9750H。** 310、312 机型只有在厂商明确支持回到 308 且已满足全部条件时才能使用。华硕的[通用说明](https://www.asus.com/support/faq/1008859/)禁止降级。其他型号不能刷入 GX502GW 镜像。

## 最短路径

先按[组件与下载指南](DOWNLOADS.md)准备环境。make probe 只构建独立只读工具。make prepare 下载微软 308 原包和工具并核验，make research 可额外生成 308 菜单搜索页。

在 x86-64 Linux 或 WSL 的工作副本中操作。验证资料只需 Python 3。宿主模拟还需要 make、gcc、GNU-EFI 头文件。完整构建需要 GNU binutils、GNU-EFI x86-64 链接脚本和静态库、Pillow 以及可合法使用的本地字体。用过 GNU-EFI 3.0.13、Pillow 13.0.0、QEMU 6.2 和相应 OVMF。可从 Ubuntu 的 build-essential、gnu-efi、python3-pil、qemu-system-x86、ovmf、seabios、mtools、gdisk、dosfstools 软件包准备工具。Python 3 建议 3.10 以上，Pillow 需要支持 Image.Resampling。

    make verify
    make test
    make unbound
    make prepare
    make vm

- GX_ROOT 默认为 /usr，须含 include/efi、lib/elf_x86_64_efi.lds、lib/crt0-efi-x86_64.o、lib/libgnuefi.a。可指向独立解包的 usr 根目录。老工具依赖可通过 GX_LIB 指向兼容库。mcopy、mmd、sgdisk、mkfs.fat 要能在 PATH 找到。
- GX_FONTS 默认 /mnt/c/Windows/Fonts。需要 segoeui.ttf、seguisb.ttf、segoeuil.ttf、msyh.ttc、msyhbd.ttc、consola.ttf、meiryo.ttc、meiryob.ttc。字体匹配决定字宽。不要把 Windows 字体添加到 Git。
- VM 需要 GX_ROOT 下 bin/qemu-system-x86_64、share/qemu、share/OVMF/{OVMF,OVMF_CODE,OVMF_VARS}.fd 和 GX_VGA 指向的 vgabios-stdvga.bin。仅有 4M 镜像的系统需提供相配的 OVMF 测试环境。确保未设置 PYTHONOPTIMIZE，不要禁用断言。命令从仓库根目录运行。生成物、日志和截图仅保存在本地。
- make test 覆盖无特权模拟。make unbound 生成 build/BOOTX64.EFI，使用空白引导身份，仅用于未绑定构建检查，不能部署。make vm 会重建该目标，用临时磁盘、模拟寄存器和独立测试加载器测试。可以分别运行 make serial 和 make graphics。成功日志应有 PASS，不应有 traceback。

## 修改档位

只改 profiles.json 的 negative_steps。按强度递增填三个整数 1 至 61。0 档恒为原压。实际偏移等于 −1000 × 步数 ÷ 1024 mV。比如 [10,20,30] 对应 −9.77、−19.53、−29.30 mV。上限只用于限制配置范围，不保证这些数值适合某颗 CPU。核心与缓存使用相同偏移，不接受任意寄存器值。

更换组合会更换 512 字节配置的前缀。原组合 [31,51,61] 沿用 GX13 格式。其余组合互不重用。每次 make test、make unbound 或 make local 生成的 build/PROFILE.DAT 都从 0 档开始。旧配置无效且检测到保留电压时会停止，需要完全关机。在硬件身份与恢复路径已确认后再单独评估部署，不要沿用不同组合的旧设置。

## 机器绑定

在 Windows 的本地 NTFS 工作副本中先阅读 [Inspect-Target.ps1](../tools/Inspect-Target.ps1)。运行不带参数的脚本可只读核对主板、CPU、BIOS 和分区几何。某些 Windows 策略会拒绝执行 WSL 网络路径上的未签名脚本，可把 tools 目录复制到可信的 Windows 本地项目目录中阅读并使用。

可选参数 -ExportPrivate 需要管理员权限。它读取实际系统分区的引导器，将其哈希与已签名的微软参考文件比较，一致才生成 private/target.json。文件已存在时会拒绝覆盖。把这一份 JSON 放到构建工作副本的同一路径。该操作不挂载新盘符、不改启动配置、不更改固件。Windows 更新后的文件差异必须单独复核。


仓库不包含可直接部署的个人构建和安装脚本。仅限已独立核对的同款硬件。检查原生 Windows Boot Manager 项、所在 NVMe 上唯一系统 ESP、GPT 分区标识和几何、实际 EFI 文件的微软签名、字节数及 SHA-256。验证依据应来自目标机 ESP 的 EFI/Microsoft/Boot/bootmgfw.efi，不要只用 Windows 目录中的缓存。以下为 private/target.json 的字段示意，示例值有意不可用。

    {
      "Signature": "Valid",
      "Bus": "NVMe",
      "SectorBytes": 512,
      "Partition": 1,
      "StartLBA": 4096,
      "Sectors": 614400,
      "PartitionGuid": "<GPT partition GUID>",
      "Bytes": 0,
      "SHA256": "<64 hex digits>"
    }

make local 仅消费离线记录，生成 build/local/BOOTX64.EFI。mkid.py 只能验证输入格式和标志，无法证明报告真实或代替签名检查。src/identity.h 是临时文件。make unbound 或 make vm 会把它重置为未绑定，不能混用不同构建的输出。Windows 更新引起引导文件变化时先回到原生入口，重新核对真实文件。不要关掉校验。

## 发生异常时

1. 备妥数据备份和独立可用的原生启动路径。没有可靠回退方式的电脑只做离线研究。
2. 仍可进入菜单时按 0 再按 Enter。仅选中不保存。F8 是单次原压，保留上次偏移。若已停止在红色警示页，按提示完全关机后冷启动。热重启可能保留上一次偏移。
3. 如果菜单无法接管，使用固件原生 Windows Boot Manager。核对匹配的 EFI 和同版 PROFILE.DAT 备份，禁止覆盖微软文件。EFI 无法自动检测系统接管后的崩溃。
4. 仅在原压稳定且做好备份后逐步验证。分别记录冷启动、热重启、空闲、轻重负载切换、持续负载及恢复场景。发生崩溃、计算异常或硬件报错时回退原压。不要以一次跑分或请求值读回作为长期稳定依据。


## 输出对应关系

| 文件 | 用途 |
| --- | --- |
| build/probe/BOOTX64.EFI | 独立只读探针。仅用于受信任的 UEFI 测试介质 |
| build/BOOTX64.EFI | 未绑定的测试构建，禁止部署 |
| build/local/BOOTX64.EFI | 仅限已核实目标的个人构建，开发时内部路径为 EFI/GX502GW/GXBOOT.EFI |
| build/PROFILE.DAT | 与个人构建匹配的原压初始文件，位置为同一目标 ESP 上的 EFI/GX502GW/PROFILE.DAT |

先确认系统接受自建 EFI 和恢复路径，切勿覆盖 EFI/Microsoft/Boot/bootmgfw.efi。用独立启动项进行一次性原压验证前，保留原生入口、已验证的启动文件备份和磁盘恢复密钥。EFI 文件与配置需要配对。项目没有自动部署脚本。旧机器可能因平台保护、磁盘布局或 Windows 更新而拒绝运行。
