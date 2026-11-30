"""Exercise real runtime patches on small source-only checkout fixtures."""


from pathlib import Path
import importlib.util
import hashlib
import io
import json
import os
import re
from collections import Counter
import shutil
import subprocess
import sys
import tarfile

import pytest

# These renderer changes postdate the historical controls/Mac-only inputs.
RENDERER_STARTUP_PATCHES = (
    '3050-windows-vulkan-primary.patch',
    '3051-windows-no-renderer-fallback.patch',
    '3052-shared-opengl-startup-recovery.patch',
    '3053-shared-shader-reflection.patch',
    '3054-shared-opengl-build.patch',
    '3055-exit-on-host-renderer-startup-failure.patch',
    '3056-guard-exit-trace-memory-faults.patch',
    '3057-native-opengl-source-path.patch',
    '3058-native-opengl-wait-dispatch.patch',
    '3059-native-renderer-dispatch-policy.patch',
)

STORY_PATCHES = (
    'network-player-payload-lifetime',
    'story-failure-trace',
    'story-lobby-details',
    'story-spawn-pad',
    'story-script-trace',
    'story-context-spawn-trace',
    'story-character-roster',
    'story-intro-transition',
    'story-cinematic-ready',
    'story-authored-records',
    'story-npc-lifecycle-trace',
    'story-npc-creation',
    'story-extra-starts',
    'story-extra-loadout',
    'story-handoff-authority',
    'story-human-teams',
    'story-level-restart',
    'story-team-initialization',
    'story-checkpoints',
    'story-world-effects',
    'story-opening-world-body',
    'story-dialogue',
    'story-drop-replay',
    'story-replica-room-clip',
    'story-result-controls',
    'story-barrel-cosmetics',
    'story-movie-stream-lifetime',
    'network-score-payload-lifetime',
    'story-guest-reward-pages',
    'story-guest-profile-save',
    'story-empty-guest-rewards',
    'story-browser-level-details',
    'story-leave-destinations',
    'story-guest-departure',
    'story-lobby-host-loss',
    'story-reward-context-slot',
)

ROOT = Path(__file__).resolve().parents[2]
PATCHES = ROOT / 'patches'
RUNTIME = ROOT / 'external/ts3FPrecomp'
spec = importlib.util.spec_from_file_location('apply_patches', ROOT / 'tools/build/apply-patches.py')
installer = importlib.util.module_from_spec(spec)
spec.loader.exec_module(installer)
PATCH_PATHS = {p.name: p for p in installer.active_patch_paths(PATCHES)}


@pytest.fixture(scope='session')
def upstream_files():
    # Read pristine bytes once, rather than starting git show for each file in
    # every test. Never reuse a mutable checkout between transition scenarios.
    names = {line[6:] for patch in PATCHES.rglob('*.patch')
             for line in patch.read_text(encoding='utf-8').splitlines()
             if line.startswith('+++ b/')}
    archive = subprocess.check_output(['git', '-C', str(RUNTIME), 'archive', 'HEAD', '--', *sorted(names)])
    with tarfile.open(fileobj=io.BytesIO(archive)) as contents:
        files = {item.name: contents.extractfile(item).read() for item in contents if item.isfile()}
    assert files.keys() == names, 'Upstream archive must include every patched source file'
    return files


@pytest.fixture
def checkout(tmp_path, upstream_files):
    subprocess.run(['git', 'init', '-q', str(tmp_path)], check=True)
    for name, content in upstream_files.items():
        destination = tmp_path / name
        destination.parent.mkdir(parents=True, exist_ok=True)
        destination.write_bytes(content)
    return tmp_path


def apply(tree, patch):
    result = installer.git(tree, 'apply', PATCH_PATHS[patch])
    assert result.returncode == 0, str(patch)+": "+result.stderr


def snapshot(tree):
    return {p.relative_to(tree): p.read_bytes() for folder in ('src', 'titles', 'tools')
            for p in (tree / folder).rglob('*') if p.is_file()}


def assert_current_pause_glass_installed(tree):
    # Historical inputs omit the feature with its graphics dependencies;
    # every full upgrade must restore both copy and placement hooks.
    record=(tree/'src/hle/hle_d3d8_record.c').read_text(encoding='utf-8')
    manual=(tree/'titles/futureperfect/src/recomp_manual.c').read_text(encoding='utf-8')
    assert 'host_CopyTextureRectToTexture' in record
    assert 'pc_display_pause_glass' in manual


def assert_current_renderer_startup_installed(tree):
    assert 'tsfp_rhi_startup(&g_rhi' in (tree/'src/d3d/rhi.c').read_text()
    assert 'host renderer initialization failed; exiting with status 2' in (tree/'src/hle/hle_d3d8.c').read_text()
    assert 'stack tracing skipped after teardown' in (tree/'src/kernel/exit_trace.c').read_text()
    assert 'get_filename_component(tsfp_gl_shared_source "${TSFP_NATIVE_DIR}/.." ABSOLUTE)' in (tree/'src/d3d/CMakeLists.txt').read_text()


def test_fresh_checkout_and_repeated_build(checkout):
    assert installer.apply_patches(checkout, PATCHES)
    # Multiple features may wrap the same guest routine. They must compose
    # under one C definition; generation alone does not reject duplicates.
    manual = (checkout / 'titles/futureperfect/src/recomp_manual.c').read_text()
    assert 'pc_story_network_dialogue(sub_00164C40_gen)' in manual
    assert 'pc_multiplayer_exit_action(sub_002EB0C0_gen,1u)' in manual
    assert 'pc_story_network_world_remove(sub_000A9070_gen)' in manual
    assert 'pc_network_ammo_pickup(sub_001BA220_gen)' in manual
    assert 'pc_story_network_replica_clip(sub_000A2430_gen)' in manual
    assert 'pc_story_network_drop_replay(sub_000C2090_gen)' in manual
    assert 'pc_story_network_blast_start(sub_000EDD40_gen)' in manual
    assert 'pc_story_network_blast_cells(sub_00186480_gen)' in manual
    assert 'pc_story_network_blast_update(sub_000EFF90_gen)' in manual
    assert 'pc_story_network_blast_source(sub_0035AF40_gen)' in manual
    assert 'pc_story_network_blood_decal(sub_001128C0_gen)' in manual
    wrappers = Counter(re.findall(r'\bvoid\s+(sub_[0-9A-Fa-f]+)\s*\([^)]*\)\s*\{', manual))
    assert all(count == 1 for count in wrappers.values()), wrappers
    # Production discovery must retain the bodies called by projectile wrappers.
    from c_source_scan import scan
    _, generated_originals, _ = scan(checkout/'titles/futureperfect/src/recomp_manual.c')
    assert {0xe2f90,0xf1a90,0xf2b80,0xf39a0,0xecb90} <= generated_originals
    # Both common RHI and legacy GL link the same live mode policy.
    assert (checkout / 'src/d3d/CMakeLists.txt').read_text().count(
        '"${TSFP_NATIVE_DIR}/../textures/texture_mode.c"') == 2
    assert_current_calendar_installed(checkout)
    assert_current_pause_glass_installed(checkout)
    complete = snapshot(checkout)
    assert installer.apply_patches(checkout, PATCHES) == []
    assert snapshot(checkout) == complete


def test_complete_flat_stack_moves_to_folders_without_runtime_or_ledger_changes(checkout, tmp_path):
    flat = tmp_path / 'flat-patches'
    flat.mkdir()
    for path in installer.active_patch_paths(PATCHES):
        shutil.copyfile(path, flat / path.name)
    shutil.copytree(PATCHES / 'legacy', flat / 'legacy')
    assert installer.patch_records(installer.active_patch_paths(flat)) == installer.patch_records(
        installer.active_patch_paths(PATCHES))
    installer.apply_patches(checkout, flat)
    before = snapshot(checkout)
    ledger = installer.state_path(checkout).read_bytes()
    assert installer.apply_patches(checkout, PATCHES) == []
    assert installer.state_path(checkout).read_bytes() == ledger
    assert snapshot(checkout) == before
    assert installer.apply_patches(checkout, flat) == []
    assert installer.state_path(checkout).read_bytes() == ledger
    assert snapshot(checkout) == before


