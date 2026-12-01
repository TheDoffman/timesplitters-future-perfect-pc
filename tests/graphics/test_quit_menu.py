from project_paths import source_file as repo_file
"""Compile shared menu/navigation adapters on either host."""


import os
import hashlib
from pathlib import Path
import struct
import subprocess
import pytest

from native_compiler import native_compiler

ROOT = Path(__file__).resolve().parents[2]


@pytest.mark.parametrize("fixture,native", [
    (fixture,native) for fixture in ('pause_settings','main_quit','story_menu','story_lobby','story_drop_state','story_browser','multiplayer_exit')
    for native in (False,True)] + [('story_browser','network')])
def test_quit_menu(tmp_path, native, fixture):
    compiler, env = native_compiler(tmp_path)
    source = repo_file(ROOT, 'tests', fixture+'.c')
    exe = tmp_path / ('quit.exe' if os.name == 'nt' else 'quit')
    if os.name == 'nt':
        args = [compiler, '/nologo', '/std:c11', '/O2', '/W4',
                '/I' + str(tmp_path), '/I' + str(ROOT / 'src'), str(source), '/Fe:' + str(exe)]
    else:
        args = [compiler, '-std=c11', '-O2', '-Wall', '-Wextra', '-Werror',
                '-I' + str(tmp_path), '-I' + str(ROOT / 'src'), str(source), '-lm', '-o', str(exe)]
    if native:
        args.insert(1, "/DTSFP_NATIVE_DISPLAY" if os.name == "nt" else "-DTSFP_NATIVE_DISPLAY")
    if native=='network':
        args.insert(1, "/DTSFP_NATIVE_NETWORK" if os.name == "nt" else "-DTSFP_NATIVE_NETWORK")
    result = subprocess.run(args, cwd=tmp_path, env=env, capture_output=True, text=True, timeout=60)
    assert result.returncode == 0, result.stdout + result.stderr
    result = subprocess.run([str(exe)], capture_output=True, text=True, timeout=10)
    assert result.returncode == 0, result.stdout + result.stderr
    assert 'PASS:' in result.stdout


def test_story_original_us_entry_contract():
    """Check the observed original route and callback padding without disclosing code."""
    xbe = ROOT / 'private/game/default.xbe'
    if not xbe.is_file():
        pytest.skip('Supported local US executable required')
    image = xbe.read_bytes()
    assert hashlib.sha256(image).hexdigest() == '3cfd001a84fc3e08175d6c4b2e42ebf49577a089b5d0bd87ac724f61a41816bc'
    base = struct.unpack_from('<I', image, 0x104)[0]
    count, table = struct.unpack_from('<II', image, 0x11c)
    sections = [struct.unpack_from('<IIII', image, table-base+i*0x38+4) for i in range(count)]
    def read(address, size):
        for start, _, offset, length in sections:
            if start <= address and address+size <= start+length:
                return image[offset+address-start:offset+address-start+size]
        raise AssertionError('Unmapped bounded US contract read')
    assert read(0x123c9, 4) == b'\xcc'*4
    # Story human animation registers the original advancing callback, whose
    # FDC0 route retains authored actor freeze flags and cinematic adapters.
    assert read(0x5feb4,2)==bytes.fromhex('6a01')
    call=read(0x5feb7,5)
    assert call[0]==0xe8 and 0x5febc+struct.unpack_from('<i',call,1)[0]==0x5fdc0
    assert read(0x5fde4,4)==bytes.fromhex('f6412c04')
    assert read(0x123fb, 4) == b'\xcc'*4  # Main-menu desktop-exit callbacks.
    # Native first-person models use synthetic viewport rooms and a local-model
    # flag; these must never enter persistent Story world-prop identity.
    assert read(0x1be1a9,11)==bytes.fromhex('8b4e5405ca000000894134')
    assert read(0x1be1b6,10)==bytes.fromhex('8b5654c74234ce000000')
    assert read(0x1be1c9,6)==bytes.fromhex('81cf00000040')

    # Browser, host and guest Back callbacks keep stock cleanup; replace only
    # these verified multiplayer destinations in the scoped Story factory.
    for address,target in ((0x1a4385,0x4e9974),(0x1a8d15,0x4e9404),(0x1a8f15,0x4e93f4)):
        assert read(address,5)==b'\x68'+struct.pack('<I',target)

    # In-match Leave confirmation and reliable lobby-return receiver both
    # originally record campaign progress; the new wrappers intercept first.
    for address,target in ((0x2ec0f0,0x2ec090),):
        assert struct.pack('<I',target) in read(address,176)
    for address,target in ((0x35930c,0x668f0),(0x35931e,0x2ec650),
                           (0x35495f,0x3592c0)):
        call=read(address,5)
        assert call[0]==0xe8 and address+5+struct.unpack_from('<i',call,1)[0]==target
    # Network peer removal kills the body through Story's coupled-death path.
    for address,target in ((0x35c194,0xbaba0),(0x35c25e,0x15bcc0),
                           (0xd5586,0xd3c50),(0xd55c4,0xd3c50)):
        call=read(address,5)
        assert call[0]==0xe8 and address+5+struct.unpack_from('<i',call,1)[0]==target
    assert read(0x3564ca,6)==bytes.fromhex('890d78417700')
    assert read(0x2ebe85,1)==b'\xe9' and 0x2ebe8a+struct.unpack('<i',read(0x2ebe86,4))[0]==0x2ebdb0
    assert read(0x2ebed2,5)==b'\x68'+struct.pack('<I',0x2ebe60)
    # Guest-lobby host loss bypasses Back through the original8D error path.
    for address in (0x1cc4d4,0x1cc54d):
        call=read(address,5)
        assert call[0]==0xe8 and address+5+struct.unpack_from('<i',call,1)[0]==0x1af950
    assert read(0x1cc546,5)==b'\x68'+struct.pack('<I',0x8d)
    assert read(0x1b0c39,8)==bytes.fromhex('c744240874994e00')
    # Failed Story result Quit installs EAF60, whose stock tail uses the
    # generic scheduler rather than the Online Leave confirmation callback.
    assert read(0x2f54e3,5)==b'\x68'+struct.pack('<I',0x2eaf60)
    assert read(0x2f54ee,5)==b'\x68'+struct.pack('<I',0x17ab)
    tail=read(0x2eafb5,5)
    assert tail[0]==0xe9 and 0x2eafba+struct.unpack_from('<i',tail,1)[0]==0x65470
    assert struct.unpack('<I',read(0x524598,4))[0]==0x2d0be0
    assert struct.unpack('<I',read(0x4e99c4,4))[0]==0x1a8da0
    assert struct.unpack('<I',read(0x4e99d4,4))[0]==0x1a8fa0

    # The unplanned multiplayer host-loss exit has this exact return address;
    # voluntary guest Leave uses the separate 2EBDB0 path and stays original.
    call=read(0x35c35b,5)
    assert call[0]==0xe8 and 0x35c360+struct.unpack_from('<i',call,1)[0]==0x65420
    assert struct.unpack('<I',read(0x4e92c4,4))[0]==0x1a2730

    # Browser selected-match arguments and the stock picture draw are separate
    # from the joined-lobby header. These exact returns scope the Story adapter.
    for address,target in ((0x1cbf9c,0x64e20),(0x1cbfbf,0x2bece0)):
        call=read(address,5)
        assert call[0]==0xe8 and address+5+struct.unpack_from('<i',call,1)[0]==target
    call = read(0x2d0c89, 5)
    assert call[0] == 0xe8
    assert 0x2d0c8e+struct.unpack_from('<i', call, 1)[0] == 0x79d60
    assert b'\x68'+struct.pack('<I', 0x5238e0) in read(0x2d0aa0, 11)
    assert struct.unpack('<I', read(0x5238e0, 4))[0] == 0x2cb090
    # Rule10's original Story spawn selects the shared human team1 branch.
    index=read(0x25a484+9,1)[0]
    assert struct.unpack('<I',read(0x25a474+index*4,4))[0]==0x25a446
    assert read(0x25a446,2)==b'\x6a\x01'
    team_call=read(0x33acd6,5)
    assert team_call[0]==0xe8 and 0x33acdb+struct.unpack_from('<i',team_call,1)[0]==0xd7550
    # D7570 also writes slot+1 directly, bypassing D7550 for remote bodies.
    assert read(0xd75fd,10)==bytes.fromhex('8b4c24048b4108408981')
    # Original353990 copies into a256-byte stack buffer before353820 sends.
    assert read(0x353996,6)==bytes.fromhex('81ec04010000')
    assert read(0x353a0c,4)==bytes.fromhex('8d7c2410')
    # Original held-model creation skips the built-in definitions41/56/61.
    # Their cosmetic fire replay cannot require a world-weapon entity.
    model_gate=read(0x1beed9,40)
    for comparison in ('83f829','83f838','83f83d'):
        assert bytes.fromhex(comparison) in model_gate
    # The original capsule/world overlap path skips bodies without collision40.
    assert read(0x733e4,4)==bytes.fromhex('f6462840')
    # Story's physical throw returns before the ordinary network-drop send.
    assert read(0xc2a34,1)==b'\xc3'
    drop_send=read(0xc2d22,5)
    assert drop_send[0]==0xe8 and 0xc2d27+struct.unpack_from('<i',drop_send,1)[0]==0x3581b0
    # Actual first-level handoff ammo/grant return sites used by the adapter.
    for address, target in ((0x218962,0x1ba2b0),(0x21896a,0x1bfca0),
                            (0x21b58d,0x1ba2b0),(0x21b595,0x1bfca0),
                            (0x218a4f,0x1ba2b0),(0x218a57,0x1bfca0)):
        call=read(address,5)
        assert call[0]==0xe8 and address+5+struct.unpack_from('<i',call,1)[0]==target



