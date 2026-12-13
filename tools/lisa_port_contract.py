"""Run a LISA behavioral contract using a complete VC4.2 owner and a native Wine caller."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import uuid

from build_link_host import verified_host
from matching_build import input_hashes, toolchain, windows_path
from matching_core import Coff
from port_records import ROOT, bootstrap
from port_behavior import CONTRACTS, build_contract_owner
from source_audit import definitions

OWNER = "decomp/src/lisa3d.c"


def read(path):
    return json.loads(path.read_bytes())


def digest(data):
    return hashlib.sha256(data).hexdigest()


def mutate_statement(source, symbol, statement, old, new):
    """Locate code tokens in one definition; splice only the changed token span."""
    text = source.decode("latin1")  # offsets are byte offsets, including CRLF and non-ASCII comments
    matches = [d for d in definitions(text.replace("\r", " "), include_offsets=True) if d["symbol"] == symbol]
    if len(matches) != 1 or "body_span" not in matches[0]:
        raise ValueError("Expected one complete definition of " + symbol)
    definition = matches[0]
    lexer = re.compile(r"\w+|->|[^\s]", re.ASCII)
    tokens = list(lexer.finditer(definition["body"]))  # source_audit already masked comments and literals
    words = [t.group() for t in tokens]
    expected = lexer.findall(statement)
    edit = lexer.findall(old)

    def unique_offset(sequence, needle, *, statement_start=False):
        offsets = [i for i in range(len(sequence)) if sequence[i:i+len(needle)] == needle
                   and (not statement_start or i == 0 or sequence[i-1] in (";", "{", "}", ":"))]
        if len(offsets) != 1 or not needle:
            raise ValueError("Missing or ambiguous mutation site in " + symbol)
        return offsets[0]

    i = unique_offset(words, expected, statement_start=True) + unique_offset(expected, edit)
    start = definition["body_span"][0]
    # Replace tokens individually so embedded comments and original whitespace survive.
    for j in reversed(range(len(edit))):
        t = tokens[i+j]
        a, b = start+t.start(), start+t.end()
        source = source[:a] + (new.encode("ascii") if j == 0 else b"") + source[b:]
    return source


def owner_comparison(manifest_path, rva):
    from workflow import protected
    from port_behavior import tracked_functions

    manifest = read(manifest_path)
    report = read(manifest_path.with_name("comparison.json"))
    path = manifest_path.relative_to(ROOT).as_posix()
    if (manifest["inputs"] != input_hashes(ROOT) or report["inputs"] != manifest["inputs"]
            or report["artifacts"].get(path) != digest(manifest_path.read_bytes())
            or set(manifest["objects"]) != {OWNER}):
        raise ValueError("Stale or unrelated owner comparison")
    owner_rvas = {n for n, row in tracked_functions(ROOT).items() if row["source_path"] == OWNER}
    rows = {row["rva"]: row for row in report["functions"]}
    if set(rows) != owner_rvas or rows[rva]["implementation"]["form"] != "c":
        raise ValueError("Missing complete owner or assembly-free target")
    required = owner_rvas & protected(ROOT, None)
    if any(rows[n]["state"] not in ("relocation_match", "exact_function") for n in required):
        raise ValueError("Complete-owner regression")
    return dict(manifest=path, root=rows[rva], protected=len(required), compared=len(rows))


def compiler_environment(compiler):
    env = os.environ.copy()
    for key in list(env):
        if key.upper() in ("CL", "_CL_", "LINK", "_LINK_", "_LIB_", "LIBPATH"):
            del env[key]
    env.update(
        WINEDEBUG="-all",
        WINEPREFIX=os.environ["IGNITION_MATCH_WINEPREFIX"],
        INCLUDE=windows_path(compiler / "include"),
        LIB=windows_path(compiler / "lib"),
    )
    return env


def compile_negative(output, owner, wrong):
    """Change only the source and output paths of the measured full-owner command."""
    object_path = output / "mutation.obj"
    measured = owner["command"]
    expected_paths = ["/Fo" + windows_path(ROOT / owner["object"]), windows_path(ROOT / OWNER)]
    if measured[-2:] != expected_paths:
        raise ValueError("Unexpected source or output path in the candidate compiler invocation")
    compiler = toolchain(ROOT)
    env = compiler_environment(compiler)
    with tempfile.TemporaryDirectory(dir=os.environ["RACING_BUILD_SCRATCH"]) as temp:
        # A distinct real path is visible to an already-running Wine server as well.
        source = Path(temp) / "lisa3d.c"
        # VC4.2 searches beside the translation unit for its quoted local headers.
        for header in (ROOT / OWNER).parent.glob("*.h"):
            shutil.copyfile(header, source.parent / header.name)
        source.write_bytes(wrong)
        command = [*measured[:-2], "/Fo" + windows_path(object_path), windows_path(source)]
        with (output / "mutation-compiler.log").open("wb") as log:
            subprocess.run(
                command,
                cwd=output,
                env=env,
                stdout=log,
                stderr=subprocess.STDOUT,
                check=True,
                timeout=120,
            )
    raw = object_path.read_bytes()
    return dict(
        object=object_path.relative_to(ROOT).as_posix(),
        sha256=digest(raw),
        source_sha256=digest(wrong),
        command=command,
    )


def native_smoke(output, variants, caller, symbol, link_report):
    from lisa_command_tables import bind_packet_loop
    from vendor_runtime import rename_imports

    compiler = toolchain(ROOT)
    host, _ = verified_host(ROOT, compiler)
    if link_report["state"] != "linked_vendor_unverified":
        raise ValueError("Supply a verified production link report")
    vendor = Path(link_report["image"]).parent
    support = read(vendor / "arguments.json")
    env = compiler_environment(compiler)
    driver = output / "driver.obj"
    subprocess.run(
        [
            "wine",
            str(compiler / "bin/CL.EXE"),
            "/nologo",
            "/c",
            "/TC",
            "/O2",
            "/Gy",
            "/I" + windows_path(ROOT / "decomp/include"),
            "/I" + windows_path(output),
            "/Fo" + windows_path(driver),
            windows_path(caller),
        ],
        env=env,
        check=True,
    )
    results = {}
    for name, src in variants.items():
        directory = output / name
        directory.mkdir()
        args = [
            "/NOLOGO",
            "/ENTRY:mainCRTStartup",
            "/SUBSYSTEM:CONSOLE",
            "/MACHINE:I386",
            "/OPT:REF",
            "/INCREMENTAL:NO",
            "/OUT:smoke.exe",
            "/MAP:smoke.map",
            "driver.obj",
        ]
        raw = (ROOT / src["object"]).read_bytes()
        if digest(raw) != src["sha256"]:
            raise ValueError("Modified owner object")
        shutil.copyfile(driver, directory / "driver.obj")
        for arg in support:
            if arg.startswith("/") or not arg.lower().endswith((".obj", ".lib")):
                continue
            if Path(arg).name != arg:
                raise ValueError("Expected a local production linker input")
            destination = directory / arg
            if arg == "lisa3d.obj":
                bound, _ = rename_imports(bind_packet_loop(raw))
                if Coff(bound).function(symbol) != Coff(raw).function(symbol):
                    raise ValueError("Production binding changed the tested callback")
                destination.write_bytes(bound)
            else:
                data = (vendor / arg).read_bytes()
                if digest(data) != link_report["artifact_hashes"].get(str(vendor / arg)):
                    raise ValueError("Unbound production linker input: " + arg)
                destination.write_bytes(data)
            args.append(arg)
        if "lisa3d.obj" not in args:
            raise ValueError("Smoke link omits candidate owner")
        (directory / "smoke.rsp").write_text(
            "".join('"' + a + '"\n' for a in args), encoding="cp1252"
        )
        with (directory / "link.log").open("wb") as log:
            subprocess.run(
                [str(host), str(compiler / "bin/LINK.EXE"), "@smoke.rsp"],
                cwd=directory,
                env=env,
                stdout=log,
                stderr=subprocess.STDOUT,
                check=True,
            )
        image = directory / "smoke.exe"
        result = subprocess.run(
            ["wine", str(image)], cwd=directory, env=env, capture_output=True, timeout=60
        )
        (directory / "run.log").write_bytes(result.stdout + result.stderr)
        results[name] = dict(exit_code=result.returncode, image_sha256=digest(image.read_bytes()))
    return results


def run_contract(name, fixture, caller, statement, old, new, prepare_caller=None):
    contract = CONTRACTS[name]
    if not __debug__:
        raise RuntimeError("The differential checks require Python assertions")
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--production-link", type=Path, help="Qualified vendor-runtime/result.json")
    parser.add_argument("--owner-manifest", type=Path, help="Fresh shared complete-owner build")
    args = parser.parse_args()
    if not args.production_link or not os.environ.get("RACING_BUILD_SCRATCH"):
        parser.error("Supply --production-link under the workspace storage launcher")

    bootstrap(ROOT)
    output = ROOT / contract.evidence_dir / uuid.uuid4().hex
    output.mkdir(parents=True)
    print("Contract evidence:", output, flush=True)
    candidate = (ROOT / OWNER).read_bytes()
    wrong = mutate_statement(candidate, contract.coff_symbol.removeprefix("_"), statement, old, new)
    owner_manifest = args.owner_manifest.resolve() if args.owner_manifest else build_contract_owner(ROOT, OWNER)
    receipt = owner_comparison(owner_manifest, contract.rva)
    (output / "candidate.json").write_text(json.dumps(receipt, indent=2) + "\n")
    manifest = read(ROOT / receipt["manifest"])
    if manifest["inputs"][OWNER] != digest(candidate):
        raise ValueError("Candidate source digest changed during compilation")
    owner = manifest["objects"][OWNER]
    objects = {"candidate": owner, "negative": compile_negative(output, owner, wrong)}
    variants = {}
    for name, item in objects.items():
        raw = (ROOT / item["object"]).read_bytes()
        if digest(raw) != item["sha256"]:
            raise ValueError("Modified full-owner object: " + name)
        variants[name] = fixture.linked_body(raw)
    if variants["candidate"] == variants["negative"]:
        raise ValueError("Mutation produced identical callback instructions")
    sources = {"candidate": digest(candidate), "negative": digest(wrong)}
    cases = fixture.compare(variants)
    if prepare_caller:
        prepare_caller(output)
    native = native_smoke(output, objects, caller, contract.coff_symbol, read(args.production_link))
    result = dict(
        target=fixture.target["sha256"].lower(),
        sources=sources,
        cases=cases,
        native=native,
        candidate_comparison=receipt,
        negative_compilation=objects["negative"],
        production_link_sha256=digest(args.production_link.read_bytes()),
    )
    (output / "result.json").write_text(json.dumps(result, indent=2) + "\n")
    failures = [
        r["case"]
        for r in cases
        if not r["comparisons"]["candidate"]["final_equal"]
        or not r["comparisons"]["candidate"]["ordered_writes_equal"]
    ]
    negatives = [r["case"] for r in cases if not r["comparisons"]["negative"]["final_equal"]]
    if (
        failures
        or not negatives
        or native["candidate"]["exit_code"] != 0
        or native["negative"]["exit_code"] != contract.negative_exit
    ):
        raise ValueError(
            f"Contract failures {failures}, negative detections {len(negatives)}, native {native}"
        )
    print(
        f"{len(cases)} complete cases passed; {len(negatives)} detected the mutation. Caller smoke passed."
    )