def test_upgrade_native_checkpoint_preserves_fixed_default(checkout, tmp_path):
    """The native checkpoint predates main's removal of interpolated replay."""
    # Later coefficient patches require the surface-constant baseline, so the
    # historical checkpoint must exclude both until the complete-stack upgrade.
    prior=tmp_path/'native-prior-patches'
    prior.mkdir()
    for patch in installer.active_patch_paths(PATCHES):
        if patch.name.endswith(('-mapmaker-responsive-canvas.patch', '-mapmaker-ui-renderer.patch')):
            continue  # Historical subsets predate the responsive canvas and its renderer dependencies.
        if '-developer-tools-' in patch.name or patch.name in ('2815-arcade-marker-name-layout.patch','2940-modern-control-presets.patch','2950-controller-deadzones.patch','2955-native-explicit-controller-prompts.patch','2960-keyboard-gameplay-independence.patch','2965-independent-keyboard-actions.patch','2970-active-player-pad-sharing.patch','2990-rollback-control-presets.patch'):
            continue  # Historical inputs predate Tools/preset dependencies; complete upgrades include both.
        prefix = patch.name.split('-', 1)[0]
        if (prefix.isdigit() and 2495 <= int(prefix) <= 2518) or patch.name in ('3061-temporal-uplink-map.patch', '3060-frame-buffer-textures.patch', '3062-permanent-color-grade.patch', '3040-vsync-settings.patch', '2600-msaa-scaled-shared-depth.patch', '2605-native-projectile-families.patch', '2610-native-shared-effect-depth.patch', '2725-inclusive-portal-scissors.patch', '2730-pause-glass-texture-copy.patch', '2731-pause-glass-placement.patch', '3001-host-visibility-queries.patch'):
            continue  # Historical stacks predate the graphics/display and kill-feed allocator dependencies.
        if patch.name in ('3061-temporal-uplink-map.patch', '3060-frame-buffer-textures.patch', '3062-permanent-color-grade.patch', '3040-vsync-settings.patch', '2470-smaa-antialiasing.patch', '2240-arcade-kill-feed.patch', '2480-kill-feed-attribution.patch',
                          '2480-kill-feed-firing-scope.patch'):
            continue  # These historical subsets predate SMAA and the optional feed/wrappers.
        if patch.name in ('2090-repository-source-layout.patch', '2140-native-online.patch', '2401-linux-vulkan-foundation.patch', '2402-linux-native-game.patch', '2403-linux-native-crypto.patch', '2404-linux-hle-renderer.patch', '2405-linux-runtime-link.patch', '2406-native-vblank-alias.patch', '2407-vulkan12-compatibility.patch', '2408-vulkan-descriptor-capacity.patch', '2409-linux-late-frame-pacing.patch', '2411-vulkan-upload-efficiency.patch', '2412-native-desktop-media.patch', '2413-linux-arm64-native-game.patch'):
            continue  # Historical subsets predate responsibility-folder routing.
        if patch.name in ('0180-independent-translation-moves.patch', '0170-independent-translation-integer.patch', '0150-independent-translation-bits.patch', '0200-independent-translation-product.patch', '0140-independent-translation-bitops.patch', 'independent-translation-exchange.patch', 'independent-translation-compare.patch', 'independent-translation-strings.patch', 'independent-translation-conditions.patch', 'independent-translation-sse.patch', 'independent-translation-mmx.patch', 'independent-translation-x87.patch', 'independent-translation-control.patch', 'independent-translation-lifting.patch', 'independent-translation-context.patch', 'independent-translation-batch.patch', 'independent-translation-discovery.patch', 'independent-translation-function.patch', 'independent-translation-cli.patch', 'independent-guest-abi.patch', '0195-independent-guest-dispatch.patch', '0196-independent-call-frames.patch', '0197-independent-vector-support.patch', '0198-independent-scalar-support.patch', '0199-independent-runtime-header.patch', '0201-runtime-header-consumer-fixture.patch', '0202-independent-branch-feedback.patch', '0203-independent-nonlocal-jumps.patch', '0204-independent-guest-state.patch', '0205-independent-image-loader.patch', '0206-independent-guest-allocations.patch', '0207-independent-thread-memory.patch', '0208-independent-virtual-memory.patch', '0209-independent-native-memory.patch', '0211-independent-guest-memory-services.patch', '0212-independent-native-vm-host.patch', '0213-independent-guest-host-maps.patch', '0214-retire-compatibility-memory.patch', '0215-independent-kernel-objects.patch', '0216-independent-kernel-boot.patch', '0217-guest-next-packet-abi.patch', '0218-independent-kernel-requests.patch', '0219-independent-kernel-devices.patch', '0220-independent-kernel-sharing.patch', '0221-independent-request-lifetime.patch', '0222-original-driver-call-composer.patch', '0223-original-transfer-completion.patch', '0224-original-request-queue.patch', '0225-original-startio-callback.patch', '0226-original-device-queue-mirrors.patch', '0227-original-device-queue-lifetime.patch', '0229-original-guest-events.patch', '0231-original-completion-targets.patch', '0232-original-symbolic-links.patch', '0233-original-path-routing.patch', '0234-original-host-storage.patch', '0235-original-kernel-pool.patch', '0236-original-kernel-time.patch', '0237-original-counted-strings.patch', '0238-original-kernel-rtl.patch', '0239-original-guest-printf.patch', '0240-original-guest-numbers.patch', '0241-original-extended-product.patch', '0242-original-extended-division.patch', '0243-original-memory-operations.patch', '0244-original-counted-codec.patch', '0245-original-string-transform.patch', '0246-original-raw-codec.patch', '0247-original-stack-diagnostics.patch', '0248-original-status-flags.patch', '0249-status-header-template.patch', '0253-original-context-records.patch', '0258-original-exception-dispatch.patch', '0259-original-execution-ownership.patch', '0260-original-execution-host-policy.patch','0261-register-header-template.patch', '2140-model-tree-trace.patch', '2150-allocation-history.patch'):
            continue  # Requires title instrumentation absent from this checkpoint.
        if not patch.name.endswith(('-fixed-60-fps.patch','-native-interp-retirement.patch','-native-frame-rate-settings.patch','-native-live-frame-rate.patch', '-display-rounded-highlight.patch', '-native-surface-trace.patch', '-native-surface-fractional.patch', '-native-surface-precision.patch', '-native-surface-copy.patch', '-native-surface-constants.patch', '-native-surface-coefficients.patch', '-native-surface-preservation.patch', '-native-vehicle-physics.patch', '-native-surface-live.patch', '-native-surface-float32.patch', '-native-flip-handoff.patch', '-native-surface-capture.patch', '-native-surface-render.patch', '-native-demo-timing.patch', '-native-wind-history.patch', '-native-minigun-intent.patch', '-native-player-trigger-event.patch', '-native-trace-quiet.patch')):
            shutil.copyfile(patch,prior/patch.name)
    assert installer.apply_patches(checkout,prior)
    assert 'pc_native_rate()' in (checkout/'src/hle/hle_d3d8_interp.c').read_text()
    assert installer.apply_patches(checkout,PATCHES)
    assert_current_calendar_installed(checkout)
    assert_current_pause_glass_installed(checkout)
    assert_current_sharing_installed(checkout)
    interp=(checkout/'src/hle/hle_d3d8_interp.c').read_text()
    assert 'gate_idle' not in interp and 'pc_native_rate' not in interp
    assert 'return 0;' in interp
    assert 'pc_native_timing_guest' in (checkout/'titles/futureperfect/src/recomp_manual.c').read_text()
    assert 'if (!pc_native_rate()) xbox_Nv2aFlipGateArm();' in (checkout/'src/hle/hle_d3d8.c').read_text()
    assert 'if (!strcmp(key, "frame_cap")) return "60";' in (checkout/'src/config/recomp_config.c').read_text()
    complete=snapshot(checkout)
    assert installer.apply_patches(checkout,PATCHES)==[]
    assert snapshot(checkout)==complete


@pytest.mark.parametrize('history', ['pc-presentation', 'native-renderer', 'native-launcher'])
@pytest.mark.parametrize('autocrlf', ['false', 'true'])
def test_integrate_independent_presentation_stacks(checkout, tmp_path, history,
                                                  autocrlf, monkeypatch):
    """Recorded PC, native-renderer and native-launcher stacks migrate safely."""
    # Exercise both hosts' Git conversion modes, including disposable staging
    # repositories created by the installer. Preserve any other test config.
    count = int(os.environ.get('GIT_CONFIG_COUNT', '0'))
    monkeypatch.setenv(f'GIT_CONFIG_KEY_{count}', 'core.autocrlf')
    monkeypatch.setenv(f'GIT_CONFIG_VALUE_{count}', autocrlf)
    monkeypatch.setenv('GIT_CONFIG_COUNT', str(count + 1))
    histories = json.loads((ROOT / 'tests/fixtures/renderer-patch-stacks.json').read_text())
    launcher_history = json.loads((ROOT / 'tests/fixtures/launcher-patch-stacks.json').read_text())
    histories['native-launcher'] = launcher_history['native-launcher']
    prior = tmp_path / 'prior-patches'
    prior.mkdir()
    for name in histories[history]['patches']:
        source = PATCH_PATHS[name]
        if name.endswith(('-144-fps.patch', '-presentation-timing.patch',
                          '-interpolation-recovery.patch')):
            source = PATCHES / 'legacy' / name
        shutil.copyfile(source, prior / name)
    installer.apply_patches(checkout, prior)
    installer.apply_patches(checkout, PATCHES)
    integrated = snapshot(checkout)
    manual = checkout / 'titles/futureperfect/src/recomp_manual.c'
    newline = b'\r\n' if manual.read_bytes().endswith(b'\r\n') else b'\n'
    local_edit = newline + b'/* integration-local edit */' + newline
    manual.write_bytes(manual.read_bytes() + local_edit)
    installer.apply_patches(checkout, prior)
    installer.apply_patches(checkout, PATCHES)
    key = Path('titles/futureperfect/src/recomp_manual.c')
    integrated[key] += local_edit
    # Hash comparison is byte-exact without dumping megabytes of source into
    # CI logs if a transition changes one file unexpectedly.
    digest = lambda files: {name: hashlib.sha256(data).hexdigest()
                            for name, data in files.items()}
    assert digest(snapshot(checkout)) == digest(integrated)
    assert installer.apply_patches(checkout, PATCHES) == []


