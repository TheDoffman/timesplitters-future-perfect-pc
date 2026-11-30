"""Exercise the production map-only codec with deterministic lossy delivery."""
import os
from pathlib import Path
import subprocess
from native_compiler import native_compiler

ROOT=Path(__file__).resolve().parents[2]

import pytest

@pytest.mark.parametrize('fixture',['map_transfer','online_map'])
def test_map_transfer(tmp_path,fixture):
    compiler,env=native_compiler(tmp_path)
    exe=tmp_path/('map-transfer.exe' if os.name=='nt' else 'map-transfer')
    source=ROOT/'tests/network'/f'{fixture}.c'
    args=([compiler,'/nologo','/std:c11','/W4','/I'+str(ROOT/'src'),str(source),'/Fe:'+str(exe)]
          if os.name=='nt' else [compiler,'-std=c11','-Wall','-Wextra','-Werror',
          '-I'+str(ROOT/'src'),str(source),'-o',str(exe)])
    built=subprocess.run(args,cwd=tmp_path,env=env,capture_output=True,text=True,timeout=60)
    assert built.returncode==0,built.stdout+built.stderr
    run=subprocess.run([str(exe)],capture_output=True,text=True,timeout=30)
    assert run.returncode==0,run.stdout+run.stderr
    assert 'PASS:' in run.stdout
