# Racing Dynamite

A C/C++ port of the Windows version of Ignition (1997). The import preserves the existing recovered source, assembly, annotations and authenticated VC4.2 comparison results. The first porting target is the LISA textured-polygon batch. It remains partial.

## Getting started

With Python 3.13 or later and Git, run:

```sh
python tools/port_records.py bootstrap
python tools/port_check.py
python tools/port_handoff.py selected --output ../lisa-selected.c
```

The bootstrap builds a local SQLite database from the versioned records. Public checks use only repository inputs. To reproduce game comparisons, supply your own authenticated Windows executable at the path in `decomp/target.json` and the toolchain in `decomp/toolchain.lock.json`. Install locked Python dependencies with `uv sync --frozen`. See [the workflow](docs/workflow.md) and [the import record](docs/migration.md).

The recovered source and tools retain their existing license and attribution. See [LICENSE](LICENSE) and [AUTHORS](AUTHORS).
