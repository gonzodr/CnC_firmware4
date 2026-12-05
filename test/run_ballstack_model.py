"""Model-based ball lifecycle checks and isolated source mutations.

Run with Python 3.10+ and GCC/Clang or Visual Studio 2022 Community.
Only generated copies are mutated. No board, serial port or production source
is written. Results include pre-existing failures; mutation kills count only
new failures on cases which the unmodified firmware passed.
"""
import argparse
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
NAMES = [
    'ResetBallDrainQualification', 'ResetTroughSensorFilters',
    'ResetTrustedTroughForNewGame', 'FilterTroughPresence', 'DecodeTroughStableMask',
    'SampleTroughSensors', 'SetTroughFault', 'ClearTroughFault',
    'SendTroughSafetyState', 'LatchTroughSafetyFault', 'ServiceTroughSafety',
    'RecoverTroughAfterService', 'ReconcileTrustedTrough', 'TroughSensorsSettled',
    'TroughTrustedPhysicalMatch', 'UpdateTrustedTroughFromStableMask',
    'BeginTroughFeed', 'BeginTroughFeedFor', 'ObserveTroughShooter',
    'ConfirmTroughLaunch', 'BallDrainTemporarilyBlocked', 'MIV',
    'Ballhandler', 'Ballsave', 'Multiball', 'Tilt', 'StartBallSave',
    'NormalBallSaveDurationMs', 'StartNormalBallSave',
    'BallSaveActive', 'ResetPendingBallSaves', 'RecordTroughReturns',
    'UpdateTiltCollection', 'StartUfoCoilPulse', 'UpdateUfoCoilPulse', 'StopUfoCoilPulse',
]


def function(source, name):
    match = re.search(r'^(?:void|boolean|uint\d+_t) ' + name + r'\([^\n]*\) \{', source, re.M)
    if not match:
        raise ValueError(f'Cannot extract {name}')
    opening = source.index('{', match.start())
    depth, end = 1, opening + 1
    while depth:
        depth += (source[end] == '{') - (source[end] == '}')
        end += 1
    return source[match.start():end]


def generate(source):
    declarations = source[source.index('const uint8_t BALL_DRAIN_CONFIRM_READS'):
                          source.index('// Kapcsolhato, gepjatek kozben is futo CSV-szeru diagnosztika.')]
    functions = [function(source, name) for name in NAMES]
    functions.append(function((ROOT / 'i_mayhem_mode.ino').read_text(encoding='utf-8'), 'MayhemTroughStable'))
    injected = declarations + '\n' + '\n'.join(f.split('{', 1)[0].strip() + ';' for f in functions)
    injected += '\n' + '\n'.join(functions)
    return '#include "' + (ROOT / 'ufo_eject_guard.h').as_posix() + '"\n' + (ROOT / 'test/ballstack_model_runtime.cpp').read_text(encoding='utf-8').replace(
        '// ACTUAL_FIRMWARE_FUNCTIONS', injected)