def test_story_original_splitter_camo(tmp_path):
    from test_recomp_float_joins import compile_and_run
    from tools.recomp import config
    from tools.recomp.translator import FunctionTranslator
    import re
    xbe=ROOT/'private/game/default.xbe'
    if not xbe.is_file():
        pytest.skip('Supported local US executable required')
    image=xbe.read_bytes()
    assert hashlib.sha256(image).hexdigest()=='3cfd001a84fc3e08175d6c4b2e42ebf49577a089b5d0bd87ac724f61a41816bc'
    previous=dict(vars(config))
    try:
        config.configure_from_xbe(str(xbe))
        functions={a:dict(name=f'sub_{a:08X}',end=b) for a,b in (
            (0x11f780,0x11f7df),(0x11f7e0,0x11faf2),(0x11d510,0x11d566),(0x11d400,0x11d4c8))}
        translator=FunctionTranslator(image,functions)
        code='\n'.join(translator.translate_function(a,info) for a,info in functions.items())
        # The current translator also loads SIMD constants via integer cells.
        constants={int(a,16)+offset for a in re.findall(r'0x([0-9A-Fa-f]+)',code)
                   for offset in (0,4,8,12)}
        constants={a for a in constants if 0x470000<=a<0x500000}
        seeds='\n'.join(f'MEM32(0x{a:x})=0x{struct.unpack_from("<I",image,config.va_to_file_offset(a))[0]:08x}u;' for a in sorted(constants))
    finally:
        vars(config).update(previous)
    source=(ROOT/'tests/network/story_camo.c').read_text().replace('/* ORIGINAL_CAMO */',code)
    defined=set(re.findall(r'void (sub_[0-9A-F]+)\(void\)',source))
    missing=set(re.findall(r'\b(sub_[0-9A-F]+)\b',code))-defined
    source=source.replace('/* UNREACHED */','\n'.join('void '+name+'(void){assert(!"unexpected '+name+'");}' for name in sorted(missing)))
    production=(ROOT/'src/interface/pc_display_menu.c').read_text()
    start=production.index('/* Replica body effects need')
    end=production.index('void pc_network_bots_pose_weapons(',start)
    source=source.replace('/* PRODUCTION_CAMO_PRESENT */',production[start:end])
    source=source.replace('/* CAMO_HEADER */',(ROOT/'src/network/pc_character_effects.h').read_text())
    source=source.replace('/* ORIGINAL_CONSTANTS */',seeds)
    assert 'PASS:' in compile_and_run(tmp_path,source)


def test_story_original_barrel_blast(tmp_path):
    from test_recomp_float_joins import compile_and_run
    from tools.recomp import config
    from tools.recomp.translator import FunctionTranslator
    import re
    xbe=ROOT/'private/game/default.xbe'
    if not xbe.is_file():
        pytest.skip('Supported local US executable required')
    image=xbe.read_bytes()
    assert hashlib.sha256(image).hexdigest()=='3cfd001a84fc3e08175d6c4b2e42ebf49577a089b5d0bd87ac724f61a41816bc'
    previous=dict(vars(config))
    try:
        config.configure_from_xbe(str(xbe))
        functions={start:dict(name=f'sub_{start:08X}',end=end) for start,end in (
            (0xefbd0,0xeff3b),(0xedd40,0xefb15),(0xedbe0,0xedca3),(0xeff90,0xf042c),(0x2160d0,0x216181))}
        translator=FunctionTranslator(image,functions)
        code='\n'.join(translator.translate_function(a,info) for a,info in functions.items())
        constants={int(a,16)+offset for a in re.findall(r'0x([0-9A-Fa-f]+)',code) for offset in (0,4,8,12)}
        constants={a for a in constants if 0x470000<=a<0x500000}
        constants.update(range(0x4db490,0x4db490+49*24,4))
        constants.update(range(0xefb18,0xefb18+43*4,4))
        constants.update(range(0xeff3c,0xeff3c+8*4,4))
        seeds='\n'.join(f'MEM32(0x{a:x})=0x{struct.unpack_from("<I",image,config.va_to_file_offset(a))[0]:08x}u;' for a in sorted(constants))
    finally:
        vars(config).update(previous)
    code=code.replace('void sub_000EDD40(void)\n{','void sub_000EDD40_gen(void)\n{')
    source=(ROOT/'tests/network/story_barrel_blast.c').read_text().replace('/* ORIGINAL_BLAST */',code)
    defined=set(re.findall(r'void (sub_[0-9A-F]+(?:_gen)?)\(void\)',source))
    missing=set(re.findall(r'\b(sub_[0-9A-F]+(?:_gen)?)\b',code))-defined
    source=source.replace('/* UNREACHED */','\n'.join('void '+name+'(void){assert(!"unexpected '+name+'");}' for name in sorted(missing)))
    production=(ROOT/'src/network/pc_story_effects.inc').read_text()
    source=source.replace('/* PRODUCTION_BLAST_GATES */',production[production.index('/* EDD40 creates'):])
    source=source.replace('/* ORIGINAL_CONSTANTS */',seeds)
    assert 'PASS:' in compile_and_run(tmp_path,source)


def test_story_original_barrel_authority(tmp_path):
    from test_recomp_float_joins import compile_and_run
    from tools.recomp import config
    from tools.recomp.translator import FunctionTranslator
    import re
    xbe=ROOT/'private/game/default.xbe'
    if not xbe.is_file():
        pytest.skip('Supported local US executable required')
    image=xbe.read_bytes()
    assert hashlib.sha256(image).hexdigest()=='3cfd001a84fc3e08175d6c4b2e42ebf49577a089b5d0bd87ac724f61a41816bc'
    previous=dict(vars(config))
    try:
        config.configure_from_xbe(str(xbe))
        functions={start:dict(name=f'sub_{start:08X}',end=end) for start,end in (
            (0x218650,0x218736),(0xbb6c0,0xbb842),(0xbb490,0xbb6bf),(0xba230,0xba306),(0x35c870,0x35cb79),(0x35af40,0x35afa7),(0x355ec0,0x355f02),(0x35be90,0x35beec))}
        translator=FunctionTranslator(image,functions)
        code='\n'.join(translator.translate_function(a,info) for a,info in functions.items())
        constants={int(a,16) for a in re.findall(r'MEMF\(0x([0-9A-Fa-f]+)\)',code)}
        constants={a for a in constants if 0x470000<=a<0x500000}
        constants.update(range(0x4db490,0x4db490+49*24,4))
        seeds='\n'.join(f'MEM32(0x{a:x})=0x{struct.unpack_from("<I",image,config.va_to_file_offset(a))[0]:08x}u;' for a in sorted(constants))
    finally:
        vars(config).update(previous)
    code=code.replace('void sub_0035AF40(void)\n{','void sub_0035AF40_gen(void)\n{')
    source=(ROOT/'tests/network/story_barrel_authority.c').read_text().replace('/* ORIGINAL_BLAST */',code)
    defined=set(re.findall(r'void (sub_[0-9A-F]+(?:_gen)?)\(void\)',source))
    missing=set(re.findall(r'\b(sub_[0-9A-F]+(?:_gen)?)\b',code))-defined
    source=source.replace('/* UNREACHED */','\n'.join('void '+name+'(void){assert(!"unexpected '+name+'");}' for name in sorted(missing)))
    production=(ROOT/'src/network/pc_story_effects.inc').read_text()
    source=source.replace('/* PRODUCTION_BLAST_GATES */',production[production.index('/* Story host owns'):])
    source=source.replace('/* ORIGINAL_CONSTANTS */',seeds)
    assert 'PASS:' in compile_and_run(tmp_path,source)


def test_story_original_vehicle_presentation(tmp_path):
    import re
    import struct
    import subprocess
    from test_recomp_float_joins import compile_and_run
    from tools.recomp import config
    from tools.recomp.translator import FunctionTranslator
    from capstone import Cs, CS_ARCH_X86, CS_MODE_32
    xbe=ROOT/'private/game/default.xbe'
    if not xbe.is_file():
        pytest.skip('Supported local US executable required')
    image=xbe.read_bytes()
    assert hashlib.sha256(image).hexdigest()=='3cfd001a84fc3e08175d6c4b2e42ebf49577a089b5d0bd87ac724f61a41816bc'
    previous=dict(vars(config))
    try:
        config.configure_from_xbe(str(xbe))
        functions={start:dict(name=f'sub_{start:08X}',end=end) for start,end in (
            (0x35b990,0x35bb04),(0x35bb10,0x35bd6b),(0x165a40,0x165b90),
            (0x9e840,0x9e95c),(0x151e80,0x151f1c),(0x152090,0x15211d),
            (0x165690,0x1656a5),(0x167780,0x1677d7),(0x35b5d0,0x35b985),(0x35d150,0x35d79f))}
        translator=FunctionTranslator(image,functions)
        code='\n'.join(f'void {info["name"]}(void);' for info in functions.values())+'\n'
        code+='\n'.join(translator.translate_function(start,info) for start,info in functions.items())
        constants=set()
        for start,info in functions.items():
            offset=config.va_to_file_offset(start)
            for instruction in Cs(CS_ARCH_X86,CS_MODE_32).disasm(image[offset:offset+info['end']-start],start):
                for value in re.findall(r'\[0x([0-9a-f]+)\]',instruction.op_str):
                    address=int(value,16)
                    if 0x470000<=address<0x490000:constants.add(address)
        initializers='\n'.join(f'MEM32(0x{a:x})=0x{struct.unpack_from("<I",image,config.va_to_file_offset(a))[0]:08x};' for a in sorted(constants))
    finally:
        vars(config).update(previous)
    for name in ('00167780','0035B5D0'):
        code=code.replace(f'void sub_{name}(void)\n{{',f'void sub_{name}_gen(void)\n{{')
    source=(ROOT/'tests/network/story_vehicle_original.c').read_text().replace('/* ORIGINAL */',code)
    defined=set(re.findall(r'void (sub_[0-9A-F]+(?:_gen)?)\(void\)',source))
    missing=set(re.findall(r'\b(sub_[0-9A-F]+(?:_gen)?)\b',code))-defined
    source=source.replace('/* UNREACHED */','\n'.join('void '+name+'(void){assert(!"unexpected '+name+'");}' for name in sorted(missing)))
    production=(ROOT/'src/network/pc_story_load.inc').read_text()
    begin=production.index('static int story_human_team_scope(')
    end=production.index('/* Story D6F00',begin)
    source=source.replace('/* CANONICAL */',production[begin:end].replace('#ifdef _WIN32','').replace('#endif',''))
    physical=(ROOT/'src/interface/pc_display_menu.c').read_text()
    begin=physical.index('static uint32_t pc_rigid_body_record(')
    end=physical.index('void pc_rigid_body_capture(',begin)
    source=source.replace('/* PHYSICAL_RECORD */',physical[begin:end])
    source=source.replace('/* PRODUCTION */',(ROOT/'src/network/pc_story_vehicle.inc').read_text())
    source=source.replace('/* CONSTANTS */',initializers)
    assert 'PASS:' in compile_and_run(tmp_path,source)
    executable=next(tmp_path.glob('float_join.exe'),tmp_path/'float_join')
    for mutation in ('legacy-origin','legacy-heading','legacy-receive'):
        result=subprocess.run([str(executable),mutation],capture_output=True,text=True,timeout=15)
        assert result.returncode and 'Assertion' in result.stderr,result.stdout+result.stderr
        assert 'unexpected' not in result.stderr


