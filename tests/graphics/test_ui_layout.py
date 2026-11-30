"""Shared UI placement rules; no game assets required."""

from project_paths import source_file as repo_file

from pathlib import Path
import os
import subprocess
import pytest
from native_compiler import native_compiler
ROOT=Path(__file__).resolve().parents[2]

@pytest.mark.parametrize('mutation', ['none', 'old-placement', 'no-flush', 'no-restore'])
def test_corona_placement_controls(tmp_path, mutation):
    from test_cutscene_letterbox import compile_and_run
    adapter=(ROOT/'src/interface/pc_display_ui.inc').read_text()
    if mutation=='old-placement':
        adapter=adapter.replace('caller==0x00017941u || caller==0x000179BCu', 'caller==0xFFFFFFFFu')
    elif mutation=='no-flush':
        adapter=adapter.replace('guest_call(sub_00022FF0,0);', '')
    elif mutation=='no-restore':
        adapter=adapter.replace('original();ui_place(old,old_tag);return;', 'original();return;')
    harness=(ROOT/'tests/graphics/ui_layout.c').read_text().replace('#include "pc_display_ui.inc"',adapter)
    source=(ROOT/'tests/graphics/corona_overlay.c').read_text().replace('#include "ui_layout.c"',harness)
    compile_and_run(tmp_path,source,fails=mutation!='none')

@pytest.mark.parametrize("fixture", ["ui_layout", "tutorial_layout", "weapon_effects", "transition_overlay", "title_matte", "flash_overlay", "corona_overlay", "crane_overlay", "settings_panel", "actor_marker_layout"])
def test_ui_layout(tmp_path,fixture):
    compiler,environment=native_compiler(tmp_path)
    exe=tmp_path/('ui.exe' if os.name=='nt' else 'ui')
    source=str(repo_file(ROOT, 'tests', f'{fixture}.c'))
    if os.name=='nt':
        command=[compiler,'/nologo','/std:c11','/O2','/I'+str(ROOT/'src'),source,'/Fe:'+str(exe),'/Fo:'+str(tmp_path/'ui.obj')]
    else:
        command=[compiler,'-std=c11','-O2','-I'+str(ROOT/'src'),source,'-lm','-o',str(exe)]
    compiled=subprocess.run(command,cwd=tmp_path,env=environment,capture_output=True,text=True)
    assert compiled.returncode==0,compiled.stdout+compiled.stderr
    result=subprocess.run([str(exe)],capture_output=True,text=True,timeout=10)
    assert result.returncode==0,result.stdout+result.stderr


def test_guest_placement_hooks():
    manual=(ROOT/'external/ts3FPrecomp/titles/futureperfect/src/recomp_manual.c').read_text()
    for address in (0x1334d0,0x133ab0,0x1358a0,0x12e3f0,0x12f670,0x14b930,0x1409c0,0x13fc50,0x142d10,0x12dba0):
        # The shared panel's callback reuses text mappings inside the same
        # placement boundary. Its execution/lifetime is tested by the scope suite.
        callback='pc_panel_text_original' if address==0x12e3f0 else f'sub_{address:08X}_gen'
        assert f'pc_display_ui({callback},0x{address:08X}u)' in manual
    assert 'if(FP_MEM32(g_esp)==0x001341B7u)pc_display_radar_begin();' in manual
    for address,name in ((0x1476f0,'tutorial'),(0x40f00,'tutorial_wrap'),(0x41dc0,'tutorial_text')):
        assert f'pc_display_{name}(sub_{address:08X}_gen);' in manual
    for address in (0x1efb0,0x2d8100):
        assert f'pc_display_footer_background(sub_{address:08X}_gen);' in manual
    for address in (0x135f30,0x1364a0,0x136b40):
        assert f'pc_display_scope(sub_{address:08X}_gen,0x{address:08X}u)' in manual
    assert 'pc_display_effect_scope(sub_00137F00_gen);' in manual
    for address, kind in ((0x1f090,0),(0x167b0,1),(0x1a6f0,2)):
        assert f'pc_display_weapon_effect(sub_{address:08X}_gen,{kind});' in manual
    for address, kind in ((0x1b7b0,0),(0x1c140,1),(0x1ba70,2)):
        assert f'pc_display_aim_primitive(sub_{address:08X}_gen,{kind});' in manual
    for address in (0x138f70,0x37a9d0,0x137010):
        assert f'pc_display_aim_panel(sub_{address:08X}_gen,0x{address:08X}u);' in manual
    assert 'pc_display_transition_overlay(sub_0001EFB0_gen)' in manual
    assert 'pc_display_scope_mask(sub_0001EFB0_gen)' in manual
    assert 'pc_display_menu_backdrop(sub_002DB010_gen);' in manual
    assert 'pc_display_flash_overlay(sub_000F90D0_gen);' in manual
    assert 'pc_display_title_matte(sub_002BD810_gen);' in manual
    assert 'pc_display_main_menu_font(sub_002D0BE0_gen,1);' in manual
    assert 'pc_display_main_menu_font(sub_00076150_gen,0);' in manual
    assert 'pc_display_video_menu_font(sub_00076810_gen);' in manual
    assert 'pc_display_health(sub_0013AB60_gen);' in manual
    assert 'if(FP_MEM32(g_esp)==0x0013BA9Cu)pc_display_health_side();' in manual
    assert 'pc_display_actor_name(pc_actor_name_original);' in manual