# Each replacement has to match exactly once. These are plausible programming
# mistakes, not simulated hardware failures. No score is claimed for equivalents.
MUTATIONS = [
    ('allow_parallel_feed', 'shoot != 0 || trustedTroughInitialized == LOW || BIS <= 0',
     'trustedTroughInitialized == LOW || BIS <= 0'),
    ('ignore_occupied_lane', 'if (troughMeasurementInhibited == HIGH || kick != 0 ||\n      SimDigitalRead(shooterLaneSwitch) == LOW) return false;',
     'if (troughMeasurementInhibited == HIGH || kick != 0) return false;'),
    ('omit_feed_accounting', '  BIS--;', '  /* BIS--; */'),
    ('double_feed_accounting', '  BIS--;', '  BIS -= 2;'),
    ('ignore_return', '    BIS = observed; // egy mintaveteli', '    BIS = BIS; // egy mintaveteli'),
    ('one_return_per_epoch', '    BIS = observed; // egy mintaveteli',
     '    BIS = observed; troughArrivalArmed = LOW; // egy mintaveteli'),
    ('lose_multi_return', '    BIS = observed; // egy mintaveteli', '    BIS++; // egy mintaveteli'),
    ('require_exact_four', 'pendingBallSaves == 0 && BIS >= 4 &&', 'pendingBallSaves == 0 && BIS == 4 &&'),
    ('multiball_ends_early', 'pendingBallSaves == 0 && BIS >= 4 &&', 'pendingBallSaves == 0 && BIS >= 3 &&'),
    ('save_never_refills', 'const boolean refillNeeded = pendingBallSaves != 0 ||\n          (BallSaveActive() && BIS + BIP > TROUGH_BALL_COUNT);',
     'const boolean refillNeeded = false;'),
    ('ignore_summary_gate', 'firstplay == HIGH && summaryWaitActive == LOW && shoot == 0',
     'firstplay == HIGH && shoot == 0'),
    ('never_release_feed', '      shoot = 0;\n      ConfirmTroughLaunch();',
     '      shoot = 1;\n      ConfirmTroughLaunch();'),
    ('never_rekick', 'else if (AutoKick == HIGH &&', 'else if (false &&'),
    ('forget_launch_witness', 'if (shoot != 0 && closed == HIGH) troughFeedShooterSeen = HIGH;',
     'if (false) troughFeedShooterSeen = HIGH;'),
    ('premature_last_ball', 'delayReady = millis() - maxBallSwTimer >= 1000UL;', 'delayReady = millis() - maxBallSwTimer <= 1000UL;'),
    ('forget_last_ball', 'if (delayReady && BeginTroughFeedFor(reason))', 'if (delayReady && BIP != 5 && BeginTroughFeedFor(reason))'),
    ('never_match_dave_returns', 'while (returned != 0 && expectedSidelaneReturns != 0)', 'while (false)'),
    ('save_never_expires', 'millis() - ballsavetimer < ballsavetime', 'true'),
    ('end_while_save_active', '!MayhemOwnsGameLifecycle() && ballsaversw == LOW && pendingBallSaves == 0 && shoot == 0 && firstplay == LOW',
     '!MayhemOwnsGameLifecycle() && pendingBallSaves == 0 && shoot == 0 && firstplay == LOW'),
    ('remove_drain_confirmation', 'millis() - bisFiveSince >= BALL_DRAIN_CONFIRM_MS &&', 'true &&'),
    ('short_delivery_guard', 'BALL_TROUGH_SETTLE_MS = 2000UL', 'BALL_TROUGH_SETTLE_MS = 1200UL'),
    ('forget_paid_save', '    // Accepted saves are scoped to this ball; only completion/abort clears them.',
     '    ResetPendingBallSaves();'),
    ('never_spend_save_credit', 'if (pendingBallSaves != 0) pendingBallSaves--;', 'if (false) pendingBallSaves--;'),
    ('cycle_counted_rescue', 'shoot == 1 && kick == 0 && !shooterLaneClosed &&\n      troughFeedShooterSeen == LOW && millis() - shoottimer >= 3000UL',
     'shoot == 1 && kick == 0 && ++shootfail > 300'),
    ('rollover_kick_bug', 'millis() - kicktimer >= 50UL', 'millis() - 50 > kicktimer'),
    ('late_save_expiry', '   Ballsave(); // Expire before any refill decision, not at the end of the frame.',
     '   /* expiry postponed to the end of the frame */'),
    ('no_tilt_ufo_release', 'now - ufoCoilPulseStartedAt >= UFO_EJECT_REARM_MS) StartUfoCoilPulse();',
     'false) StartUfoCoilPulse();'),
    ('no_tilt_auto_launch', '        AutoKick = HIGH;\n        AbortMunchiesForService();',
     '        AutoKick = LOW;\n        AbortMunchiesForService();'),
]


