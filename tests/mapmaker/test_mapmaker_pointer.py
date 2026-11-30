"""Compile the MapMaker editor pointer prototype against fake guest memory on any host."""
import os
from pathlib import Path
import subprocess
import pytest

from native_compiler import native_compiler

ROOT = Path(__file__).resolve().parents[2]
ADAPTER = ROOT / 'src/interface/pc_mapmaker_pointer.inc'
POLICY = ROOT / 'src/interface/pc_mapmaker_pointer.h'

# Each mutation breaks one contract the fixture must detect.
MUTATIONS = {
    'cannot-disable': (ADAPTER, "mapmaker_pointer.enabled=!(v && v[0]=='0' && !v[1]);", 'mapmaker_pointer.enabled=1;'),
    'default-off': (ADAPTER, "mapmaker_pointer.enabled=!(v && v[0]=='0' && !v[1]);", "mapmaker_pointer.enabled=v && v[0]=='1' && !v[1];"),
    'any-scene': (ADAPTER, '(int32_t)WORD_AT(0x0079094Cu)==MAPMAKER_POINTER_SCENE &&', ''),
    'child-menu': (ADAPTER, ' && !WORD_AT(menu+0x170);', ';'),
    'still-mouse-overrides': (ADAPTER, 'if(moved || pressed) mapmaker_pointer_place(x,y);', 'mapmaker_pointer_place(x,y);'),
    'no-max-clamp': (ADAPTER, 'if(px>FLOAT_AT(b+0x50)) {', 'if(0) {'),
    'wrong-player': (ADAPTER, 'b=MAPMAKER_POINTER_BLOCK+player*MAPMAKER_POINTER_STRIDE;', 'b=MAPMAKER_POINTER_BLOCK;'),
    'held-click-leaks': (POLICY, 'if (active != s->active) s->blocked = left_down;', ''),
    'row-carries-to-editor': (POLICY, '(s->row && !active && left_down)', '(s->row && left_down)'),
    'row-latch-sticks': (POLICY, 'if (!left_down) s->blocked = s->row = 0;', 'if (!left_down) s->blocked = 0;'),
    'escape-still-start': (POLICY, 'if (key == ESCAPE) return escape_back ? 0 : down;', ''),
    'escape-not-latched': (POLICY, 'if (escape_down && !s->was) s->back = !!menu_open;', 's->back = !!menu_open;'),
    'escape-back-on-screen': (POLICY, 'if (escape_down && !s->was) s->back = !!menu_open;', 'if (escape_down && !s->was) s->back = 1;'),
    'escape-not-back': (POLICY, 'if (key == cancel_key) return down || escape_back;', 'if (key == cancel_key) return down;'),
    'wasd-still-moves': (POLICY, 'for (int i = 0; i < 4; i++) if (move[i] && key == move[i]) return 0;', ''),
    'no-toolbar-alias': (POLICY, 'return key == LEFT ? move[2] : key == RIGHT ? move[3] : 0;', 'return 0;'),
    'escape-everywhere': (POLICY, 'if (!editor || !cancel_key', 'if (!cancel_key'),
    'pan-any-state': (ADAPTER, '(WORD_AT(editor+0x25c)&0x0C044088u) ||', ''),
    'edge-pan-unclamped-left': (ADAPTER, 'fmaxf(-1.f,fminf(1.f,ex))*MAPMAKER_EDGE_SPEED', 'fminf(1.f,ex)*MAPMAKER_EDGE_SPEED'),
    'pan-no-clamp':(ADAPTER, 'c=left+w*.5f; if(c<0) left-=c; else if(c>MAPMAKER_GRID) left-=c-MAPMAKER_GRID;', ''),
    'pan-grid-fixed-40': (ADAPTER, '#define MAPMAKER_GRID mapmaker_pointer_grid()', '#define MAPMAKER_GRID 40.f'),
    'pan-grid-unchecked': (ADAPTER, 'return g>=40.f && g<=127.f?g:40.f;', 'return g>0.f?g:40.f;'),
    'pan-in-menus': (ADAPTER, 'if(root) mapmaker_pointer_navigate(', 'if(1) mapmaker_pointer_navigate('),
    'no-scroll-clamp': (ADAPTER, 'if(target>last) target=last;', ''),
    'arrow-no-repeat-delay': (ADAPTER, 'if(now<mapmaker_pointer.grab_next) return;', ''),
    'thumb-ignores-grab': (ADAPTER, '(y-mapmaker_pointer.grab-s.track0)/(s.track1-s.track0)*s.content);', '(y-s.track0)/(s.track1-s.track0)*s.content);'),
    'scroll-any-scene': (ADAPTER, 'if(!mapmaker_pointer_enabled() || !mapmaker_pointer_scene(menu)) return 0;\n    ok=', 'if(!mapmaker_pointer_enabled()) return 0;\n    ok='),
    'rotate-lost': (ADAPTER, 'else WORD_AT(menu+0xc4)|=0x20u; /* as the shared hook', 'else (void)0; /* as the shared hook'),
    'drag-rotates': (ADAPTER, 'if(mapmaker_pointer.right_travel<MAPMAKER_RIGHT_CLICK && guest_writable(menu,0x23c))', 'if(guest_writable(menu,0x23c))'),
    'parent-any-menu': (ADAPTER, ' || WORD_AT(parent+0x170)!=menu) return 0;', ') return 0;'),
    'parent-disabled-rows': (ADAPTER, "if((type==4 || type==7 || type==8) && !(flags&5) &&\n           x>=FLOAT_AT(item+0x78) && x<FLOAT_AT(item+0x80) &&\n           y>=FLOAT_AT(item+0x7c) && y<FLOAT_AT(item+0x84)) {\n            if(WORD_AT(parent", "if((type==4 || type==7 || type==8) &&\n           x>=FLOAT_AT(item+0x78) && x<FLOAT_AT(item+0x80) &&\n           y>=FLOAT_AT(item+0x7c) && y<FLOAT_AT(item+0x84)) {\n            if(WORD_AT(parent"),
    'trigger-everywhere': (POLICY, 'if (!editor || !trigger_key || key != trigger_key) return down;', 'if (!trigger_key || key != trigger_key) return down;'),
    'panel-any-menu': (ADAPTER, 'if(WORD_AT(menu+4)==0x0052E9D8u || WORD_AT(menu+4)==0x0052E9E8u) {', 'if(1) {'),
    'panel-no-a': (ADAPTER, '                pc_controls_mapmaker_row_press();\n                return item;\n            }\n    }', '                return item;\n            }\n    }'),
    'wheel-scroll-down-is-up': (ADAPTER, 'FLOAT_AT(menu+0x88)-(float)notches*3.f', 'FLOAT_AT(menu+0x88)+(float)notches*3.f'),
    'wheel-zoom-in-menus': (ADAPTER, 'if(mapmaker_pointer_context(menu)) { pc_controls_mapmaker_zoom(notches);return 1; }', 'pc_controls_mapmaker_zoom(notches);'),
    'zoom-no-cap': (POLICY, 'if (z->until > now + 1000u) z->until = now + 1000u;', ''),
    'zoom-no-reset': (POLICY, 'if (dir != z->dir || now >= z->until) { z->dir = dir; z->until = now; }', 'z->dir = dir; if (now >= z->until) z->until = now;'),
    'right-never-clears': (ADAPTER, 'if(mapmaker_pointer_right_clears()) pc_controls_mapmaker_pulse(PC_MAPMAKER_PULSE_Y);\n            else ', ''),
    'right-clears-held': (ADAPTER, '!WORD_AT(editor+0x2f7c) && ', ''),
    'row-any-scene': (ADAPTER, '(int32_t)WORD_AT(0x0079094Cu)!=MAPMAKER_POINTER_SCENE) return 0;', '0) return 0;'),
    'lighting-back-late': (ADAPTER, 'if(d!=0x0052DFF0u && d!=', 'if(d!='),
    'tick-back-any-list': (ADAPTER, '    if(d!=0x0052DFF0u && d!=0x0052E000u && d!=0x0052E020u && d!=0x0052E030u && d!=0x0052E040u) return 0;\n', ''),
    'tick-back-on-screen': (ADAPTER, ' || mapmaker_pointer_context(menu)) return 0;\n    d=', ') return 0;\n    d='),
    'tick-back-any-scene': (ADAPTER, 'if(!mapmaker_pointer_enabled() || !mapmaker_pointer_scene(menu) || mapmaker_pointer_context(menu)) return 0;\n    d=', 'if(!mapmaker_pointer_enabled() || mapmaker_pointer_context(menu)) return 0;\n    d='),
    'tick-back-no-bit': (ADAPTER, '    WORD_AT(menu+0xc4)|=0x20u;\n    return 1;\n}', '    return 1;\n}'),
}


