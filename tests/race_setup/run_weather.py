"""Compare Race_InitWeather and exercise the stage-three scene."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from setup_cases import Setup, CANDIDATE, WEATHER
from port_leaf_contract import run


if __name__ == '__main__':
    oracle = Setup(ROOT, WEATHER)
    run('race-weather-init-v1', 'decomp/src/weather_init.c', 'decomp/src/race.c',
        '_Race_InitSceneryObjects', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('if (Lisa_CreateDynamicObject(g_weatherDescriptors553030 + index, (const LisaObjectMesh *)mesh, (void *)2, 200, 0, 1000, 0) == -1) {',
                      '1000', '999')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings,
        runtime=oracle.runtime)
