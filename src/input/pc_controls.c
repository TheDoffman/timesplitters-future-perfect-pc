#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include "pc_controls.h"
#include "pc_crash.h"
#include "pc_discord.h"
#include "pc_input.h"
#include "pc_text_input.h"
#include "pc_camera.h"
#include "pc_reload_guest.h"
#include "pc_mounted.h"
#include "pc_terminal.h"
#include "pc_scope_wheel.h"
#include "pc_mapmaker_pointer.h"
#include "pc_native_rate.h"
#include "pc_settings.h"
#include "pc_developer.h"
#include "pc_prompts.h"
#include "texture_mode.h"
#include "pc_window_theme.h"
#include "pc_menu_theme.h"
#include "pc_mouse_capture.h"
#include <shlobj.h>
#include "pc_storage.h"
#pragma comment(lib,"shell32.lib")
#pragma comment(lib,"ole32.lib")
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static SRWLOCK lock = SRWLOCK_INIT;
static PcInput input;
static unsigned char developer_blocked[256];
void pc_controls_developer_release(void) {
    AcquireSRWLockExclusive(&lock);
    memcpy(developer_blocked,input.keys,sizeof developer_blocked);
    pc_reload_reset(&input.reload);input.dx=input.dy=0;
    ReleaseSRWLockExclusive(&lock);
}
static HWND window_handle;
#define PC_DEVELOPER_DEBUG_MESSAGE (WM_APP+0x188)
void pc_controls_developer_debug_action(int open_folder) {
    if(window_handle)PostMessage(window_handle,PC_DEVELOPER_DEBUG_MESSAGE,open_folder,0);
}
float pc_controls_developer_ui_scale(void) {return window_handle?GetDpiForWindow(window_handle)/96.f:1.f;}
int pc_controls_developer_is_fullscreen(void) {
    return window_handle && !(GetWindowLongPtrW(window_handle,GWL_STYLE)&WS_OVERLAPPEDWINDOW);
}
void pc_controls_developer_fullscreen(void) {
    if(window_handle)PostMessage(window_handle,WM_COMMAND,PC_FULLSCREEN_COMMAND,0);
}
static int enabled = 1, want_capture = 1, replaying;
static float sensitivity = 0.10f;
static int invert_y;
static int wheel_remainder;
static unsigned long applied;
static volatile LONG editing;
static int menu_mode, menu_button_block;
static int mapmaker_pointer_active, mapmaker_editor, mapmaker_cancel_key, mapmaker_trigger_key;
static int mapmaker_zoom_up_key, mapmaker_zoom_down_key, mapmaker_move_keys[4], mapmaker_y_key;
static PcMapMakerZoom mapmaker_zoom;
static ULONGLONG mapmaker_pulse_until[1];
static PcMapMakerClick mapmaker_click;
static PcMapMakerEscape mapmaker_escape;
static PcTextInput text_input;
static PcScopeWheel scope_wheel; /* wheel zoom while player 1 is scoped */

void pc_controls_text_mode(uint32_t owner) {
    if(pc_developer_open())owner=0;
    AcquireSRWLockExclusive(&lock);
    if(text_input.owner!=owner) {
        pc_text_session(&text_input,owner);
        for(unsigned i=8;i<256;i++) if(pc_text_key(i)) input.keys[i]=0;
    }
    ReleaseSRWLockExclusive(&lock);
}
unsigned pc_controls_text_event(uint32_t owner) {
    AcquireSRWLockExclusive(&lock);
    unsigned event=text_input.owner==owner?pc_text_get(&text_input):0;
    ReleaseSRWLockExclusive(&lock);
    return event;
}
static int menu_wheel;
static ULONGLONG menu_wheel_at;
static int test_cursor_x=-1,test_cursor_y=-1;
#define PC_MENU_MOUSE_MESSAGE (WM_APP+0x186)
#define PC_MOUSE_CAPTURE_TIMER 0x7e31


static void capture(HWND window,int on);
#define PC_SAVE_FOLDER_MESSAGE (WM_APP+0x187)
static volatile LONG save_picker_state;
static char save_picker_path[4096];
int pc_storage_picker_start(void)
{
    if(!window_handle||InterlockedCompareExchange(&save_picker_state,1,0))return 0;
    if(!PostMessage(window_handle,PC_SAVE_FOLDER_MESSAGE,0,0)){InterlockedExchange(&save_picker_state,0);return 0;}
    return 1;
}
int pc_storage_picker_poll(char *out,size_t capacity)
{
    LONG state=InterlockedCompareExchange(&save_picker_state,0,0);
    if(state<2)return 0;
    if(state==2)snprintf(out,capacity,"%s",save_picker_path);
    InterlockedExchange(&save_picker_state,0);return state==2?1:-1;
}
static void choose_save_folder(HWND window)
{
    if(InterlockedCompareExchange(&editing,1,0)){InterlockedExchange(&save_picker_state,3);return;}
    capture(window,0);pc_crash_inhibit(1);
    HRESULT initialized=CoInitializeEx(NULL,COINIT_APARTMENTTHREADED);
    BROWSEINFOW info={0};WCHAR path[MAX_PATH];
    info.hwndOwner=window;info.lpszTitle=L"Choose an empty folder or your existing TimeSplitters saves. Existing files stay where they are.";
    info.ulFlags=BIF_RETURNONLYFSDIRS|BIF_NEWDIALOGSTYLE;
    PIDLIST_ABSOLUTE item=SHBrowseForFolderW(&info);int accepted=0;
    if(item){if(SHGetPathFromIDListW(item,path))accepted=WideCharToMultiByte(CP_UTF8,0,path,-1,save_picker_path,sizeof save_picker_path,NULL,NULL)>0;CoTaskMemFree(item);}
    if(SUCCEEDED(initialized))CoUninitialize();
    pc_crash_inhibit(0);InterlockedExchange(&editing,0);
    AcquireSRWLockExclusive(&lock);pc_input_focus(&input,GetForegroundWindow()==window);ReleaseSRWLockExclusive(&lock);
    capture(window,want_capture);fprintf(stderr,"[SAVE-FOLDER] desktop picker %s\n",accepted?"selected":"cancelled");InterlockedExchange(&save_picker_state,accepted?2:3);
}

