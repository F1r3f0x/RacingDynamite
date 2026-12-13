"""Run the private original-vs-C batch contract and its native caller smoke on Linux."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile
import uuid

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from build_link_host import verified_host
from lisa_command_tables import bind_packet_loop
from matching_build import build, toolchain, windows_path
from matching_core import Coff
from port_records import bootstrap
from vendor_runtime import rename_imports

OWNER = "decomp/src/lisa3d.c"
SYMBOL = "_Lisa_EmitTexturedPolygonBatch"
RVA = 0x4BB90


def read(path):
    return json.loads(path.read_bytes())


def digest(data):
    return hashlib.sha256(data).hexdigest()


def compile_owner(output):
    from verify_matching import run
    from windows_tracking import inventory

    manifest = build(ROOT, [OWNER])
    rows = [
        r["rva"]
        for r in inventory(ROOT)
        if r.get("source_path") == OWNER and r["analysis_stage"] == "reconstructed"
    ]
    report = run(ROOT, rows, manifest, False)
    baseline = [
        json.loads(line) for line in (ROOT / "tracking/baseline.jsonl").read_bytes().splitlines()
    ]
    protected = {
        r["rva"] for r in baseline if r["owner"] == OWNER and r["state"] == "relocation_match"
    }
    matches = {r["rva"] for r in report["functions"] if r["state"] == "relocation_match"}
    result = next(r for r in report["functions"] if r["rva"] == RVA)
    if protected - matches or result["implementation"]["form"] != "c":
        raise ValueError("Complete-owner regression or assembly-bearing target")
    receipt = dict(
        manifest=manifest.relative_to(ROOT).as_posix(),
        root=result,
        protected=len(protected),
        compared=len(rows),
    )
    output.write_text(json.dumps(receipt, indent=2) + "\n")
    return receipt


def compiler_environment(compiler):
    env = os.environ.copy()
    for key in ("CL", "_CL_", "LINK", "_LINK_", "_LIB_", "LIBPATH"):
        env.pop(key, None)
    env.update(
        WINEDEBUG="-all",
        WINEPREFIX=os.environ["IGNITION_MATCH_WINEPREFIX"],
        INCLUDE=windows_path(compiler / "include"),
        LIB=windows_path(compiler / "lib"),
    )
    return env


def compile_negative(output, owner, wrong):
    """Change only the source and output paths of the measured full-owner command."""
    object_path = output / "wrong-depth.obj"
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
        with (output / "wrong-depth-compiler.log").open("wb") as log:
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


def native_smoke(output, variants, expected, link_report):
    compiler = toolchain(ROOT)
    host, _ = verified_host(ROOT, compiler)
    if link_report["state"] != "linked_vendor_unverified":
        raise ValueError("Supply a verified production link report")
    vendor = Path(link_report["image"]).parent
    support = read(vendor / "arguments.json")
    env = compiler_environment(compiler)
    (output / "expected.h").write_text(
        "#include <stdint.h>\nstatic const uint32_t expected[] = {"
        + ", ".join(hex(v) + "u" for v in expected)
        + "};\n"
    )
    source = Path(__file__).with_name("caller.c")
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
            windows_path(source),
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
                if Coff(bound).function(SYMBOL) != Coff(raw).function(SYMBOL):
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


def main():
    if not __debug__:
        raise RuntimeError("The differential checks require Python assertions")
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--production-link", type=Path, help="Qualified vendor-runtime/result.json")
    args = parser.parse_args()
    if not args.production_link or not os.environ.get("RACING_BUILD_SCRATCH"):
        parser.error("Supply --production-link under the workspace storage launcher")
    from contract import compare, linked_body, one, packets, target

    bootstrap(ROOT)
    output = ROOT / "build/lisa-batch-contract" / uuid.uuid4().hex
    output.mkdir(parents=True)
    print("Contract evidence:", output, flush=True)
    candidate = (ROOT / OWNER).read_bytes()
    correct = b"a = Lisa_ScaleSceneDepthDelta(z2, mean);"
    if candidate.count(correct) != 1:
        raise ValueError("Update the negative control for the current third-vertex expression")
    wrong = candidate.replace(correct, b"a = Lisa_ScaleSceneDepthDelta(z1, mean);")
    receipt = compile_owner(output / "candidate.json")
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
        variants[name] = linked_body(raw)
    if variants["candidate"] == variants["negative"]:
        raise ValueError("Wrong-depth mutation produced identical callback instructions")
    sources = {"candidate": digest(candidate), "negative": digest(wrong)}
    cases = compare(variants)
    _, _, reference = one(None, ["visible", "left", "visible"])
    expected = struct.unpack("<34I", reference.mem_read(packets, 136))
    native = native_smoke(
        output,
        objects,
        expected,
        read(args.production_link),
    )
    result = dict(
        target=target["sha256"].lower(),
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
        or native["negative"]["exit_code"] != 42
    ):
        raise ValueError(
            f"Contract failures {failures}, negative detections {len(negatives)}, native {native}"
        )
    print(
        f"{len(cases)} complete cases passed; {len(negatives)} detected the wrong third depth. Caller smoke passed."
    )


if __name__ == "__main__":
    main()
