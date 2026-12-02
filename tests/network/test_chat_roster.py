from pathlib import Path
import os,struct,subprocess
import pytest
from native_compiler import native_compiler
from online_menu import decode_chat_roster,CHAT_PERSON

ROOT=Path(__file__).resolve().parents[2]

def test_host_chat_capture_matches_companion_abi(tmp_path):
    compiler,env=native_compiler(tmp_path);exe=tmp_path/('roster.exe' if os.name=='nt' else 'roster');output=tmp_path/'chat-roster.bin'
    source=ROOT/'tests/network/chat_roster.c'
    args=([compiler,'/nologo','/std:c11','/W3','/WX',str(source),'/Fe:'+str(exe)] if os.name=='nt' else
          [compiler,'-std=c11','-Wall','-Wextra','-Werror','-Wno-unused-function',str(source),'-o',str(exe)])
    result=subprocess.run(args,cwd=tmp_path,env=env,capture_output=True,text=True,timeout=60);assert result.returncode==0,result.stdout+result.stderr
    result=subprocess.run([str(exe),str(output)],cwd=tmp_path,capture_output=True,text=True,timeout=10);assert result.returncode==0,result.stdout+result.stderr
    data=decode_chat_roster(output.read_bytes())
    assert data['people'][1]==dict(native_id=1,slot=1,team=2,peer=2,name='Bravo')

@pytest.mark.parametrize('offset,value',[(0,0),(4,2),(8,101),(16,17),(20,0),(24,16),(28,16),(32,16),(36,5),(40,255)])
def test_invalid_host_roster_rejected(offset,value):
    from online_menu import CHAT_ROSTER_HEADER
    data=bytearray(CHAT_ROSTER_HEADER.pack(0x31524354,1,53,120,1,1,0)+CHAT_PERSON.pack(0,0,1,1,b'Host')+bytes(15*CHAT_PERSON.size))
    struct.pack_into('<I',data,offset,value)
    with pytest.raises(ValueError):decode_chat_roster(data)