/* Deterministic integration tests use the same key/motion model as the
   window messages. No desktop keyboard or mouse events are synthesized. */
static struct Replay { unsigned long at; char type[12]; int a, b; } replay[256];
static int replay_count, replay_next;
static ULONGLONG replay_started;
/* Opt-in integration harness: hold a key until an atomic state-file update.
   Unlike timed startup replays this survives loading stalls and allows two
   background game processes to be driven without desktop focus changes. */
static const char *test_state_path;
static ULONGLONG test_state_checked;
static unsigned test_state_key;
static unsigned test_state_motion;

/* Caller holds lock. Raw input is the only wheel event source, avoiding a
 * duplicate step from Windows' corresponding WM_MOUSEWHEEL message. */
static void wheel_input(int steps)
{
    if(menu_mode) {
        if(!input.focused || InterlockedCompareExchange(&editing,0,0) ||
           (!replaying && GetForegroundWindow()!=window_handle)) return;
        menu_wheel+=steps>8?8:steps<-8?-8:steps;
        if(menu_wheel>8) menu_wheel=8;
        if(menu_wheel<-8) menu_wheel=-8;
        menu_wheel_at=GetTickCount64();
        if(steps)pc_settings_capture_key(steps>0?0x86:0x87);
    } else if(input.focused && input.captured) {
        /* In a zoomable scope, notches bound to weapon switching zoom instead. */
        pc_input_wheel(&input,pc_scope_wheel_input(&scope_wheel,steps,GetTickCount64()));
    }
}

static void replay_tick(void)
{
    ULONGLONG now = GetTickCount64();
    if (!replaying) return;
    if(test_state_path && now-test_state_checked>=16) {
        FILE *state; unsigned key=0,motion=0; int down=0,dx=0,dy=0,fields=0;
        test_state_checked=now;
        state=fopen(test_state_path,"r");
        if(state) {
            char line[128];
            if(fgets(line,sizeof line,state)) {
                fields=sscanf(line,"%u %d %u %d %d",&key,&down,&motion,&dx,&dy);
                /* Four fields describe an absolute menu cursor; five describe
                   a sequenced gameplay motion. Do not interpret one as both. */
                if(fields==4) {
                    int x=-1,y=-1;
                    if(sscanf(line,"%u %d %d %d",&key,&down,&x,&y)==4) {
                        test_cursor_x=x;test_cursor_y=y;
                    }
                }
            }
            if(fields<2 || key>=256) {key=0;down=0;}
            fclose(state);
        }
        if(test_state_key!=key || !down) pc_input_key_at(&input,test_state_key,0,GetTickCount64());
        test_state_key=key;
        pc_input_key_at(&input,key,down!=0,GetTickCount64());
        /* Optional sequence + raw counts allow a bounded test to aim after
           loading. Apply a motion update once, regardless of polling rate. */
        if(fields==5 && motion!=test_state_motion) {
            test_state_motion=motion;pc_input_motion(&input,dx,dy,now);
        }
    }
    if (!replay_started) replay_started = now;
    while (replay_next < replay_count && now - replay_started >= replay[replay_next].at) {
        struct Replay *r = &replay[replay_next++];
        if (!strcmp(r->type, "key")) pc_input_key_at(&input, (unsigned)r->a, r->b,GetTickCount64());
        else if (!strcmp(r->type, "cursor")) { test_cursor_x=r->a; test_cursor_y=r->b; }
        else if (!strcmp(r->type, "mouse")) pc_input_motion(&input, r->a, r->b, now);
        else if (!strcmp(r->type, "wheel")) wheel_input(r->a);
        fprintf(stderr, "[PC-INPUT-TEST] %lu %s %d %d\n", r->at, r->type, r->a, r->b);
    }
}

/* Window thread only: it owns cursor confinement and visibility. */
static void capture(HWND window, int on)
{
    AcquireSRWLockExclusive(&lock);
    pc_input_capture(&input, enabled && on && !menu_mode);
    pc_scope_wheel_reset(&scope_wheel);
    wheel_remainder = 0;
    menu_wheel = 0;
    /* Replays need the same logical capture/motion state, without confining
     * the desktop cursor or hiding it during an automated background run. */
    on = input.captured && !replaying;
    ReleaseSRWLockExclusive(&lock);
    if (on) { clip_to_window(window); SetCursor(NULL); }
    else { ClipCursor(NULL); SetCursor(LoadCursor(NULL, IDC_ARROW)); }
}

