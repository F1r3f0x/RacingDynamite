"""Replay Color_StepPalette and its function-scoped control."""
from replay import run


if __name__ == "__main__":
    run('color-step-v1', 'Color_StepPalette', '_ProbeStep',
        ('int32_t change = target_value - current_value;', 'target_value - current_value', 'current_value - target_value'))
