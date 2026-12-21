"""Schedule ordinary press/release pairs and explicit idle frames in menu replays."""


def key_args(taps):
    return [arg for i, scan in enumerate(taps) if scan is not None
            for arg in ('--hold', str(scan), str(i*2), str(i*2 + 1))]


def car_route(taps):
    # Use only for routes whose horizontal keys all select cars. After a
    # press the 16 ms replay clock needs 16 polls to clear the 400 delay.
    result = []
    for key in taps:
        result.append(key)
        if key in (203, 205):
            result.extend([None]*8)
    return result