def run():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--mutations', action='store_true')
    parser.add_argument('--seeds', type=int, default=1000)
    parser.add_argument('--mutation-seeds', type=int, default=200)
    parser.add_argument('--out', type=Path, default=ROOT / 'logs/ballstack-model')
    args = parser.parse_args()
    if args.seeds < 1 or args.mutation_seeds < 1:
        parser.error('Seed counts must be positive')
    args.out.mkdir(parents=True, exist_ok=True)
    source = (ROOT / 'CnC_firmware4.ino').read_text(encoding='utf-8')
    compiler = shutil.which('c++') or shutil.which('g++') or shutil.which('clang++')
    vcvars = Path(os.environ.get('ProgramFiles', 'C:/Program Files')) / 'Microsoft Visual Studio/2022/Community/VC/Auxiliary/Build/vcvars64.bat'
    report = {'source': subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=ROOT, text=True).strip(),
              'seeds': args.seeds, 'mutation_seeds': min(args.seeds, args.mutation_seeds),
              'baseline': {}, 'mutations': []}
    with tempfile.TemporaryDirectory(prefix='cnc-ballstack-', ignore_cleanup_errors=True) as tmp:
        build = Path(tmp)

        def execute(label, text):
            cpp, exe = build / f'{label}.cpp', build / f'{label}.exe'
            cpp.write_text(generate(text), encoding='utf-8')
            if compiler:
                command = [compiler, '-std=c++14', '-O1', str(cpp), '-o', str(exe)]
                shell = False
            else:
                if not vcvars.is_file():
                    raise SystemExit('Install GCC/Clang or Visual Studio 2022 Community')
                command = f'call "{vcvars}" >nul && cl /nologo /EHsc /O1 /std:c++14 /Fe:"{exe}" /Fo:"{build / (label+".obj")}" "{cpp}"'
                shell = True
            compile_result = subprocess.run(command, shell=shell, cwd=build, capture_output=True, text=True)
            if compile_result.returncode:
                (args.out / f'{label}-compile.txt').write_text(compile_result.stdout+compile_result.stderr, encoding='utf-8')
                return {'compile_error': compile_result.stdout+compile_result.stderr}
            seed_count = args.seeds if label == 'baseline' else min(args.seeds, args.mutation_seeds)
            result = subprocess.run([str(exe), str(seed_count)], capture_output=True, text=True, timeout=90)
            (args.out / f'{label}.txt').write_text(result.stdout+result.stderr, encoding='utf-8')
            if result.returncode:
                return {'runtime_error': result.returncode, 'output': result.stdout+result.stderr}
            cases = {}
            for line in result.stdout.splitlines():
                if line.startswith(('RESULT ', 'CELL ')):
                    entry = json.loads(line.split(' ', 1)[1])
                    cases[entry['name']] = entry
            if not cases:
                raise RuntimeError(f'No cases: {label}')
            return cases

        baseline = execute('baseline', source)
        report['baseline'] = baseline
        if 'compile_error' in baseline or 'runtime_error' in baseline:
            print(json.dumps(baseline, ensure_ascii=False))
            return 2
        passing = {name for name, result in baseline.items() if result['ok']}
        groups = [v for k,v in baseline.items() if not k.startswith('matrix_')]
        cells = [v for k,v in baseline.items() if k.startswith('matrix_')]
        print(f'Baseline: {sum(v["ok"] for v in groups)}/{len(groups)} groups pass; '
              f'{sum(v["ok"] for v in cells)}/{len(cells)} physical/policy cells pass', flush=True)
        for result in baseline.values():
            if not result['ok'] and not result['name'].startswith('matrix_'):
                print(f"  FAIL {result['name']}: {result.get('detail')}", flush=True)
        if args.mutations:
            for name, before, after in MUTATIONS:
                count = source.count(before)
                if count != 1:
                    entry = {'name': name, 'status': 'invalid', 'matches': count}
                else:
                    results = execute(name, source.replace(before, after, 1))
                    if 'compile_error' in results:
                        entry = {'name': name, 'status': 'compile_error'}
                    elif 'runtime_error' in results:
                        entry = {'name': name, 'status': 'runtime_error', 'code': results['runtime_error']}
                    else:
                        kills = sorted(n for n in passing if n in results and not results[n]['ok'])
                        entry = {'name': name, 'status': 'killed' if kills else 'survived',
                                 'new_failure_count': len(kills), 'new_failures': kills}
                report['mutations'].append(entry)
                print(f"  {entry['status']} {name}", flush=True)
    (args.out / 'report.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
    print(f'Report: {args.out / "report.json"}', flush=True)
    return 1 if any(not entry['ok'] for entry in baseline.values()) else 0


if __name__ == '__main__':
    raise SystemExit(run())
