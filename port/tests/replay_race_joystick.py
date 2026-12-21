"""Compare pause and retry controller decisions with Windows, then drive a live race."""
from itertools import product
import struct
import subprocess

from replay_joystick import ROOT, JoystickPollOracle, words
from input_joystick_poll.run import DATA

# RdRaceJoystick fields in declaration order. Axes and button are sampled by
# the Windows poll hook. The last two fields are effects, not stored globals.
FIELDS = (
    'racePaused', 'pauseMenuSelection', 'ConfirmationPromptType', 'lastHotkeyScancode',
    'PlayerCarChoice', 'raceResultsSelection', 'resultsCreditSpendDelay', 'ChampionshipCredits',
    'gameMode', 'raceNetworkState', 'TimeTrialActive', 'IsAttractDemoMode', 'raceTrialLimitFlag',
    None, None, None, 'inputJoystickPreviousX', 'inputJoystickPreviousY',
    'AudioCdTrackMode', 'ScreenSizeSetting', 'raceExitRequested', 'racePausePending',
)
ADDR = dict(DATA, _g_AudioCdTrackMode=0x639497)
SURFACE = DATA['_g_gameSurfaceBuffer']


class Menus(JoystickPollOracle):
    def _hook(self, name):
        original = super()._hook(name)

        def hook(uc, addr, size, data):
            if name == '_Joystick_PollDevices':
                for field, value in zip(FIELDS, self.state, strict=True):
                    if field:
                        uc.mem_write(ADDR['_g_' + field], words(value))
                uc.mem_write(DATA['_g_inputJoystickAxisX'], words(self.state[16]))
                uc.mem_write(DATA['_g_inputJoystickAxisY'], words(self.state[17]))
                uc.mem_write(DATA['_g_cdAudioMediaPresent'], words(int(self.count > 0)))
                uc.mem_write(DATA['_g_cdTrackCount'], words(self.count))
                uc.mem_write(DATA['_g_CurrentTrackIndex'], words(0))
                uc.mem_write(SURFACE, b'\x55' * 256)
            original(uc, addr, size, data)
        return hook

    def expected(self, vm, case):
        self.count, *self.state = case
        x, y, button = self.state[13:16]
        self.observe(vm, True, ax0=x, ax1=y, btn0=button)
        result = [struct.unpack('<i', vm.uc.mem_read(ADDR['_g_' + field], 4))[0] if field else value
                  for field, value in zip(FIELDS, self.state, strict=True)]
        frame = vm.uc.mem_read(SURFACE, 256)
        assert frame in (bytes(256), b'\x55' * 256)
        return (*result, int('_Audio_PlayCDTrack' in self.events), int(frame == bytes(256)))


def cases():
    axes = (-100, -26, -25, -24, 0, 24, 25, 26, 100)
    for y, previous, row, button, network in product(axes, (-1, 0, 1), range(4), range(2), (2, 4)):
        yield (8, 1, row, 0, 0, 0, 0, 0, 3, 0, network, 0, 0, 0, 0, y, button, 0, previous, 2, row, 0, 0)
    for row, credits, mode, trial, demo in product(range(4), (0, 1), range(2), range(2), range(2)):
        yield (8, 1, row, 0, 0, 0, 0, 0, credits, mode, 2, trial, demo, 0, 0, 0, 1, 0, 0, 0, 3, 0, 0)
    for x, previous, music, count, y in product(axes, (-1, 0, 1), (1, 2, 8), (0, 8), (0, 25)):
        yield (count, 1, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, x, y, 0, previous, 0, music, 0, 0, 0)
    for y, previous, button, choice, credits, last, available in product(
            axes, (-1, 0, 1), range(2), range(2), (0, 3), (0, 200, 208), range(2)):
        yield (8, 0, 0, 0, last, 7, available, choice, credits, 0, 2, 0, 0, 0, 0, y, button,
               0, previous, 0, 0, 0, 0)


def main(binary=ROOT / 'port/build-san/rd_input_tests'):
    oracle = Menus()
    vm = oracle.engine(None)
    samples = list(cases())
    result = subprocess.check_output([binary, '--race-joystick'],
                                     input=b''.join(words(*s, 0, 0) for s in samples))
    for sample, actual in zip(samples, struct.iter_unpack('<24i', result), strict=True):
        expected = oracle.expected(vm, sample)
        assert actual == expected, (sample, actual, expected)
    print(f'Matched {len(samples)} Windows pause and championship joystick polls')
    subprocess.run([binary.with_name('rd_camera_tests'), '--race-joystick'], check=True)
    print('Checked live controller navigation, CD mode, resume, credit retry and quit')


if __name__ == '__main__':
    main()