def test_story_original_camera_owner(tmp_path):
    import re
    from test_recomp_float_joins import compile_and_run
    from tools.recomp import config
    from tools.recomp.translator import FunctionTranslator
    xbe=ROOT/'private/game/default.xbe'
    if not xbe.is_file():
        pytest.skip('Supported local US executable required')
    image=xbe.read_bytes()
    assert hashlib.sha256(image).hexdigest()=='3cfd001a84fc3e08175d6c4b2e42ebf49577a089b5d0bd87ac724f61a41816bc'
    previous=dict(vars(config))
    try:
        config.configure_from_xbe(str(xbe))
        functions={start:dict(name=f'sub_{start:08X}',end=end) for start,end in (
            (0xd4b00,0xd4bd1),(0xcb110,0xcb235),(0xd4be0,0xd4ce4),(0xc8640,0xc86e3))}
        translator=FunctionTranslator(image,functions)
        code='\n'.join(translator.translate_function(start,info) for start,info in functions.items())
    finally:
        vars(config).update(previous)
    for name in ('000D4B00','000D4BE0'):
        code=code.replace(f'void sub_{name}(void)\n{{',f'void sub_{name}_gen(void)\n{{')
    source=(ROOT/'tests/network/story_camera_owner_original.c').read_text().replace('/* ORIGINAL_CAMERAS */',code)
    defined=set(re.findall(r'void (sub_[0-9A-F]+(?:_gen)?)\(void\)',source))
    missing=set(re.findall(r'\b(sub_[0-9A-F]+(?:_gen)?)\b',code))-defined
    source=source.replace('/* UNREACHED */','\n'.join('void '+name+'(void){assert(!"unexpected '+name+'");}' for name in sorted(missing)))
    production=(ROOT/'src/network/pc_story_cinematic.inc').read_text()
    begin=production.index('static uint32_t story_cine_local_context(')
    end=production.index('static int story_cine_receive(',begin)
    source=source.replace('/* PRODUCTION_CAMERA_OWNER */',production[begin:end])
    begin=production.index('static int story_cine_camera(')
    end=production.index('/* Stage every guest',begin)
    source=source.replace('/* PRODUCTION_CAMERA_RECOVERY */',production[begin:end])
    assert 'PASS:' in compile_and_run(tmp_path,source)
    # Recreate the observed missing host camera owner: the original Local
    # Story visibility policy must make this regression fail.
    broken=source.replace('owner=story_cine_local_context();','owner=context;')
    with pytest.raises(AssertionError,match='1b0218'):
        compile_and_run(tmp_path,broken)


def test_story_original_drop_constructor(tmp_path):
    import re
    from test_recomp_float_joins import compile_and_run
    from tools.recomp import config
    from tools.recomp.translator import FunctionTranslator
    xbe=ROOT/'private/game/default.xbe'
    if not xbe.is_file():
        pytest.skip('Supported local US executable required')
    image=xbe.read_bytes()
    assert hashlib.sha256(image).hexdigest()=='3cfd001a84fc3e08175d6c4b2e42ebf49577a089b5d0bd87ac724f61a41816bc'
    previous=dict(vars(config))
    try:
        config.configure_from_xbe(str(xbe))
        functions={start:dict(name=f'sub_{start:08X}',end=end) for start,end in (
            (0xc1950,0xc2087),(0x358160,0x3581a4),(0x355ec0,0x355f02))}
        translator=FunctionTranslator(image,functions)
        code='\n'.join(translator.translate_function(start,info) for start,info in functions.items())
    finally:
        vars(config).update(previous)
    source=(ROOT/'tests/network/story_drop_constructor.c').read_text().replace('/* ORIGINAL_CONSTRUCTOR */',code)
    defined=set(re.findall(r'void (sub_[0-9A-F]+)\(void\)',source))
    missing=set(re.findall(r'\b(sub_[0-9A-F]+)\b',code))-defined
    source=source.replace('/* UNREACHED */','\n'.join('void '+name+'(void){assert(!"unexpected '+name+'");}' for name in sorted(missing)))
    source=source.replace('/* PRODUCTION_DROP_STATE */',(ROOT/'src/network/pc_story_drops.inc').read_text())
    assert 'PASS:' in compile_and_run(tmp_path,source)


def test_story_original_corpse_copy(tmp_path):
    import re
    from test_recomp_float_joins import compile_and_run
    from tools.recomp import config
    from tools.recomp.translator import FunctionTranslator
    xbe=ROOT/'private/game/default.xbe'
    if not xbe.is_file():
        pytest.skip('Supported local US executable required')
    image=xbe.read_bytes()
    assert hashlib.sha256(image).hexdigest()=='3cfd001a84fc3e08175d6c4b2e42ebf49577a089b5d0bd87ac724f61a41816bc'
    previous=dict(vars(config))
    try:
        config.configure_from_xbe(str(xbe))
        functions={start:dict(name=f'sub_{start:08X}',end=end) for start,end in (
            (0xb3630,0xb3909),(0x15c310,0x15c386),(0x27cbd0,0x27cc1c),
            (0x27cef0,0x27d48b),(0x27cb10,0x27cbc3))}
        translator=FunctionTranslator(image,functions)
        code='\n'.join(translator.translate_function(start,info) for start,info in functions.items())
    finally:
        vars(config).update(previous)
    code=code.replace('void sub_0015C310(void)\n{','void sub_0015C310_gen(void)\n{')
    source=(ROOT/'tests/network/story_corpse_copy.c').read_text().replace('/* ORIGINAL_CORPSE_COPY */',code)
    defined=set(re.findall(r'void (sub_[0-9A-F]+(?:_gen)?)\(void\)',source))
    missing=set(re.findall(r'\b(sub_[0-9A-F]+(?:_gen)?)\b',code))-defined
    source=source.replace('/* UNREACHED */','\n'.join('void '+name+'(void){assert(!"unexpected '+name+'");}' for name in sorted(missing)))
    source=source.replace('/* CHARACTER_POSE_HEADER */',(ROOT/'src/network/pc_character_pose.h').read_text())
    source=source.replace('/* PRODUCTION_CORPSE_COPY */',(ROOT/'src/network/pc_character_corpses.inc').read_text())
    production=(ROOT/'src/interface/pc_display_menu.c').read_text()
    start=production.index('int pc_network_bots_preserve_corpse(')
    end=production.index('/* Recreate only a missing guest body',start)
    source=source.replace('/* PRODUCTION_BOT_CORPSE_BRIDGE */',production[start:end])
    removal=(ROOT/'src/network/pc_story_world.inc').read_text()
    removal=removal[removal.index('void pc_story_network_world_remove('):]
    source=source.replace('/* PRODUCTION_BOT_REMOVAL */','#undef _WIN32\n'+removal)
    source='#define TSFP_NATIVE_NETWORK 1\n'+source
    assert 'PASS:' in compile_and_run(tmp_path,source)


def test_network_original_room_cache(tmp_path):
    from test_recomp_float_joins import compile_and_run
    from tools.recomp import config
    from tools.recomp.translator import FunctionTranslator
    import re
    xbe=ROOT/'private/game/default.xbe'
    if not xbe.is_file():
        pytest.skip('Supported local US executable required')
    image=xbe.read_bytes()
    assert hashlib.sha256(image).hexdigest()=='3cfd001a84fc3e08175d6c4b2e42ebf49577a089b5d0bd87ac724f61a41816bc'
    previous=dict(vars(config))
    try:
        config.configure_from_xbe(str(xbe))
        functions={0xa17c0:dict(name='sub_000A17C0',end=0xa1aa5),
                   0xa1ab0:dict(name='sub_000A1AB0',end=0xa1b79)}
        translator=FunctionTranslator(image,functions)
        code='\n'.join(translator.translate_function(a,info) for a,info in functions.items())
    finally:
        vars(config).update(previous)
    missing=set(re.findall(r'\b(sub_[0-9A-F]+)\b',code))-{v['name'] for v in functions.values()}
    stubs='\n'.join('void '+name+'(void){assert(!"unexpected '+name+'");}' for name in sorted(missing))
    production=(ROOT/'src/interface/pc_display_menu.c').read_text()
    start=production.index('void pc_network_bots_entity_refresh(')
    refresh=production[start:production.index('#include "pc_physical_state.h"',start)]
    source=(ROOT/'tests/network/network_room_cache.c').read_text().replace('/* ORIGINAL_ROOM_CACHE */',code)
    source=source.replace('/* UNREACHED */',stubs).replace('/* PRODUCTION_REFRESH */',refresh)
    assert 'PASS:' in compile_and_run(tmp_path,source)