def test_upgrade_previous_controls_with_newer_input_features(checkout):
    # Historical state: controls/debug/prompts applied before display/textures
    # and the later Mac bring-up patch. Upgrade it with the complete stack.
    for patch in installer.active_patch_paths(PATCHES):
        if '-mapmaker-' in patch.name:
            continue  # This input snapshot predates MapMaker UI and its omitted scope/display wrappers.
        if patch.name in RENDERER_STARTUP_PATCHES or patch.name in ('2730-pause-glass-texture-copy.patch','2731-pause-glass-placement.patch', '2810-arcade-player-name-anchor.patch', '2815-arcade-marker-name-layout.patch', '3001-host-visibility-queries.patch'):
            continue  # Requires the complete graphics stack installed by the upgrade.
        if '-developer-tools-' in patch.name or patch.name in ('2815-arcade-marker-name-layout.patch','2940-modern-control-presets.patch','2950-controller-deadzones.patch','2955-native-explicit-controller-prompts.patch','2960-keyboard-gameplay-independence.patch','2965-independent-keyboard-actions.patch','2970-active-player-pad-sharing.patch','2990-rollback-control-presets.patch','3010-present-frame-capture.patch','3020-arcade-join-contexts.patch'):
            continue  # Historical inputs predate Tools/presets and capture/join wrappers; full upgrades include all.
        prefix = patch.name.split('-', 1)[0]
        if (prefix.isdigit() and 2495 <= int(prefix) <= 2518) or patch.name in ('3061-temporal-uplink-map.patch', '3060-frame-buffer-textures.patch', '3062-permanent-color-grade.patch', '3040-vsync-settings.patch', '2600-msaa-scaled-shared-depth.patch', '2605-native-projectile-families.patch', '2610-native-shared-effect-depth.patch', '2725-inclusive-portal-scissors.patch', '2730-pause-glass-texture-copy.patch', '2731-pause-glass-placement.patch', '3001-host-visibility-queries.patch'):
            continue  # Historical stacks predate the graphics/display and kill-feed allocator dependencies.
        if patch.name in ('3061-temporal-uplink-map.patch', '3060-frame-buffer-textures.patch', '3062-permanent-color-grade.patch', '3040-vsync-settings.patch', '2470-smaa-antialiasing.patch', '2240-arcade-kill-feed.patch', '2480-kill-feed-attribution.patch',
                          '2480-kill-feed-firing-scope.patch'):
            continue  # These historical subsets predate SMAA and the optional feed/wrappers.
        if patch.name in ('2090-repository-source-layout.patch', '2140-native-online.patch', '2401-linux-vulkan-foundation.patch', '2402-linux-native-game.patch', '2403-linux-native-crypto.patch', '2404-linux-hle-renderer.patch', '2405-linux-runtime-link.patch', '2406-native-vblank-alias.patch', '2407-vulkan12-compatibility.patch', '2408-vulkan-descriptor-capacity.patch', '2409-linux-late-frame-pacing.patch', '2411-vulkan-upload-efficiency.patch', '2412-native-desktop-media.patch', '2413-linux-arm64-native-game.patch'):
            continue  # Historical subsets predate responsibility-folder routing.
        if patch.name in ('0180-independent-translation-moves.patch', '0170-independent-translation-integer.patch', '0150-independent-translation-bits.patch', '0200-independent-translation-product.patch', '0140-independent-translation-bitops.patch', 'independent-translation-exchange.patch', 'independent-translation-compare.patch', 'independent-translation-strings.patch', 'independent-translation-conditions.patch', 'independent-translation-sse.patch', 'independent-translation-mmx.patch', 'independent-translation-x87.patch', 'independent-translation-control.patch', 'independent-translation-lifting.patch', 'independent-translation-context.patch', 'independent-translation-batch.patch', 'independent-translation-discovery.patch', 'independent-translation-function.patch', 'independent-translation-cli.patch', 'independent-guest-abi.patch', '0195-independent-guest-dispatch.patch', '0196-independent-call-frames.patch', '0197-independent-vector-support.patch', '0198-independent-scalar-support.patch', '0199-independent-runtime-header.patch', '0201-runtime-header-consumer-fixture.patch', '0202-independent-branch-feedback.patch', '0203-independent-nonlocal-jumps.patch', '0204-independent-guest-state.patch', '0205-independent-image-loader.patch', '0206-independent-guest-allocations.patch', '0207-independent-thread-memory.patch', '0208-independent-virtual-memory.patch', '0209-independent-native-memory.patch', '0211-independent-guest-memory-services.patch', '0212-independent-native-vm-host.patch', '0213-independent-guest-host-maps.patch', '0214-retire-compatibility-memory.patch', '0215-independent-kernel-objects.patch', '0216-independent-kernel-boot.patch', '0217-guest-next-packet-abi.patch', '0218-independent-kernel-requests.patch', '0219-independent-kernel-devices.patch', '0220-independent-kernel-sharing.patch', '0221-independent-request-lifetime.patch', '0222-original-driver-call-composer.patch', '0223-original-transfer-completion.patch', '0224-original-request-queue.patch', '0225-original-startio-callback.patch', '0226-original-device-queue-mirrors.patch', '0227-original-device-queue-lifetime.patch', '0229-original-guest-events.patch', '0231-original-completion-targets.patch', '0232-original-symbolic-links.patch', '0233-original-path-routing.patch', '0234-original-host-storage.patch', '0235-original-kernel-pool.patch', '0236-original-kernel-time.patch', '0237-original-counted-strings.patch', '0238-original-kernel-rtl.patch', '0239-original-guest-printf.patch', '0240-original-guest-numbers.patch', '0241-original-extended-product.patch', '0242-original-extended-division.patch', '0243-original-memory-operations.patch', '0244-original-counted-codec.patch', '0245-original-string-transform.patch', '0246-original-raw-codec.patch', '0247-original-stack-diagnostics.patch', '0248-original-status-flags.patch', '0249-status-header-template.patch', '0253-original-context-records.patch', '0258-original-exception-dispatch.patch', '0259-original-execution-ownership.patch', '0260-original-execution-host-policy.patch','0261-register-header-template.patch', '2140-model-tree-trace.patch', '2150-allocation-history.patch'):
            continue  # Replaces handlers only after the complete instrumentation stack.
        if patch.name.endswith(('-texture-bind-scan.patch', '-model-transform-entry.patch', '-stable-gpr-refs.patch', '-zero-base-indices.patch', '-temporal-uplink-map.patch')):
            continue  # Requires the later cross-platform renderer context.
        if patch.name in ('2302-audio-normal-exit.patch', '2303-audio-window-exit.patch'):
            continue  # Exit cleanup follows the RHI/independent-kernel migration below.
        if patch.name.endswith('-text-panel-scope.patch'):
            continue  # Depends on the later shared panel/display wrapper.
        if patch.name == '0360-texture-upload-streaming.patch':
            continue  # The historical state has neither texture-pack nor toggle.
        if patch.name.endswith(('-auto-display.patch', '-crane-vignette.patch')):
            continue  # Depends on display/viewport hooks installed by the complete migration.
        if patch.name.endswith(('-texture-mode-shared.patch', '-texture-mode-ui.patch')):
            continue  # Depends on the common native renderer added by migration.
        if patch.name.endswith(('-discord-presence.patch', '-shared-renderer-host.patch', '-shared-vulkan-mac.patch', '-shared-native-renderer.patch', '-shared-interpolation-depth.patch', '-shared-present-metrics.patch', '-native-launcher-services.patch', '-shared-screen-copy-clipping.patch', '-vulkan-portability-swizzle.patch', '-shared-interpolation-capture.patch')):
            continue  # These changes depend on later native/display or feedback blocks.
        if patch.name in ('2070-profile-unlock-content.patch',
                         '2290-assault-marker-placement.patch',
                         '2291-world-marker-anchor.patch',
                         '1430-white-flash-overlay.patch',
                         '1420-title-screen-matte.patch',
                          '1400-menu-character-mouse.patch',
                          '1380-menu-team-mouse.patch',
                          '1370-menu-custom-choice-arrows.patch',
                          '1350-menu-choice-arrows.patch',
                          '1310-menu-setting-sliders.patch',
                          '1290-audio-menu-mouse.patch',
                          '1210-native-build-identity.patch',
                          '1180-native-menu-mode.patch',
                          '0810-decal-projection.patch',
                          '1020-arcade-rank-anchor.patch',
                          '0830-model-projection.patch',
                          '0910-channel-clears.patch',
                          '0950-ui-layout.patch',
                          '0960-ui-narrow.patch',
                          '0970-tutorial-layout.patch',
                          '0980-fullscreen-effects.patch',
                          '0990-story-caption.patch',
                          '1000-objectives-ui-integration.patch',
                          '1090-spirit-rendering.patch',
                          '2720-viewmodel-shoulder-visibility.patch',
                          '1100-menu-mouse.patch',
                          '1130-ghost-target-feedback.patch',
                          '1140-menu-mouse-source.patch',
                          '1160-menu-mouse-footer.patch',
                          '1170-menu-mouse-themed-footer.patch',
                          '1190-quit-desktop.patch',
                          '1200-menu-footer-background.patch',
                          '1220-menu-backdrop.patch',
                          '1230-main-menu-font.patch',
                          '1240-objectives-scope-coverage.patch',
                          '1250-sniper-scope-coverage.patch',
                          '1280-weapon-aim-overlays.patch',
                          '1300-special-weapon-overlays.patch',
                          '1320-transition-overlay.patch',
                          'zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-mapmaker-meter-probe.patch',
                          'zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-mapmaker-meter-raise.patch',
                          'zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-mapmaker-meter-stagea.patch',
                          'zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-mapmaker-meter-story-chain.patch',
                          'zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-mapmaker-meter-wrappers.patch',
                          '2160-custom-music-codec.patch'):
            continue  # Requires the display wrapper / native test block, absent in this historical state.
        if patch.name.endswith(('-keyboard-settings-menu.patch', '-keyboard-weapon-slots.patch', '-controller-profile-routing.patch', '-keyboard-reload-buffer.patch', '-radial-stick-deadzone.patch', '-keycap-prompts.patch', '-local-player-devices.patch', '-controller-reconnect-identity.patch')):
            continue  # Needs shared-input locks/display wrappers absent in the old snapshot.
        if patch.name.endswith(('-144-fps.patch', '-presentation-timing.patch', '-interpolation-recovery.patch', '-shared-presentation-integration.patch', '-fixed-60-fps.patch', '-late-frame-pacing.patch', '-native-frame-timing.patch', '-native-interp-retirement.patch', '-native-numeric-policy.patch', '-native-animation-scope.patch', '-native-input-ticks.patch', '-native-script-events.patch', '-native-frame-decay.patch', '-native-camera-timing.patch', '-native-weapon-event-scope.patch', '-native-npc-weapon-event-scope.patch', '-native-npc-animation-shots.patch', '-native-npc-aim-timing.patch', '-native-kind35-projectile-timing.patch', '-native-rocket-projectile-timing.patch', '-native-projectile-families.patch', '-native-object-pause.patch', '-native-object-rocking.patch', '-native-light-preview.patch', '-native-visual-time.patch', '-native-movie-pacing.patch', '-native-frame-rate-settings.patch','-native-live-frame-rate.patch', '-display-rounded-highlight.patch', '-native-surface-trace.patch', '-native-surface-fractional.patch', '-native-surface-precision.patch', '-native-surface-copy.patch', '-native-surface-constants.patch', '-native-surface-coefficients.patch', '-native-surface-preservation.patch', '-native-vehicle-physics.patch', '-native-surface-live.patch', '-native-surface-float32.patch', '-native-flip-handoff.patch', '-native-surface-capture.patch', '-native-surface-render.patch', '-native-demo-timing.patch', '-native-wind-history.patch', '-native-minigun-intent.patch', '-native-player-trigger-event.patch', '-native-trace-quiet.patch')):
            continue  # Depends on native/shared renderer context added by the full migration below.
        if patch.name not in ('0250-pc-display.patch', '0340-texture-pack.patch', '0350-texture-toggle.patch', '0400-mac-native-boot.patch', '0630-mac-renderer.patch', '0660-mac-input.patch', '0740-mac-high-refresh.patch', '0750-interpolation-layouts.patch', '0760-framebuffer-sampling-passes.patch', '0780-shared-input-model.patch', '0790-mac-feature-adapters.patch', '0800-shared-screen-space.patch', '0820-native-settings-init.patch', '0840-shared-linear-formats.patch', '0850-native-prompts.patch', '0860-native-camera.patch', '0870-native-debug.patch', '0880-cutscene-letterbox.patch', '0940-terminal-mouse-select.patch', '0930-story-objectives-health.patch'):
            apply(checkout, patch.name)
    manual = checkout / 'titles/futureperfect/src/recomp_manual.c'
    manual.write_bytes(manual.read_bytes() + b'\r\n/* unrelated local edit */\r\n')
    assert installer.apply_patches(checkout, PATCHES)
    assert_current_renderer_startup_installed(checkout)
    assert_current_calendar_installed(checkout)
    assert_current_pause_glass_installed(checkout)
    # The historical subset omits the newer graphics prerequisites; its full
    # upgrade must still install Vulkan preference, recovery and build policy.
    rhi=(checkout/'src/d3d/rhi.c').read_text()
    assert '#if defined(RHI_HAVE_VULKAN)\nconst RhiBackend *g_rhi = &rhi_vulkan_backend;' in rhi
    assert 'if (!rhi_vk_dxc_available()) return -1;' in (checkout/'src/d3d/rhi_vulkan.c').read_text()
    assert 'tsfp_configure_generated_msvc' in (checkout/'titles/futureperfect/CMakeLists.txt').read_text()
    # This historical snapshot predates shared effect depth; verify the full upgrade.
    for name in ('src/hle/hle_d3d8_record.c', 'src/replay/d3d8_replay.c'):
        text = (checkout / name).read_text()
        assert '#if defined(_WIN32) || defined(TSFP_RHI_RENDERER)' in text
        assert 'xbox_D3D8PrepareSharedDepthTarget' in text
    assert_current_sharing_installed(checkout)
    assert b'pc_display_mapmaker_prompt(sub_00081980_gen);' in manual.read_bytes()
    assert b'pc_display_mapmaker_help(sub_0030B150_gen);' in manual.read_bytes()
    assert b'pc_display_aim_panel(sub_00137010_gen,0x00137010u);' in manual.read_bytes()
    assert b'pc_display_ui(sub_00142D10_gen,0x00142D10u);' in manual.read_bytes()
    assert b'pc_display_ui(sub_0012DBA0_gen,0x0012DBA0u);' in manual.read_bytes()
    for hook in ('pc_unlock_requirement', 'pc_unlock_event', 'pc_unlock_movie', 'pc_unlock_profile_init'):
        assert hook.encode() + b'(' in manual.read_bytes()
    bindings=(checkout / 'src/input/input_bindings.c').read_text()
    assert 'pc_settings_capture_pump()' in bindings
    assert 'tmp.bind[i].count > 2' in bindings
    assert 'pc_weapon_keys_sample' in bindings
    assert 'pc_controls_reload_sample(reload_roles' in bindings
    assert 'pc_input_radial_axis_magnitude' in bindings
    assert 'use_pad_defaults = have_pad && (auto_pad >= 0 || c->pad_fallback' in bindings
    assert 'modern_controller' not in bindings and 'pc_preset_accumulate' not in bindings
    assert b'pc_display_weapon_slots();' in manual.read_bytes()
    assert b'pc_viewmodel_node_hidden()' in manual.read_bytes()
    assert b'pc_display_keycap_text(sub_00040FA0_gen);' in manual.read_bytes()
    assert b'pc_display_keycap_glyph(sub_00040260_gen);' in manual.read_bytes()
    device = (checkout / 'src/d3d/d3d8_device.c').read_bytes()
    assert b'pc_ui_world_draw(&g_2d_world_anchor,vertices,stride,count,0,640.f)' in device
    assert b'tsfp_texture_frame_complete();' in device
    assert b'tsfp_texture_binding_revision();' in device
    assert b'pc_ui_vignette_clip(g_2d_tag,g_2d_placement,clip);' in device
    assert b'pc_display_camera' in manual.read_bytes()
    assert b'pc_prompt_guest' in manual.read_bytes()
    assert b'PcDisplayMode mode = pc_display_effective();' in manual.read_bytes()
    for name in ('d3d8_device.c', 'd3d8_display.c'):
        renderer = (checkout / 'src/d3d' / name).read_bytes()
        assert b'pc_display_effective().width' in renderer
        assert b'pc_display_current().width' not in renderer
    assert manual.read_bytes().endswith(b'/* unrelated local edit */\r\n')
    assert installer.apply_patches(checkout, PATCHES) == []


