"""Verify the complete HUD font loader against original effects and real native callees."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import uuid

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from build_link_host import verified_host
from matching_build import input_hashes, toolchain, windows_path
from matching_core import Coff
from port_records import bootstrap
from port_behavior import build_contract_owner, compiled_language, tracked_functions
from lisa_port_contract import mutate_statement
from vendor_runtime import rename_imports

OWNER = "decomp/src/race_hud_load.c"
SYMBOL = "_sub_0041AC40"
RVA = 0x1AC40


def read(path):
    return json.loads(path.read_bytes())


def digest(data):
    return hashlib.sha256(data).hexdigest()


def owner_comparison(manifest_path):
    from workflow import protected

    manifest=read(manifest_path)
    report=read(manifest_path.with_name('comparison.json'))
    relative=manifest_path.relative_to(ROOT).as_posix()
    if (set(manifest['objects'])!={OWNER} or manifest['inputs']!=input_hashes(ROOT)
            or report['inputs']!=manifest['inputs']
            or report['artifacts'].get(relative)!=digest(manifest_path.read_bytes())):
        raise ValueError('Stale or unrelated complete-owner comparison')
    rows={r['rva']:r for r in report['functions']}
    expected={r for r,row in tracked_functions(ROOT).items() if row['source_path']==OWNER}
    required=expected & protected(ROOT,None)
    if (set(rows)!=expected or rows[RVA]['implementation']['form']!='c'
            or any(rows[r]['state']not in ('relocation_match','exact_function')for r in required)):
        raise ValueError('Missing complete owner, assembly-bearing target or protected regression')
    if compiled_language(ROOT,OWNER,manifest_path,manifest,toolchain(ROOT),read(ROOT/'decomp/matching.json'))!='C':
        raise ValueError('Expected a measured /TC owner')
    return dict(manifest=relative,root=rows[RVA],protected=len(required),compared=len(rows))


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
    """Compile the function-scoped wrong-publication control in its complete owner."""
    object_path = output / "wrong-slot.obj"
    measured = owner["command"]
    expected_paths = ["/Fo" + windows_path(ROOT / owner["object"]), windows_path(ROOT / OWNER)]
    if measured[-2:] != expected_paths:
        raise ValueError("Unexpected source or output path in the candidate compiler invocation")
    compiler = toolchain(ROOT)
    env = compiler_environment(compiler)
    with tempfile.TemporaryDirectory(dir=os.environ["RACING_BUILD_SCRATCH"]) as temp:
        # A distinct real path is visible to an already-running Wine server as well.
        source = Path(temp) / "race_hud_load.c"
        # VC4.2 searches beside the translation unit for its quoted local headers.
        for header in (ROOT / OWNER).parent.glob("*.h"):
            shutil.copyfile(header, source.parent / header.name)
        source.write_bytes(wrong)
        command = [*measured[:-2], "/Fo" + windows_path(object_path), windows_path(source)]
        with (output / "wrong-slot-compiler.log").open("wb") as log:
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


def native_smoke(output, variants, link_report):
    compiler = toolchain(ROOT)
    host, _ = verified_host(ROOT, compiler)
    if link_report["state"] != "linked_vendor_unverified":
        raise ValueError("Supply a verified production link report")
    vendor = Path(link_report["image"]).parent
    support = read(vendor / "arguments.json")
    env = compiler_environment(compiler)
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
        make_fonts(directory)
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
            if arg == "race_hud_load.obj":
                bound, _ = rename_imports(raw)
                if Coff(bound).function(SYMBOL) != Coff(raw).function(SYMBOL):
                    raise ValueError("Production binding changed the tested function")
                destination.write_bytes(bound)
            else:
                data = (vendor / arg).read_bytes()
                if digest(data) != link_report["artifact_hashes"].get(str(vendor / arg)):
                    raise ValueError("Unbound production linker input: " + arg)
                destination.write_bytes(data)
            args.append(arg)
        if "race_hud_load.obj" not in args:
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


def make_fonts(directory):
    import struct
    from contract import names
    fonts=directory/'FONTS'
    fonts.mkdir()
    (fonts/'IGNITION.FNT').write_bytes(bytes(range(32)))
    for i,name in enumerate(names):
        header=bytearray(2124)
        header[:4]=b'LFT\0'
        struct.pack_into('<HHHH',header,4,100,256+i,16+i,32+i)
        for j in range(224):
            struct.pack_into('<i',header,12+4*j,-1)
            struct.pack_into('<H',header,1676+2*j,i+1)
        (fonts/name).write_bytes(header)


def main():
    if not __debug__:
        raise RuntimeError('The differential checks require Python assertions')
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--production-link',type=Path)
    parser.add_argument('--owner-manifest',type=Path)
    args=parser.parse_args()
    if not args.production_link or not os.environ.get('RACING_BUILD_SCRATCH'):
        parser.error('Supply --production-link under the workspace storage launcher')
    bootstrap(ROOT)
    from contract import compare,linked_body,target
    output=ROOT/'build/hud-font-contract'/uuid.uuid4().hex
    output.mkdir(parents=True)
    print('Contract evidence:',output,flush=True)
    candidate=(ROOT/OWNER).read_bytes()
    wrong=mutate_statement(candidate,SYMBOL.removeprefix('_'),
        'g_raceHudAssetHandles[17] = (GfxSpriteHandle *)(uintptr_t)(uint32_t)handle;', '17', '16')
    manifest_path=args.owner_manifest.resolve()if args.owner_manifest else build_contract_owner(ROOT,OWNER)
    receipt=owner_comparison(manifest_path)
    (output/'candidate.json').write_text(json.dumps(receipt,indent=2)+'\n')
    manifest=read(manifest_path)
    if manifest['inputs'][OWNER]!=digest(candidate):raise ValueError('Owner changed during compilation')
    objects={'candidate':manifest['objects'][OWNER]}
    objects['negative']=compile_negative(output,objects['candidate'],wrong)
    variants={}
    for name,item in objects.items():
        raw=(ROOT/item['object']).read_bytes()
        if digest(raw)!=item['sha256']:raise ValueError('Modified full-owner object: '+name)
        variants[name]=linked_body(raw)
    if variants['candidate']==variants['negative']:raise ValueError('Identical wrong-slot control')
    cases=compare(variants)
    native=native_smoke(output,objects,read(args.production_link))
    result=dict(target=target['sha256'].lower(),sources={'candidate':digest(candidate),'negative':digest(wrong)},
        cases=cases,native=native,candidate_comparison=receipt,negative_compilation=objects['negative'],
        production_link_sha256=digest(args.production_link.read_bytes()))
    (output/'result.json').write_text(json.dumps(result,indent=2)+'\n')
    failures=[r['case']for r in cases if not all(r['comparisons']['candidate'][key]for key in ('final_equal','ordered_writes_equal'))]
    detections=sum(not r['comparisons']['negative']['final_equal']for r in cases)
    if failures or not detections or {k:v['exit_code']for k,v in native.items()}!={'candidate':0,'negative':42}:
        raise ValueError(f'Contract failures {failures}, detections {detections}, native {native}')
    print(f'{len(cases)} complete cases passed; {detections} detected the wrong slot. Native caller passed.')

if __name__=='__main__':main()