void pc_controls_attach(HWND window)
{
    const char *v;
    FILE *f;
    RAWINPUTDEVICE mouse = { 0x01, 0x02, 0, NULL };
    window_handle = window;
    pc_window_theme_apply(window);
    v = getenv("RECOMP_PC_MOUSE");
    enabled = !v || strcmp(v, "0");
    v = getenv("RECOMP_MOUSE_SENSITIVITY");
    if (v) {
        char *end;
        double x = strtod(v, &end);
        if (end != v && !*end && isfinite(x) && x >= 0.001 && x <= 10) sensitivity = (float)x;
    }
    v = getenv("RECOMP_MOUSE_INVERT_Y");
    invert_y = v && !strcmp(v, "1");
    mouse.hwndTarget = window;
    if (window && !RegisterRawInputDevices(&mouse, 1, sizeof mouse)) {
        fprintf(stderr, "[PC-INPUT] raw mouse registration failed: %lu\n", GetLastError());
        enabled = 0;
    }
    v = getenv("TSFP_PC_INPUT_REPLAY");
    if (v && (f = fopen(v, "r")) != NULL) {
        char line[160];
        while (replay_count < 256 && fgets(line, sizeof line, f)) {
            struct Replay *r = &replay[replay_count];
            if (sscanf(line, "%lu %11s %d %d", &r->at, r->type, &r->a, &r->b) == 4) replay_count++;
        }
        fclose(f);
        replaying = 1;
        pc_input_focus(&input, 1);
        pc_input_capture(&input, 1);
    }
    test_state_path=getenv("TSFP_PC_INPUT_STATE");
    if(test_state_path && *test_state_path) {
        replaying=1; pc_input_focus(&input,1); pc_input_capture(&input,1);
    } else test_state_path=NULL;
    fprintf(stderr, "[PC-INPUT] WASD/mouse controls ready; %.3f degrees/count, invert Y %s. Configured shortcut opens enabled Developer Tools; F2 opens settings; F10 switches Classic/4K textures; F12 opens Debug; Alt+Enter toggles fullscreen; Escape releases mouse.\n",
            sensitivity, invert_y ? "on" : "off");
    if (window) { pc_settings_attach(window); SetTimer(window, PC_MOUSE_CAPTURE_TIMER, 250, NULL); }
    pc_debug_init(window);
    pc_crash_window(window);
    pc_discord_start();
}

void pc_controls_get_mouse(double *value, int *on, int *inverted)
{
    AcquireSRWLockShared(&lock);
    *value = sensitivity; *on = enabled; *inverted = invert_y;
    ReleaseSRWLockShared(&lock);
}

void pc_controls_set_mouse(double value, int on, int inverted)
{
    AcquireSRWLockExclusive(&lock);
    sensitivity = (float)value; enabled = !!on; invert_y = !!inverted;
    pc_input_focus(&input, input.focused);
    wheel_remainder = 0;
    ReleaseSRWLockExclusive(&lock);
}

static void show_settings(HWND window, int debug)
{
    if (InterlockedCompareExchange(&editing, 1, 0)) return;
    capture(window, 0);
    pc_crash_inhibit(1);
    if (debug) pc_debug_show(window); else pc_settings_show(window);
    pc_crash_inhibit(0);
    AcquireSRWLockExclusive(&lock);
    pc_input_focus(&input, replaying || GetForegroundWindow() == window);
    if(replaying) pc_input_capture(&input,1);
    ReleaseSRWLockExclusive(&lock);
    InterlockedExchange(&editing, 0);
    if(!replaying) capture(window, want_capture);
}

static void toggle_fullscreen(HWND window)
{
    /* Use the runtime's existing Alt+Enter path on its window thread. */
    PostMessage(window, WM_SYSKEYDOWN, VK_RETURN, (LPARAM)1 << 29);
}

static void update_fullscreen_menu(HWND window)
{
    HMENU menu = GetSubMenu(GetMenu(window), 0);
    if (menu) CheckMenuItem(menu, PC_FULLSCREEN_COMMAND, MF_BYCOMMAND |
        ((GetWindowLongPtr(window, GWL_STYLE) & WS_CAPTION) ? MF_UNCHECKED : MF_CHECKED));
    if (menu) CheckMenuItem(menu, PC_TEXTURE_MODE_COMMAND, MF_BYCOMMAND |
        (tsfp_texture_is_4k() ? MF_CHECKED : MF_UNCHECKED));
}