def test_already_integrated_controls_and_display(checkout):
    # Same result as the previously combined 0230-pc-controls.patch from main.
    apply(checkout, '0230-pc-controls.patch')
    apply(checkout, '0250-pc-display.patch')
    assert installer.apply_patches(checkout, PATCHES)
    assert installer.apply_patches(checkout, PATCHES) == []


def test_upgrade_existing_mac_stack_with_networking(checkout, tmp_path):
    old_patches = tmp_path / 'mac-only-patches'
    old_patches.mkdir()
    for patch in installer.active_patch_paths(PATCHES):
        if patch.name.endswith(('-mapmaker-responsive-canvas.patch', '-mapmaker-ui-renderer.patch')):
            continue  # Historical subsets predate the responsive canvas and its renderer dependencies.
        if patch.name in RENDERER_STARTUP_PATCHES:
            continue  # Missing common graphics dependencies arrive in the complete upgrade.
        if '-developer-tools-' in patch.name or patch.name in ('2815-arcade-marker-name-layout.patch','2940-modern-control-presets.patch','2950-controller-deadzones.patch','2955-native-explicit-controller-prompts.patch','2960-keyboard-gameplay-independence.patch','2965-independent-keyboard-actions.patch','2970-active-player-pad-sharing.patch','2990-rollback-control-presets.patch','3010-present-frame-capture.patch','3020-arcade-join-contexts.patch','3030-native-story-browser-preview.patch','3040-arcade-solo-lobby.patch'):
            continue  # Historical inputs predate Tools/presets and capture/join/solo wrappers; full upgrades include all.
        prefix = patch.name.split('-', 1)[0]
        if (prefix.isdigit() and 2495 <= int(prefix) <= 2518) or patch.name in ('3061-temporal-uplink-map.patch', '3060-frame-buffer-textures.patch', '3062-permanent-color-grade.patch', '3040-vsync-settings.patch', '2600-msaa-scaled-shared-depth.patch', '2605-native-projectile-families.patch', '2610-native-shared-effect-depth.patch', '2725-inclusive-portal-scissors.patch', '2730-pause-glass-texture-copy.patch', '2731-pause-glass-placement.patch', '3001-host-visibility-queries.patch'):
            continue  # Historical stacks predate the graphics/display and kill-feed allocator dependencies.
        if patch.name in ('3061-temporal-uplink-map.patch', '3060-frame-buffer-textures.patch', '3062-permanent-color-grade.patch', '3040-vsync-settings.patch', '2470-smaa-antialiasing.patch', '2240-arcade-kill-feed.patch', '2480-kill-feed-attribution.patch',
                          '2480-kill-feed-firing-scope.patch'):
            continue  # These historical subsets predate SMAA and the optional feed/wrappers.
        if patch.name in ('2090-repository-source-layout.patch', '2140-native-online.patch', '2401-linux-vulkan-foundation.patch', '2402-linux-native-game.patch', '2403-linux-native-crypto.patch', '2404-linux-hle-renderer.patch', '2405-linux-runtime-link.patch', '2406-native-vblank-alias.patch', '2407-vulkan12-compatibility.patch', '2408-vulkan-descriptor-capacity.patch', '2409-linux-late-frame-pacing.patch', '2411-vulkan-upload-efficiency.patch', '2412-native-desktop-media.patch', '2413-linux-arm64-native-game.patch'):
            continue  # Historical subsets predate responsibility-folder routing.
        if patch.name in ('0180-independent-translation-moves.patch', '0170-independent-translation-integer.patch', '0150-independent-translation-bits.patch', '0200-independent-translation-product.patch', '0140-independent-translation-bitops.patch', 'independent-translation-exchange.patch', 'independent-translation-compare.patch', 'independent-translation-strings.patch', 'independent-translation-conditions.patch', 'independent-translation-sse.patch', 'independent-translation-mmx.patch', 'independent-translation-x87.patch', 'independent-translation-control.patch', 'independent-translation-lifting.patch', 'independent-translation-context.patch', 'independent-translation-batch.patch', 'independent-translation-discovery.patch', 'independent-translation-function.patch', 'independent-translation-cli.patch', 'independent-guest-abi.patch', '0195-independent-guest-dispatch.patch', '0196-independent-call-frames.patch', '0197-independent-vector-support.patch', '0198-independent-scalar-support.patch', '0199-independent-runtime-header.patch', '0201-runtime-header-consumer-fixture.patch', '0202-independent-branch-feedback.patch', '0203-independent-nonlocal-jumps.patch', '0204-independent-guest-state.patch', '0205-independent-image-loader.patch', '0206-independent-guest-allocations.patch', '0207-independent-thread-memory.patch', '0208-independent-virtual-memory.patch', '0209-independent-native-memory.patch', '0211-independent-guest-memory-services.patch', '0212-independent-native-vm-host.patch', '0213-independent-guest-host-maps.patch', '0214-retire-compatibility-memory.patch', '0215-independent-kernel-objects.patch', '0216-independent-kernel-boot.patch', '0217-guest-next-packet-abi.patch', '0218-independent-kernel-requests.patch', '0219-independent-kernel-devices.patch', '0220-independent-kernel-sharing.patch', '0221-independent-request-lifetime.patch', '0222-original-driver-call-composer.patch', '0223-original-transfer-completion.patch', '0224-original-request-queue.patch', '0225-original-startio-callback.patch', '0226-original-device-queue-mirrors.patch', '0227-original-device-queue-lifetime.patch', '0229-original-guest-events.patch', '0231-original-completion-targets.patch', '0232-original-symbolic-links.patch', '0233-original-path-routing.patch', '0234-original-host-storage.patch', '0235-original-kernel-pool.patch', '0236-original-kernel-time.patch', '0237-original-counted-strings.patch', '0238-original-kernel-rtl.patch', '0239-original-guest-printf.patch', '0240-original-guest-numbers.patch', '0241-original-extended-product.patch', '0242-original-extended-division.patch', '0243-original-memory-operations.patch', '0244-original-counted-codec.patch', '0245-original-string-transform.patch', '0246-original-raw-codec.patch', '0247-original-stack-diagnostics.patch', '0248-original-status-flags.patch', '0249-status-header-template.patch', '0253-original-context-records.patch', '0258-original-exception-dispatch.patch', '0259-original-execution-ownership.patch', '0260-original-execution-host-policy.patch','0261-register-header-template.patch', '2140-model-tree-trace.patch', '2150-allocation-history.patch'):
            continue  # Added after the native timing hooks excluded below.
        if patch.name.endswith(('-native-frame-timing.patch', '-native-interp-retirement.patch', '-native-numeric-policy.patch',
                                '-native-animation-scope.patch', '-native-input-ticks.patch', '-native-script-events.patch', '-native-frame-decay.patch', '-native-camera-timing.patch', '-native-weapon-event-scope.patch', '-native-npc-weapon-event-scope.patch', '-native-npc-animation-shots.patch', '-native-npc-aim-timing.patch', '-native-kind35-projectile-timing.patch', '-native-rocket-projectile-timing.patch', '-native-projectile-families.patch', '-native-object-pause.patch', '-native-object-rocking.patch', '-native-light-preview.patch', '-native-visual-time.patch', '-native-movie-pacing.patch', '-native-frame-rate-settings.patch','-native-live-frame-rate.patch', '-display-rounded-highlight.patch', '-native-surface-trace.patch', '-native-surface-fractional.patch', '-native-surface-precision.patch', '-native-surface-copy.patch', '-native-surface-constants.patch', '-native-surface-coefficients.patch', '-native-surface-preservation.patch', '-native-vehicle-physics.patch', '-native-surface-live.patch', '-native-surface-float32.patch', '-native-flip-handoff.patch', '-native-surface-capture.patch', '-native-surface-render.patch', '-native-demo-timing.patch', '-native-wind-history.patch', '-native-minigun-intent.patch', '-native-player-trigger-event.patch', '-native-trace-quiet.patch', '-model-transform-entry.patch', '-stable-gpr-refs.patch', '-zero-base-indices.patch')):
            continue  # This historical Mac stack predates native timing and network wrappers.
        if patch.name not in ('0470-pc-network.patch', '0640-pc-online.patch',
                              '0890-pc-network-movement.patch',
                                  '2620-multiplayer-lobby-return.patch',
                                  '2625-native-multiplayer-save-wrappers.patch',
                                  '0900-pc-network-state-refresh.patch',
                                  '1010-pc-network-bots-test.patch',
                                  '1030-pc-network-bot-combat.patch',
                                  '1040-pc-network-bot-scoreboard.patch',
                                  '1050-pc-network-bot-shots.patch',
                                  '1060-pc-network-bot-bounds.patch',
                                  '1070-pc-network-bot-authority.patch',
                                  '1080-pc-network-bot-presentation.patch',
                                  '1110-pc-network-bot-capacity.patch') and not patch.name.endswith(tuple('-'+name+'.patch' for name in STORY_PATCHES)) \
                and not patch.name.endswith('-mapmaker-meter-story-chain.patch'):  # renames the story patches' wrappers, so it needs them
            shutil.copyfile(patch, old_patches / patch.name)
    # The trace depends on network wrapper context; like the network patches,
    # it belongs to the full migration, not the historical Mac-only fixture.
    assert installer.apply_patches(checkout, old_patches)
    manual = checkout / 'titles/futureperfect/src/recomp_manual.c'
    assert 'pc_network_bots_guest_minimum' not in manual.read_text()
    assert installer.apply_patches(checkout, PATCHES)
    assert 'pc_display_actor_name(pc_actor_name_original);' in manual.read_text()
    assert 'two_d_vertical_anchor()' in (checkout / 'src/d3d/d3d8_device.c').read_text()
    assert_current_renderer_startup_installed(checkout)
    assert_current_calendar_installed(checkout)
    assert_current_pause_glass_installed(checkout)
    assert_current_sharing_installed(checkout)
    cmake = (checkout / 'titles/futureperfect/CMakeLists.txt').read_text()
    assert 'TSFP_NATIVE_DIR' in cmake and 'pc_network.c' in cmake
    manual = (checkout / 'titles/futureperfect/src/recomp_manual.c').read_text()
    assert manual.count('pc_network_bots_guest_minimum(sub_00064EA0_gen)') == 1
    assert 'pc_story_failure_trace(sub_00067450_gen,0x00067450u)' in manual
    assert 'pc_story_network_frame(sub_000681C0_gen)' in manual
    assert 'pc_story_lobby_details(sub_001986A0_gen)' in manual
    assert 'pc_story_network_spawn_pad(sub_000CF060_gen)' in manual
    assert 'pc_story_network_script_trace(sub_000D4B00_gen,0x000D4B00u)' in manual
    assert 'pc_story_network_script_trace(sub_000D4BE0_gen,0x000D4BE0u)' in manual
    assert 'pc_story_network_character_remove(sub_0015BCC0_gen)' in manual
    assert 'pc_story_network_advance(sub_00065C70_gen)' in manual
    assert 'pc_story_network_ready(sub_00357540_gen)' in manual
    assert 'pc_story_network_asset(sub_0006B100_gen)' in manual
    assert 'pc_story_network_npc_spawn(sub_0015F8C0_gen)' in manual
    assert 'pc_story_network_npc_receive(sub_003580D0_gen)' in manual
    assert 'pc_story_network_start_record(sub_0009A420_gen)' in manual
    assert 'pc_story_network_loadout_grant(sub_001BFCA0_gen)' in manual
    assert 'pc_story_network_handoff(sub_00218910_gen)' in manual
    assert 'pc_story_network_team(sub_000D7550_gen)' in manual
    assert 'pc_story_failure_trace(sub_000D50E0_gen,0x000D50E0u)' in manual
    assert installer.apply_patches(checkout, PATCHES) == []


