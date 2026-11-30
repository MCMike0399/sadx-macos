"""Guard, action-selection and store faults; each must fail the original judge."""
import argparse
import json
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', required=True)
    parser.add_argument('--output-dir', default='build/gamma-action-state/mutants')
    args = parser.parse_args()
    destination = ROOT / args.output_dir
    destination.mkdir(parents=True, exist_ok=True)
    source = (ROOT / 'src/player/gamma_action_state.cpp').read_text()
    faults = {
        'no_hud_guard': source.replace('if (!flags.time_hud_enabled)',
                                       'if (false)'),
        'beam_direction': source.replace('if (extra.beam_num > 0)',
                                         'if (extra.beam_num >= 0)'),
        'timer_threshold': source.replace('kGeneralTimerThreshold = 0x3c',
                                          'kGeneralTimerThreshold = 0x3b'),
        'action_swap': source.replace('kGroundRunTimeOverAction = 0x46',
                                      'kGroundRunTimeOverAction = 0x47'),
        'kill_wrong_index': source.replace('services.kill_player(task.player_index);',
                                           'services.kill_player(0);'),
        'laser_always': source.replace('if (extra.laser_mode == kLaserLocked)',
                                       'if (true)'),
        'sound_unconditional': source.replace('if (flags.event_enabled)',
                                              'if (true)'),
    }
    results = []
    for name, changed in faults.items():
        assert changed != source
        path = destination / (name + '.cpp')
        path.write_text(changed)
        probe = path.with_suffix('.dylib')
        command = ['xcrun', 'clang++', '-std=c++17', '-O2', '-shared', '-fPIC', '-Isrc',
                   'tests/probes/native_gamma_action_state_probe.cpp', str(path), '-o', str(probe)]
        build = subprocess.run(command, cwd=ROOT, capture_output=True, text=True)
        report_path = destination / (name + '.json')
        run = subprocess.run([sys.executable, 'tools/oracles/verify_original_gamma_action_state.py',
            args.exe, str(probe), '--cases', '64', '--output', str(report_path)],
            cwd=ROOT, capture_output=True, text=True) if build.returncode == 0 else None
        report = json.loads(report_path.read_text()) if report_path.exists() else {}
        caught = (build.returncode == 0 and run is not None and run.returncode == 1
                  and report.get('mismatch_count', 0) > 0)
        results.append({'name': name, 'compiled': build.returncode == 0, 'caught': caught,
                        'mismatch_case_ids': [r['case_id'] for r in report.get('mismatches', [])][:8],
                        'build_stderr': build.stderr})
    report = {'mutants': results, 'passed': all(r['caught'] for r in results)}
    (destination / 'summary.json').write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({r['name']: r['caught'] for r in results}))
    return int(not report['passed'])


if __name__ == '__main__':
    raise SystemExit(main())