def test_split_skull_regression_control(tmp_path):
    """The old per-half midpoint fit must fail the shared-edge assertions."""
    compiler, environment = native_compiler(tmp_path)
    adapter = (ROOT/'src/interface/pc_display_ui.inc').read_text()
    needle = 'pc_ui_actor_icon_shape(xy,pc_display_hud_scale(),name_width,caller==0x0013D04Eu)'
    assert adapter.count(needle) == 1
    adapter = adapter.replace(needle, 'pc_ui_aim_shape(xy,points,pc_display_hud_scale())')
    fixture = (ROOT/'tests/graphics/ui_layout.c').read_text()
    source = tmp_path/'split-skull-control.c'
    source.write_text(fixture.replace('#include "pc_display_ui.inc"', adapter))
    exe = tmp_path/('control.exe' if os.name=='nt' else 'control')
    if os.name=='nt':
        command=[compiler,'/nologo','/std:c11','/O2','/I'+str(ROOT/'src'),str(source),'/Fe:'+str(exe),'/Fo:'+str(tmp_path/'control.obj')]
    else:
        command=[compiler,'-std=c11','-O2','-I'+str(ROOT/'src'),str(source),'-lm','-o',str(exe)]
    compiled=subprocess.run(command,cwd=tmp_path,env=environment,capture_output=True,text=True)
    assert compiled.returncode==0,compiled.stdout+compiled.stderr
    result=subprocess.run([str(exe)],capture_output=True,text=True,timeout=10)
    assert result.returncode!=0 and 'aim_seen[2]-cx' in result.stderr,result.stdout+result.stderr


@pytest.mark.parametrize("fixture_name,broken", [("ui_viewport",False),("ui_viewport",True),("ui_screen_effects",False),("world_projected_effects",False)])
def test_production_viewport_and_scissor(tmp_path, fixture_name, broken):
    source=(ROOT/'external/ts3FPrecomp/src/d3d/d3d8_device.c').read_text()
    def body(signature):
        start=source.index(signature+'\n{');end=source.index('{',start);depth=1;end+=1
        while depth:
            depth+=(source[end]=='{')-(source[end]=='}');end+=1
        return source[start:end]
    signatures=(
        'float d3d8_GetUiCanvasWidth(void)',
        'static BOOL two_d_squeeze(float *k_out, float *cx_out)',
        'static float two_d_vertical_scale(void)',
        'static float two_d_vertical_anchor(void)',
        'BOOL d3d8_GetScissor(RhiRect *out)',
        'static void apply_host_viewport(void)',
        'void xbox_D3D8SetTwoDPlacement(int placement, uint32_t tag)')
    if fixture_name=='ui_screen_effects':
        signatures=(
            'static BOOL draw_extent(const void *vertices, UINT stride, UINT count,\n                        float *lo_out, float *hi_out)',
            'BOOL d3d8_draw_escapes_squeeze(const void *vertices, UINT stride, UINT count)')
    elif fixture_name=='world_projected_effects':
        signatures=('void d3d8_place_2d_draw(const void *vertices, UINT stride, UINT count)',)
    implementations='\n'.join(body(name) for name in signatures)
    if broken:
        assert 'return g_2d_world_anchor.y;' in implementations
        implementations=implementations.replace('return g_2d_world_anchor.y;','return .5f;')
    fixture=(repo_file(ROOT, 'tests', f'{fixture_name}.c')).read_text().replace('/* PRODUCTION */',implementations)
    path=tmp_path/'viewport.c';path.write_text(fixture)
    compiler,environment=native_compiler(tmp_path);exe=tmp_path/('viewport.exe' if os.name=='nt' else 'viewport')
    if os.name=='nt':
        command=[compiler,'/nologo','/std:c11','/O2','/I'+str(ROOT/'src'),str(path),'/Fe:'+str(exe),'/Fo:'+str(tmp_path/'viewport.obj')]
    else:command=[compiler,'-std=c11','-O2','-I'+str(ROOT/'src'),str(path),'-lm','-o',str(exe)]
    compiled=subprocess.run(command,cwd=tmp_path,env=environment,capture_output=True,text=True)
    assert compiled.returncode==0,compiled.stdout+compiled.stderr
    result=subprocess.run([str(exe)],capture_output=True,text=True,timeout=10)
    if broken:
        assert result.returncode!=0 and 'actual.y+cy' in result.stderr,result.stdout+result.stderr
    else:
        assert result.returncode==0,result.stdout+result.stderr