@pytest.mark.parametrize('without_fix', [False, True])
def test_network_original_primary_room(tmp_path,without_fix):
    """Reproduce the recorded room5/27 omission in the actual render lists."""
    from test_recomp_float_joins import compile_and_run
    from tools.recomp import config
    from tools.recomp.translator import FunctionTranslator
    xbe=ROOT/'private/game/default.xbe'
    if not xbe.is_file():
        pytest.skip('Supported local US executable required')
    image=xbe.read_bytes()
    assert hashlib.sha256(image).hexdigest()=='3cfd001a84fc3e08175d6c4b2e42ebf49577a089b5d0bd87ac724f61a41816bc'
    previous=dict(vars(config))
    try:
        config.configure_from_xbe(str(xbe))
        functions={start:dict(name=f'sub_{start:08X}',end=end) for start,end in (
            (0xa1ea0,0xa1f96),(0x9e430,0x9e4aa),(0xa79b0,0xa79f9))}
        translator=FunctionTranslator(image,functions)
        code='\n'.join(translator.translate_function(a,info) for a,info in functions.items())
    finally:
        vars(config).update(previous)
    production=(ROOT/'src/interface/pc_display_menu.c').read_text()
    start=production.index('void pc_network_bots_entity_room(')
    helper=production[start:production.index('#include "pc_physical_state.h"',start)]
    if without_fix:
        helper='void pc_network_bots_entity_room(uint32_t entity,uint32_t room){(void)entity;(void)room;}'
    source=(ROOT/'tests/network/network_primary_room.c').read_text().replace('/* ORIGINAL_RENDER_ROOMS */',code)
    source=source.replace('/* PRODUCTION_PRIMARY_ROOM */',helper)
    if without_fix:
        with pytest.raises(AssertionError,match=r'MEM32\(0x20034\)==5'):
            compile_and_run(tmp_path,source)
    else:
        assert 'PASS:' in compile_and_run(tmp_path,source)


def test_story_original_drop_wire(tmp_path):
    import re
    from test_recomp_float_joins import compile_and_run
    from tools.recomp import config
    from tools.recomp.translator import FunctionTranslator
    xbe=ROOT/'private/game/default.xbe'
    if not xbe.is_file():
        pytest.skip('Supported local US executable required')
    image=xbe.read_bytes()
    assert hashlib.sha256(image).hexdigest()=='3cfd001a84fc3e08175d6c4b2e42ebf49577a089b5d0bd87ac724f61a41816bc'
    previous=dict(vars(config))
    try:
        config.configure_from_xbe(str(xbe))
        functions={0x3c9d90:dict(name='sub_003C9D90',end=0x3c9dd1),
                   0x35b190:dict(name='sub_0035B190',end=0x35b53a),
                   0xc2090:dict(name='sub_000C2090',end=0xc2d35)}
        translator=FunctionTranslator(image,functions)
        code='\n'.join(translator.translate_function(a,info) for a,info in functions.items())
    finally:
        vars(config).update(previous)
    code=code.replace('void sub_000C2090(void)\n{','void sub_000C2090_gen(void)\n{')
    source=(ROOT/'tests/network/story_drop_wire.c').read_text().replace('/* ORIGINAL_DROP_RECEIVER */',code)
    defined=set(re.findall(r'void (sub_[0-9A-F]+(?:_gen)?)\(void\)',source))
    missing=set(re.findall(r'\b(sub_[0-9A-F]+(?:_gen)?)\b',code))-defined
    stubs='\n'.join('void '+name+'(void){assert(!"unexpected '+name+'");}' for name in sorted(missing))
    source=source.replace('/* UNREACHED */',stubs)
    source=source.replace('/* PRODUCTION_REPLAY */',(ROOT/'src/network/pc_story_drops.inc').read_text().split('\n#ifdef _WIN32\n/* Completed')[0])
    assert 'PASS:' in compile_and_run(tmp_path,source)


def test_story_original_room_scissor(tmp_path):
    from test_recomp_float_joins import compile_and_run
    from tools.recomp import config
    from tools.recomp.translator import FunctionTranslator
    xbe=ROOT/'private/game/default.xbe'
    if not xbe.is_file():
        pytest.skip('Supported local US executable required')
    image=xbe.read_bytes()
    assert hashlib.sha256(image).hexdigest()=='3cfd001a84fc3e08175d6c4b2e42ebf49577a089b5d0bd87ac724f61a41816bc'
    previous=dict(vars(config))
    try:
        config.configure_from_xbe(str(xbe))
        info=dict(name='sub_000862C0',end=0x86479)
        code=FunctionTranslator(image,{0x862c0:info}).translate_function(0x862c0,info)
    finally:
        vars(config).update(previous)
    production=(ROOT/'src/network/pc_story_npc.inc').read_text()
    adapter=production[production.index('void pc_story_network_replica_clip('):]
    source=(ROOT/'tests/network/story_room_clip.c').read_text().replace('/* ORIGINAL_ROOM_SCISSOR */',code)
    source=source.replace('/* PRODUCTION_REPLICA_CLIP */',adapter)
    assert 'PASS:' in compile_and_run(tmp_path,source)


def test_story_original_player_asset_preload(tmp_path):
    from test_recomp_float_joins import compile_and_run, config, FunctionTranslator
    xbe=ROOT/'private/game/default.xbe'
    if not xbe.is_file():
        pytest.skip('Supported local US executable required')
    image=xbe.read_bytes()
    assert hashlib.sha256(image).hexdigest()=='3cfd001a84fc3e08175d6c4b2e42ebf49577a089b5d0bd87ac724f61a41816bc'
    previous=dict(vars(config))
    try:
        config.configure_from_xbe(str(xbe))
        info=dict(name='sub_00158BC0_gen',end=0x158c7e)
        original=FunctionTranslator(image,{0x158bc0:info}).translate_function(0x158bc0,info)
    finally:
        vars(config).update(previous)
    production=(ROOT/'src/network/pc_story_load.inc').read_text(encoding='utf-8')
    adapter=production[production.index('void pc_story_network_player_assets('):production.index('/* Original6B100')]
    source=(ROOT/'tests/network/story_assets_original.c').read_text(encoding='utf-8')
    output=compile_and_run(tmp_path,source.replace('/* ORIGINAL_ASSET_PRELOAD */',original).replace('/* PRODUCTION_ASSET_ADAPTER */',adapter))
    assert 'PASS:' in output


def test_story_complete_player_catalog(tmp_path):
    from test_recomp_float_joins import compile_and_run
    production=(ROOT/'src/network/pc_story_load.inc').read_text(encoding='utf-8')
    adapter=production[production.index('void pc_story_network_catalog('):production.index("/* Story's original158BC0")]
    reader=(ROOT/'src/network/pc_story_catalog.h').read_text(encoding='utf-8')
    source=(ROOT/'tests/network/story_catalog.c').read_text(encoding='utf-8')
    assert 'PASS:' in compile_and_run(tmp_path,'#define _WIN32 1\n'+source.replace('/* CATALOG_READER */',reader).replace('/* CATALOG_ADAPTER */',adapter))
    archive=ROOT/'private/game/pak/arcade/l_100.pak'
    if archive.is_file():
        import json
        code=reader+'\n#include <assert.h>\nint main(void){uint32_t n=0;FILE *f=fopen('+json.dumps(archive.as_posix())+',"rb");assert(f);unsigned char *d=story_catalog_read(f,&n);fclose(f);assert(d);uint32_t pool;memcpy(&pool,d+4,4);unsigned found=0;for(uint32_t o=8+pool;o+40<=n;o+=40){uint32_t r[10];memcpy(r,d+o,40);if(r[0]==1595 || r[0]==1596 || r[0]==1597 || r[0]==1598){assert(!(r[8]&0x2000000));++found;}}assert(found==4);free(d);puts("PASS: original complete catalog contains both extra player models and hands");return 0;}\n'
        assert 'PASS:' in compile_and_run(tmp_path,code)


@pytest.mark.parametrize('primary_for_everyone', [False, True])
def test_story_original_splitscreen_spawns(tmp_path, primary_for_everyone):
    from test_recomp_float_joins import compile_and_run, config, FunctionTranslator
    xbe=ROOT/'private/game/default.xbe'
    if not xbe.is_file():
        pytest.skip('Supported local US executable required')
    image=xbe.read_bytes()
    assert hashlib.sha256(image).hexdigest()=='3cfd001a84fc3e08175d6c4b2e42ebf49577a089b5d0bd87ac724f61a41816bc'
    previous=dict(vars(config))
    try:
        config.configure_from_xbe(str(xbe))
        info=dict(name='sub_000CF060_gen',end=0xcf1fd)
        original=FunctionTranslator(image,{0xcf060:info}).translate_function(0xcf060,info)
    finally:
        vars(config).update(previous)
    production=(ROOT/'src/network/pc_story_load.inc').read_text(encoding='utf-8')
    adapter=production[production.index('void pc_story_network_spawn_pad('):production.index('void pc_story_network_frame(')]
    if primary_for_everyone:
        needle='WORD_AT(context)=slot?1u:0u;'
        assert needle in adapter
        adapter=adapter.replace(needle,'WORD_AT(context)=0u;')
    source=(ROOT/'tests/network/story_spawn_original.c').read_text(encoding='utf-8')
    source=source.replace('/* ORIGINAL_SPAWN_SELECTOR */',original).replace('/* PRODUCTION_SPAWN_ADAPTER */',adapter)
    if primary_for_everyone:
        with pytest.raises(AssertionError,match='select_pad'):
            compile_and_run(tmp_path,source)
    else:
        output=compile_and_run(tmp_path,source)
        assert 'PASS:' in output


