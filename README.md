# FP6U3 UMA Research — TexHoo ZNR / Ryzen 7 7730U

**Case study / experimental UEFI utilities.** 28–29 November 2026. A single physical TexHoo ZNR with 32 GiB DDR4 was tested. The factory AMI menu offered up to 4 GiB of reserved UMA. Windows successfully booted with 8 and 16 GiB, and subsequently with 8 GiB again. No modified ROM image was flashed. Firmware settings were persistently changed through the firmware's configuration path; this is not a risk-free or universal tool.

## Results / resultados

| Configuration | Windows dedicated GPU memory | Usable system RAM (approx.) |
|---|---:|---:|
| Factory menu maximum | 4 GiB | 27.9 GiB |
| First successful experiment | 8 GiB | 23.9 GiB |
| Second successful experiment | 16 GiB | 15.9 GiB |
| Final configuration, after factory 2 GiB reset | 8 GiB | 23.9 GiB |

![Windows 8 GiB](evidence/windows-8g.jpg)

![Windows 16 GiB](evidence/windows-16g.jpg)

## Scope and risk / alcance y riesgo

- Tested on one machine: Ryzen 7 7730U, Radeon Vega 8, 32 GiB DDR4-3200; AMI Aptio V core 5.19, FP6U3 0.06 x64, setup UI 2.20.1276, build string `02/08/2025 11:53:12` (as displayed, date format not inferred). ZEDK build `20260224`.
- Do not run on another board or BIOS version on the basis of a matching CPU alone. Hard-coded GUIDs, IFR signatures, offsets and an AMD private protocol are firmware-specific.
- Firmware saves can write SPI and trigger memory reinitialization. Clear CMOS is not a guaranteed recovery method. A verified independent recovery path is strongly recommended before experimenting. The test machine lacked one; that is not recommended practice.
- The HII menu expansion is temporary. Persistent UMA settings are separate. Entering stock Setup may display 2G even when 16G is active; discarding changes preserved 16G in the observed test. Saving stock settings can reset the allocation.
- No claims about increased GPU compute, bandwidth, benchmark gains, or long-term stability. UMA is reserved system DDR4, not separate GDDR. Cold-power-cycle persistence and controlled benchmarks were not documented.

## Findings

The crucial difference was the order: set the manufacturer AMI `Setup` UMA field first, then submit the original AMD CBS graphics form with the same value. Verify AMI, AMD CBS and APCB before rebooting. Prior attempts changed one configuration at a time, or attempted a broad form submission which failed. The stock firmware handles the update; the successful applications do not directly call SetVariable or APCB write/flush methods.

See [technical report and exact successful sequence (Spanish)](docs/INVESTIGACION.md).

## Contents

- `src/` — five original C sources from the successful workflow.
- `bin/` — the exact EFI files retained from that workflow, not newly substituted builds.
- `evidence/` — photos of menu, diagnostic readbacks and Windows. Review before making public.
- `SHA256SUMS.txt` — SHA-256 of the archived source and binaries.
- `build.sh` — reproducible compile recipe using Clang and LLD (17.0.0 used in the verification). `ExternalOpen` uses `-Os`, the other four use `-O2`. The five rebuilt files matched the corresponding archived files after ignoring the PE/COFF timestamp; physical tests were on the archived binaries.

## Credits and publication

Hardware investigation, physical testing and results: repository owner (add your preferred attribution). AI-assisted analysis and C tool development: ChatGPT (OpenAI). Upstream concepts and dependencies: [ZEDK](https://github.com/kohlschuetter/zedk), [Smokeless UMAF](https://github.com/DavidS95/Smokeless_UMAF), [TianoCore EDK II](https://github.com/tianocore/edk2), [UEFI specifications](https://uefi.org/specifications). Firmware belongs to its respective rights holders. This is an independent board-specific case study, not an official TexHoo/AMD tool or a fork of Smokeless.

This archive intentionally excludes the BIOS dumps, full IFR dumps, NVRAM dumps, AMI utilities, and third-party binaries (including ZEDK and Smokeless). Obtain dependencies from upstream. The source contains a short exact IFR signature for identifying the target form; review redistribution rights and choose a license before public release. No license has been selected on your behalf. Consider publishing the report and evidence first, then sources and releases after review. The repository has not been uploaded to GitHub.
