"""Navigation reflects the loader, stays bounded and requires maintained guides."""


import importlib.util
import json
from pathlib import Path
import subprocess

import pytest

ROOT = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location('repo_context', ROOT / 'tools/repo-context.py')
context = importlib.util.module_from_spec(spec)
spec.loader.exec_module(context)


def test_repository_context_links_index_and_summary_budgets():
    assert 'current' in context.check(ROOT)
    for query in ('fix Issue 105 FPS flip gate', 'launcher install updates', 'controls texture network',
                  'build compiler test', 'investigation slow context', '\u754c' * 10000):
        assert len(context.packet(ROOT, query).encode('utf-8')) <= 6500


def test_portable_guard_is_preserved_without_linux_and_not_applied_twice():
    spec = importlib.util.spec_from_file_location('guard_loader', ROOT/'tools/build/apply-patches.py')
    loader = importlib.util.module_from_spec(spec);spec.loader.exec_module(loader)
    linux = ROOT/'patches/platform/2401-linux-vulkan-foundation.patch'
    guard = ROOT/'patches/graphics/rendering/2512-portable-renderer-declarations.patch'
    text = linux.read_text(encoding='utf-8')
    duplicate = text[text.index('--- a/src/d3d/d3d8_internal.h'):text.index('--- a/src/replay/CMakeLists.txt')]
    assert duplicate.strip() == guard.read_text(encoding='utf-8').strip()
    assert [p['name'] for p in loader.patch_records([guard])] == [guard.name]
    assert [p['name'] for p in loader.patch_records([guard,linux])] == [linux.name]