def test_story_original_config_stages(tmp_path):
    """Execute the original stage builder, not a hand-written factory model."""
    from test_recomp_float_joins import compile_and_run
    from tools.recomp import config
    from tools.recomp.translator import FunctionTranslator
    xbe=ROOT/'private/game/default.xbe'
    if not xbe.is_file():
        pytest.skip('Supported local US executable required')
    image=xbe.read_bytes()
    assert hashlib.sha256(image).hexdigest()=='3cfd001a84fc3e08175d6c4b2e42ebf49577a089b5d0bd87ac724f61a41816bc'
    previous=dict(vars(config))
    try:
        config.configure_from_xbe(str(xbe))
        functions={start:dict(name=f'sub_{start:08X}',end=end) for start,end in (
            (0x65940,0x65c69),(0x64ce0,0x64d04),(0x3533f0,0x3533f6),(0x357540,0x35768e),
            (0x6b100,0x6b281),(0x3568c0,0x356913),(0x358560,0x358590),
            (0x65c70,0x65d11),(0x65470,0x654da),(0x65420,0x6546a),
            (0x356920,0x356935),(0x3592c0,0x3592e4),
            (0x35a3c0,0x35a473),(0x352680,0x3526ca),(0x3535c0,0x3535cf),
            (0x2ec650,0x2ec68a),(0xd2ce0,0xd2d16),(0x15bcc0,0x15bcfd),(0x60310,0x6038a),
            (0x60390,0x6040e),(0x60410,0x604cf),(0x606e0,0x60737),(0x60740,0x60796),
            (0x64810,0x64c56),(0x646b0,0x6480c),(0x3578a0,0x357aff))}
        translator=FunctionTranslator(image,functions)
        code='\n'.join(translator.translate_function(start,info) for start,info in functions.items())
        code=code.replace('void sub_00065940(void)\n{','void sub_00065940_gen(void)\n{')
        row=image[config.va_to_file_offset(0x4d1ac0):config.va_to_file_offset(0x4d1ac0)+0x44]
        movie=struct.unpack_from('<I',row,0x20)[0]
        scene=image[config.va_to_file_offset(0x51fc30+movie*36)]
        outro=struct.unpack_from('<I',row,0x24)[0]
        outro_scene=image[config.va_to_file_offset(0x51fc30+outro*36)]
        constants='\n'.join(f'MEM8(0x{0x4d1ac0+i:x})={value};' for i,value in enumerate(row))
        constants+=f'\nMEM8(0x{0x51fc30+movie*36:x})={scene};'
        constants+=f'\nMEM8(0x{0x51fc30+outro*36:x})={outro_scene};'
        next_row=image[config.va_to_file_offset(0x4d1b04):config.va_to_file_offset(0x4d1b04)+0x44]
        next_movie=struct.unpack_from('<I',next_row,0x20)[0]
        next_scene=image[config.va_to_file_offset(0x51fc30+next_movie*36)]
        constants+='\n'+'\n'.join(f'MEM8(0x{0x4d1b04+i:x})={value};' for i,value in enumerate(next_row))
        constants+=f'\nMEM8(0x{0x51fc30+next_movie*36:x})={next_scene};'
        # Seed the complete original mission table, including missing intros
        # and endings, for the campaign-wide stage transition matrix.
        campaign=image[config.va_to_file_offset(0x4d1ac0):config.va_to_file_offset(0x4d1ac0)+13*0x44]
        constants+='\n'+'\n'.join(f'MEM8(0x{0x4d1ac0+i:x})={value};' for i,value in enumerate(campaign))
        movies={struct.unpack_from('<i',campaign,i*0x44+offset)[0] for i in range(13) for offset in (0x20,0x24)}
        for entry in movies:
            if entry<0:continue
            value=image[config.va_to_file_offset(0x51fc30+entry*36)]
            constants+=f'\nMEM8(0x{0x51fc30+entry*36:x})={value};'
        table=image[config.va_to_file_offset(0x6b284):config.va_to_file_offset(0x6b284)+40]
        constants+='\n'+'\n'.join(f'MEM8(0x{0x6b284+i:x})={value};' for i,value in enumerate(table))
    finally:
        vars(config).update(previous)
    source=(ROOT/'tests/network/story_config_guest.c').read_text()
    production=(ROOT/'src/network/pc_story_load.inc').read_text()
    adapters=production[production.index('void pc_story_network_stage_builder('):production.index('/* Gameplay payloads')]
    adapters+=production[production.index('void pc_story_network_ready('):production.index('void pc_story_network_advance(')]
    adapters+=production[production.index('void pc_story_network_movie_release('):production.index('void pc_story_failure_trace(',production.index('void pc_story_network_movie_release('))]
    scores=(ROOT/'src/network/pc_network_guest.inc').read_text(encoding='utf-8')
    adapters+=scores[scores.index('static void pc_network_guest_scores('):]
    adapters=(ROOT/'src/network/pc_story_campaign.inc').read_text(encoding='utf-8')+'\n'+adapters
    lobby=(ROOT/'src/network/pc_story_lobby.inc').read_text(encoding='utf-8')
    characters=lobby[lobby.index('static uint8_t story_player_character('):lobby.index('/* The existing reliable lobby packet')]
    adapters+=characters
    source=source.replace('/* PRODUCTION_TRANSITION_ADAPTERS */',adapters)
    output=compile_and_run(tmp_path,source.replace('/* ORIGINAL_STAGE_BUILDER */',code)
        .replace('/* ORIGINAL_MISSION_DATA */',constants)
        .replace('NEXT_INTRO_SCENE',str(next_scene))
        .replace('INTRO_SCENE',str(scene)).replace('OUTRO_SCENE',str(outro_scene)))
    assert 'PASS:' in output



@pytest.mark.parametrize('context_mapping',[True,False])
def test_story_original_guest_rewards(tmp_path,context_mapping):
    """Run stock completion/profile writes and reward UI with the real adapters."""
    from test_recomp_float_joins import compile_and_run
    from tools.recomp import config
    from tools.recomp.translator import FunctionTranslator
    xbe=ROOT/'private/game/default.xbe'
    if not xbe.is_file():
        pytest.skip('Supported local US executable required')
    image=xbe.read_bytes()
    assert hashlib.sha256(image).hexdigest()=='3cfd001a84fc3e08175d6c4b2e42ebf49577a089b5d0bd87ac724f61a41816bc'
    previous=dict(vars(config))
    try:
        config.configure_from_xbe(str(xbe))
        functions={start:dict(name=f'sub_{start:08X}',end=end) for start,end in (
            (0x668f0,0x66e8f),(0x69900,0x6992d),(0x69a60,0x69d40),
            (0x696f0,0x69716),(0x69790,0x697c1),(0x697d0,0x69811),
            (0x356800,0x356861),(0x356870,0x3568be),(0x3568c0,0x356913),(0x64d60,0x64d88),
            (0x2d2bc0,0x2d2bd3),(0x2cb210,0x2cb300),(0x2cb490,0x2cb4e4),
            (0x2cb550,0x2cb587),(0x2cbba0,0x2cbcd9),(0x2cbaf0,0x2cbb57),
            (0x2cbb60,0x2cbb9b))}
        translator=FunctionTranslator(image,functions)
        # The real scene-entry zero-count branch selects the loading menu,
        # bypassing the unlock constructor. Keep this contract tied to the XBE.
        empty_entry=config.va_to_file_offset(0x2d71c3)
        assert image[empty_entry:empty_entry+5]==bytes.fromhex('be dc 36 52 00')
        # Online skips the snapshot on the host too, after its guest-only early
        # return. Do not invent a guest-only baseline for already-unlocked data.
        assert image[config.va_to_file_offset(0x2d2cb4):config.va_to_file_offset(0x2d2cb4)+2]==bytes.fromhex('75 13')
        assert image[config.va_to_file_offset(0x2d2cbf)]==0xe8
        assert 0x2d2cc4+struct.unpack_from('<i',image,config.va_to_file_offset(0x2d2cc0))[0]==0x2cb210
        unlock_descriptor=config.va_to_file_offset(0x523900)
        assert struct.unpack_from('<4I',image,unlock_descriptor)==(0x2cbba0,0x2cbb60,0,0)
        code='\n'.join(translator.translate_function(start,info) for start,info in functions.items())
        code=code.replace('void sub_002CBAF0(void)\n{','void sub_002CBAF0_gen(void)\n{')
        code=code.replace('void sub_00356800(void)\n{','void sub_00356800_gen(void)\n{')
        constants=''
        for address in (0x475c78,0x4760cc):
            value=int.from_bytes(image[config.va_to_file_offset(address):config.va_to_file_offset(address)+4],'little')
            constants+=f'MEM32(0x{address:x})={value}u;\n'
    finally:
        vars(config).update(previous)
    source=(ROOT/'tests/network/story_rewards_guest.c').read_text(encoding='utf-8')
    production=(ROOT/'src/network/pc_story_restart.inc').read_text(encoding='utf-8')
    adapters=(ROOT/'src/network/pc_story_campaign.inc').read_text(encoding='utf-8')+'\n#include "../src/network/pc_network_profiles.inc"\nstatic int multiplayer_profile_save(void (*fn)(void)){(void)fn;return 0;}\nstatic unsigned story_leave_destination;\nstatic int story_lobby_return_build;\nvoid pc_online_disconnect(void){assert(0);}\n'+production[production.index('extern void sub_002EB0A0('):production.index('static void story_rewards_continue(')]
    adapters+=production[production.index('void pc_story_network_rewards_context_slot('):production.index('void pc_story_network_result_action(void (*original)(void),unsigned action)\n{')]
    import re
    defined=set(re.findall(r'(?:void|uint32_t)\s+(sub_[0-9A-F]+(?:_gen)?)\s*\([^;]*?\)\s*\{',source+code))
    referenced=set(re.findall(r'\bsub_[0-9A-F]+(?:_gen)?\b',source+code+adapters))
    missing=referenced-defined
    spies='\n'.join(f'void {name}(void){{assert(!"unexpected {name}");}}' for name in sorted(missing))
    prototypes='\n'.join(f'void {name}(void);' for name in sorted(referenced))
    source=source.replace('/* ORIGINAL_PROTOTYPES */',prototypes+'\n'+spies)
    source=source.replace('/* ORIGINAL_REWARD_FUNCTIONS */',code).replace('/* PRODUCTION_REWARD_ADAPTERS */',adapters)
    source=source.replace('/* ORIGINAL_REWARD_CONSTANTS */',constants)
    if not context_mapping:
        source=source.replace('if(story_rewards_guest() && WORD_AT(0x790950u)==1u &&',
                              'if(0 && story_rewards_guest() && WORD_AT(0x790950u)==1u &&')
    output=compile_and_run(tmp_path,source,expect_success=context_mapping)
    if context_mapping: assert 'PASS:' in output