def build(tmp_path, mutation):
    compiler, env = native_compiler(tmp_path)
    if mutation != 'fixed':
        path, old, new = MUTATIONS[mutation]
        text = path.read_text(encoding='utf-8')
        assert old in text
        # Keep the fault observable at runtime under fatal native warnings.
        # Removing behavior can otherwise leave only an unused local/helper.
        uses = {
            'cannot-disable': '(void)v;',
            'still-mouse-overrides': '(void)moved;(void)pressed;',
            'escape-back-on-screen': '(void)menu_open;',
            'wasd-still-moves': '(void)move;',
            'no-toolbar-alias': '(void)key;(void)move;',
            'escape-everywhere': '(void)editor;',
            'no-scroll-clamp': '(void)last;',
            'parent-disabled-rows': '(void)flags;',
            'trigger-everywhere': '(void)editor;',
            'tick-back-any-list': '(void)d;',
        }
        if mutation == 'pan-grid-fixed-40':
            new = '#define MAPMAKER_GRID (mapmaker_pointer_grid(),40.f)'
        elif mutation == 'right-never-clears':
            new = 'if(0 && mapmaker_pointer_right_clears()) pc_controls_mapmaker_pulse(PC_MAPMAKER_PULSE_Y);\n            else '
        else:
            new = uses.get(mutation, '') + new
        (tmp_path / path.name).write_text(text.replace(old, new), encoding='utf-8')
    exe = tmp_path / ('pointer.exe' if os.name == 'nt' else 'pointer')
    source = ROOT / 'tests/mapmaker/mapmaker_pointer.c'
    if os.name == 'nt':
        args = [compiler, '/nologo', '/std:c11', '/O2', '/W4', '/wd4996',
                '/I' + str(tmp_path), '/I' + str(ROOT / 'src'), str(source), '/Fe:' + str(exe)]
    else:
        args = [compiler, '-std=c11', '-O2', '-Wall', '-Wextra', '-Werror', '-D_POSIX_C_SOURCE=200809L',
                '-I' + str(tmp_path), '-I' + str(ROOT / 'src'), str(source), '-o', str(exe), '-lm']
    result = subprocess.run(args, cwd=tmp_path, env=env, capture_output=True, text=True, timeout=60)
    assert result.returncode == 0, result.stdout + result.stderr
    return exe