def test_index_excludes_untracked_experiments_and_uses_real_loader_order():
    index = context.patch_index(ROOT)
    tracked = context.tracked(ROOT)
    names = [p['name'] for p in index['patches']]
    assert {p['path'] for p in index['patches']} == {
        n for n in tracked if n.startswith('patches/') and n.endswith('.patch')
        and 'legacy' not in Path(n).parts and not n.endswith('2512-portable-renderer-declarations.patch')}
    assert all(Path(p['path']).name == p['name'] for p in index['patches'])
    def position(suffix):
        return next(i for i, name in enumerate(names) if name.endswith(suffix))
    assert position('-native-frame-timing.patch') < position('-native-interp-retirement.patch')
    assert position('-native-interp-retirement.patch') < position('-fixed-60-fps.patch')
    assert position('-late-frame-pacing.patch') == position('-fixed-60-fps.patch') + 1
    assert position('-late-frame-pacing.patch') < position('-native-numeric-policy.patch')
    assert position('-native-surface-live.patch') < position('-native-flip-handoff.patch')
    assert position('-native-flip-handoff.patch') < position('-native-surface-capture.patch')
    assert position('-native-surface-capture.patch') < position('-native-surface-render.patch')
    assert position('-native-surface-render.patch') < position('-native-demo-timing.patch')
    assert position('-native-demo-timing.patch') < position('-texture-bind-scan.patch')
    assert position('-texture-bind-scan.patch') < position('-model-transform-entry.patch')
    assert position('-model-transform-entry.patch') < position('-zero-base-indices.patch')
    assert position('-zero-base-indices.patch') < position('-radial-stick-deadzone.patch')
    assert position('-radial-stick-deadzone.patch') < position('0180-independent-translation-moves.patch')
    assert position('0180-independent-translation-moves.patch') < position('0170-independent-translation-integer.patch')
    assert position('0170-independent-translation-integer.patch') < position('0150-independent-translation-bits.patch')
    assert position('0150-independent-translation-bits.patch') < position('0200-independent-translation-product.patch')
    assert position('0200-independent-translation-product.patch') < position('0140-independent-translation-bitops.patch')
    assert position('0140-independent-translation-bitops.patch') < position('independent-translation-exchange.patch')
    assert position('independent-translation-exchange.patch') < position('independent-translation-compare.patch')
    assert position('independent-translation-compare.patch') < position('independent-translation-strings.patch')
    assert position('independent-translation-strings.patch') < position('independent-translation-conditions.patch')
    assert position('independent-translation-conditions.patch') < position('independent-translation-sse.patch')
    assert position('independent-translation-sse.patch') < position('independent-translation-mmx.patch')
    assert position('independent-translation-mmx.patch') < position('independent-translation-x87.patch')
    assert position('independent-translation-x87.patch') < position('independent-translation-control.patch')
    assert position('independent-translation-control.patch') < position('independent-translation-lifting.patch')
    assert position('independent-translation-lifting.patch') < position('independent-translation-context.patch')
    assert position('independent-translation-context.patch') < position('independent-translation-batch.patch')
    assert position('independent-translation-batch.patch') < position('independent-translation-discovery.patch')
    assert position('independent-translation-discovery.patch') < position('independent-translation-function.patch')
    assert position('independent-translation-function.patch') < position('independent-translation-cli.patch')
    assert position('independent-translation-cli.patch') < position('independent-guest-abi.patch')
    assert position('independent-guest-abi.patch') < position('0195-independent-guest-dispatch.patch')
    assert position('0195-independent-guest-dispatch.patch') < position('0196-independent-call-frames.patch')
    # Fork patches load after the upstream stack, so anchor on its newest patch.
    assert names[-1] == '3065-native-float-contraction.patch'
    upstream_end = position('2815-arcade-marker-name-layout.patch')
    assert names[upstream_end - 110:upstream_end] == ['0196-independent-call-frames.patch', '0197-independent-vector-support.patch', '0198-independent-scalar-support.patch', '0199-independent-runtime-header.patch', '0201-runtime-header-consumer-fixture.patch', '0202-independent-branch-feedback.patch', '0203-independent-nonlocal-jumps.patch', '0204-independent-guest-state.patch', '0205-independent-image-loader.patch', '0206-independent-guest-allocations.patch', '0207-independent-thread-memory.patch', '0208-independent-virtual-memory.patch', '0209-independent-native-memory.patch', '0211-independent-guest-memory-services.patch', '0212-independent-native-vm-host.patch', '0213-independent-guest-host-maps.patch', '0214-retire-compatibility-memory.patch', '0215-independent-kernel-objects.patch', '0216-independent-kernel-boot.patch', '0217-guest-next-packet-abi.patch', '0218-independent-kernel-requests.patch', '0219-independent-kernel-devices.patch', '0220-independent-kernel-sharing.patch', '0221-independent-request-lifetime.patch', '0222-original-driver-call-composer.patch', '0223-original-transfer-completion.patch', '0224-original-request-queue.patch', '0225-original-startio-callback.patch', '0226-original-device-queue-mirrors.patch', '0227-original-device-queue-lifetime.patch', '0229-original-guest-events.patch', '0231-original-completion-targets.patch', '0232-original-symbolic-links.patch', '0233-original-path-routing.patch', '0234-original-host-storage.patch', '0235-original-kernel-pool.patch', '0236-original-kernel-time.patch', '0237-original-counted-strings.patch', '0238-original-kernel-rtl.patch', '0239-original-guest-printf.patch', '0240-original-guest-numbers.patch', '0241-original-extended-product.patch', '2303-audio-window-exit.patch', '2150-allocation-history.patch', '2090-repository-source-layout.patch', '2140-native-online.patch', '2502-ambient-occlusion-capture.patch', '2504-scene-target-lifecycle.patch', '2507-msaa-offscreen-bindings.patch', '2508-msaa-primary-scene.patch', '2510-msaa-surface-aliases.patch', '2511-msaa-screen-copy-sync.patch', '0242-original-extended-division.patch', '0243-original-memory-operations.patch', '0244-original-counted-codec.patch', '0245-original-string-transform.patch', '0246-original-raw-codec.patch', '0247-original-stack-diagnostics.patch', '0248-original-status-flags.patch', '0249-status-header-template.patch', '0253-original-context-records.patch', '0258-original-exception-dispatch.patch', '0259-original-execution-ownership.patch', '0260-original-execution-host-policy.patch', '0261-register-header-template.patch', '2470-smaa-antialiasing.patch', '2516-native-resolution-hud.patch', '2517-native-hud-stencil-plane.patch', '2401-linux-vulkan-foundation.patch', '2402-linux-native-game.patch', '2403-linux-native-crypto.patch', '2404-linux-hle-renderer.patch', '2405-linux-runtime-link.patch', '2406-native-vblank-alias.patch', '2407-vulkan12-compatibility.patch', '2408-vulkan-descriptor-capacity.patch', '2409-linux-late-frame-pacing.patch', '2411-vulkan-upload-efficiency.patch', '2412-native-desktop-media.patch', '2413-linux-arm64-native-game.patch', '2520-developer-tools-overlay.patch', '2530-developer-tools-controls-and-cheats.patch', '2540-developer-tools-settings-and-shortcut.patch', '2550-developer-tools-cutscene-speed.patch', '2560-developer-tools-ui-audio-and-bindings.patch', '2570-developer-tools-game-audio-clock.patch', '2580-developer-tools-lobby-wrench.patch', '2590-developer-tools-optional-audio-speed.patch', '2600-developer-tools-sidebar-renderer.patch', '2610-developer-tools-sidebar-refinement.patch', '2620-developer-tools-shared-font.patch', '2630-developer-tools-native-player-input.patch', '2595-config-source-worktree.patch', '2600-msaa-scaled-shared-depth.patch', '2725-inclusive-portal-scissors.patch', '2940-modern-control-presets.patch', '2950-controller-deadzones.patch', '2955-native-explicit-controller-prompts.patch', '2960-keyboard-gameplay-independence.patch', '2965-independent-keyboard-actions.patch', '2970-active-player-pad-sharing.patch', '2990-rollback-control-presets.patch', '2730-pause-glass-texture-copy.patch', '2731-pause-glass-placement.patch', '3001-host-visibility-queries.patch', '3040-vsync-settings.patch', '3061-temporal-uplink-map.patch', '3060-frame-buffer-textures.patch', '3062-permanent-color-grade.patch', '3064-visibility-draw-scope.patch']

    assert position('-native-surface-live.patch') < position('-native-surface-float32.patch')
    assert all(p['targets'] and len(p['sha256']) == 64 for p in index['patches'])


