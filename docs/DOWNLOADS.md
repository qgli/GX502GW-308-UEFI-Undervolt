# Downloads · 获取组件 · ダウンロード

**GX502GW.308 only.** A download is not a recovery or downgrade procedure. The official ASUS instructions [disallow downgrading](https://www.asus.com/support/faq/1008859/). The project does not flash firmware.

## Original 308

- [Microsoft Update Catalog entry](https://www.catalog.update.microsoft.com/ScopedViewInline.aspx?updateid=ba9416a4-6d8c-4fda-9c33-f64ecd862024) · [Download the original Microsoft-hosted CAB](https://catalog.s.download.windowsupdate.com/c/msdownload/update/driver/drvs/2020/04/catcab_89e8bef7518fa9a8d4f1f355eb05cac8de4aaafb.cab) · [ASUS model support](https://www.asus.com/supportonly/gx502gw/helpdesk_bios/)
- CAB SHA-256 **ef28869277edbf09b2729f7a070dfbdb3e6ba7ef43bce4bba0942b0814bb1aaa**
- GX502GW.308, 16,779,264 bytes, SHA-256 **290270366278739a86a1dc647cb0778429a4c0c8081fbfee2637900d2c49eaf3**
- Original boot art, 480 × 270, SHA-256 **a24e170d971e4e3ba9d3e9febc3659ef807d8e7c85c5779d0e82436a568b51f3**

Use **make prepare** to fetch and verify the CAB and extract only the capsule and boot art. No INF installation or firmware update occurs. cabextract can warn about trailing data in the signed CAB. The script verifies both the full download and extracted bytes and stops on any discrepancy. A known-good offline copy can be supplied with **python3 tools/prepare.py --capsule /path/to/GX502GW.308**. The local cache in downloads/ also accepts the original filenames of the two tool ZIPs. Never substitute a different board or turn off the hash checks.

## Toolchain

Use x86-64 Ubuntu 22.04 or a compatible environment. [WSL installation](https://learn.microsoft.com/windows/wsl/install) · [Ubuntu packages](https://packages.ubuntu.com/jammy/) · [GNU-EFI](https://sourceforge.net/projects/gnu-efi/) · [Pillow](https://pypi.org/project/pillow/) · [QEMU](https://www.qemu.org/download/) · [OVMF](https://packages.ubuntu.com/jammy/ovmf).

    sudo apt update
    sudo apt install git build-essential binutils gnu-efi python3 python3-venv curl ca-certificates cabextract
    sudo apt install qemu-system-x86 ovmf seabios mtools gdisk dosfstools
    python3 -m venv .venv
    . .venv/bin/activate
    python -m pip install 'Pillow>=9.1'

- The first apt line of packages supports compiling and extracting assets. The second supplies optional VM tests. Python 3.10 or newer is recommended. Python 3.14 with Pillow 13.0.0 was used for the release check.
- As part of prepare, [UEFIExtract 0.40.0 for Linux x64](https://github.com/LongSoft/UEFITool/releases/download/0.40.0/UEFIExtract_0.40.0_x64_linux.zip) is verified before execution. Only make research needs [IFRExtractor-RS 1.6.1](https://github.com/LongSoft/IFRExtractor-RS/releases/download/v1.6.1/ifrextractor_1.6.1_linux.zip). The pinned ZIP hashes are in [tools/prepare.py](../tools/prepare.py).
- Rendering uses your licensed Windows installation at /mnt/c/Windows/Fonts. Use [Windows optional language fonts](https://learn.microsoft.com/windows/deployment/windows-10-missing-fonts) for Japanese and Simplified Chinese. Set GX_FONTS for a different local directory. See [the exact filenames](BUILD.md). The project does not redistribute Windows font files.
- The Windows loader and private disk identity must come from your own machine. No universal ready-to-flash or ready-to-boot menu is provided. The [read-only probe](../analysis/README.md) can be built without fonts, downloads or a private identity.