@pytest.mark.parametrize('mutation', ['fixed', *MUTATIONS])
def test_mapmaker_pointer(tmp_path, mutation):
    exe = build(tmp_path, mutation)
    env = {k: v for k, v in os.environ.items() if k != 'TSFP_MAPMAKER_POINTER'}
    result = subprocess.run([str(exe)], env=env, capture_output=True, text=True, timeout=60)
    if mutation == 'fixed':
        assert result.returncode == 0, result.stdout + result.stderr
        assert 'mapmaker pointer ok' in result.stdout
    else:
        assert result.returncode != 0, f'{mutation} was not detected'


def test_pointer_wiring():
    guest = (ROOT / 'src/interface/pc_menu_mouse_guest.inc').read_text(encoding='utf-8')
    assert '#include "pc_mapmaker_pointer.inc"' in guest
    # After the original stick update, before any early return of the menu hook.
    hook = guest.split('void pc_display_menu_mouse_input(void (*original)(void))', 1)[1]
    assert hook.index('original();') < hook.index('mapmaker_pointer_input(menu);') < hook.index('return;')
    # Editor rows get a real A press instead of the menu-engine confirm.
    confirm = guest.split('void pc_display_menu_mouse(void (*original)(void))', 1)[1]
    gate = confirm.index('if(!mapmaker_pointer_row_click()) {')
    assert gate < confirm.index('menu_mouse_press(menu_mouse_dispatch,0x80u);') < confirm.index('WORD_AT(menu+0xc4)|=0x100010u;')
    assert 'if(!hit && (actions&2) && !mapmaker_pointer_parent_press(menu,x,y))\n        mapmaker_pointer_scroll_press(menu,x,y);' in confirm
    assert 'switch_press' not in guest  # toolbar clicks with a list open do nothing
    # Both wheel samples (dispatch and layout fallback) go to the editor first.
    assert guest.count('.wheel && mapmaker_pointer_wheel(menu,') == 2
    assert '(actions&4) && !(mapmaker_pointer_enabled() && mapmaker_pointer_context(menu))' in confirm
    # Lighting list Back: after the input read, before the tick; the late hook skips it.
    early = guest.split('void pc_display_menu_mouse_input(void (*original)(void))', 1)[1]
    back = 'if((s->actions&4) && mapmaker_pointer_tick_back(menu)) s->actions&=~4u;'
    assert early.index('s->sampled=1;') < early.index(back) < early.index('if(!(s->actions&2))')
    for host in ('src/input/pc_controls.c', 'src/native/input_sdl.c'):
        text = (ROOT / host).read_text(encoding='utf-8')
        assert 'void pc_controls_mapmaker_pointer(int active)' in text
        assert 'pc_mapmaker_row_press(&mapmaker_click);' in text
        assert 'void pc_controls_mapmaker_editor(int active)' in text
        click = text.split('int pc_controls_terminal_click(void)', 1)[1].split('return down;', 1)[0]
        assert 'pc_mapmaker_click(&mapmaker_click,' in click