def test_changed_systems_require_each_owning_guide():
    data = context.manifest(ROOT)
    changed = ['patches/new.patch', 'src/input/pc_input.c', 'tools/launcher/GameSessions.cs']
    required = context.missing_updates(data, changed)
    assert set(required) == {context.CONTEXT + n + '.md' for n in ('runtime', 'systems', 'launcher', 'build-test')}
    assert not context.missing_updates(data, changed + required)
    assert not context.missing_updates(data, ['docs/players/launcher.md'])


def test_finder_is_literal_bounded_and_points_to_effective_runtime_target():
    text = context.find(ROOT, 'Nv2aFlipGate', limit=3)
    assert 'src/kernel/xbox_memory_layout.c' in text
    assert 'active order' in text or 'untracked experiment' in text
    assert 'showing 3.' in text
    assert 'showing 0.' in context.find(ROOT, '.*[not-a-regex')
    assert 'patches/compiler/0140-independent-translation-bitops.patch' in context.find(
        ROOT, '0140-independent-translation-bitops.patch')


def test_stale_index_is_rejected_without_modifying_sources(tmp_path, monkeypatch):
    monkeypatch.setattr(context, 'manifest', lambda root: {'overview': 'map.md', 'topics': [], 'owners': []})
    monkeypatch.setattr(context, 'excerpt', lambda *args: 'reference')
    monkeypatch.setattr(context, 'index_text', lambda root: 'new stack')
    path = tmp_path / context.INDEX
    path.parent.mkdir(parents=True)
    path.write_text('old stack')
    with pytest.raises(ValueError, match='stale'):
        context.check(tmp_path)
    assert path.read_text() == 'old stack'


@pytest.mark.parametrize('name', ['../auth.json', 'C:/auth.json', 'docs/../auth.json', 'docs\\auth.json'])
def test_context_reader_rejects_outside_or_ambiguous_paths(tmp_path, name):
    with pytest.raises(ValueError):
        context.safe_file(tmp_path, name)


def test_guide_sources_are_fixed_not_arbitrary_manifest_paths(tmp_path):
    path = tmp_path / context.CONTEXT
    path.mkdir(parents=True)
    (path / 'manifest.json').write_text(json.dumps({'version': 1, 'overview': context.CONTEXT + 'README.md',
        'topics': [{'id': 'runtime', 'file': 'private/game/default.xbe'}]}))
    with pytest.raises(ValueError, match='Only named'):
        context.manifest(tmp_path)