int pc_controls_message(HWND window, UINT message, WPARAM wp, LPARAM lp, LRESULT *result)
{
    int captured, frontend;
    *result = 0;
    if (window != window_handle) return 0;
    if((message==WM_KEYDOWN || message==WM_SYSKEYDOWN) && !InterlockedCompareExchange(&editing,0,0) && pc_developer_shortcut_key((int)wp)) {
        if(!(lp&((LPARAM)1<<30)))pc_developer_toggle();return 1;
    }
    if((message==WM_KEYUP || message==WM_SYSKEYUP) && !InterlockedCompareExchange(&editing,0,0) && pc_developer_shortcut_key((int)wp))return 1;
    if(message==PC_SAVE_FOLDER_MESSAGE){choose_save_folder(window);return 1;}
    if (pc_menu_theme_message(window,message,wp,lp,result)) return 1;
    if (message == WM_SETTINGCHANGE || message == WM_THEMECHANGED) pc_window_theme_apply(window);
    if (message == WM_TIMER && wp == PC_DEBUG_TIMER) { pc_debug_poll(); return 1; }
    if (message == WM_TIMER && wp == PC_MOUSE_CAPTURE_TIMER) {
        AcquireSRWLockShared(&lock); captured = input.captured; ReleaseSRWLockShared(&lock);
        if (captured) restore_window_clip(window);
        return 1;
    }
    if (message == WM_DESTROY) { KillTimer(window, PC_MOUSE_CAPTURE_TIMER); pc_discord_stop(); pc_crash_window(NULL); pc_settings_detach(window); pc_debug_shutdown(); }
    if(message==PC_MENU_MOUSE_MESSAGE) {
        /* Escape temporarily releases capture to open Pause. Returning to
         * gameplay restores the capture preference without another click.
         * Focus loss still prevents capture and does not steal focus. */
        AcquireSRWLockShared(&lock); frontend=menu_mode; ReleaseSRWLockShared(&lock);
        if(wp && !frontend) want_capture=1;
        if(!replaying && !InterlockedCompareExchange(&editing,0,0)) capture(window,want_capture);
        return 1;
    }
    if(replaying) return 0;
    /* Binding capture owns key events before text/menu and host shortcuts. */
    if((message==WM_KEYDOWN || message==WM_SYSKEYDOWN ||
        message==WM_KEYUP || message==WM_SYSKEYUP) && pc_settings_capture_blocked()) {
        AcquireSRWLockExclusive(&lock);
        pc_input_key_at(&input,(unsigned)wp,message==WM_KEYDOWN || message==WM_SYSKEYDOWN,GetTickCount64());
        if(input.focused && (message==WM_KEYDOWN || message==WM_SYSKEYDOWN))pc_settings_capture_key((int)wp);
        ReleaseSRWLockExclusive(&lock);
        return 1;
    }
    if(message==WM_CHAR || message==WM_UNICHAR) {
        if(message==WM_UNICHAR && wp==0xffff) { *result=TRUE;return 1; }
        AcquireSRWLockExclusive(&lock);
        int typing=text_input.owner!=0;
        if(typing && input.focused) pc_text_character(&text_input,(unsigned)wp);
        ReleaseSRWLockExclusive(&lock);
        if(typing)return 1;
    }
    if((message==WM_KEYDOWN || message==WM_KEYUP) && pc_text_key((unsigned)wp)) {
        AcquireSRWLockExclusive(&lock);
        int typing=text_input.owner!=0;
        if(typing) {
            input.keys[wp]=0;
            if(message==WM_KEYDOWN && input.focused)
                pc_text_command(&text_input,(unsigned)wp,!!(lp&((LPARAM)1<<30)),!!(GetKeyState(VK_CONTROL)&0x8000));
        }
        ReleaseSRWLockExclusive(&lock);
        if(typing) { if(message==WM_KEYDOWN)pc_prompts_keyboard();return 1; }
    }
    switch (message) {
    case PC_DEVELOPER_DEBUG_MESSAGE:
        if(wp)pc_debug_open_logs(window);else pc_debug_clear();return 1;
    case WM_COMMAND:
        if (LOWORD(wp) == PC_TEXTURE_MODE_COMMAND) {
            tsfp_texture_toggle(); update_fullscreen_menu(window); return 1;
        }
        if (LOWORD(wp) == PC_MENU_BAR_COMMAND) {
            pc_settings_toggle_menu(window); update_fullscreen_menu(window); return 1;
        }
        if (LOWORD(wp) == PC_FULLSCREEN_COMMAND) { toggle_fullscreen(window); return 1; }
        if (LOWORD(wp) == PC_SETTINGS_COMMAND || LOWORD(wp) == PC_DEBUG_COMMAND) {
            show_settings(window, LOWORD(wp) == PC_DEBUG_COMMAND); return 1;
        }
        break;
    case WM_INITMENUPOPUP:
        update_fullscreen_menu(window);
        break;
    case WM_STYLECHANGED:
        if ((int)wp == GWL_STYLE) update_fullscreen_menu(window);
        break;
    case WM_ENTERMENULOOP:
        pc_crash_inhibit(1);
        capture(window, 0);
        break;
    case WM_EXITMENULOOP:
        pc_crash_inhibit(0);
        capture(window, want_capture);
        break;
    case WM_MOUSEACTIVATE:
        AcquireSRWLockShared(&lock); captured = input.captured; frontend=menu_mode; ReleaseSRWLockShared(&lock);
        if (!captured && enabled && !frontend) {
            want_capture = 1;
            *result = MA_ACTIVATEANDEAT; /* focus the game without an accidental shot */
            return 1;
        }
        break;
    case WM_ACTIVATEAPP:
        if (!wp) {
            capture(window, 0);
            AcquireSRWLockExclusive(&lock);
            pc_input_focus(&input, 0);
            memset(developer_blocked,0,sizeof developer_blocked);
            ReleaseSRWLockExclusive(&lock);
        } else if (GetForegroundWindow() == window) {
            AcquireSRWLockExclusive(&lock);
            pc_input_focus(&input, 1);
            ReleaseSRWLockExclusive(&lock);
            capture(window, want_capture);
        }
        break;
    case WM_SETFOCUS:
        AcquireSRWLockExclusive(&lock);
        pc_input_focus(&input, 1);
        ReleaseSRWLockExclusive(&lock);
        capture(window, want_capture);
        break;
    case WM_KILLFOCUS:
        capture(window, 0);
        AcquireSRWLockExclusive(&lock);
        pc_input_focus(&input, 0);
        memset(developer_blocked,0,sizeof developer_blocked);
        text_input.head=text_input.count=0;
        ReleaseSRWLockExclusive(&lock);
        break;
    case WM_CLOSE: case WM_DESTROY:
        capture(window, 0);
        break;
    case WM_MOVE: case WM_SIZE:
        AcquireSRWLockShared(&lock); captured = input.captured; ReleaseSRWLockShared(&lock);
        if (captured) clip_to_window(window);
        break;
    case WM_KEYDOWN: case WM_SYSKEYDOWN:
        pc_prompts_keyboard();
        if (wp == VK_F10) {
            if (!(lp & (1LL << 30))) {
                tsfp_texture_toggle(); update_fullscreen_menu(window);
            }
            return 1;
        }
        if (wp == VK_F2 || wp == VK_F12) {
            if (!(lp & (1LL << 30))) show_settings(window, wp == VK_F12);
            return 1;
        }
        if (wp == VK_F11) {
            /* Ctrl+F11 belongs to the renderer's diagnostic frame capture. */
            return 1;
        }
        if (message == WM_SYSKEYDOWN && wp == VK_RETURN && (lp & (1LL << 29))) break;
        if (wp == VK_ESCAPE && !(lp & (1LL << 30))) {
            want_capture = 0;
            capture(window, 0);
        }
        AcquireSRWLockExclusive(&lock);
        pc_input_key_at(&input, (unsigned)wp, 1,GetTickCount64());
        ReleaseSRWLockExclusive(&lock);
        break;
    case WM_KEYUP: case WM_SYSKEYUP:
        if (wp == VK_F2 || wp == VK_F12 || wp == VK_F11 || wp == VK_F10) return 1;
        AcquireSRWLockExclusive(&lock);
        pc_input_key_at(&input, (unsigned)wp, 0,GetTickCount64());
        if(wp<256)developer_blocked[wp]=0;
        ReleaseSRWLockExclusive(&lock);
        break;
    case WM_LBUTTONDOWN: case WM_RBUTTONDOWN: case WM_MBUTTONDOWN:
    case WM_LBUTTONUP: case WM_RBUTTONUP: case WM_MBUTTONUP: {
        unsigned key = message == WM_LBUTTONDOWN || message == WM_LBUTTONUP ? VK_LBUTTON :
                       message == WM_RBUTTONDOWN || message == WM_RBUTTONUP ? VK_RBUTTON : VK_MBUTTON;
        int down = message == WM_LBUTTONDOWN || message == WM_RBUTTONDOWN || message == WM_MBUTTONDOWN;
        if (down) pc_prompts_keyboard();
        AcquireSRWLockShared(&lock); captured = input.captured; frontend=menu_mode; ReleaseSRWLockShared(&lock);
        if (!captured && message == WM_LBUTTONDOWN && enabled && !frontend) {
            want_capture = 1;
            capture(window, 1); /* recapture click must not fire a weapon */
            return 1;
        }
        AcquireSRWLockExclusive(&lock);
        pc_input_key_at(&input, key, down && (captured || menu_mode),GetTickCount64());
        if(!down)developer_blocked[key]=0;
        if(down && input.focused)pc_settings_capture_key((int)key);
        ReleaseSRWLockExclusive(&lock);
        break;
    }
    case WM_XBUTTONDOWN: case WM_XBUTTONUP:
        if (message == WM_XBUTTONDOWN) pc_prompts_keyboard();
        AcquireSRWLockExclusive(&lock);
        pc_input_key_at(&input, HIWORD(wp) == XBUTTON1 ? VK_XBUTTON1 : VK_XBUTTON2,
                     message == WM_XBUTTONDOWN && (input.captured || menu_mode),GetTickCount64());
        if(message==WM_XBUTTONUP)developer_blocked[HIWORD(wp)==XBUTTON1?VK_XBUTTON1:VK_XBUTTON2]=0;
        if(message==WM_XBUTTONDOWN && input.focused)pc_settings_capture_key(HIWORD(wp)==XBUTTON1?VK_XBUTTON1:VK_XBUTTON2);
        ReleaseSRWLockExclusive(&lock);
        *result = TRUE;
        return 1;
    case WM_INPUT: {
        RAWINPUT raw;
        UINT bytes = sizeof raw;
        if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &raw, &bytes, sizeof raw.header) != (UINT)-1 &&
            raw.header.dwType == RIM_TYPEMOUSE) {
            if (GetForegroundWindow()==window &&
                (raw.data.mouse.usButtonFlags ||
                 (!(raw.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) &&
                  (abs(raw.data.mouse.lLastX)+abs(raw.data.mouse.lLastY)>=2))))
                pc_prompts_keyboard();
            AcquireSRWLockExclusive(&lock);
            if (!(raw.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE))
                pc_input_motion(&input, raw.data.mouse.lLastX, raw.data.mouse.lLastY, GetTickCount64());
            if (raw.data.mouse.usButtonFlags & RI_MOUSE_WHEEL) {
                int delta = (short)raw.data.mouse.usButtonData + wheel_remainder;
                wheel_input(delta / WHEEL_DELTA);
                wheel_remainder = delta % WHEEL_DELTA;
            }
            ReleaseSRWLockExclusive(&lock);
            AcquireSRWLockShared(&lock); captured = input.captured; ReleaseSRWLockShared(&lock);
            if (captured) restore_window_clip(window);
        }
        break; /* DefWindowProc must perform WM_INPUT cleanup */
    }
    case WM_SETCURSOR:
        AcquireSRWLockShared(&lock); captured = input.captured; frontend=menu_mode; ReleaseSRWLockShared(&lock);
        if (captured && LOWORD(lp) == HTCLIENT) { SetCursor(NULL); *result = TRUE; return 1; }
        if (frontend && LOWORD(lp) == HTCLIENT) {
            SetCursor(LoadCursor(NULL, IDC_ARROW)); *result = TRUE; return 1;
        }
        break;
    }
    return 0;
}