def test_escape_wiring():
    controls = (ROOT / 'src/input/pc_controls.c').read_text(encoding='utf-8')
    key = controls.split('int pc_controls_key_down(int key)', 1)[1].split('return down;', 1)[0]
    # Applied before typing and focus checks, so text entry still wins.
    assert key.index('down=pc_mapmaker_key(') < key.index('if(text_input.owner && pc_text_key')
    assert '!mapmaker_pointer_active));' in key  # menu open = editor screen does not own the pointer
    # B is the runtime's second control ("b"); the prompt table follows that order.
    bindings = (ROOT / 'src/input/pc_bindings.inc').read_text(encoding='utf-8')
    assert '"Interact / confirm (A)", "Melee / back (B)"' in bindings
    assert 'back = keys[1];' in controls  # B closes editor menus


def test_editor_keys_wiring():
    controls = (ROOT / 'src/input/pc_controls.c').read_text(encoding='utf-8')
    key = controls.split('int pc_controls_key_down(int key)', 1)[1].split('return down;', 1)[0]
    # WASD is not the D-pad in the editor; T applies after the mouse-button blocks.
    assert 'down=pc_mapmaker_move_key(1,key,mapmaker_move_keys,down);' in key
    assert 'move[i] = keys[14 + i];' in controls  # Move forward..Strafe right
    assert key.index("(key==VK_RBUTTON && (menu_mode") < key.index('down=pc_mapmaker_trigger_key(')
    assert 'trigger = keys[9];' in controls  # "Fire" is the runtime's rtrigger
    bindings = (ROOT / 'src/input/pc_bindings.inc').read_text(encoding='utf-8')
    assert '"Objectives / Back",\n    "Throw grenade", "Fire"' in bindings
