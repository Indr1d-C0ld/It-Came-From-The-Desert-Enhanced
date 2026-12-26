# From the Amiga clock to the night watch

[English](../README.en.md) · [Italiano](../README.md)

These probes belong to the HTML/JavaScript prototype (episode 042). The `npm` commands work in the [`v0.42.0`](https://github.com/Indr1d-C0ld/Segnale-57/tree/v0.42.0) tag, which still has the build files.

## Two kinds of evidence

The source release includes probes for selected m68000 routines and tests of the new browser game. The probes compare bytes, counters and branch decisions. The browser tests exercise the enhanced design. The four-stop night street, social consequences, conversations and visible windows are project additions.

## Reproduce the probes

Run `npm run build` first. The OFS reader extracts the disk images locally and the HUNK loader relocates the supported Amiga shell. Run `npm run research` to recreate these tables under the ignored directory `analysis/research/`.

| Probe | Cases | What it checks |
| --- | ---: | --- |
| [proof038](../analysis/scripts/proof038.py) | 16 | How the evidence and ant information entries are appended to a menu. Also checks the DOS labels in SHELL.EXE. |
| [choice039](../analysis/scripts/choice039.py) | 30 | Which selection consumes the evidence option and which advances an information counter. |
| [recall040](../analysis/scripts/recall040.py) | 512 | Selection of the first set bit and the difference between new and previously presented evidence. |
| [ledger041](../analysis/scripts/ledger041.py) | 512 | A per-day word table, evidence masks and the branch at the day-counter threshold. |
| [night042](../analysis/scripts/night042.py) | 120 | The connection between minute ticks, the hourly defense routine and midnight damage. |

The tests use temporary ELF images, run on the m68000 CPU model and compare captured state with an independently calculated expectation. They cover selected paths. They do not emulate the full Amiga hardware or demonstrate equivalent behavior in the DOS executable.

### Midnight ordering

The 042 probe calls 0x15406 once per simulated minute, starting at 21:00. The hourly handler at 0x14AC4 runs before the clock reaches midnight. The damage handler at 0x14C5C sees the outgoing day before 0x1544A decrements the counter. At the end of day fifteen the game clamps the counter to zero and sets the ending word to 3.

The matrix combines fifteen daily lists, two states of flag 233 and four defense profiles. It compares 25,704 bytes across 120 cases. The damage vector is clear at 22:00 and 23:00. Twenty-eight cases have a nonempty vector at midnight. Calls at 0x18CFE, 0x19020, 0x17108, 0x16126 and 0x172A2 are stubbed. Early lists are relocated together to avoid the ELF header.

## Optional static inspection

The wrappers use [Indr1d-C0ld/rea](https://github.com/Indr1d-C0ld/rea) with its Ghidra provider. Supply a working checkout of REA, a Ghidra installation and a compatible JDK. The local analysis used Ghidra 12.1.4 and JDK 25.

```bash
export REA_ROOT=/path/to/rea
export GHIDRA_INSTALL_DIR=/path/to/ghidra
export JAVA_HOME=/path/to/jdk
bash analysis/rea/night042.sh
```

The generated slice, JSON and log stay in `analysis/rea/`. For a fragment that jumps outside its boundaries, inspect the enclosing routine as well. The original memory offsets in the probes refer to the supported Amiga build. Avoid committing binaries, decompiled listings and generated resource tables.