def texture_branch_patches(tmp_path):
    patches = tmp_path / 'texture-patches'
    patches.mkdir()
    for patch in installer.active_patch_paths(PATCHES):
        if patch.name.endswith(('-mapmaker-responsive-canvas.patch', '-mapmaker-ui-renderer.patch')):
            continue  # Historical subsets predate the responsive canvas and its renderer dependencies.
        if '-developer-tools-' in patch.name or patch.name in ('2815-arcade-marker-name-layout.patch','2940-modern-control-presets.patch','2950-controller-deadzones.patch','2955-native-explicit-controller-prompts.patch','2960-keyboard-gameplay-independence.patch','2965-independent-keyboard-actions.patch','2970-active-player-pad-sharing.patch','2990-rollback-control-presets.patch'):
            continue  # Historical inputs predate Tools/preset dependencies; complete upgrades include both.
        prefix = patch.name.split('-', 1)[0]
        if (prefix.isdigit() and 2495 <= int(prefix) <= 2518) or patch.name in ('3061-temporal-uplink-map.patch', '3060-frame-buffer-textures.patch', '3062-permanent-color-grade.patch', '3040-vsync-settings.patch', '2600-msaa-scaled-shared-depth.patch', '2605-native-projectile-families.patch', '2610-native-shared-effect-depth.patch', '2725-inclusive-portal-scissors.patch', '2730-pause-glass-texture-copy.patch', '2731-pause-glass-placement.patch', '3001-host-visibility-queries.patch'):
            continue  # Historical stacks predate the graphics/display and kill-feed allocator dependencies.
        if patch.name in ('3061-temporal-uplink-map.patch', '3060-frame-buffer-textures.patch', '3062-permanent-color-grade.patch', '3040-vsync-settings.patch', '2470-smaa-antialiasing.patch', '2240-arcade-kill-feed.patch', '2480-kill-feed-attribution.patch',
                          '2480-kill-feed-firing-scope.patch'):
            continue  # These historical subsets predate SMAA and the optional feed/wrappers.
        if patch.name in ('2090-repository-source-layout.patch', '2140-native-online.patch',
                          '0242-original-extended-division.patch', '0243-original-memory-operations.patch', '0244-original-counted-codec.patch', '0245-original-string-transform.patch', '0246-original-raw-codec.patch', '0247-original-stack-diagnostics.patch', '0248-original-status-flags.patch', '0249-status-header-template.patch', '0253-original-context-records.patch', '0258-original-exception-dispatch.patch', '0259-original-execution-ownership.patch', '0260-original-execution-host-policy.patch','0261-register-header-template.patch', '2401-linux-vulkan-foundation.patch', '2402-linux-native-game.patch', '2403-linux-native-crypto.patch', '2404-linux-hle-renderer.patch', '2405-linux-runtime-link.patch', '2406-native-vblank-alias.patch', '2407-vulkan12-compatibility.patch', '2408-vulkan-descriptor-capacity.patch', '2409-linux-late-frame-pacing.patch', '2411-vulkan-upload-efficiency.patch', '2412-native-desktop-media.patch', '2413-linux-arm64-native-game.patch'):
            continue  # Historical subsets predate layout routing and kernel fault ownership.
        shutil.copyfile(patch, patches / patch.name)
    shutil.copyfile(PATCHES / 'legacy/0350-texture-toggle.patch', patches / '0350-texture-toggle.patch')
    return patches


