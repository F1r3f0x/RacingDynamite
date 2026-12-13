# Racing Dynamite

A pure C port of the Windows version of Ignition (1997). The import preserves the existing recovered source, assembly, annotations and authenticated VC4.2 comparison results. Existing C++ owners are migration targets. The first accepted C port is the LISA textured-polygon batch at RVA `0x4BB90`. It passes differential and native caller checks and still differs from the original in machine code. See the [tested behavior and coverage limits](docs/lisa_batch_port.md).

## Getting started

With Python 3.13 or later and Git, run:

```sh
python tools/port_records.py bootstrap
python tools/port_check.py
python tools/port_status.py --rva 0x4bb90
```

The bootstrap builds a local SQLite database from the versioned records. Public checks use only repository inputs. To reproduce game comparisons, supply your own authenticated Windows executable at the path in `decomp/target.json` and the toolchain in `decomp/toolchain.lock.json`. Install locked Python dependencies with `uv sync --frozen`. See [the workflow](docs/workflow.md) and [the import record](docs/migration.md).

The recovered source and tools retain their existing license and attribution. See [LICENSE](LICENSE) and [AUTHORS](AUTHORS).
