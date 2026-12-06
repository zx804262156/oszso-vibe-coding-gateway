"""Device pattern verification; restores user settings in finally."""
import copy
import json
import sys
import time
import urllib.error
import urllib.request

if len(sys.argv) not in (2, 3):
    raise SystemExit("Usage: python scripts/check_led_patterns.py http://<device-address> [serial-port]")
base = sys.argv[1].rstrip('/')

def api(path, body=None):
    data = None if body is None else json.dumps(body).encode()
    req = urllib.request.Request(base + path, data, {'Content-Type': 'application/json'})
    with urllib.request.urlopen(req, timeout=3) as response:
        return json.load(response)

def save(config):
    return api('/api/gpt/config', {'enabled': config['enabled'], 'effects': config['effects']})

def preview():
    api('/api/gpt/preview', {'state': 'stopped'})
    time.sleep(0.02)

def samples(seconds):
    values = []
    deadline = time.monotonic() + seconds
    while time.monotonic() < deadline:
        values.append(api('/api/led')['pixel'])
        time.sleep(0.025)
    return values

before = api('/api/gpt')
probe = copy.deepcopy(before)
probe['enabled'] = True
effect = probe['effects']['stopped']
effect.update(color='#FF0000', brightness=16, mode='flash', on_ms=120,
              off_ms=120, count=3, repeat=False, pause_ms=0,
              period_ms=600, duration_ms=3000)
try:
    save(probe)
    preview()
    values = samples(0.85)
    on = [value == 0x100000 for value in values]
    pulses = sum(value and (i == 0 or not on[i - 1]) for i, value in enumerate(on))
    assert pulses == 3, ('finite flash count', pulses, values)

    effect.update(mode='steady')
    save(probe)
    preview()
    assert all(value == 0x100000 for value in samples(0.25)), 'steady must not blink'

    effect.update(mode='off')
    save(probe)
    preview()
    assert all(value == 0 for value in samples(0.25)), 'off must stay dark'

    effect.update(mode='breathe')
    save(probe)
    preview()
    values = samples(1.0)
    levels = [(value >> 16) & 255 for value in values]
    # HTTP sampling can skip the exact peak of a 600 ms cycle; verify a
    # substantial changing envelope rather than requiring a peak sample.
    assert len(set(levels)) >= 5 and max(levels) >= 8 and min(levels) <= 3, ('breathe', levels)

    effect.update(mode='flash', count=2, repeat=True, on_ms=100, off_ms=100, pause_ms=300)
    save(probe)
    preview()
    values = samples(1.35)
    on = [value == 0x100000 for value in values]
    pulses = sum(value and (i == 0 or not on[i - 1]) for i, value in enumerate(on))
    assert pulses == 4, ('repeat flash groups', pulses, values)

    invalid = copy.deepcopy(probe)
    invalid['effects']['stopped']['on_ms'] = 0
    try:
        save(invalid)
        raise AssertionError('zero on-time was accepted')
    except urllib.error.HTTPError as error:
        assert error.code == 400
    assert api('/api/gpt')['effects']['stopped']['on_ms'] == 100

    if len(sys.argv) > 2:
        import serial
        with serial.Serial(sys.argv[2], 115200, timeout=0.2) as port:
            port.dtr = False
            port.rts = True
            time.sleep(0.15)
            port.rts = False
        reloaded = None
        for _ in range(15):
            time.sleep(0.7)
            try:
                reloaded = api('/api/gpt')
                break
            except (OSError, urllib.error.URLError):
                pass
        assert reloaded and reloaded['effects']['stopped'] == probe['effects']['stopped'], 'patterns must survive reboot'
    print('PASS: finite count, repeating groups, steady, off, breathing waveform, invalid timing rejection and persistence.')
finally:
    try:
        api('/api/gpt/preview', {'state': 'cancel'})
    finally:
        restored = save(before)
        assert restored['effects'] == before['effects'], 'Failed to restore original user settings'
        print('Original GPT lamp settings restored.')