def main_branch_patches(tmp_path):
    """Model historical main before the toggle and its streaming dependency."""
    patches = tmp_path / 'main-patches'
    patches.mkdir()
    for patch in installer.active_patch_paths(PATCHES):
        if patch.name.endswith(('-mapmaker-responsive-canvas.patch', '-mapmaker-ui-renderer.patch')):
            continue  # Historical subsets predate the responsive canvas and its renderer dependencies.
        if '-developer-tools-' in patch.name or patch.name in ('2815-arcade-marker-name-layout.patch','2940-modern-control-presets.patch','2950-controller-deadzones.patch','2955-native-explicit-controller-prompts.patch','2960-keyboard-gameplay-independence.patch','2965-independent-keyboard-actions.patch','2970-active-player-pad-sharing.patch','2990-rollback-control-presets.patch'):
            continue  # Historical inputs predate Tools/preset dependencies; complete upgrades include both.
        prefix = patch.name.split('-', 1)[0]
        if (prefix.isdigit() and 2495 <= int(prefix) <= 2518) or patch.name in ('3061-temporal-uplink-map.patch', '3060-frame-buffer-textures.patch', '3062-permanent-color-grade.patch', '3040-vsync-settings.patch', '2600-msaa-scaled-shared-depth.patch', '2605-native-projectile-families.patch', '2610-native-shared-effect-depth.patch', '2725-inclusive-portal-scissors.patch', '2730-pause-glass-texture-copy.patch', '2731-pause-glass-placement.patch', '3001-host-visibility-queries.patch'):
            continue  # Historical stacks predate the graphics/display and kill-feed allocator dependencies.
        if patch.name in ('3061-temporal-uplink-map.patch', '3060-frame-buffer-textures.patch', '3062-permanent-color-grade.patch', '3040-vsync-settings.patch', '2470-smaa-antialiasing.patch', '2240-arcade-kill-feed.patch', '2480-kill-feed-attribution.patch',
                          '2480-kill-feed-firing-scope.patch'):
            continue  # These historical subsets predate SMAA and the optional feed/wrappers.
        if patch.name in ('2090-repository-source-layout.patch', '2140-native-online.patch',
                          '0242-original-extended-division.patch', '0243-original-memory-operations.patch', '0244-original-counted-codec.patch', '0245-original-string-transform.patch', '0246-original-raw-codec.patch', '0247-original-stack-diagnostics.patch', '0248-original-status-flags.patch', '0249-status-header-template.patch', '0253-original-context-records.patch', '0258-original-exception-dispatch.patch', '0259-original-execution-ownership.patch', '0260-original-execution-host-policy.patch','0261-register-header-template.patch', '2401-linux-vulkan-foundation.patch', '2402-linux-native-game.patch', '2403-linux-native-crypto.patch', '2404-linux-hle-renderer.patch', '2405-linux-runtime-link.patch', '2406-native-vblank-alias.patch', '2407-vulkan12-compatibility.patch', '2408-vulkan-descriptor-capacity.patch', '2409-linux-late-frame-pacing.patch', '2411-vulkan-upload-efficiency.patch', '2412-native-desktop-media.patch', '2413-linux-arm64-native-game.patch'):
            continue  # Historical subsets predate layout routing and kernel fault ownership.
        if patch.name not in ('0350-texture-toggle.patch', '0360-texture-upload-streaming.patch'):
            shutil.copyfile(patch, patches / patch.name)
    shutil.copytree(PATCHES / 'legacy', patches / 'legacy')
    return patches


@pytest.mark.parametrize('autocrlf', ['false', 'true'])
@pytest.mark.parametrize('crlf', [False, True])
def test_switch_from_texture_branch_to_main_and_back(checkout, tmp_path, crlf, autocrlf, monkeypatch):
    count = int(os.environ.get('GIT_CONFIG_COUNT', '0'))
    monkeypatch.setenv('GIT_CONFIG_COUNT', str(count + 1))
    monkeypatch.setenv(f'GIT_CONFIG_KEY_{count}', 'core.autocrlf')
    monkeypatch.setenv(f'GIT_CONFIG_VALUE_{count}', autocrlf)
    main_patches = main_branch_patches(tmp_path)
    texture_patches = texture_branch_patches(tmp_path)
    installer.apply_patches(checkout, texture_patches)
    manual = checkout / 'titles/futureperfect/src/recomp_manual.c'
    manual.write_bytes(manual.read_bytes() + b'\n/* unrelated local edit */\n')
    if crlf:
        for name, content in snapshot(checkout).items():
            (checkout / name).write_bytes(content.replace(b'\r\n', b'\n').replace(b'\n', b'\r\n'))
    assert installer.apply_patches(checkout, main_patches)
    cmake = (checkout / 'src/input/CMakeLists.txt').read_text()
    assert 'texture_mode.c' not in cmake
    assert 'pc_controls.c' in cmake
    assert 'pc_network.c' in (checkout / 'titles/futureperfect/CMakeLists.txt').read_text()
    assert 'tsfp_texture_sync_bindings' not in (checkout / 'src/d3d/d3d8_device.c').read_text()
    assert 'unrelated local edit' in manual.read_text()
    complete = snapshot(checkout)
    assert installer.apply_patches(checkout, main_patches) == []
    assert snapshot(checkout) == complete
    # The same legacy patch can become active again on the texture branch.
    shutil.copytree(PATCHES / 'legacy', texture_patches / 'legacy')
    assert installer.apply_patches(checkout, texture_patches)
    assert 'texture_mode.c' in (checkout / 'src/input/CMakeLists.txt').read_text()
    assert installer.apply_patches(checkout, texture_patches) == []
    assert installer.apply_patches(checkout, main_patches)
    assert snapshot(checkout) == complete
    # Exercise current kernel fault ownership and reverse migration too.
    assert installer.apply_patches(checkout, PATCHES)
    assert_current_original_division_installed(checkout)
    assert 'unrelated local edit' in manual.read_text()
    assert installer.apply_patches(checkout, main_patches)
    assert snapshot(checkout) == complete
    assert installer.apply_patches(checkout, PATCHES)
    assert_current_original_division_installed(checkout)


def test_modified_legacy_patch_rejects_switch_without_writes(checkout, tmp_path):
    main_patches = main_branch_patches(tmp_path)
    installer.apply_patches(checkout, texture_branch_patches(tmp_path))
    source = checkout / 'src/d3d/d3d8_device.c'
    source.write_bytes(source.read_bytes().replace(b'tsfp_texture_is_4k()',
                                                 b'custom_texture_is_4k()'))
    before = snapshot(checkout)
    with pytest.raises(RuntimeError, match='conflicts with the runtime checkout'):
        installer.apply_patches(checkout, main_patches)
    assert snapshot(checkout) == before


def test_native_boot_source_conflict_preserves_all_files(checkout):
    installer.apply_patches(checkout, PATCHES)
    cmake = checkout / 'titles/futureperfect/CMakeLists.txt'
    content = cmake.read_bytes()
    native_sources = b'list(APPEND GAME_SOURCES "${TSFP_NATIVE_DIR}/main.c")'
    assert native_sources in content
    cmake.write_bytes(content.replace(native_sources,
                                     native_sources.replace(b'${TSFP_NATIVE_DIR}/main.c', b'custom_main.c')))
    before = snapshot(checkout)
    with pytest.raises(RuntimeError, match='conflicts with the runtime checkout'):
        installer.apply_patches(checkout, PATCHES)
    assert snapshot(checkout) == before


def test_conflict_preserves_every_runtime_file(checkout):
    apply(checkout, '0230-pc-controls.patch')
    target = checkout / 'src/input/input_bindings.c'
    target.write_bytes(target.read_bytes().replace(
        b'pc_input_normalize_movement', b'custom_normalize_movement'))
    before = snapshot(checkout)
    with pytest.raises(RuntimeError, match='0230-pc-controls.patch conflicts'):
        installer.apply_patches(checkout, PATCHES)
    assert snapshot(checkout) == before


def test_developer_wrapper_unwind_preserves_appended_edit(tmp_path):
    tree, patches, empty = tmp_path/'runtime', tmp_path/'patches', tmp_path/'empty'
    target=tree/'titles/futureperfect/src/recomp_manual.c'
    target.parent.mkdir(parents=True);patches.mkdir();empty.mkdir()
    installer.git(tree,'init','-q')
    target.write_text('void original(void) {\n    original_body();\n}\n',encoding='utf-8')
    (patches/'2580-developer-tools-lobby-wrench.patch').write_text(
        '--- a/titles/futureperfect/src/recomp_manual.c\n'
        '+++ b/titles/futureperfect/src/recomp_manual.c\n'
        '@@ -1,3 +1,7 @@\n void original(void) {\n     original_body();\n }\n'
        '+\n+void wrapper(void) {\n+    wrapped_body();\n+}\n',encoding='utf-8')
    installer.apply_patches(tree,patches)
    with target.open('a',encoding='utf-8') as out:out.write('/* retained local comment */\n')
    complete=target.read_bytes()
    installer.apply_patches(tree,empty)
    assert b'wrapper' not in target.read_bytes() and b'retained local comment' in target.read_bytes()
    installer.apply_patches(tree,patches);assert target.read_bytes()==complete
    target.write_bytes(complete.replace(b'wrapped_body();',b'changed_body();'))
    before=target.read_bytes()
    with pytest.raises(RuntimeError,match='conflicts with the runtime checkout'):
        installer.apply_patches(tree,empty)
    assert target.read_bytes()==before


def test_windows_line_endings(checkout):
    apply(checkout, '0230-pc-controls.patch')
    for name, content in snapshot(checkout).items():
        (checkout / name).write_bytes(content.replace(b'\r\n', b'\n').replace(b'\n', b'\r\n'))
    assert installer.apply_patches(checkout, PATCHES)
    assert installer.apply_patches(checkout, PATCHES) == []