def test_changed_path_check_includes_deleted_files(tmp_path):
    subprocess.run(['git', 'init', '-q', str(tmp_path)], check=True)
    p = tmp_path / 'src/removed.c'
    p.parent.mkdir()
    p.write_text('old')
    subprocess.run(['git', '-C', str(tmp_path), 'add', '.'], check=True)
    subprocess.run(['git', '-C', str(tmp_path), '-c', 'user.name=Fixture', '-c', 'user.email=fixture@example.invalid',
                    'commit', '-qm', 'fixture'], check=True)
    p.unlink()
    assert 'src/removed.c' in context.changed_paths(tmp_path, 'HEAD')


@pytest.mark.parametrize('change, exempt', [
    ('version', True), ('initial', True), ('question', False),
    ('empty', False), ('marker', False), ('duplicate', False),
    ('injected', False), ('deleted', False), ('other-path', False),
])
def test_only_generated_version_data_avoids_guide_churn(tmp_path, monkeypatch, change, exempt):
    name = '.github/ISSUE_TEMPLATE/01-bug-report.yml'
    path = tmp_path / name
    path.parent.mkdir(parents=True)
    import re
    before = (ROOT / name).read_text(encoding='utf-8')
    for kind in ('GAME', 'LAUNCHER'):
        before = re.sub(rf'(?m)(^        <!-- BEGIN AUTO {kind} VERSIONS -->\n).*?(?=^        <!-- END AUTO {kind} VERSIONS -->$)',
                        lambda m: m[1] + '        - `v1.0.0`\n', before, flags=re.S)
    if change == 'initial':
        before = re.sub(r'(?m)^        - `v[^`]+`\n', '', before)
        before = before.replace('VERSIONS -->\n        <!-- END',
                                'VERSIONS -->\n        No published releases.\n        <!-- END')
    path.write_text(before, encoding='utf-8')
    subprocess.run(['git', 'init', '-q', str(tmp_path)], check=True)
    subprocess.run(['git', '-C', str(tmp_path), 'add', '.'], check=True)
    subprocess.run(['git', '-C', str(tmp_path), '-c', 'user.name=Fixture',
                    '-c', 'user.email=fixture@example.invalid', 'commit', '-qm', 'baseline'], check=True)
    marker = '        <!-- BEGIN AUTO GAME VERSIONS -->\n'
    if change == 'version':
        after = before.replace(marker, marker + '        - `v99.0.0`\n')
    elif change == 'initial':
        after = before.replace('        No published releases.\n', '        - `v99.0.0`\n')
    elif change == 'question':
        after = before + '\n  - type: input\n    id: new-question\n'
    elif change == 'empty':
        after = before.replace(marker + '        - `v1.0.0`\n',
                               marker + '        No published releases.\n')
    elif change == 'marker':
        after = before.replace('END AUTO GAME', 'END GAME')
    elif change == 'duplicate':
        after = before + marker + '        <!-- END AUTO GAME VERSIONS -->\n'
    elif change == 'injected':
        after = before.replace(marker, marker + '        Arbitrary text\n')
    else:
        after = before.replace(marker, marker + '        - `v99.0.0`\n')
    path.write_text(after, encoding='utf-8')
    if change == 'deleted':
        path.unlink()
    if change == 'other-path':
        name = '.github/ISSUE_TEMPLATE/other.yml'
        (tmp_path / name).write_text(after, encoding='utf-8')
    assert context.version_reference_only(tmp_path, 'HEAD', name) is exempt
    # The real ownership gate must still reject structural/form changes.
    if change != 'other-path':
        guide = context.CONTEXT + 'launcher.md'
        monkeypatch.setattr(context, 'manifest', lambda root: {
            'overview': 'overview.md', 'topics': [{'file': guide}],
            'owners': [{'patterns': ['.github/ISSUE_TEMPLATE/**'], 'guide': guide}]})
        monkeypatch.setattr(context, 'excerpt', lambda *args: '')
        monkeypatch.setattr(context, 'index_text', lambda root: 'fixture')
        index = tmp_path / context.INDEX
        index.parent.mkdir(parents=True)
        index.write_text('fixture')
        if exempt:
            assert 'current' in context.check(tmp_path, 'HEAD')
        else:
            with pytest.raises(ValueError, match='require guide updates'):
                context.check(tmp_path, 'HEAD')