@pytest.mark.parametrize("native", [False, True])
@pytest.mark.parametrize("omit_limb", [False, True], ids=["fixed", "omitted-arm-state"])
def test_original_character_limb_pose(tmp_path, native, omit_limb):
    from test_recomp_float_joins import compile_and_run
    from tools.recomp import config
    from tools.recomp.translator import FunctionTranslator
    import re
    xbe=ROOT/'private/game/default.xbe'
    if not xbe.is_file():
        pytest.skip('Supported local US executable required')
    image=xbe.read_bytes()
    assert hashlib.sha256(image).hexdigest()=='3cfd001a84fc3e08175d6c4b2e42ebf49577a089b5d0bd87ac724f61a41816bc'
    previous=dict(vars(config))
    try:
        config.configure_from_xbe(str(xbe))
        functions={a:dict(name=f'sub_{a:08X}',end=b) for a,b in ((0x5afb0,0x5b71c),(0xa2b50,0xa2c00))}
        translator=FunctionTranslator(image,functions)
        code='\n'.join(translator.translate_function(a,info) for a,info in functions.items())
        constants={int(a,16)+offset for a in re.findall(r'0x([0-9A-Fa-f]+)',code) for offset in (0,4,8,12)}
        constants={a for a in constants if 0x470000<=a<0x500000}
        seeds='\n'.join(f'MEM32(0x{a:x})=0x{struct.unpack_from("<I",image,config.va_to_file_offset(a))[0]:08x}u;' for a in sorted(constants))
    finally:
        vars(config).update(previous)
    production=(ROOT/'src/interface/pc_display_menu.c').read_text()
    weapons=production[production.index('void pc_network_bots_pose_weapons('):production.index('/* Send the original reliable hit request')]
    production=production[production.index('void pc_character_pose_present('):production.index('void pc_network_bots_present(')]
    source=(ROOT/'tests/network/character_limb_pose.c').read_text()
    source=source.replace('/* POSE_HEADER */',(ROOT/'src/network/pc_character_pose.h').read_text())
    source=source.replace('/* ORIGINAL_LIMB */',code).replace('/* PRODUCTION_POSE */',production).replace('/* PRODUCTION_WEAPONS */',weapons)
    source=source.replace('/* ORIGINAL_CONSTANTS */',seeds)
    if native: source='#define TEST_NATIVE 1\n'+source
    if omit_limb:
        start=source.index('    /* US5AFB0 resolves')
        end=source.index('    WORD_AT(model+0xa8u)=',start)
        source=source[:start]+source[end:]
        source=source.replace('assert(MEM32(MODEL+0x9c)==8184 && MEM32(MODEL+0xa0)==108 && MEM32(MODEL+0xd0)==18);',
            'if(MEM32(MODEL+0x9c)!=8184 || MEM32(MODEL+0xa0)!=108 || MEM32(MODEL+0xd0)!=18){fputs("FAIL: sensitivity omitted arm animation\\n",stderr);return 1;}')
    compile_and_run(tmp_path,source,expect_success=not omit_limb)


def test_story_drop_cadence_rejects_legacy(tmp_path):
    from test_recomp_float_joins import compile_and_run
    production=(ROOT/'src/network/pc_story_drops.inc').read_text(encoding='utf-8')
    guard='story_drop_ticked && tick==story_drop_tick'
    assert guard in production
    production=production.replace(guard,'story_drop_ticked && (uint32_t)(tick-story_drop_tick)<6u')
    source=(ROOT/'tests/network/story_drop_state.c').read_text(encoding='utf-8')
    source=source.replace('#include "pc_story_drops.inc"',production)
    check='story_drop_frame();assert(sends==tick-999 && sent[sends-1].position[0]==pos[0]);'
    assert check in source
    source=source.replace(check,'story_drop_frame();if(sends!=tick-999){fputs("FAIL: sensitivity dropped-weapon10Hz hold\\n",stderr);return 1;}')
    source='#ifdef _MSC_VER\n#define _Static_assert(c,m) typedef char story_drop_message_bound[(c)?1:-1]\n#endif\n'+source
    compile_and_run(tmp_path,source,expect_success=False)


@pytest.mark.parametrize("native", [False, True])
def test_character_physical_replication(tmp_path,native):
    from test_recomp_float_joins import compile_and_run
    production=(ROOT/'src/interface/pc_display_menu.c').read_text(encoding='utf-8')
    start=production.index('#include "pc_physical_state.h"')
    production=production[start:production.index('/* Share the contiguous animation slice',start)]
    production=production.replace('#include "pc_character_ragdoll.inc"',(ROOT/'src/network/pc_character_ragdoll.inc').read_text(encoding='utf-8'))
    menu=(ROOT/'src/interface/pc_display_menu.c').read_text(encoding='utf-8')
    production+=menu[menu.index('void pc_network_bots_present('):menu.index('/* Replica body effects need')]
    source=(ROOT/'tests/network/character_physics.c').read_text(encoding='utf-8').replace('/* PRODUCTION_PHYSICS */',production)
    if native: source='#define TEST_NATIVE 1\n'+source
    assert 'PASS:' in compile_and_run(tmp_path,source)


def test_original_rigid_rotation(tmp_path):
    from test_recomp_float_joins import compile_and_run
    from tools.recomp import config
    from tools.recomp.translator import FunctionTranslator
    import re
    xbe=ROOT/'private/game/default.xbe'
    if not xbe.is_file(): pytest.skip('Supported local US executable required')
    image=xbe.read_bytes()
    assert hashlib.sha256(image).hexdigest()=='3cfd001a84fc3e08175d6c4b2e42ebf49577a089b5d0bd87ac724f61a41816bc'
    previous=dict(vars(config))
    try:
        config.configure_from_xbe(str(xbe))
        functions={a:dict(name=f'sub_{a:08X}',end=b) for a,b in ((0x165d80,0x165fdd),(0x152540,0x1526bc),(0x1677e0,0x167877))}
        translator=FunctionTranslator(image,functions)
        code='\n'.join(translator.translate_function(a,info) for a,info in functions.items())
        constants={int(a,16)+offset for a in re.findall(r'0x([0-9A-Fa-f]+)',code) for offset in (0,4,8,12)}
        constants={a for a in constants if 0x470000<=a<0x500000}
        seeds='\n'.join(f'MEM32(0x{a:x})=0x{struct.unpack_from("<I",image,config.va_to_file_offset(a))[0]:08x}u;' for a in sorted(constants))
    finally: vars(config).update(previous)
    source=(ROOT/'tests/network/physical_rotation.c').read_text(encoding='utf-8')
    source=source.replace('/* ORIGINAL_PHYSICAL_ROTATION */',code).replace('/* ORIGINAL_CONSTANTS */',seeds)
    assert 'PASS:' in compile_and_run(tmp_path,source)


def test_original_ragdoll_corpse_bake(tmp_path):
    from test_recomp_float_joins import compile_and_run
    from tools.recomp import config
    from tools.recomp.translator import FunctionTranslator
    xbe=ROOT/'private/game/default.xbe'
    if not xbe.is_file(): pytest.skip('Supported local US executable required')
    image=xbe.read_bytes()
    assert hashlib.sha256(image).hexdigest()=='3cfd001a84fc3e08175d6c4b2e42ebf49577a089b5d0bd87ac724f61a41816bc'
    previous=dict(vars(config))
    try:
        config.configure_from_xbe(str(xbe))
        functions={a:dict(name=f'sub_{a:08X}',end=b) for a,b in ((0xb2e50,0xb2efe),(0x351570,0x351580),(0x3515a0,0x3515cc))}
        translator=FunctionTranslator(image,functions)
        code='\n'.join(translator.translate_function(a,info) for a,info in functions.items())
    finally: vars(config).update(previous)
    source=(ROOT/'tests/network/ragdoll_corpse.c').read_text(encoding='utf-8').replace('/* ORIGINAL_RAGDOLL_CORPSE */',code)
    assert 'PASS:' in compile_and_run(tmp_path,source)