int pc_controls_weapon_slots_active(void)
{
    int active;
    AcquireSRWLockShared(&lock);
    active=!pc_developer_blocks_player() && !InterlockedCompareExchange(&editing,0,0) && !menu_mode && !text_input.owner &&
        input.focused && input.captured && (replaying || GetForegroundWindow()==window_handle);
    ReleaseSRWLockShared(&lock);
    return active;
}

void pc_controls_reload_sample(const unsigned char roles[256],int active,
                               int *reload,int *fire,int *secondary)
{
    AcquireSRWLockExclusive(&lock);
    replay_tick();
    active=active && !pc_developer_blocks_player() && !InterlockedCompareExchange(&editing,0,0) && !menu_mode && !text_input.owner &&
        input.focused && input.captured && (replaying || GetForegroundWindow()==window_handle);
    pc_reload_sample(&input.reload,roles,active,GetTickCount64(),reload,fire,secondary);
    pc_input_cockpit_fire(&input,active,GetTickCount64(),secondary);
    ReleaseSRWLockExclusive(&lock);
}

int pc_controls_accept_pad(void)
{
    return !pc_developer_open() && !pc_developer_blocks_player() && !replaying && !InterlockedCompareExchange(&editing,0,0) &&
           window_handle && GetForegroundWindow()==window_handle;
}