@pytest.mark.parametrize('already_applied', [False, True])
def test_watermark_beside_native_overlay_guard(tmp_path, already_applied):
    tree, patches = tmp_path / 'runtime', tmp_path / 'patches'
    target = tree / 'src/hle/hle_d3d8.c'
    target.parent.mkdir(parents=True)
    patches.mkdir()
    installer.git(tree, 'init', '-q')
    original = '/* overlay */\nstatic int shown;\nstatic char line[96];\nvoid redraw(void);\n'
    target.write_text(original, encoding='utf-8')
    (patches / '0400-mac-native-boot.patch').write_text(
        '--- a/src/hle/hle_d3d8.c\n+++ b/src/hle/hle_d3d8.c\n'
        '@@ -1,4 +1,5 @@\n /* overlay */\n+#ifdef _WIN32\n'
        ' static int shown;\n static char line[96];\n void redraw(void);\n', encoding='utf-8')
    watermark = patches / '0700-pc-debug-latency-watermark.patch'
    watermark.write_text(
        '--- a/src/hle/hle_d3d8.c\n+++ b/src/hle/hle_d3d8.c\n'
        '@@ -1,4 +1,4 @@\n /* overlay */\n static int shown;\n'
        '-static char line[96];\n+static char line[192];\n void redraw(void);\n', encoding='utf-8')
    if already_applied:
        assert installer.git(tree, 'apply', watermark).returncode == 0
    assert installer.apply_patches(tree, patches)
    complete = target.read_bytes()
    assert b'#ifdef _WIN32' in complete and b'line[192]' in complete
    assert installer.apply_patches(tree, patches) == []
    # Reduced context must still reject changes to the actual patched code.
    target.write_bytes(complete.replace(b'line[192]', b'line[256]'))
    before = target.read_bytes()
    with pytest.raises(RuntimeError, match='conflicts with the runtime checkout'):
        installer.apply_patches(tree, patches)
    assert target.read_bytes() == before


@pytest.mark.skipif(sys.platform != 'win32', reason='Windows PowerShell stderr behavior')
@pytest.mark.parametrize('exit_code', [0, 7])
def test_checked_command_uses_exit_status_with_redirected_stderr(exit_code, tmp_path):
    def quote(value):
        return "'" + str(value).replace("'", "''") + "'"

    native = tmp_path / 'native warning.py'
    native.write_text('import sys\nsys.stderr.write("warning\\n")\nsys.exit(int(sys.argv[1]))\n',
                      encoding='utf-8')
    script = f"""
$ErrorActionPreference = 'Stop'
$ast = [System.Management.Automation.Language.Parser]::ParseFile(
    {quote(ROOT / 'tsfp.ps1')}, [ref]$null, [ref]$null)
$function = $ast.Find({{ param($node)
    $node -is [System.Management.Automation.Language.FunctionDefinitionAst] -and
    $node.Name -eq 'Invoke-Checked'
}}, $true)
. ([scriptblock]::Create($function.Extent.Text))
try {{
    $output = Invoke-Checked {quote(sys.executable)} @({quote(native)}, '{exit_code}') *>&1
    if ({exit_code} -ne 0) {{ throw 'Nonzero exit was accepted' }}
    if ($ErrorActionPreference -ne 'Stop') {{ throw 'Preference was not restored' }}
    if (($output | Out-String) -notmatch 'warning') {{ throw 'Warning was lost' }}
}} catch {{
    if ({exit_code} -eq 0 -or $_.Exception.Message -notmatch 'failed \\(exit {exit_code}\\)') {{
        throw
    }}
    if ($ErrorActionPreference -ne 'Stop') {{ throw 'Preference was not restored' }}
}}
exit 0
"""
    result = subprocess.run(['powershell.exe', '-NoProfile', '-Command', script],
                            capture_output=True, text=True)
    assert result.returncode == 0, result.stdout + result.stderr


def assert_current_original_printf_installed(tree):
    assert_current_original_numbers_installed(tree)
    kernel=tree/'src/kernel'
    assert (kernel/'CMakeLists.txt').read_text(encoding='utf-8').count('${TSFP_SHARED_SOURCE}/runtime/guest_printf.c')==1
    bridge=(kernel/'kernel_bridge.c').read_text(encoding='utf-8')
    assert bridge.count('#include "guest_kernel_printf.inc"')==1
    for name in ('bridge_format_printf','bridge_va_next32','bridge_va_next64'):
        assert name not in bridge


def assert_current_original_rtl_installed(tree):
    assert_current_original_printf_installed(tree)
    kernel=tree/'src/kernel'
    cmake=(kernel/'CMakeLists.txt').read_text(encoding='utf-8')
    assert '    kernel_rtl.c\n' not in cmake
    for name in ('guest_critical','host_critical','guest_rtl_services','guest_kernel_rtl'):
        assert cmake.count('${TSFP_SHARED_SOURCE}/runtime/'+name+'.c')==1
    bridge=(kernel/'kernel_bridge.c').read_text(encoding='utf-8')
    assert bridge.count('#include "guest_kernel_rtl.inc"')==1
    assert 'bridge_try_cs_shadow' not in bridge
    assert 'xbox_RtlEnterCriticalSection' not in (kernel/'kernel.h').read_text(encoding='utf-8')


def assert_current_counted_strings_installed(tree):
    assert_current_original_rtl_installed(tree)
    kernel=tree/'src/kernel'
    assert (kernel/'CMakeLists.txt').read_text(encoding='utf-8').count('${TSFP_SHARED_SOURCE}/runtime/guest_strings.c')==1
    assert (kernel/'kernel_bridge.c').read_text(encoding='utf-8').count('#include "guest_kernel_strings.inc"')==1
    for name in ('InitAnsiString','InitUnicodeString','AnsiStringToUnicodeString','UnicodeStringToAnsiString','EqualString','CompareMemoryUlong'):
        assert 'xbox_Rtl'+name not in (kernel/'kernel_rtl.c').read_text(encoding='utf-8')
        assert 'xbox_Rtl'+name not in (kernel/'kernel.h').read_text(encoding='utf-8')


def assert_current_calendar_installed(tree):
    assert_current_counted_strings_installed(tree)
    kernel=tree/'src/kernel'
    assert (kernel/'CMakeLists.txt').read_text(encoding='utf-8').count('${TSFP_SHARED_SOURCE}/runtime/guest_time.c')==1
    bridge=(kernel/'kernel_bridge.c').read_text(encoding='utf-8')
    assert bridge.count('#include "guest_kernel_time.inc"')==1
    for name in ('xbox_RtlTimeFieldsToTime','xbox_RtlTimeToTimeFields'):
        assert name not in (kernel/'kernel_rtl.c').read_text(encoding='utf-8')
        assert name not in (kernel/'kernel.h').read_text(encoding='utf-8')
    for name in ('SystemTimeToFileTime','FileTimeToSystemTime'):
        assert name not in (tree/'src/platform/win32_compat.c').read_text(encoding='utf-8')
        assert name not in (tree/'src/platform/win32_compat.h').read_text(encoding='utf-8')


def assert_current_sharing_installed(checkout):
    """Historical inputs omit0220; the complete upgrade must still install it."""
    bridge=(checkout/'src/kernel/kernel_bridge.c').read_text(encoding='utf-8')
    cmake=(checkout/'src/kernel/CMakeLists.txt').read_text(encoding='utf-8')
    assert '    kernel_path.c\n' not in cmake
    assert '    kernel_pool.c\n' not in cmake
    assert bridge.count('#include "guest_kernel_pool.inc"')==1
    assert bridge.count('#include "guest_kernel_share.inc"')==1
    assert 'case  80: return 16;' in bridge
    assert 'static void bridge_IoSetShareAccess(void)' not in bridge
    assert bridge.count('#include "guest_kernel_event_init.inc"')==1
    assert 'static void bridge_KeInitializeEvent(void)' not in bridge
    assert cmake.count('"${TSFP_SHARED_SOURCE}/runtime/guest_io_share.c"')==1
    for name in ('guest_io_scope.c','guest_io_devices.c','guest_io_target.c','guest_io_call.c','guest_io_transfer.c','guest_io_build.c','guest_io_complete.c','guest_io_queue.c','guest_io_startio.c','guest_io_queue_wire.c','guest_io_scheduler.c','guest_event.c','guest_io_targets.c','guest_symlinks.c','guest_kernel_symlinks.c','guest_paths.c','guest_storage.c','guest_kernel_storage.c'):
        assert cmake.count('"${TSFP_SHARED_SOURCE}/runtime/'+name+'"')==1


def assert_current_original_numbers_installed(tree):
    assert_current_original_product_installed(tree)
    kernel=tree/'src/kernel'
    assert (kernel/'CMakeLists.txt').read_text(encoding='utf-8').count('${TSFP_SHARED_SOURCE}/runtime/guest_numbers.c')==1
    bridge=(kernel/'kernel_bridge.c').read_text(encoding='utf-8')
    assert bridge.count('#include "guest_kernel_numbers.inc"')==1
    for name in ('RtlIntegerToChar','RtlIntegerToUnicodeString','RtlCharToInteger','RtlUnicodeStringToInteger'):
        assert 'static void bridge_'+name+'(void)' not in bridge


