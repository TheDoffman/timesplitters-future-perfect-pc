from pathlib import Path
import os, subprocess
from native_compiler import native_compiler

ROOT=Path(__file__).resolve().parents[2]

def test_shared_chat_ui(tmp_path):
    compiler,env=native_compiler(tmp_path)
    exe=tmp_path/('chat.exe' if os.name=='nt' else 'chat')
    source=ROOT/'tests/input/multiplayer_chat.c'
    args=([compiler,'/nologo','/std:c11','/W3','/WX',str(source),'/Fe:'+str(exe)] if os.name=='nt' else
          [compiler,'-std=c11','-Wall','-Wextra','-Werror','-Wno-unused-function',str(source),'-lm','-o',str(exe)])
    result=subprocess.run(args,cwd=tmp_path,env=env,capture_output=True,text=True,timeout=60)
    assert result.returncode==0,result.stdout+result.stderr
    result=subprocess.run([str(exe)],cwd=tmp_path,capture_output=True,text=True,timeout=10)
    assert result.returncode==0,result.stdout+result.stderr