int pc_controls_developer_keys(unsigned char keys[256])
{
    AcquireSRWLockExclusive(&lock);
    replay_tick(); /* The overlay owns polling while guest input is suppressed. */
    int focused=input.focused && (replaying || GetForegroundWindow()==window_handle);
    memset(keys,0,256);
    if(focused) {
        for(unsigned i=1;i<256;i++) {
            int held=pc_input_down(&input,i,GetTickCount64());
            if(!held)developer_blocked[i]=0;
            keys[i]=(unsigned char)(held && (pc_developer_open() || !developer_blocked[i]));
        }
        if(menu_mode && GetTickCount64()-menu_wheel_at<250) {
            keys[0x86]|=menu_wheel>0;keys[0x87]|=menu_wheel<0;
        }
    }
    ReleaseSRWLockExclusive(&lock);return focused;
}

int pc_controls_binding_keys(unsigned char keys[256]) {
    if(pc_developer_open()){memset(keys,0,256);return 0;}
    return pc_controls_developer_keys(keys);
}
int pc_controls_key_down(int key)
{
    int down;
    if(pc_developer_open() || pc_developer_blocks_player())return 0;
    if (InterlockedCompareExchange(&editing, 0, 0)) return 0;
    AcquireSRWLockExclusive(&lock);
    replay_tick();
    down = pc_input_down(&input, (unsigned)key, GetTickCount64());
    if(key>0 && key<256 && developer_blocked[key])down=0;
    /* Custom menus may read D-pad edges instead of the WASD analogue stick. */
    if(menu_mode && mapmaker_editor) {
        /* MapMaker editor: the mouse moves the pointer, so the movement keys
         * no longer do; strafe left/right step the toolbar as the D-pad. */
        int alias;
        down=pc_mapmaker_move_key(1,key,mapmaker_move_keys,down);
        alias=pc_mapmaker_dpad_alias(1,key,mapmaker_move_keys);
        if(alias>0 && alias<256 && !developer_blocked[alias])
            down|=pc_input_down(&input,(unsigned)alias,GetTickCount64());
    } else if(menu_mode) {
        unsigned alias=pc_input_menu_alias((unsigned)key);
        if(alias && !developer_blocked[alias]) down|=pc_input_down(&input,alias,GetTickCount64());
    }
    /* A menu is open when the editor screen does not own the pointer. */
    down=pc_mapmaker_key(menu_mode && mapmaker_editor,key,mapmaker_cancel_key,down,
                         pc_mapmaker_escape_back(&mapmaker_escape,
                             pc_input_down(&input,VK_ESCAPE,GetTickCount64()),
                             !mapmaker_pointer_active));
    if(text_input.owner && pc_text_key((unsigned)key))down=0;
    down=down && (replaying || GetForegroundWindow()==window_handle);
    if(!input.keys[VK_LBUTTON]) menu_button_block &= ~1;
    if(!input.keys[VK_RBUTTON]) menu_button_block &= ~2;
    if((key==VK_LBUTTON && (menu_mode || (menu_button_block&1))) ||
       (key==VK_RBUTTON && (menu_mode || (menu_button_block&2)))) down=0;
    if (key == VK_LBUTTON && pc_input_terminal_suppresses_left(&input, input.keys[VK_LBUTTON])) down = 0;
    down=pc_mapmaker_trigger_key(menu_mode && mapmaker_editor,key,mapmaker_trigger_key,down,
                                 pc_input_down(&input,PC_MAPMAKER_FLOOR_UP_KEY,GetTickCount64()) &&
                                 (replaying || GetForegroundWindow()==window_handle));
    if(menu_mode && mapmaker_editor && mapmaker_y_key && key==mapmaker_y_key &&
       GetTickCount64()<mapmaker_pulse_until[PC_MAPMAKER_PULSE_Y] &&
       (replaying || GetForegroundWindow()==window_handle)) down=1;
    down=pc_mapmaker_zoom_key(&mapmaker_zoom,menu_mode && mapmaker_editor &&
                              (replaying || GetForegroundWindow()==window_handle),
                              key,mapmaker_zoom_up_key,mapmaker_zoom_down_key,down,GetTickCount64());
    /* Scoped: the weapon-switch wheel keys stay up and a notch holds zoom. */
    down=pc_scope_wheel_key(&scope_wheel,key,down,
                            !menu_mode && !text_input.owner && input.focused && input.captured &&
                            (replaying || GetForegroundWindow()==window_handle),GetTickCount64());
    ReleaseSRWLockExclusive(&lock);
    return down;
}

