"""Production logical canvas, grid/pointer inverses and scene/preview restoration."""
from pathlib import Path
import os,subprocess,re
from native_compiler import native_compiler

def test_responsive_mapmaker_canvas(tmp_path):
    root=Path(__file__).resolve().parents[2]
    compiler,env=native_compiler(tmp_path)
    production=(root/'src/interface/pc_display_ui.inc').read_text(encoding='utf-8')
    frame_wrapper=re.search(r'void pc_mapmaker_tile_frame\(void \(\*original\)\(void\)\)\n\{.*?\n\}',production,re.S)
    assert frame_wrapper
    wrapper=re.search(r'void pc_mapmaker_tile_preview\(void \(\*original\)\(void\)\)\n\{.*?\n\}',production,re.S)
    assert wrapper, 'Production tile-preview scope required'
    source=tmp_path/'canvas.c'
    source.write_text((root/'tests/mapmaker/mapmaker_canvas.c').read_text(encoding='utf-8').replace(
        '/* PREVIEW_SCOPE_WRAPPER */',frame_wrapper.group()+'\n'+wrapper.group()),encoding='utf-8')
    exe=tmp_path/('canvas.exe' if os.name=='nt' else 'canvas')
    if os.name=='nt':
        args=[compiler,'/nologo','/std:c11','/O2','/I'+str(root/'src'),str(source),'/Fe:'+str(exe)]
    else:
        args=[compiler,'-std=c11','-O2','-I'+str(root/'src'),str(source),'-o',str(exe),'-lm']
    compiled=subprocess.run(args,cwd=tmp_path,env=env,capture_output=True,text=True,timeout=60)
    assert compiled.returncode==0,compiled.stdout+compiled.stderr
    env.pop('TSFP_MAPMAKER_WIDESCREEN',None)
    result=subprocess.run([str(exe)],env=env,capture_output=True,text=True,timeout=30)
    assert result.returncode==0,result.stdout+result.stderr
    assert 'responsive mapmaker canvas ok' in result.stdout
