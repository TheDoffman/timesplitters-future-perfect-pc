"""Exercise the real patched runtime parser and in-game settings writer."""
from pathlib import Path
import json,os,re,subprocess
import pytest
from native_compiler import native_compiler

ROOT=Path(__file__).resolve().parents[2]
RUNTIME=ROOT/'external/ts3FPrecomp/src'
pytestmark=pytest.mark.skipif(os.name!='nt',reason='Full Win32 settings adapter; shared native model checks run separately')

@pytest.fixture(scope='module')
def chat_bindings_exe(tmp_path_factory):
    folder=tmp_path_factory.mktemp('chat-bindings');compiler,env=native_compiler(folder);exe=folder/'chat.exe'
    command=[compiler,'/nologo','/std:c11','/DTSFP_PC_CONTROLS','/D_CRT_SECURE_NO_WARNINGS','/I'+str(RUNTIME),'/I'+str(RUNTIME/'input'),str(ROOT/'tests/input/chat_bindings.c'),str(RUNTIME/'input/input_bindings.c'),str(ROOT/'src/input/pc_input.c'),'/Fe:'+str(exe),'user32.lib','shell32.lib']
    result=subprocess.run(command,cwd=folder,env=env,capture_output=True,text=True,timeout=60)
    assert result.returncode==0,result.stdout+result.stderr
    return exe

@pytest.mark.parametrize('changes,expected',[
    ({},(89,85)),
    ({'y':'key:Y'},(84,85)),
    ({'y':'key:Y','rstick_up':'key:T'},(13,85)),
    ({'y':'key:Y','rstick_up':'key:T','back':'key:ENTER','rstick_down':'key:U'},(0,0)),
    ({'chat_all':'none','chat_team':'key:J'},(0,74)),
])
def test_missing_bindings_seed_without_stealing_saved_controls(chat_bindings_exe,tmp_path,changes,expected):
    config=json.loads((ROOT/'config/pc-controls.default.json').read_text());bindings=config['controllers'][0]['bindings']
    bindings.pop('chat_all');bindings.pop('chat_team');bindings.update(changes)
    file=tmp_path/'controls.json';file.write_text(json.dumps(config));before=file.read_bytes()
    result=subprocess.run([str(chat_bindings_exe),str(file),'read'],capture_output=True,text=True,timeout=10)
    assert result.returncode==0,result.stdout+result.stderr
    found=re.search(r'CHAT_KEYS (\d+) (\d+)',result.stdout);assert found,result.stdout
    assert tuple(map(int,found.groups()))==expected
    assert file.read_bytes()==before

def test_in_game_remapping_roundtrips_both_chat_bindings_and_keeps_other_settings(chat_bindings_exe,tmp_path):
    config=json.loads((ROOT/'config/pc-controls.default.json').read_text());config['future_option']='preserve'
    file=tmp_path/'controls.json';file.write_text(json.dumps(config));original=file.read_bytes()
    result=subprocess.run([str(chat_bindings_exe),str(file),'save'],capture_output=True,text=True,timeout=10)
    assert result.returncode==0,result.stdout+result.stderr
    saved=json.loads(file.read_text());b=saved['controllers'][0]['bindings']
    assert b['chat_all'][0]=='key:#75' and b['chat_team'][0]=='key:#76'
    assert saved['future_option']=='preserve' and saved['controllers'][1:]==config['controllers'][1:]
    assert Path(str(file)+'.bak').read_bytes()==original

@pytest.mark.parametrize('chat,expected',[(None,(100,185,10)),({'text_size':137,'background_opacity':0,'message_duration':3},(137,0,3)),({'text_size':200,'background_opacity':True,'message_duration':4.5},(100,185,10))])
def test_chat_appearance_defaults_and_custom_values(chat_bindings_exe,tmp_path,chat,expected):
    config=json.loads((ROOT/'config/pc-controls.default.json').read_text());config.pop('chat')
    if chat is not None: config['chat']=chat
    file=tmp_path/'controls.json';file.write_text(json.dumps(config));before=file.read_bytes()
    result=subprocess.run([str(chat_bindings_exe),str(file),'read'],capture_output=True,text=True,timeout=10)
    assert result.returncode==0,result.stdout+result.stderr
    assert tuple(map(int,re.search(r'CHAT_APPEARANCE (\d+) (\d+) (\d+)',result.stdout).groups()))==expected
    assert file.read_bytes()==before

def test_chat_appearance_save_preserves_unknown_fields(chat_bindings_exe,tmp_path):
    config=json.loads((ROOT/'config/pc-controls.default.json').read_text());config['chat']['future']={'keep':True}
    file=tmp_path/'controls.json';file.write_text(json.dumps(config));before=file.read_bytes()
    result=subprocess.run([str(chat_bindings_exe),str(file),'appearance'],capture_output=True,text=True,timeout=10)
    assert result.returncode==0,result.stdout+result.stderr
    saved=json.loads(file.read_text());assert saved.pop('chat')==dict(text_size=125,background_opacity=64,message_duration=15,future={'keep':True})
    config.pop('chat');assert saved==config
    assert Path(str(file)+'.bak').read_bytes()==before
    result=subprocess.run([str(chat_bindings_exe),str(file),'read'],capture_output=True,text=True,timeout=10)
    assert result.returncode==0 and 'CHAT_APPEARANCE 125 64 15' in result.stdout

def test_chat_appearance_malformed_save_is_non_destructive(chat_bindings_exe,tmp_path):
    config=json.loads((ROOT/'config/pc-controls.default.json').read_text());config['chat']='invalid'
    file=tmp_path/'controls.json';file.write_text(json.dumps(config));before=file.read_bytes()
    result=subprocess.run([str(chat_bindings_exe),str(file),'reject-appearance'],capture_output=True,text=True,timeout=10)
    assert result.returncode==0,result.stdout+result.stderr
    assert file.read_bytes()==before