int pc_controls_in_menu(void) {AcquireSRWLockShared(&lock);int value=menu_mode;ReleaseSRWLockShared(&lock);return value;}

void pc_controls_menu_mode(int active)
{
    int changed;
    active=active || pc_developer_open();
    AcquireSRWLockExclusive(&lock);
    changed=menu_mode!=!!active;
    if(changed) {
        menu_button_block=(input.keys[VK_LBUTTON]?1:0)|(input.keys[VK_RBUTTON]?2:0);
        menu_mode=!!active;
        if(!menu_mode) mapmaker_pointer_active=mapmaker_editor=0;
        pc_scope_wheel_reset(&scope_wheel);
        pc_reload_reset(&input.reload);
        menu_wheel=0; wheel_remainder=0;
        input.dx=input.dy=0;
    }
    ReleaseSRWLockExclusive(&lock);
    if(changed && window_handle) PostMessage(window_handle,PC_MENU_MOUSE_MESSAGE,!active,0);
}

static PcMenuPointer menu_pointer(int consume)
{
    PcMenuPointer p={0};
    POINT point={0}; RECT client;
    AcquireSRWLockExclusive(&lock);
    if(consume) replay_tick();
    if(menu_mode && !InterlockedCompareExchange(&editing,0,0) &&
       (replaying || GetForegroundWindow()==window_handle) &&
       GetClientRect(window_handle,&client)) {
        p.width=(float)client.right; p.height=(float)client.bottom;
        if(replaying) { point.x=test_cursor_x; point.y=test_cursor_y; p.valid=point.x>=0 && point.y>=0; }
        else p.valid=GetCursorPos(&point) && ScreenToClient(window_handle,&point);
        p.x=(float)point.x; p.y=(float)point.y;
        p.valid=p.valid && p.x>=0 && p.y>=0 && p.x<p.width && p.y<p.height;
        p.left=input.keys[VK_LBUTTON]; p.right=input.keys[VK_RBUTTON];
        if(consume && p.valid && GetTickCount64()-menu_wheel_at<250) p.wheel=menu_wheel;
    }
    if(consume) menu_wheel=0;
    ReleaseSRWLockExclusive(&lock);
    if(pc_settings_capture_blocked()&&!pc_developer_open())p.valid=p.left=p.right=p.wheel=0;
    return p;
}

PcMenuPointer pc_controls_developer_pointer(void) {return menu_pointer(1);}
PcMenuPointer pc_controls_menu_pointer(void) {PcMenuPointer empty={0};return pc_developer_open()?empty:menu_pointer(1);}
/* Drawing must not consume wheel packets or advance the input replay. */
PcMenuPointer pc_controls_menu_hover_pointer(void) {PcMenuPointer empty={0};return pc_developer_open()?empty:menu_pointer(0);}

void pc_controls_mapmaker_pointer(int active)
{
    AcquireSRWLockExclusive(&lock);
    mapmaker_pointer_active = !!active;
    ReleaseSRWLockExclusive(&lock);
}

/* Called from the guest menu hook, never while the bindings are evaluated,
 * so reading the Back binding here cannot re-enter the bindings lock. */
void pc_controls_mapmaker_editor(int active)
{
    int keys[PC_ACTION_COUNT], back = 0, trigger = 0, white = 0, black = 0, move[4] = {0};
    if (active && pc_settings_prompt_keys(keys)) {
        /* "Melee / back (B)": editor menus close on B; Back is the 3D view. */
        back = keys[1];
        for (int i = 0; i < 4; i++) move[i] = keys[14 + i]; /* forward, backward, left, right */
        trigger = keys[9]; /* "Fire": right trigger, floor up in the editor */
        white = keys[5];   /* zoom (held), wheel up */
        black = keys[4];   /* zoom (held), wheel down */
    }
    AcquireSRWLockExclusive(&lock);
    mapmaker_editor = !!active;
    mapmaker_cancel_key = back;
    mapmaker_trigger_key = trigger;
    mapmaker_zoom_up_key = white;
    mapmaker_zoom_down_key = black;
    mapmaker_y_key = active ? keys[3] : 0; /* "Y action": clears the tile selection */
    memcpy(mapmaker_move_keys, move, sizeof mapmaker_move_keys);
    ReleaseSRWLockExclusive(&lock);
}

void pc_controls_mapmaker_pulse(int button)
{
    if (button != PC_MAPMAKER_PULSE_Y) return;
    AcquireSRWLockExclusive(&lock);
    mapmaker_pulse_until[button] = GetTickCount64() + PC_MAPMAKER_PULSE_MS;
    ReleaseSRWLockExclusive(&lock);
}

/* Polled from the guest meter input (pc_mapmaker_restable.inc), which checks
 * for the editor screen itself; never while the bindings are evaluated. */
