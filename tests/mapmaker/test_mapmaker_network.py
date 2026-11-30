"""Production expanded-map guest handoff, including the real map validator."""
import os
from pathlib import Path
import subprocess
from native_compiler import native_compiler
import pytest
ROOT=Path(__file__).resolve().parents[2]

@pytest.mark.parametrize('fixture',['mapmaker_network','mapmaker_consent'])
def test_mapmaker_network_handoff(tmp_path,fixture):
    compiler,env=native_compiler(tmp_path)
    exe=tmp_path/('mapmaker-network.exe' if os.name=='nt' else 'mapmaker-network')
    source=ROOT/'tests/mapmaker'/f'{fixture}.c'
    includes=[ROOT/'src',ROOT/'src/interface',ROOT/'src/input']
    args=([compiler,'/nologo','/std:c11','/W4',*['/I'+str(p) for p in includes],str(source),'/Fe:'+str(exe)]
          if os.name=='nt' else [compiler,'-std=c11','-D_DEFAULT_SOURCE','-Wall','-Wextra',
          *['-I'+str(p) for p in includes],str(source),'-o',str(exe),'-lm'])
    built=subprocess.run(args,cwd=tmp_path,env=env,capture_output=True,text=True,timeout=60)
    assert built.returncode==0,built.stdout+built.stderr
    run=subprocess.run([str(exe)],capture_output=True,text=True,timeout=30)
    assert run.returncode==0,run.stdout+run.stderr
    assert 'PASS:' in run.stdout