def test_story_original_bomb_feedback(tmp_path):
    from test_recomp_float_joins import compile_and_run
    from tools.recomp import config
    from tools.recomp.translator import FunctionTranslator
    import re
    xbe=ROOT/'private/game/default.xbe'
    if not xbe.is_file():
        pytest.skip('Supported local US executable required')
    image=xbe.read_bytes()
    assert hashlib.sha256(image).hexdigest()=='3cfd001a84fc3e08175d6c4b2e42ebf49577a089b5d0bd87ac724f61a41816bc'
    previous=dict(vars(config))
    try:
        config.configure_from_xbe(str(xbe))
        functions={a:dict(name=f'sub_{a:08X}',end=b) for a,b in (
            (0x219ca0,0x21a109),(0xd1ec0,0xd1eea),(0xc7880,0xc78b3))}
        translator=FunctionTranslator(image,functions)
        code='\n'.join(translator.translate_function(a,info) for a,info in functions.items())
        constants={int(a,16)+offset for a in re.findall(r'0x([0-9A-Fa-f]+)',code) for offset in (0,4,8,12)}
        constants={a for a in constants if 0x470000<=a<0x500000}
        constants.update(range(0x21a10c,0x21a11c,4))
        seeds='\n'.join(f'MEM32(0x{a:x})=0x{struct.unpack_from("<I",image,config.va_to_file_offset(a))[0]:08x}u;' for a in sorted(constants))
    finally:
        vars(config).update(previous)
    source=(ROOT/'tests/network/story_bomb_feedback.c').read_text()
    production=(ROOT/'src/network/pc_story_effects.inc').read_text()
    shape=production[production.index('typedef struct StoryEffect'):production.index('#define STORY_EFFECT_MAGIC')]
    helper=production[production.index('/*219F9F'):production.index('static void story_effect_frame(void)')]
    source=source.replace('/* PRODUCTION_FEEDBACK */',shape+helper).replace('/* ORIGINAL_BOMB */',code)
    defined=set(re.findall(r'void (sub_[0-9A-F]+)\(void\)',source))
    missing=set(re.findall(r'\b(sub_[0-9A-F]+)\b',code))-defined
    source=source.replace('/* UNREACHED */','\n'.join('void '+name+'(void){assert(!"unexpected '+name+'");}' for name in sorted(missing)))
    source=source.replace('/* ORIGINAL_CONSTANTS */',seeds)
    assert 'PASS:' in compile_and_run(tmp_path,source)


def test_original_story_position_reset(tmp_path):
    from test_recomp_float_joins import compile_and_run
    from tools.recomp import config
    from tools.recomp.translator import FunctionTranslator
    import re
    xbe=ROOT/'private/game/default.xbe'
    if not xbe.is_file():
        pytest.skip('Supported local US executable required')
    image=xbe.read_bytes()
    assert hashlib.sha256(image).hexdigest()=='3cfd001a84fc3e08175d6c4b2e42ebf49577a089b5d0bd87ac724f61a41816bc'
    previous=dict(vars(config))
    try:
        config.configure_from_xbe(str(xbe))
        functions={0xd2de0:dict(name='sub_000D2DE0',end=0xd2fce)}
        code=FunctionTranslator(image,functions).translate_function(0xd2de0,functions[0xd2de0])
        constants={int(a,16)+offset for a in re.findall(r'0x([0-9A-Fa-f]+)',code) for offset in (0,4,8,12)}
        constants={a for a in constants if 0x470000<=a<0x500000}
        seeds='\n'.join(f'MEM32(0x{a:x})=0x{struct.unpack_from("<I",image,config.va_to_file_offset(a))[0]:08x}u;' for a in sorted(constants))
    finally:
        vars(config).update(previous)
    source=(ROOT/'tests/network/story_position_reset.c').read_text(encoding='utf-8')
    source=source.replace('/* ORIGINAL_POSITION_RESET */',code).replace('/* ORIGINAL_CONSTANTS */',seeds)
    assert 'PASS:' in compile_and_run(tmp_path,source)


@pytest.mark.parametrize("version,enabled", [("0.4.0", 0), ("0.5.0-beta.1", 0), ("development", 0), ("", 0),
                                              ("0.4.0-story-coop.1", 1), ("0.5.0-story-coop-beta.1", 1)])
@pytest.mark.parametrize("native", [False, True])
def test_story_version_feature_flag(tmp_path, version, enabled, native):
    # Compile the production chooser and callback lookup, not a second policy.
    source = (ROOT/'tests/network/story_menu.c').read_text(encoding='utf-8')
    fixture = tmp_path/'story_version.c'
    # The menu target deliberately has a different private macro. Only the
    # separately compiled diagnostics provider owns the actual build version.
    fixture.write_text('#define TSFP_PC_VERSION "menu-target"\n#define PC_EXTERNAL_BUILD_VERSION 1\n#define EXPECT_STORY_COOP '+str(enabled)+'\n'+source, encoding='utf-8')
    provider = tmp_path/'build_version.c'
    provider.write_text('#define TSFP_PC_VERSION "'+version+'"\n#include "diagnostics/pc_build_version.inc"\n', encoding='utf-8')
    compiler, env = native_compiler(tmp_path)
    exe = tmp_path/('story_version.exe' if os.name=='nt' else 'story_version')
    if os.name=='nt':
        args = [compiler, '/nologo', '/std:c11', '/O2', '/W4', '/I'+str(ROOT/'src'), str(fixture), str(provider), '/Fe:'+str(exe)]
    else:
        args = [compiler, '-std=c11', '-O2', '-Wall', '-Wextra', '-Werror', '-I'+str(ROOT/'src'), str(fixture), str(provider), '-lm', '-o', str(exe)]
    if native:
        args.insert(1, '/DTSFP_NATIVE_DISPLAY' if os.name=='nt' else '-DTSFP_NATIVE_DISPLAY')
    built = subprocess.run(args, cwd=tmp_path, env=env, capture_output=True, text=True, timeout=60)
    assert built.returncode==0, built.stdout+built.stderr
    ran = subprocess.run([str(exe)], capture_output=True, text=True, timeout=10)
    assert ran.returncode==0, ran.stdout+ran.stderr
    assert 'PASS:' in ran.stdout


@pytest.mark.parametrize('short_scope', [False, True], ids=['fixed', 'short-scope-reproduction'])
def test_multiplayer_original_profile_save(tmp_path, short_scope):
    """Keep the stock CRC/write errors while saving the guest's persistent profile."""
    from test_recomp_float_joins import compile_and_run
    from tools.recomp import config
    from tools.recomp.translator import FunctionTranslator
    xbe = ROOT/'private/game/default.xbe'
    if not xbe.is_file():
        pytest.skip('Supported local US executable required')
    image = xbe.read_bytes()
    assert hashlib.sha256(image).hexdigest() == '3cfd001a84fc3e08175d6c4b2e42ebf49577a089b5d0bd87ac724f61a41816bc'
    previous = dict(vars(config))
    try:
        config.configure_from_xbe(str(xbe))
        functions = {a: dict(name=f'sub_{a:08X}', end=b) for a,b in (
            (0x1922d0,0x192578), (0x696f0,0x69716), (0x69750,0x69781),
            (0x69790,0x697c1), (0x697d0,0x69811),
            (0x1504f0,0x150522), (0x150560,0x15057c))}
        translator = FunctionTranslator(image, functions)
        code = '\n'.join(translator.translate_function(a, info) for a,info in functions.items())
        table = '\n'.join(f'MEM32(0x{a:x})=0x{struct.unpack_from("<I",image,config.va_to_file_offset(a))[0]:08x}u;'
                          for a in range(0x4e74b8,0x4e78b8,4))
    finally:
        vars(config).update(previous)
    adapters = (ROOT/'src/network/pc_network_profiles.inc').read_text(encoding='utf-8')
    production = (ROOT/'src/network/pc_multiplayer_exit.inc').read_text(encoding='utf-8')
    adapters += production[production.index('static int multiplayer_profile_save(void (*original)(void))'):]
    if short_scope:
        adapters = adapters.replace('(multiplayer_destination ||\n       (WORD_AT(0x76b108u) && (WORD_AT(0x76b140u)==1u || WORD_AT(0x76b140u)==2u)))',
                                    'multiplayer_destination')
    source = (ROOT/'tests/network/multiplayer_profile_save.c').read_text(encoding='utf-8')
    prototypes = '\n'.join(f'void {info["name"]}(void);' for info in functions.values())
    source = source.replace('/* ORIGINAL_SAVE_PROTOTYPES */', prototypes)
    source = source.replace('/* ORIGINAL_SAVE_FUNCTIONS */', code)
    source = source.replace('/* ORIGINAL_CRC_TABLE */', table)
    source = source.replace('/* PRODUCTION_NETWORK_PROFILE_SAVE */', adapters)
    if short_scope:
        source = '#define REPRODUCE_SHORT_SCOPE 1\n' + source
    assert 'PASS:' in compile_and_run(tmp_path, source)