@pytest.mark.parametrize('crlf', [False, True])
def test_graphics_branch_round_trip_preserves_local_edits(checkout, tmp_path, crlf):
    baseline = tmp_path / 'without-graphics'
    baseline.mkdir()
    for patch in installer.active_patch_paths(PATCHES):
        if patch.name.endswith(('-mapmaker-responsive-canvas.patch', '-mapmaker-ui-renderer.patch')):
            continue  # Historical subsets predate the responsive canvas and its renderer dependencies.
        if '-developer-tools-' in patch.name or patch.name in ('2815-arcade-marker-name-layout.patch','2940-modern-control-presets.patch','2950-controller-deadzones.patch','2955-native-explicit-controller-prompts.patch','2960-keyboard-gameplay-independence.patch','2965-independent-keyboard-actions.patch','2970-active-player-pad-sharing.patch','2990-rollback-control-presets.patch'):
            continue  # Historical inputs predate Tools/preset dependencies; complete upgrades include both.
        prefix = patch.name.split('-', 1)[0]
        if patch.name in ('3061-temporal-uplink-map.patch', '3060-frame-buffer-textures.patch', '3062-permanent-color-grade.patch', '3040-vsync-settings.patch', '2600-msaa-scaled-shared-depth.patch', '2605-native-projectile-families.patch', '2610-native-shared-effect-depth.patch', '2725-inclusive-portal-scissors.patch', '2730-pause-glass-texture-copy.patch', '2731-pause-glass-placement.patch', '3001-host-visibility-queries.patch'):
            continue  # This baseline predates shared MSAA/effect-depth dependencies.
        if not (prefix.isdigit() and 2495 <= int(prefix) <= 2517):
            shutil.copyfile(patch, baseline / patch.name)
    shutil.copytree(PATCHES / 'legacy', baseline / 'legacy')
    installer.apply_patches(checkout, baseline)
    manual = checkout / 'titles/futureperfect/src/recomp_manual.c'
    manual.write_bytes(manual.read_bytes() + b'\n/* preserved graphics test local edit */\n')
    # The pristine Windows archive may already contain CRLF. Establish the
    # requested convention explicitly; do not accidentally test mixed endings.
    for name, content in snapshot(checkout).items():
        normalized = content.replace(b'\r\n', b'\n')
        (checkout / name).write_bytes(normalized.replace(b'\n', b'\r\n') if crlf else normalized)
    before = snapshot(checkout)
    installer.apply_patches(checkout, PATCHES)
    assert 'd3d8_msaa_image_written' in (checkout / 'src/d3d/d3d8_screencopy.c').read_text()
    assert '8, 9, 10, 11' in (checkout / 'src/d3d/rhi_vulkan.c').read_text()
    assert 'preserved graphics test local edit' in manual.read_text()
    assert installer.apply_patches(checkout, PATCHES) == []
    installer.apply_patches(checkout, baseline)
    after = snapshot(checkout)
    # Git may restore the upstream CRLF convention during unwind/reapply.
    # Compare source content; CRLF input must also remain byte-identical here.
    assert {name: data.replace(b'\r\n', b'\n') for name, data in after.items()} == {
        name: data.replace(b'\r\n', b'\n') for name, data in before.items()}
    if crlf and os.name == 'nt':
        assert after == before
    assert installer.apply_patches(checkout, baseline) == []

def assert_current_original_product_installed(tree):
    assert_current_original_division_installed(tree)
    kernel=tree/'src/kernel'
    assert (kernel/'CMakeLists.txt').read_text(encoding='utf-8').count('${TSFP_SHARED_SOURCE}/runtime/guest_integer_product.c')==1
    bridge=(kernel/'kernel_bridge.c').read_text(encoding='utf-8')
    assert bridge.count('#include "guest_kernel_product.inc"')==1
    assert 'static void bridge_RtlExtendedIntegerMultiply(void)' not in bridge


def assert_current_original_division_installed(tree):
    assert_current_original_memory_ops_installed(tree)
    kernel=tree/'src/kernel'
    assert (kernel/'CMakeLists.txt').read_text(encoding='utf-8').count('${TSFP_SHARED_SOURCE}/runtime/guest_integer_division.c')==1
    bridge=(kernel/'kernel_bridge.c').read_text(encoding='utf-8')
    assert bridge.count('#include "guest_kernel_division.inc"')==1
    for name in ('RtlExtendedLargeIntegerDivide','RtlExtendedMagicDivide'):
        assert 'static void bridge_'+name+'(void)' not in bridge
    assert 'case 283: return 20;' in bridge
    assert (kernel/'CMakeLists.txt').read_text(encoding='utf-8').count('${TSFP_SHARED_SOURCE}/runtime/guest_integer_fault.c')==1
    assert 'guest_integer_fault.c' not in (tree/'titles/futureperfect/CMakeLists.txt').read_text(encoding='utf-8')


@pytest.mark.parametrize('before,after,expected', [
    (b'a\r\nold\r\nz\r\n', b'a\r\nnew\nz\r\n', b'a\r\nnew\r\nz\r\n'),
    (b'a\nold\nz\n', b'a\r\nnew\r\nz\r\n', b'a\nnew\nz\n'),
    (b'a\r\nold\r\nz\r\n/* local */\n', b'a\r\nnew\nz\r\n/* local */\n', b'a\r\nnew\r\nz\r\n/* local */\n'),
    (b'a\r\nkeep\nz\r\n', b'a\nkeep\r\nz\n', b'a\r\nkeep\nz\r\n'),
    (b'a\r\nz\r\n', b'a\r\ninsert\nz\r\n', b'a\r\ninsert\r\nz\r\n'),
    (b'a\r\nold', b'a\r\nnew', b'a\r\nnew'),
    (b'a', b'a\n', b'a\n'),
    (b'a\r\n', b'a', b'a'),
    (b'', b'new\n', b'new\n'),
    (b'', b'', b''),
    (b'a\0\r\n', b'b\0\n', b'b\0\n'),
])
def test_source_line_endings_preserve_edits_and_patch_content(before, after, expected):
    assert installer.preserve_line_endings(before, after) == expected


def assert_current_original_memory_ops_installed(tree):
    assert_current_original_text_codec_installed(tree)
    kernel=tree/'src/kernel'
    assert (kernel/'CMakeLists.txt').read_text(encoding='utf-8').count('${TSFP_SHARED_SOURCE}/runtime/guest_memory_ops.c')==1
    bridge=(kernel/'kernel_bridge.c').read_text(encoding='utf-8')
    assert bridge.count('#include "guest_kernel_memory_ops.inc"')==1
    for name in ('RtlFillMemory','RtlZeroMemory','RtlMoveMemory','RtlFillMemoryUlong','RtlUlongByteSwap','RtlUshortByteSwap','RtlMapGenericMask'):
        assert 'static void bridge_'+name+'(void)' not in bridge


def assert_current_original_text_codec_installed(tree):
    assert_current_original_string_transform_installed(tree)
    kernel=tree/'src/kernel';cmake=(kernel/'CMakeLists.txt').read_text(encoding='utf-8')
    for name in ('guest_text_codec','host_text_codec'):
        assert cmake.count('${TSFP_SHARED_SOURCE}/runtime/'+name+'.c')==1
    bridge=(kernel/'kernel_bridge.c').read_text(encoding='utf-8')
    assert bridge.count('#include "guest_kernel_text_codec.inc"')==1
    for name in ('RtlAnsiStringToUnicodeString','RtlUnicodeStringToAnsiString','RtlFreeUnicodeString','RtlFreeAnsiString'):
        assert 'static void bridge_'+name+'(void)' not in bridge


def assert_current_original_string_transform_installed(tree):
    assert_current_original_raw_codec_installed(tree)
    kernel=tree/'src/kernel';cmake=(kernel/'CMakeLists.txt').read_text(encoding='utf-8')
    for name in ('guest_string_transform','host_string_case'):
        assert cmake.count('${TSFP_SHARED_SOURCE}/runtime/'+name+'.c')==1
    bridge=(kernel/'kernel_bridge.c').read_text(encoding='utf-8')
    assert bridge.count('#include "guest_kernel_string_transform.inc"')==1
    assert 'bridge_guest_wcslen_bytes' not in bridge
    for name in ('RtlCreateUnicodeString','RtlDowncaseUnicodeChar','RtlLowerChar','RtlUpcaseUnicodeChar','RtlUpperChar','RtlDowncaseUnicodeString','RtlUpcaseUnicodeString'):
        assert 'static void bridge_'+name+'(void)' not in bridge


def assert_current_original_raw_codec_installed(tree):
    assert_current_original_stack_diagnostics_installed(tree)
    kernel=tree/'src/kernel';cmake=(kernel/'CMakeLists.txt').read_text(encoding='utf-8')
    assert cmake.count('${TSFP_SHARED_SOURCE}/runtime/guest_text_raw.c')==1
    bridge=(kernel/'kernel_bridge.c').read_text(encoding='utf-8')
    assert bridge.count('#include "guest_kernel_text_raw.inc"')==1
    for name in ('RtlMultiByteToUnicodeN','RtlMultiByteToUnicodeSize','RtlUnicodeToMultiByteN','RtlUnicodeToMultiByteSize','RtlUpcaseUnicodeToMultiByteN'):
        assert 'static void bridge_'+name+'(void)' not in bridge


def assert_current_original_stack_diagnostics_installed(tree):
    assert_current_original_status_flags_installed(tree)
    kernel=tree/'src/kernel';cmake=(kernel/'CMakeLists.txt').read_text(encoding='utf-8')
    assert cmake.count('${TSFP_SHARED_SOURCE}/runtime/guest_stack_trace.c')==1
    assert cmake.count('${TSFP_SHARED_SOURCE}/runtime/guest_x86_context.c')==1
    bridge=(kernel/'kernel_bridge.c').read_text(encoding='utf-8')
    assert bridge.count('#include "guest_kernel_stack_trace.inc"')==1
    for name in ('RtlGetCallersAddress','RtlWalkFrameChain','RtlCaptureStackBackTrace','RtlAssert'):
        assert 'static void bridge_'+name+'(void)' not in bridge
    for ordinal in (264,266):assert re.search(r'case\s+'+str(ordinal)+r':\s+return\s+16;',bridge)
    assert 'xbox_GetGuestStackBounds' in (kernel/'xbox_memory_layout.c').read_text(encoding='utf-8')


def assert_current_original_status_flags_installed(tree):
    cmake=(tree/'titles/futureperfect/CMakeLists.txt').read_text(encoding='utf-8')
    assert cmake.count('TSFP_RECORD_STATUS_FLAGS=1')==1
    assert cmake.index('TSFP_RECORD_STATUS_FLAGS=1')<cmake.index('add_subdirectory(')
    assert (tree/'templates/runtime/recomp_types.h').read_text(encoding='utf-8')==(ROOT/'src/runtime/recomp_types.h').read_text(encoding='utf-8')
