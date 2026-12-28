# GXBoot contributor handoff

Only GX502GW.308 is supported. Never force a firmware downgrade. Start with README.md and docs/BUILD.md. Work in a clean clone. User-specific enrollment, physical deployment and firmware research are separate operations.

## Control flow

1. src/probe.c checks SMBIOS, a SHA-256 known answer, exposed firmware sections and the Setup layout. Read src/manifest.h together with analysis/308-reference.tsv. The first five matches, at least 316 matches and zero mismatches are required. N/A means unavailable.
2. src/trial.h checks CPU, OC lock and mailbox allowlist. src/transaction.h handles zero-baseline writes, double readback and recovery. src/retained.h handles a matched warm boot. Never infer safety from the rounded label.
3. src/target.h binds a single internal ESP and a measured Windows file. src/profile.h reads and validates one fixed sector. src/windows.h handles input, verified load, selection, cleanup and handoff. Successful StartImage need not return. No OS watchdog exists.
4. src/visual.h draws RLE layers via GOP. src/bgrt.h manages temporary boot graphics using UEFI ACPI protocols. Keep the native resolution, pixel match and rollback checks. src/devices.h handles F8, src/setup-entry.h handles an explicit F12 request. Do not silently modify BootOrder.
5. ui.py runs art.py, extra.py and locale_ui.py in a shared drawing context. Update all three languages. src/localized.h supplies runtime diagnostics. Keep hardware units and decimal strings intact. Text rescue and exceptions must remain readable on ASCII-only firmware.

## Small changes

- Change magnitudes only in profiles.json. presets.py generates values, labels and a profile namespace. Never reuse an old slot with a new interpretation. Do not edit generated headers.
- Run make research locally, then search analysis/forms.jsonl by prompt, store, offset and version. Read surrounding IFR for conditions. Find code by GUID via analysis/308-reference.tsv. The archive is immutable evidence. A form alone proves neither visibility nor runtime behavior.
- For a new target start with a separate read-only probe and fixture. Validate model, firmware, CPU, board, disk layout, safe recovery and observable behavior independently. Never relax checks to force a match. Keep machine-specific evidence out of Git.
- Use make verify and make test before changing code. After firmware-visible changes run make prepare and make vm. Read docs/VALIDATION.md for the coverage boundary. Test stock, wrong machine, invalid profile, warm retention, partial failure, boot return, language switching and logo handoff. No hardware stimulation is required to work on this repo.
- Do not install an EFI, edit the ESP, change boot variables, write CPU registers or reboot as part of a test. Keep external tooling offline and inside temporary directories when possible.
- Do not commit a real identity.h, target.json, boot logs, Windows loader, user screenshots, variable dumps or builds. Inspect git diff --cached --stat and the staged content. Check NOTICE.md before any public export.