@pytest.mark.parametrize('provider', ['stock', 'windows', 'native'])
def test_multiplayer_runtime_wrapper_dispatch(tmp_path, provider):
    """Compile the applied runtime wrappers, not just the shared adapter include."""
    import re
    manual = ROOT/'external/ts3FPrecomp/titles/futureperfect/src/recomp_manual.c'
    if not manual.is_file():
        pytest.skip('Prepared patched runtime required')
    text = manual.read_text(encoding='utf-8')
    addresses = ('003592F0', '00065420', '001AF950', '00079860', '001922D0',
                 '002EAF60', '002EAFC0', '002EB030', '002EC090', '002EC650',
                 '00065470', '002EB0C0', '002EB290', '00158BC0', '00062F50')
    wrappers = []
    for address in addresses:
        match = re.search(r'void sub_'+address+r'\(void\)\n\{\n.*?\n\}', text, re.S)
        assert match, address
        wrappers.append(match[0])
    source = '#include <assert.h>\n#include <stdio.h>\nstatic unsigned adapters, originals;\n'
    if provider != 'stock':
        source += '#define '+('TSFP_PC_CONTROLS' if provider == 'windows' else 'TSFP_NATIVE_DISPLAY')+' 1\n'
    for address in addresses:
        source += f'void sub_{address}_gen(void){{++originals;}}\n'
    callbacks = set(re.findall(r'\b(pc_[a-z_]+)\(', '\n'.join(wrappers)))
    for callback in callbacks:
        action = callback == 'pc_multiplayer_exit_action'
        source += ('void '+callback+'(void (*fn)(void)'+(', unsigned action' if action else '')+'){'
                   + ('(void)action;' if action else '')+'++adapters;fn();}\n')
    source += '\n'.join(wrappers)
    source += '\nint main(void){'+''.join(f'sub_{address}();' for address in addresses)
    source += f'assert(originals=={len(addresses)} && adapters=={0 if provider=="stock" else len(addresses)});'
    source += 'puts("PASS: native and Windows runtime wrapper dispatch");return 0;}\n'
    compiler, env = native_compiler(tmp_path)
    path = tmp_path/'wrapper.c';path.write_text(source, encoding='utf-8')
    exe = tmp_path/('wrapper.exe' if os.name=='nt' else 'wrapper')
    args = ([compiler, '/nologo', '/O2', str(path), '/Fe:'+str(exe)] if os.name=='nt' else
            [compiler, '-std=c11', '-O2', '-Wall', '-Wextra', '-Werror', str(path), '-o', str(exe)])
    built = subprocess.run(args, cwd=tmp_path, env=env, capture_output=True, text=True, timeout=60)
    assert built.returncode==0, built.stdout+built.stderr
    result = subprocess.run([str(exe)], capture_output=True, text=True, timeout=10)
    assert result.returncode==0, result.stdout+result.stderr


def test_story_original_human_friendliness(tmp_path):
    from test_recomp_float_joins import compile_and_run, config, FunctionTranslator
    xbe=ROOT/'private/game/default.xbe'
    if not xbe.is_file():
        pytest.skip('Supported local US executable required')
    image=xbe.read_bytes()
    assert hashlib.sha256(image).hexdigest()=='3cfd001a84fc3e08175d6c4b2e42ebf49577a089b5d0bd87ac724f61a41816bc'
    previous=dict(vars(config))
    try:
        config.configure_from_xbe(str(xbe))
        functions={0xd6f00:dict(name='sub_000D6F00_gen',end=0xd6f51),
                   0xd00f0:dict(name='sub_000D00F0_gen',end=0xd015a)}
        translator=FunctionTranslator(image,functions)
        native={a:translator.translate_function(a,info) for a,info in functions.items()}
    finally:
        vars(config).update(previous)
    production=(ROOT/'src/network/pc_story_load.inc').read_text(encoding='utf-8')
    scope=production[production.index('static int story_human_team_scope('):production.index('/* Story D6F00')]
    scope=scope.replace('#endif','').replace('#ifdef _WIN32','')
    adapter=production[production.index('void pc_story_network_friendly('):production.index('static void story_human_teams_frame(void)\n{')]
    adapter=adapter[:adapter.rfind('#ifdef _WIN32')]
    source=(ROOT/'tests/network/story_friendly_original.c').read_text(encoding='utf-8')
    reticle=native[0xd00f0].replace('sub_000D6F00_gen','sub_000D6F00')
    source=source.replace('/* ORIGINAL_FRIENDLY */',native[0xd6f00]).replace('/* ORIGINAL_RETICLE */',reticle)
    source=source.replace('/* PRODUCTION_SCOPE */',scope).replace('/* PRODUCTION_FRIENDLY */',adapter)
    output=compile_and_run(tmp_path,source)
    assert 'PASS:' in output


def test_story_original_guest_health_fade(tmp_path):
    from test_recomp_float_joins import compile_and_run, config, FunctionTranslator
    xbe=ROOT/'private/game/default.xbe'
    if not xbe.is_file():
        pytest.skip('Supported local US executable required')
    image=xbe.read_bytes()
    assert hashlib.sha256(image).hexdigest()=='3cfd001a84fc3e08175d6c4b2e42ebf49577a089b5d0bd87ac724f61a41816bc'
    previous=dict(vars(config))
    try:
        config.configure_from_xbe(str(xbe))
        functions={0x12c830:dict(name='sub_0012C830',end=0x12c8c7),
                   0x13a2c0:dict(name='sub_0013A2C0',end=0x13a3fe)}
        translator=FunctionTranslator(image,functions)
        original='\n'.join(translator.translate_function(a,info) for a,info in functions.items())
        addresses=[0x475c78,0x475d10,0x4785e0]+[a+i*20 for a in (0x4e6d80,0x4e6f28) for i in range(20)]
        constants='\n'.join(f'MEM32(0x{a:x})=0x{struct.unpack_from("<I",image,config.va_to_file_offset(a))[0]:08x}u;' for a in addresses)
    finally:
        vars(config).update(previous)
    source=(ROOT/'tests/network/story_hud_original.c').read_text(encoding='utf-8')
    source=source.replace('/* ORIGINAL_HUD */',original).replace('/* ORIGINAL_HUD_CONSTANTS */',constants)
    source=source.replace('/* PRODUCTION_HUD */',(ROOT/'src/network/pc_story_hud.inc').read_text(encoding='utf-8'))
    assert 'PASS:' in compile_and_run(tmp_path,source)


def test_story_original_guest_objective_notice(tmp_path):
    from test_recomp_float_joins import compile_and_run, config, FunctionTranslator
    xbe=ROOT/'private/game/default.xbe'
    if not xbe.is_file():
        pytest.skip('Supported local US executable required')
    image=xbe.read_bytes()
    assert hashlib.sha256(image).hexdigest()=='3cfd001a84fc3e08175d6c4b2e42ebf49577a089b5d0bd87ac724f61a41816bc'
    previous=dict(vars(config))
    try:
        config.configure_from_xbe(str(xbe))
        functions={0x227430:dict(name='sub_00227430',end=0x227497),
                   0xd1c90:dict(name='sub_000D1C90',end=0xd1caf),
                   0x148dc0:dict(name='sub_00148DC0',end=0x148ed2)}
        translator=FunctionTranslator(image,functions)
        prototypes='\n'.join(f'void {i["name"]}(void);' for i in functions.values())
        original=prototypes+'\n'+'\n'.join(translator.translate_function(a,info) for a,info in functions.items())
        constants='\n'.join(f'MEM32(0x{a:x})=0x{struct.unpack_from("<I",image,config.va_to_file_offset(a))[0]:08x}u;'
                            for a in (0x475d18,0x4760cc,0x47d5dc))
    finally:
        vars(config).update(previous)
    source=(ROOT/'tests/network/story_objective_original.c').read_text(encoding='utf-8')
    source=source.replace('/* ORIGINAL_OBJECTIVE */',original).replace('/* ORIGINAL_OBJECTIVE_CONSTANTS */',constants)
    source=source.replace('/* PRODUCTION_OBJECTIVE */',(ROOT/'src/network/pc_story_objectives.inc').read_text(encoding='utf-8'))
    assert 'PASS:' in compile_and_run(tmp_path,source)


def test_story_original_human_aim_start(tmp_path):
    from test_recomp_float_joins import compile_and_run, config, FunctionTranslator
    xbe=ROOT/'private/game/default.xbe'
    if not xbe.is_file():pytest.skip('Supported local US executable required')
    image=xbe.read_bytes()
    assert hashlib.sha256(image).hexdigest()=='3cfd001a84fc3e08175d6c4b2e42ebf49577a089b5d0bd87ac724f61a41816bc'
    previous=dict(vars(config))
    try:
        config.configure_from_xbe(str(xbe))
        functions={0xd19f0:dict(name='sub_000D19F0',end=0xd1b3a),
                   0x57550:dict(name='sub_00057550',end=0x57878),
                   0x57880:dict(name='sub_00057880',end=0x57a31)}
        translator=FunctionTranslator(image,functions)
        original='\n'.join(translator.translate_function(a,info) for a,info in functions.items())
        constants='\n'.join(f'MEM32(0x{a:x})=0x{struct.unpack_from("<I",image,config.va_to_file_offset(a))[0]:08x}u;'
                            for a in (0x475d0c,0x4785e4,0x475d1c,0x478628,0x478634,0x478630,
                                      0x4760ac,0x475d24,0x475c78,0x475cd4,0x47862c,0x475ce8,
                                      0x4782c4,0x475c88,0x475cac,0x478638,0x475c8c,0x475c84))
    finally:vars(config).update(previous)
    source=(ROOT/'tests/network/story_aim_original.c').read_text(encoding='utf-8')
    source=source.replace('/* ORIGINAL_AIM */',original).replace('/* ORIGINAL_CONSTANTS */',constants)
    source=source.replace('/* PRODUCTION_AIM */',(ROOT/'src/network/pc_story_aim.inc').read_text(encoding='utf-8'))
    assert 'PASS:' in compile_and_run(tmp_path,source)
