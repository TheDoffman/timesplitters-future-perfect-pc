"""Real two-process LAN/Online framing with a lossy owned loopback bridge."""
import os
import json
from pathlib import Path
import socket
import subprocess
import sys
import threading
import time
import pytest
from native_compiler import native_compiler

ROOT=Path(__file__).resolve().parents[2]

@pytest.mark.parametrize('choice',[0,1,2])
@pytest.mark.parametrize('mode',['lan','online'])
@pytest.mark.parametrize('size',[0x7fe0,0x7ffe0])
def test_map_transport(tmp_path,mode,size,choice):
    if sys.platform=='darwin' and mode=='lan':
        pytest.skip('The LAN fixture requires two configured loopback aliases; Online uses ordinary loopback')
    compiler,env=native_compiler(tmp_path)
    (tmp_path/'pc_network_build.h').write_text('#define TSFP_NETWORK_COMPATIBILITY {1}\n#define TSFP_NETWORK_COMPATIBILITY_HEX "01'+'00'*31+'"\n')
    exe=tmp_path/('map-transport.exe' if os.name=='nt' else 'map-transport')
    sources=[ROOT/'src/network/pc_network.c',ROOT/'tests/network/map_transport.c']
    includes=[tmp_path,ROOT/'src/network']
    args=([compiler,'/nologo','/std:c11','/W4',*['/I'+str(p) for p in includes],*map(str,sources),'/Fe:'+str(exe),'ws2_32.lib','bcrypt.lib']
          if os.name=='nt' else [compiler,'-std=c11','-D_DEFAULT_SOURCE','-Wall','-Wextra','-pthread',
          *['-I'+str(p) for p in includes],*map(str,sources),'-o',str(exe)])
    built=subprocess.run(args,cwd=tmp_path,env=env,capture_output=True,text=True,timeout=60)
    assert built.returncode==0,built.stdout+built.stderr
    with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as choose:
        choose.bind(('127.0.0.1',0));port=choose.getsockname()[1]
    bridge=socket.socket(socket.AF_INET,socket.SOCK_DGRAM);bridge.bind(('127.0.0.1',0));bridge.settimeout(.01)
    stop=threading.Event();forwarded=[];failures=[];trace=[]
    def relay():
        peers={};pending=[];data_seq=ack_seq=0
        try:
            while not stop.is_set():
                now=time.monotonic()
                for when,payload,target in pending[:]:
                    if when<=now:bridge.sendto(payload,target);pending.remove((when,payload,target))
                try:data,address=bridge.recvfrom(8192)
                except socket.timeout:continue
                if len(data)<68 or data[:8]!=b'TSFB\1\0\0\0':continue
                ip=data[56:60];target_ip=data[60:64];peers[ip]=(address,data[40:56])
                if target_ip==bytes(4):continue
                if target_ip not in peers:continue
                target,token=peers[target_ip];out=data[:40]+token+data[56:]
                if len(data)>84 and data[68:76]==b'TSFMAP2\0':
                    kind=int.from_bytes(data[84:88],'little')
                    event={'kind':kind,'generation':int.from_bytes(data[88:92],'little'),
                           'part':int.from_bytes(data[100:104],'little'),'source':ip.hex(),'drop':False}
                    if kind==2:event['bits']=data[108:116].hex()
                    trace.append(event)
                    if kind==1:
                        data_seq+=1
                        if data_seq%11==0:event['drop']=True;continue
                    else:
                        ack_seq+=1
                        if ack_seq%7==0:event['drop']=True;continue
                    forwarded.append(kind)
                    # Delay alternating data packets to exercise out-of-order arrival.
                    if kind==1 and data_seq%2:pending.append((now+.015,out,target));continue
                bridge.sendto(out,target)
        except Exception as error:failures.append(error)
    thread=threading.Thread(target=relay,daemon=True);thread.start()
    key=tmp_path/'host-session.key';processes=[]
    try:
        common=[mode,str(port),str(bridge.getsockname()[1]),str(key),str(size),str(choice)]
        flags={'creationflags':subprocess.CREATE_NO_WINDOW} if os.name=='nt' else {}
        host=subprocess.Popen([str(exe),'host',*common],stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True,**flags);processes.append(host)
        deadline=time.monotonic()+5
        while (not key.exists() or key.stat().st_size!=8) and host.poll() is None and time.monotonic()<deadline:time.sleep(.01)
        assert key.exists() and key.stat().st_size==8,host.communicate(timeout=2)
        guest=subprocess.Popen([str(exe),'guest',*common],stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True,**flags);processes.append(guest)
        outputs=[]
        for index,process in enumerate(processes):
            out,err=process.communicate(timeout=70);outputs.append((process.returncode,out,err))
            (tmp_path/('host' if index==0 else 'guest')).with_suffix('.log').write_text(out+err)
        assert not failures,failures
        if not all(code==0 and 'PASS:' in out for code,out,_ in outputs):
            (tmp_path/'relay.json').write_text(json.dumps(trace))
            pytest.fail('\n\n'.join(f'{peer}: exit {code}\n{out}{err}' for peer,(code,out,err) in zip(('host','guest'),outputs)))
        if mode=='online':assert 1 in forwarded and 2 in forwarded and 3 in forwarded
    finally:
        stop.set();thread.join(timeout=2);bridge.close()
        for process in processes:
            if process.poll() is None:process.terminate();process.wait(timeout=5)