int pc_controls_mapmaker_table_key(void)
{
    int bound[PC_ACTION_COUNT][PC_BINDING_SLOTS], have, down;
    if (InterlockedCompareExchange(&editing, 0, 0)) return 0;
    have = pc_settings_bound_keys(bound);
    AcquireSRWLockExclusive(&lock);
    down = !text_input.owner && (replaying || GetForegroundWindow() == window_handle) &&
           pc_input_down(&input, PC_MAPMAKER_TABLE_KEY, GetTickCount64());
    ReleaseSRWLockExclusive(&lock);
    return pc_mapmaker_table_key(down, have ? &bound[0][0] : NULL, PC_ACTION_COUNT * PC_BINDING_SLOTS);
}

void pc_controls_mapmaker_zoom(int notches)
{
    AcquireSRWLockExclusive(&lock);
    pc_mapmaker_zoom_add(&mapmaker_zoom, notches, GetTickCount64());
    ReleaseSRWLockExclusive(&lock);
}

int pc_controls_mapmaker_editor_active(void)
{
    int active;
    AcquireSRWLockShared(&lock);
    active = menu_mode && mapmaker_editor && mapmaker_trigger_key;
    ReleaseSRWLockShared(&lock);
    return active;
}

void pc_controls_mapmaker_row_press(void)
{
    AcquireSRWLockExclusive(&lock);
    pc_mapmaker_row_press(&mapmaker_click);
    ReleaseSRWLockExclusive(&lock);
}

int pc_controls_terminal_click(void)
{
    int down, mapmaker;
    if(pc_developer_open())return 0;
    if (InterlockedCompareExchange(&editing, 0, 0)) return 0;
    AcquireSRWLockExclusive(&lock);
    replay_tick();
    /* Always evaluated so its held-button block tracks every poll. */
    mapmaker = pc_mapmaker_click(&mapmaker_click, menu_mode && mapmaker_pointer_active,
                                 input.keys[VK_LBUTTON]);
    down = (replaying || GetForegroundWindow() == window_handle) &&
           (pc_input_terminal_click(&input, input.keys[VK_LBUTTON]) || mapmaker);
    ReleaseSRWLockExclusive(&lock);
    return down;
}

void pc_controls_apply_mouse(uint32_t player, uint32_t fov_object, ptrdiff_t memory_offset)
{
    float *yaw, *pitch, fov, old_yaw, old_pitch;
    int changed, terminal, bound[PC_ACTION_COUNT][PC_BINDING_SLOTS], have_bound, scope;
    if (InterlockedCompareExchange(&editing, 0, 0)) return;
    /* Read bindings and guest scope state before taking the controls lock. */
    have_bound = pc_settings_bound_keys(bound);
    scope = pc_scope_view(player, fov_object, memory_offset);
    AcquireSRWLockExclusive(&lock);
    pc_scope_wheel_bindings(&scope_wheel, have_bound ? (const int (*)[PC_BINDING_SLOTS])bound : NULL);
    pc_scope_wheel_state(&scope_wheel, scope, GetTickCount64());
    replay_tick();
    if (!(replaying || GetForegroundWindow() == window_handle)) {
        ReleaseSRWLockExclusive(&lock);
        return;
    }
    /* No guest callbacks run before this local mapping snapshot expires. */
    PcGuestRegion region=pc_camera_mouse_region(player,fov_object,memory_offset);
    if (player && !pc_camera_mouse_primary_in_region(player,memory_offset,&region)) {
        ReleaseSRWLockExclusive(&lock);
        return;
    }
    if(!pc_settings_keyboard_player()) {
        input.dx=input.dy=0;input.cockpit_active=0;
        ReleaseSRWLockExclusive(&lock);return;
    }
    pc_reload_guest_context(&input.reload,player,memory_offset,GetTickCount64(),&region);
    if(pc_developer_mouse(&input,GetTickCount64(),sensitivity,invert_y,1.f)) {
        ReleaseSRWLockExclusive(&lock);return;
    }
    terminal = pc_terminal_mouse_in_region(&input, GetTickCount64(), sensitivity, player, memory_offset, pc_native_rate()!=0,&region);
    pc_input_terminal_context(&input, terminal >= 0, input.keys[VK_LBUTTON]);
    int mech_before = input.mech_status, mech_after;
    if (terminal >= 0 || pc_mounted_mouse_in_region(&input, GetTickCount64(), sensitivity, invert_y,
            player, fov_object, memory_offset, pc_native_rate()!=0,&region) >= 0 || !pc_camera_fields_in_region(player,fov_object,memory_offset,&yaw,&pitch,&fov,&region)) {
        mech_after = input.mech_status;
        ReleaseSRWLockExclusive(&lock);
        /* Name the first Battle Mech outcome after each change (bounded). */
        static unsigned mech_logs;
        if (mech_after != mech_before && mech_after != PC_MECH_NONE && mech_logs < 16) {
            mech_logs++;
            fprintf(stderr, "[PC-MOUSE] Battle Mech: %s\n", pc_mech_status_text(mech_after));
        }
        return;
    }
    old_yaw = *yaw; old_pitch = *pitch;
    changed = pc_input_look(&input, GetTickCount64(), sensitivity, invert_y,
                            fov < 55 ? fov / 55 : 1, yaw, pitch);
    ReleaseSRWLockExclusive(&lock);
    if (changed && applied++ < 12)
        fprintf(stderr, "[PC-MOUSE] yaw %.3f -> %.3f, pitch %.3f -> %.3f, fov %.3f\n",
                old_yaw, *yaw, old_pitch, *pitch, fov);
}
