# GX502GW-308-UEFI-Undervolt

[简体中文](README.md) · [English](README.en.md) · **日本語** · [ファームウェア検索](analysis/README.md)　|　[プロジェクトページ・メニューのプレビュー](https://qgli.github.io/GX502GW-308-UEFI-Undervolt/?lang=ja)

**ROG Zephyrus S GX502GW（i7-9750H、BIOS 308）** 向けに、Windows の起動前に CPU のコアとキャッシュに同じ負の電圧オフセットを設定する UEFI アプリです。設定値を読み戻して確認し、Windows を起動します。Intel XTU や常駐サービスは不要で、Hyper-V、WSL2、VT-d は有効のまま使えます。

選択した設定を保存し、起動のたびにオフセットを適用します。値が保持されている場合は、その値を検証します。純正 BIOS や BIOS に保存された電圧設定は変更しません。

> [!CAUTION]
> **GX502GW.308 専用です。310 や 312 に更新すると、308 に戻せない可能性があります。** [ASUS の EZ Flash ガイド](https://www.asus.com/support/faq/1008859/)ではダウングレードを認めていません。308 のファイルが入手できても、書き戻せるとは限りません。古い BIOS には未適用のセキュリティ修正があります。強制的な書き戻しや別機種の BIOS の使用は避けてください。

> [!IMPORTANT]
> **タスク マネージャーにターボ時の周波数が反映されない場合があります。** 開発機では同じ負荷で HWiNFO と Armoury Crate にターボ動作が表示されました。[Microsoft の解説](https://learn.microsoft.com/en-us/troubleshoot/windows-client/performance/task-manager-shows-incorrect-cpu-speed)と[確認方法](docs/VALIDATION.md#turbo-boost)をご覧ください。

## 動作条件

Windows PowerShell で GX502GW、GX502GW.308、i7-9750H であることを確認してください。

~~~powershell
(Get-CimInstance Win32_BaseBoard).Product
(Get-CimInstance Win32_BIOS).SMBIOSBIOSVersion
(Get-CimInstance Win32_Processor).Name
~~~

[Inspect-Target.ps1](tools/Inspect-Target.ps1) でディスク構成を確認できます。内蔵 NVMe の GPT 第 1 パーティションがシステム領域で、論理セクター 512 バイト、開始 LBA 4096、容量 300 MiB の構成に対応します。使用のためにパーティションを変更しないでください。

ファームウェアと起動ファイルの検証に合格し、CPU が電圧オフセットに対応している必要があります。ロック解除機能はありません。データをバックアップし、標準の Windows Boot Manager から単独で起動できることを確認してください。

## ビルド

[ソース ZIP](https://github.com/qgli/GX502GW-308-UEFI-Undervolt/archive/refs/heads/main.zip) · [純正 308 と依存ツール](docs/DOWNLOADS.md) · [ビルドと復旧](docs/BUILD.md)

x86-64 Linux または WSL で依存ツールを用意し、プロジェクトのルートで実行します。以下の操作では起動順序は変わりません。

~~~sh
make verify test   # 検証とシミュレーション
make probe         # 読み取り専用ツール
make prepare       # Microsoft から 308 を入手し、起動画像を抽出
make unbound       # ビルドの確認専用。実機には導入しないでください
make vm            # 任意の QEMU テスト
~~~

実機用には、対象機で private/target.json を作成してから make local を実行します。EFI システムパーティションと Windows の起動ファイルを照合するため、汎用の起動イメージは配布していません。個別設定や起動ファイル、実機用 EFI は公開しないでください。

## 操作方法

初期値は定格です。ほかに −30.27、−49.80、−59.57 mV を選べます。[profiles.json](profiles.json) を編集して再ビルドすると変更できます。まず定格から試してください。過度の低電圧化はフリーズや計算エラー、データ破損を招くおそれがあります。

| キー | 操作 |
| --- | --- |
| ↑ / ↓ または 0–3 | 選択。キーを押すと 10 秒のカウントダウンが停止 |
| Enter | 保存して起動。時間切れの場合は前回の設定で起動 |
| 0 または Esc の後に Enter | 定格を保存して起動 |
| L | 英語・簡体字中国語・日本語を切り替え |
| I / P / V | ロック、電力・温度制限の表示、Windows 起動ファイルの検証 |
| F / T | 縦横比・テキスト表示の切り替え |
| F8 | 今回のみ定格で内蔵 Windows または信頼できる USB から起動 |
| F12 / Q | BIOS 設定へ再起動・ファームウェアへ戻る |

起動に失敗したら、カウントダウン中に 0、Enter の順に押してください。警告で停止した場合は一度完全に電源を切ってください。Windows 起動後の障害は検出できません。メニューが開けない場合は標準の Windows Boot Manager を使ってください。

## ファームウェア検索

プロジェクト直下で `make research` を実行し、`analysis/index.html` を開きます。BIOS 308 の 217 フォーム、5,713 項目、329 モジュールを名前、オフセット、GUID で検索できます。スクリプトからは `analysis/forms.jsonl` を利用できます。項目があっても表示や動作は保証されません。

[ファームウェア解析](analysis/README.md) · [テスト](docs/VALIDATION.md) · [開発ガイド](AGENTS.md) · [MIT](LICENSE) · [第三者の権利](NOTICE.md)
