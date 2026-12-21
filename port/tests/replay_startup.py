"""Replay the startup clock and diff the Windows hardware breakpoint stream."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

from replay_driving import BINARY, ROOT


def main():
    baseline = ROOT / 'build/traces/baseline_original.ndjson'
    rows = [json.loads(line) for line in baseline.read_text().splitlines()]
    sites = {r['site'] for r in rows}
    assert sites == {'Game_ProcessFrame', 'Menu_Tick', 'Audio_CheckCDMediaPresent', 'Audio_InitCDTracks'}
    assert len(rows) >= 20 and rows[0]['site'] == 'Game_ProcessFrame'
    # Replay only environmental inputs. The final entry may be a frame start
    # before the next timer sample, in which case that sample is unobserved.
    samples = [r['scalars']['g_nativeLastFrameTime'] for r in rows if r['site'] == 'Menu_Tick']
    assert samples
    if rows[-1]['site'] == 'Game_ProcessFrame':
        samples.append(samples[-1])
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as folder:
        actual = Path(folder) / 'startup.ndjson'

        def compare(inputs, assets=ROOT / 'build/port-assets'):
            with actual.open('w') as output:
                subprocess.run([BINARY, '--startup-trace', assets],
                               input=json.dumps(inputs), stdout=output, text=True, check=True)
            result = subprocess.run([sys.executable, '-B', ROOT / 'tools/port_trace.py',
                                     'diff', baseline, actual], capture_output=True, text=True)
            report = json.loads(result.stdout)
            assert result.returncode == int(not report['match']), result.stderr
            return report

        inputs = dict(limit=len(rows), clock_ms=samples)
        aligned = compare(inputs)
        assert aligned['match'] and aligned['matched_ticks'] == len(rows), aligned
        print('Recorded clock and native headless CD backend', aligned)
        changed = compare(dict(inputs, clock_ms=[t + 1 for t in samples]))
        assert changed['first_divergence']['field'] == '$.scalars.g_nativeLastFrameTime', changed
        # Keep the recorded clock unchanged and independently vary the disc.
        assets = Path(folder)
        (assets / 'data').symlink_to(ROOT / 'build/port-assets/data', target_is_directory=True)
        toc = dict(leadout_frame=48649, tracks=[dict(track=1, frame=150, type='data'),
                                               dict(track=2, frame=25690, type='audio')])
        (assets / 'toc.json').write_text(json.dumps(dict(kernel_toc=toc)))
        changed = compare(inputs, assets)['first_divergence']
        assert changed['field'] == '$.scalars.g_cdTrackCount' and changed['actual'] == 2, changed
        print('Detected changed clock and disc track count')


if __name__ == '__main__':
    main()
