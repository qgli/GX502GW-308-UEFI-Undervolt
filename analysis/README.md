# GX502GW.308 firmware research

Only the exact GX502GW.308 target is supported. The original 308 capsule can be retrieved from the [Microsoft Update Catalog](https://www.catalog.update.microsoft.com/ScopedViewInline.aspx?updateid=ba9416a4-6d8c-4fda-9c33-f64ecd862024). See [download instructions](../docs/DOWNLOADS.md).

Run **make research** in the repository root to download and verify the inputs, extract the Setup menu and generate the offline search page in analysis/index.html. The web page requires no server. The same data is available to scripts in analysis/forms.jsonl. Generated files stay local. No module containing key material is required for the menu or the index.

| 308 evidence | What to inspect |
| --- | --- |
| Setup IFR, line 3254 | Overclocking Lock. Disabled by default on the 308 reference. The 310 reference defaults to Enabled. CFG Lock is a different control. |
| Lines 4943, 4948 and 4967 | OverClocking Performance Menu, OC feature and XTU interface |
| Lines 5000 and 5016 | Core voltage mode and offset |
| [329 module references](308-reference.tsv) | Module names, GUIDs, section types, lengths and SHA-256 hashes |
| [Saved settings](../src/saved.h) and [power information](../src/limits.h) | Selected firmware preferences and pre-OS package readings |

The 308 English listing has 217 forms and 5,713 entries with a QuestionId. Line numbers count LF bytes. Read surrounding visibility conditions and verify the variable store before interpreting a field. A menu definition alone cannot establish what is visible, writable or active at runtime.

The offline trace followed NvramPei, PlatformInitPreMem, FspmWrapperPeim and SiInitPreMemFsp. These relate to setup data, OC policy, forwarding parameters and early CPU configuration respectively. GXBoot takes a separate temporary pre-OS path. No edits to the firmware image or Setup variables are needed.

The read-only diagnostic is in [diagnostic](diagnostic/). Build it with make probe. Its separate output is build/probe/BOOTX64.EFI. It checks exposed sections and selected settings and returns to firmware. It does not exercise voltage adjustment. The diagnostic and menu both use the same reference manifest.
