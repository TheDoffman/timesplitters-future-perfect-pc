"""Bounded Story lobby precondition, or explicit experimental --load-probe.

Uses the production Story entry and companion on disposable Test Lab copies,
one loopback directory, and independent bridge ports/settings/logs. Review the
two pair-wait.png captures as well as the numeric roster/role evidence. Only
--load-probe sends GO and movement; its success still requires visual review and
does not certify Story scripts/NPC authority or the complete feature checklist.
"""
import hashlib
import argparse
import json
import math
import os
import re
import shutil
from pathlib import Path
import subprocess
import sys
import time
import zipfile

ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'tools'))
from project_paths import configure
configure()
from story_coop_local import LocalTestDirectory, verify_build
from online_client import Client


def read_json(path,default=None):
    try:return json.loads(path.read_text(encoding='utf-8'))
    except (OSError,ValueError):return default


def owned_player_slot(state):
    """Admission order, rather than process launch order, owns the human slot."""
    owned=[actor['slot'] for actor in state['actors'] if actor.get('local_port')==0]
    assert len(owned)==1,('Expected exactly one owned input context',owned)
    return owned[0]


def npc_health_agrees(host,peer):
    """Retired bodies and nonpositive health are equivalent only after death."""
    if host is not None and not math.isfinite(host):return False
    if peer is not None and not math.isfinite(peer):return False
    if host is None or host<=0:return peer is None or peer<=0
    return peer is not None and abs(peer-host)<=.05


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--load-probe',action='store_true',help='Opt-in experimental Story start and movement check')
    parser.add_argument('--lobby-controls',action='store_true',help='Select mission/difficulty, verify guest settings and own Progress before loading')
    parser.add_argument('--mission',type=int,choices=range(13),default=0,help='Story mission index; 0 is Time to Split')
    parser.add_argument('--difficulty',type=int,choices=range(3),default=1,help='0 Easy, 1 Normal, 2 Hard')
    parser.add_argument('--lobby-only',action='store_true',help='Stop after changed lobby controls; no GO/load/movement')
    parser.add_argument('--menu-navigation-probe',action='store_true',help='With --lobby-only, capture difficulty Back, lobby exit, host-loss browser return and native network chooser for visual review')
    parser.add_argument('--players',type=int,choices=[2,3,4],default=2,help='Actual instances/players admitted to the isolated lobby')
    parser.add_argument('--fire-probe',action='store_true',help='Check owned firearms and ammunition consumption; save captures for interaction review')
    parser.add_argument('--combat-probe',action='store_true',help='After firearm checks, walk an added guest forward and test host acceptance of a hit on a live enemy')
    parser.add_argument('--restart-probe',action='store_true',help='After opening/fire checks, test host-only level restart and fresh handoff on every peer')
    parser.add_argument('--friendly-probe',action='store_true',help='Aim P1/P2 at P3/P4 through ordinary mouse input and check native friendly targeting')
    parser.add_argument('--health-fade-probe',action='store_true',help='In Scotland, damage the guest with ordinary pistol input and check the native health HUD expires')
    parser.add_argument('--objective-probe',action='store_true',help='Capture the initial objective popup on every owned Online Story view')
    parser.add_argument('--aim-pose-probe',action='store_true',help='Observe arm-controller state immediately after intro and level reload')
    parser.add_argument('--aim-checkpoint-probe',action='store_true',help='Use the host Tools checkpoint advance to exercise a native checkpoint reload')
    parser.add_argument('--scotland-checkpoint-probe',action='store_true',help='Check the guest gate camera and landed K-SMG after a native Scotland checkpoint reload')
    parser.add_argument('--portcullis-probe',action='store_true',help='Use isolated Tools flight for setup, then test the guest lever camera and passage through the raised gate')
    parser.add_argument('--vehicle-probe',action='store_true',help='Use isolated Tools flight for setup, then check native turret heading and observer vehicle grounding')
    parser.add_argument('--role-spawn-probe',action='store_true',help='Check first-mission character roles and original Splitscreen P1/P2 start selection on every peer')
    parser.add_argument('--checkpoint-probe',action='store_true',help='Walk ordinary inputs toward the first checkpoint; stop after checkpoint reload, never complete the level')
    parser.add_argument('--opening-view-probe',action='store_true',help='Check the native upside-down intro camera for every player in mission one')
    parser.add_argument('--presentation-probe',action='store_true',help='Retain five early-opening frames per peer for cinematic/black-screen review')
    parser.add_argument('--skip-intro',action='store_true',help='Diagnostic host skip after fresh intro captures; default lets the first-level intro finish naturally')
    parser.add_argument('--script-observe-seconds',type=int,default=0,choices=range(31),metavar='0..30',help='Passive diagnostic wait if a peer is script-suspended; does not replace failed startup evidence')
    parser.add_argument('--npc-observe-seconds',type=int,default=0,choices=range(31),help='Bounded passive wait after opening inputs for a simultaneous read-only NPC observer')
    parser.add_argument('--receipt-id',help='Caller nonce for interpreter-independent receipt identity')
    args=parser.parse_args()
    assert not args.lobby_controls or args.load_probe
    assert not args.lobby_only or args.lobby_controls
    assert not args.menu_navigation_probe or args.lobby_only
    assert not args.fire_probe or (args.load_probe and not args.lobby_only)
    assert not args.checkpoint_probe or (args.fire_probe and args.mission==0 and not args.restart_probe)
    assert not args.restart_probe or (args.fire_probe and not args.lobby_only)
    assert not args.opening_view_probe or (args.load_probe and args.mission==0 and args.skip_intro and args.presentation_probe)
    assert not args.friendly_probe or (args.load_probe and args.players==4 and not args.lobby_only)
    assert not args.health_fade_probe or (args.load_probe and args.mission==1 and args.players==2 and not args.lobby_only)
    assert not args.objective_probe or (args.load_probe and args.mission==1 and not args.lobby_only)
    assert not args.aim_pose_probe or (args.load_probe and args.mission==1 and args.restart_probe)
    assert not args.aim_checkpoint_probe or args.aim_pose_probe
    assert not args.scotland_checkpoint_probe or (args.load_probe and args.mission==1 and args.players==2)
    assert not args.portcullis_probe or (args.load_probe and args.mission==1 and args.players==2)
    assert not args.vehicle_probe or (args.load_probe and args.mission==1 and args.players==2)
    assert not args.role_spawn_probe or (args.load_probe and not args.lobby_only and args.mission==0)
    assert not args.combat_probe or (args.fire_probe and args.mission==0)
    assert not args.npc_observe_seconds or (args.load_probe and not args.lobby_only)
    assert not args.script_observe_seconds or (args.load_probe and not args.lobby_only)
    assert not args.skip_intro or (args.load_probe and not args.lobby_only)
    assert args.players==2 or args.load_probe
    roles=['host','guest']+['guest2','guest3'][:args.players-2]
    if args.receipt_id:
        assert len(args.receipt_id)==32 and all(c in '0123456789abcdef' for c in args.receipt_id)
    assert os.name=='nt','Windows native transport required'
    seal=read_json(ROOT/'build/windows/generated/network-build.json')
    exe=verify_build(ROOT)
    assert seal and hashlib.sha256(exe.read_bytes()).hexdigest()==seal['executable_sha256']
    identity=read_json(ROOT/'build/windows/generated/network-identity.json')
    assert identity and identity['compatibility']==seal['compatibility']
    evidence_root=ROOT/'private/network-validation'/('story-four' if args.players==4 else 'story-load-pair' if args.load_probe else 'story-pair')
    evidence_root.mkdir(parents=True,exist_ok=True)
    # Each child owns a different run lock and every save/settings path. Never
    # reset either profile if another runner is active in that directory.
    runs={role:ROOT/'private/test-saves'/(('online-story-four-' if args.players==4 else 'online-story-load-pair-' if args.load_probe else 'online-story-pair-')+role) for role in roles}
    assert all(not (run/'run.lock').exists() for run in runs.values()),'Pair runner already active; inspect its PID'
    result=dict(scope='Story lobby precondition only; no GO or gameplay',status='running',
        build=seal,parent_pid=os.getpid(),processes={},admitted_players=args.players,
        requested_mission=args.mission,requested_difficulty=args.difficulty)
    if args.receipt_id:result['receipt_id']=args.receipt_id
    if args.load_probe:result['scope']=f'Experimental Story synchronized load and {args.players} actor movement; not full goal acceptance'
    if args.lobby_only:result['scope']='Story lobby controls and visual layout only; no GO or gameplay'
    if args.load_probe:
        # A later build may replace the regular executable/PDB archive. Retain
        # the EXACT sealed pair before spawning either process, not after crash.
        archive=ROOT/'build/windows/crash-symbols.zip'
        with zipfile.ZipFile(archive) as bundle:
            symbols=json.loads(bundle.read('BUILD.json'))
            assert symbols['files']['futureperfect_recomp.exe']==seal['executable_sha256'],'Crash symbols do not match probe build'
        saved=evidence_root/'probe-symbols.zip'
        shutil.copyfile(archive,saved)
        result['symbols_archive']=saved.relative_to(ROOT).as_posix()
        result['symbols_archive_sha256']=hashlib.sha256(saved.read_bytes()).hexdigest()
    record=evidence_root/'pair-evidence.json'
    record.write_text(json.dumps(result,indent=2)+'\n')
    directory=LocalTestDirectory(ROOT)
    address=directory.address
    client=Client(address,directory.fingerprint)
    result['menu_flow']='native: Story > Online > Online > Matches Available > Start New Match/Create Lobby or select host'
    result['directory_implementation']='current online_private HTTPS/UDP relay; loopback test endpoint'
    children={};streams=[]
    deadline=time.monotonic()+(590 if args.vehicle_probe or args.portcullis_probe or args.restart_probe or args.checkpoint_probe else 450 if args.load_probe and args.mission==0 and not args.skip_intro else 330 if args.load_probe else 210)

    def launch(role,code=None):
        command=[sys.executable,str(ROOT/'tests/gameplay/stability_transitions_game.py'),
            '--run-name',runs[role].name,'--scenario','story-pair','--pair-role',('host' if role=='host' else 'guest'),
            '--pair-owner-pid',str(os.getpid()),'--directory',address,
            '--directory-fingerprint',directory.fingerprint]
        if code:command+=['--lobby-code',code]
        if args.load_probe:command+=['--pair-load-probe']
        if args.presentation_probe:command+=['--story-presentation-probe']
        if args.objective_probe:command+=['--watch-hud']
        if args.vehicle_probe or args.portcullis_probe or ((args.aim_checkpoint_probe or args.scotland_checkpoint_probe) and role=='host'):command+=['--enable-developer-tools']
        if args.vehicle_probe or args.portcullis_probe:command+=['--bind-test-flight']
        output=(evidence_root/(role+'-runner.log')).open('wb');streams.append(output)
        child=subprocess.Popen(command,cwd=ROOT,stdout=output,stderr=subprocess.STDOUT,
            creationflags=subprocess.CREATE_NO_WINDOW)
        children[role]=child;result['processes'][role]=dict(runner_pid=child.pid,run=runs[role].relative_to(ROOT).as_posix())
        record.write_text(json.dumps(result,indent=2)+'\n')
        print(f'{role} runner PID {child.pid}',flush=True)

    def wait_for(check,description):
        while time.monotonic()<deadline:
            for role,child in children.items():
                assert child.poll() is None,f'{role} runner exited {child.returncode}; inspect {role}-runner.log'
            value=check()
            if value:return value
            time.sleep(.2)
        raise TimeoutError(description)

    def append(role,**step):
        with (runs[role]/'commands.jsonl').open('a',encoding='utf-8') as stream:
            stream.write(json.dumps(step)+'\n')

    def captured(role,label):
        return next((r for r in reversed(read_json(runs[role]/'report.json',[]))
                     if r.get('command',{}).get('label')==label),None)

    def check_aim_start(states):
        checks={}
        for role,state in states.items():
            checked=[];scripted=[]
            for actor in state['actors'][:args.players]:
                if actor['local_port']!=4294967295:continue
                if actor['arm_clips'][-1]&1:
                    scripted.append(actor['slot']);continue # Native full-body/cinematic pose, no aim overlay.
                assert abs(actor['cached_muzzle_height']-actor['muzzle'][1])<.03,(role,'Remote spawn height still easing from zero',actor)
                assert abs(actor['look'][1])<1 and abs(actor['arm_controller']['0xbc'])<25,(role,'Remote arms point skyward at neutral look',actor)
                checked.append(actor['slot'])
            assert checked,(role,'No active remote aim layers to validate')
            checks[role]=dict(active=checked,scripted=scripted)
        return checks

    try:
        launch('host')
        def host_ready():
            state=read_json(runs['host']/'current.json',{})
            if state.get('network_phase')!=11 or state.get('role')!=1:return None
            reply=client.request('GET','/v2/lobbies?compatibility='+seal['compatibility']+'&mode=story')
            lobbies=reply['lobbies']
            assert len(lobbies)<=1,'Unexpected lobby on isolated directory'
            return lobbies[0]['code'] if lobbies else None
        code=wait_for(host_ready,'Host did not create its Story lobby')
        result['directory_lobby_code']=code
        for role in roles[1:]:launch(role,code)
        if args.load_probe:
            def roster_present():
                states={role:read_json(run/'current.json',{}) for role,run in runs.items()}
                return states if all(s.get('player_slots',0)>=args.players for s in states.values()) else None
            wait_for(roster_present,'Both original network rosters did not join')
            for role in runs:append(role,label='pair-wait',wait=3)
        def joined():
            states={role:read_json(run/'current.json',{}) for role,run in runs.items()}
            phases={role:(11 if role=='host' else 12) for role in roles}
            if any(s.get('network_phase')!=phases[role] or s.get('player_slots',0)<args.players for role,s in states.items()):return None
            if any(states[role].get('role')!=(1 if role=='host' else 2) for role in roles):return None
            # Each retained capture must come from a settled step observing two
            # slots, not an old PNG left by a previous run or startup frame.
            for role,run in runs.items():
                reports=read_json(run/'report.json',[])
                if not any(r.get('command',{}).get('label')=='pair-wait' and r.get('player_slots',0)>=args.players
                           and r.get('network_phase')==phases[role] for r in reports):return None
            return states
        result['joined_states']=wait_for(joined,'Both Story game instances did not reach the shared two-player lobby')
        result['status']='lobby-precondition-passed'
        if args.load_probe:
            if args.lobby_controls:
                append('host',keys=[89],label='story-options',wait=4)
                wait_for(lambda:captured('host','story-options'),'Host Options did not complete')
                append('host',keys=[40]*args.mission+[69],label='story-difficulty',wait=4)
                wait_for(lambda:captured('host','story-difficulty'),'Host level choice did not complete')
                append('host',keys=[40]*args.difficulty+[69],label='story-settings-return',wait=4)
                selected=wait_for(lambda:captured('host','story-settings-return'),'Host difficulty choice did not complete')
                expected=selected['frontend_config']
                assert expected['scene']<100 and expected['rule']==10 and expected['difficulty']==args.difficulty,selected
                def replicated():
                    guests=[read_json(runs[role]/'current.json',{}).get('frontend_config',{}) for role in roles[1:]]
                    return guests[0] if all(all(g.get(k)==expected[k] for k in ('scene','rule','variant','difficulty')) for g in guests) else None
                result['replicated_lobby_settings']=wait_for(replicated,'Guest did not receive host Story selection')
                append('guest',keys=[82],label='guest-progress',wait=4)
                wait_for(lambda:captured('guest','guest-progress'),'Guest Progress input not completed')
                append('guest',keys=[70],label='guest-progress-return',wait=4)
                returned=wait_for(lambda:captured('guest','guest-progress-return'),'Guest Progress Back input not completed')
                assert returned['network_phase']==12 and returned['player_slots']==args.players,returned
            if args.lobby_controls:
                append('guest',keys=[69],label='guest-confirm-ignored',wait=3)
                ignored=wait_for(lambda:captured('guest','guest-confirm-ignored'),'Guest authority input not completed')
                assert ignored['network_phase']==12 and ignored['scene']==101,ignored
            else:
                append('guest',keys=[69],label='guest-ready',wait=3)
                wait_for(lambda:captured('guest','guest-ready'),'Guest ready input not completed')
            if args.lobby_only:
                if args.menu_navigation_probe:
                    def menu_step(role,label,keys=(),wait=3):
                        append(role,keys=list(keys),label=label,wait=wait)
                        return wait_for(lambda:captured(role,label),'Missing navigation capture: '+label)
                    navigation={}
                    navigation['levels']=menu_step('host','nav-levels',[89])
                    navigation['difficulty']=menu_step('host','nav-difficulty',[69])
                    navigation['difficulty_back']=menu_step('host','nav-difficulty-back',[70])
                    navigation['levels_back']=menu_step('host','nav-levels-back',[70])
                    navigation['lobby_back']=menu_step('host','nav-lobby-back',[70])
                    navigation['guest_host_loss']=menu_step('guest','nav-host-loss',wait=20)
                    navigation['network_chooser']=menu_step('host','nav-network-chooser',[70])
                    result['menu_navigation']=navigation
                    result['menu_navigation_review']='Review all nav-*.png; captures alone do not assert menu content.'
                result['status']='lobby-controls-passed'
            else:
                append('host',keys=[69],label='story-go',wait=8)
                wait_for(lambda:captured('host','story-go'),'Host GO input not completed')
                if args.mission==0:
                    def intro_loaded():
                        states={role:read_json(run/'current.json',{}) for role,run in runs.items()}
                        return states if all(s.get('flags',0)&0x20000000 and s.get('network_phase') in (10,14,15)
                                             for s in states.values()) else None
                    wait_for(intro_loaded,'All peers did not enter the original first-level intro')
                    for role in runs:append(role,label='intro-before',wait=2,world_probe=True)
                    intros=wait_for(lambda:{role:captured(role,'intro-before') for role in runs}
                        if all(captured(role,'intro-before') for role in runs) else None,'Missing intro captures')
                    assert all(s['flags']&0x20000000 and s['scene']==intros['host']['scene'] for s in intros.values()),intros
                    result['intro_states']=intros
                    if args.skip_intro:
                        # Only skip after observing a real cinematic; never retry
                        # a failure menu or obscure an initial loading fault.
                        append('host',keys=[69],label='intro-host-handoff',wait=20)
                        wait_for(lambda:captured('host','intro-host-handoff'),'Host intro handoff did not complete')
                    else:
                        for role in runs:append(role,label='intro-progress',wait=25)
                        result['intro_progress']=wait_for(lambda:{role:captured(role,'intro-progress') for role in runs}
                            if all(captured(role,'intro-progress') for role in runs) else None,'Missing long-intro captures')
                    def gameplay_after_intro():
                        states={role:read_json(run/'current.json',{}) for role,run in runs.items()}
                        if not all(states.values()):return None
                        assert all(s.get('network_enabled') and s.get('role') in (1,2) for s in states.values()),('Peer disconnected during Story intro',states)
                        return states if all(not s.get('flags',0)&0x20000000 and s.get('scene',101)<100 and
                                             s.get('network_phase')==15 for s in states.values()) else None
                    result['first_gameplay_states']=wait_for(gameplay_after_intro,'Host intro did not hand off every peer to gameplay')
                    if args.opening_view_probe:
                        views=wait_for(lambda:{role:read_json(run/'opening-auto-600.json') for role,run in runs.items()}
                            if all(read_json(run/'opening-auto-600.json') for run in runs.values()) else None,'Missing early opening views')
                        result['opening_views']=views
                        primary_view=views['host']['local_player']['story_view']
                        assert primary_view['camera_type']==27 and primary_view['camera_up'][1]<-.5,('Cortez opening reference not hanging',primary_view)
                        for role,state in views.items():
                            view=state['local_player']['story_view']
                            assert view['camera_target']==view['body'],(role,'Opening view targets another human',view)
                            assert view['camera_type']==27 and view['camera_animation_time']>.1,(role,'Opening lost its native animation camera',view)
                            assert view['camera_up'][1]<-.5,(role,'Opening view is not upside down',view)
                    # Retain world identities/positions even if the scripted opening stalls.
                    for role in runs:
                        append(role,label='opening-world',wait=8,world_probe=True)
                        append(role,label='opening-later',wait=20,world_probe=True)
                    # The original first-level opening has its own scripted
                    # firearm handoff. Observe it, without forcing control flags.
                    opening_deadline=min(deadline,time.monotonic()+60)
                    def opening_ready():
                        states={role:read_json(run/'current.json',{}) for role,run in runs.items()}
                        if not all(states.values()):return None
                        assert all(s.get('game_state')!=8 and not (s.get('result_flags',0)&0x10000) and
                                   s.get('network_phase')==15 for s in states.values()),('Opening failed or left the network',states)
                        ready=all(s.get('context_states')==[2]*args.players and s.get('result_flags')==0 and
                                  (s.get('local_player') or {}).get('equipped',[None,None])[1]==14 for s in states.values())
                        assert ready or time.monotonic()<opening_deadline,('Original opening firearm/control handoff did not complete in 60 seconds',states)
                        return states if ready else None
                    result['opening_ready_states']=wait_for(opening_ready,'Original Story opening did not become playable')
                else:
                    if args.skip_intro and read_json(runs['host']/'current.json',{}).get('flags',0)&0x20000000:
                        append('host',keys=[69],label='intro-host-handoff',wait=10)
                        wait_for(lambda:captured('host','intro-host-handoff'),'Host intro skip did not complete')
                    def campaign_ready():
                        states={role:read_json(run/'current.json',{}) for role,run in runs.items()}
                        return states if all(s.get('scene',101)<100 and not s.get('flags',0)&0x20000000 and
                            s.get('network_phase')==15 and s.get('context_states')==[2]*args.players and
                            s.get('result_flags')==0 for s in states.values()) else None
                    result['first_gameplay_states']=wait_for(campaign_ready,'Campaign intro/load did not activate every player')
                if args.aim_pose_probe:
                    for label,delay in [('aim-load-early',.05),('aim-load-later',3)]:
                        for role in runs:append(role,label=label,wait=delay,world_probe=True)
                        result[label]=wait_for(lambda:{role:captured(role,label) for role in runs}
                            if all(captured(role,label) for role in runs) else None,'Aim pose captures missing')
                        result.setdefault('aim_pose_checks',{})[label]=check_aim_start(result[label])
                if args.objective_probe:
                    for role in runs:append(role,label='objective-start',wait=.2,world_probe=True)
                    objective_start=wait_for(lambda:{role:captured(role,'objective-start') for role in runs}
                        if all(captured(role,'objective-start') for role in runs) else None,'Initial objective captures missing')
                    result['objective_start']=objective_start
                    # Host snapshots refresh once per second. The first capture
                    # can precede delivery; require the visible notice below.
                    for role in runs:append(role,label='objective-visible',wait=3,world_probe=True)
                    visible=wait_for(lambda:{role:captured(role,'objective-visible') for role in runs}
                        if all(captured(role,'objective-visible') for role in runs) else None,'Visible objective captures missing')
                    result['objective_visible']=visible
                    for role,state in visible.items():
                        assert any(m['kind']==6 and m.get('objective_record') and m['timing'][0]>=0
                                   for m in state.get('hud',[])),(role,'Queued objective did not reach its visible phase',state.get('hud'))
                for role in runs:append(role,label='load-before',wait=8,world_probe=True)
                before=wait_for(lambda:{role:captured(role,'load-before') for role in runs}
                    if all(captured(role,'load-before') for role in runs) else None,'Missing pre-movement captures')
                result['loaded_states']=before
                if args.script_observe_seconds and any(s.get('result_flags',0)&0x02000000 or 256 in s.get('context_states',[]) for s in before.values()):
                    # Observe whether the original restore runs naturally. Keep
                    # the original settled-start assertions/evidence unchanged.
                    for role in runs:append(role,label='script-observe',wait=args.script_observe_seconds)
                    result['script_wait_states']=wait_for(lambda:{role:captured(role,'script-observe') for role in runs}
                        if all(captured(role,'script-observe') for role in runs) else None,'Script observation captures missing')
                for role,s in before.items():
                    assert s['active_mode']==4 and s['network_phase']==15, (role,'One-view Story/network phase',s)
                    assert s['paused']==0,(role,'Story paused or failure menu before movement; inspect load-before.png and states.json',s)
                    assert s.get('context_count')==args.players and len(s.get('context_states',[]))==args.players and all(
                        value==2 for value in s['context_states']), (role,'player context not active',s)
                    assert s.get('result_flags')==0,(role,'Story result flags before movement',s)
                    assert s['scene']<100 and s['active_config']['players']==args.players and s['active_config']['local_players']==1,(role,s)
                    assert len(s['actors'])==args.players and all(a['entity'] for a in s['actors']),(role,'missing actor',s)
                    assert len({a['entity'] for a in s['actors']})==args.players,(role,'aliased actors',s)
                    assert all(a.get('health') is not None and math.isfinite(a['health']) and a['health']>0 for a in s['actors']),(role,'nonliving actor before movement',s)
                assert all(s['scene']==before['host']['scene'] for s in before.values()),'Story scenes differ'
                if args.role_spawn_probe:
                    expected_characters=[12,75,104,103][:args.players]
                    role_starts={}
                    for role,s in before.items():
                        assert s['active_config']['characters'][:args.players]==expected_characters,(role,'Story config roles',s['active_config'])
                        assert [a['kind'][0] for a in s['actors']]==expected_characters,(role,'Constructed Story bodies',s['actors'])
                        trace=(runs[role]/'run0.err').read_text(errors='replace')
                        starts={}
                        for slot,local_role,pad in re.findall(r'\[PC-STORY-SPLITSCREEN-START\] slot=(\d+) local_role=(\d+) pad=([0-9A-F]+) rejoin=0',trace):
                            slot=int(slot)
                            assert int(local_role)==(1 if slot else 0)
                            starts.setdefault(slot,int(pad,16))
                        owned_slot=owned_player_slot(s)
                        assert owned_slot in starts,(role,'Missing owned original start selection',owned_slot,starts)
                        assert all(pad!=0xffffffff for pad in starts.values()),(role,'Invalid Splitscreen start',starts)
                        role_starts[role]=dict(characters=expected_characters,owned_slot=owned_slot,starts=starts)
                    observed={slot:{row['starts'][slot] for row in role_starts.values() if slot in row['starts']} for slot in range(args.players)}
                    assert all(len(pads)==1 for pads in observed.values()),('Peer start disagreement',observed)
                    assert observed[0]!=observed[1] and all(observed[slot]=={0x7f00+slot} for slot in range(2,args.players)),('Splitscreen and adjacent starts',observed)
                    for role,s in before.items():
                        secondary=[a['position'] for a in s['actors'][1:]]
                        assert all(math.dist(secondary[i],secondary[j])>.9 for i in range(len(secondary)) for j in range(i)),(role,'Overlapping secondary starts',secondary)
                        assert all(math.dist(secondary[0],p)<2.5 for p in secondary[1:]),(role,'Extra players not adjacent to P2',secondary)
                    result['roles_and_starts']=role_starts
                if args.lobby_controls:
                    for role,s in before.items():
                        assert all(s['active_config'][k]==expected[k] for k in ('scene','rule','variant','difficulty')),(role,'Loaded selection differs from host lobby',s)
                for role,s in before.items():
                    assert sum(a.get('local_port')==0 for a in s['actors'])==1,(role,'Expected one owned input context',s)
                    assert all(c.get('team')==1 for c in s.get('world',{}).get('characters',[]) if c.get('context')),(role,'Story humans lost their original shared team',s.get('world'))
                if args.health_fade_probe:
                    # Aim the host's real pistol at the guest, using the same
                    # mouse path as the targeting/combat probes. Never write
                    # health, timers or entity state from the test runner.
                    current=before['host'];initial_look=current['local_player']['look']
                    controls=read_json(runs['host']/'controls.json')['mouse'];sensitivity=controls['sensitivity']
                    target=next(a for a in current['actors'] if a['slot']==owned_player_slot(before['guest']))
                    point=list(target['position']);point[1]+=1.1
                    local=current['local_player'];delta=[a-b for a,b in zip(point,local['position'])]
                    yaw=math.degrees(math.atan2(delta[0],delta[2]));pitch=math.degrees(math.atan2(delta[1],math.hypot(delta[0],delta[2])))
                    dx=round(math.remainder(local['look'][0]-yaw,360)/sensitivity)
                    dy=round((local['look'][1]-pitch)/sensitivity)*(-1 if controls.get('invert_y') else 1)
                    append('host',mouse=[dx,dy],label='health-aim',wait=1)
                    wait_for(lambda:captured('host','health-aim'),'Health aim missing')
                    initial_health=before['guest']['local_player']['health']
                    result['health_fade']={'before':before['guest']}
                    for attempt in range(6):
                        label=f'health-hit-{attempt}'
                        append('host',keys=[1],hold_seconds=.12,label=label,wait=.2)
                        wait_for(lambda:captured('host',label),'Health shot missing')
                        append('guest',label=label,wait=.2,world_probe=True)
                        hit=wait_for(lambda:captured('guest',label),'Health hit capture missing')
                        if hit['local_player']['health']<initial_health:break
                    result['health_fade']['hit']=hit
                    assert 0<hit['local_player']['health']<initial_health,('Guest did not receive a nonlethal ordinary hit',hit)
                    assert hit['local_player']['health_hud']['timer']>0,('Damage did not display guest health',hit)
                    append('guest',label='health-expired',wait=4,world_probe=True)
                    expired=wait_for(lambda:captured('guest','health-expired'),'Health expiry capture missing')
                    result['health_fade']['expired']=expired
                    assert expired['local_player']['health']==hit['local_player']['health'],('Additional damage invalidated fade interval',hit,expired)
                    assert expired['local_player']['health_hud']['timer']<=0,('Guest health HUD did not expire',hit['local_player'],expired['local_player'])
                    local=captured('host',label)['local_player']
                    dx=round(math.remainder(local['look'][0]-initial_look[0],360)/sensitivity)
                    dy=round((local['look'][1]-initial_look[1])/sensitivity)*(-1 if controls.get('invert_y') else 1)
                    append('host',mouse=[dx,dy],label='health-restore',wait=1)
                    wait_for(lambda:captured('host','health-restore'),'Health view reset missing')
                if args.friendly_probe:
                    result['friendly_targets']={}
                    for viewer in (0,1):
                        role=next(role for role in roles if owned_player_slot(before[role])==viewer)
                        current=before[role];initial_look=current['local_player']['look']
                        controls=read_json(runs[role]/'controls.json')['mouse'];sensitivity=controls['sensitivity']
                        for target_slot in (2,3):
                            for attempt in range(3):
                                target=next(actor for actor in current['actors'] if actor['slot']==target_slot)
                                point=list(target['position']);point[1]+=1.1
                                local=current['local_player'];delta=[a-b for a,b in zip(point,local['position'])]
                                yaw=math.degrees(math.atan2(delta[0],delta[2]));pitch=math.degrees(math.atan2(delta[1],math.hypot(delta[0],delta[2])))
                                dx=round(math.remainder(local['look'][0]-yaw,360)/sensitivity)
                                dy=round((local['look'][1]-pitch)/sensitivity)*(-1 if controls.get('invert_y') else 1)
                                label=f'friendly-{viewer}-{target_slot}-{attempt}'
                                append(role,mouse=[dx,dy],label=label,wait=1,world_probe=True)
                                current=wait_for(lambda:captured(role,label),'Friendly aim capture missing')
                                if current['local_player'].get('reticle_target')==target['entity']:break
                            assert current['local_player'].get('reticle_target')==target['entity'],(role,'Reticle did not acquire intended teammate',target_slot,current['local_player'])
                            trace=(runs[role]/'run0.err').read_text(errors='replace')
                            assert f'[PC-STORY-FRIENDLY] viewer={viewer} target={target_slot} caller=000D011C friendly=1' in trace,(role,'Native reticle did not classify teammate as friendly',target_slot)
                            result['friendly_targets'][f'{viewer}-{target_slot}']=current
                        local=current['local_player'];dx=round(math.remainder(local['look'][0]-initial_look[0],360)/sensitivity)
                        dy=round((local['look'][1]-initial_look[1])/sensitivity)*(-1 if controls.get('invert_y') else 1)
                        label=f'friendly-restore-{viewer}'
                        append(role,mouse=[dx,dy],label=label,wait=1)
                        wait_for(lambda:captured(role,label),'Friendly aim reset missing')
                # Local first-level reference shows W blocked against the initial
                # wreck, while S produces real movement. Use the verified escape
                # direction one owner at a time; keep real displacement checks.
                # Exercise owners in native slot order regardless of parallel
                # admission order; keep displacement checks for every player.
                result['movement_steps']={}
                movement_roles=sorted(roles,key=lambda role:owned_player_slot(before[role]))
                for role,key in zip(movement_roles,[83]*len(roles) if args.mission==0 else [87,68,83,65]):
                    append(role,keys=[key],hold_seconds=1,sample_hold=True,label='move-own-player',wait=2)
                    step=wait_for(lambda:captured(role,'move-own-player'),'Owned movement input not completed')
                    result['movement_steps'][role]=step
                wait_for(lambda:all(captured(role,'move-own-player') for role in runs),'Movement input not completed')
                for role in runs:append(role,label='load-after',wait=4,world_probe=True)
                after=wait_for(lambda:{role:captured(role,'load-after') for role in runs}
                    if all(captured(role,'load-after') for role in runs) else None,'Missing post-movement captures')
                result['after_movement']=after
                for role in runs:
                    assert after[role]['scene']==before[role]['scene'] and after[role]['network_phase']==15,(role,after[role])
                    assert not after[role]['paused'] and after[role]['context_states']==[2]*args.players and after[role]['result_flags']==0,(role,'Story not active after movement',after[role])
                    for slot in range(args.players):
                        a=before[role]['actors'][slot]['position'];b=after[role]['actors'][slot]['position']
                        assert len(a)==len(b)==3 and all(v is not None and math.isfinite(v) for v in a+b),(role,slot,'invalid position')
                        assert sum((x-y)**2 for x,y in zip(a,b))>.01,(role,slot,'actor did not move')
                        # Inputs have ended and the capture waits four seconds;
                        # allow one world unit for residual interpolation/contact.
                        host_position=after['host']['actors'][slot]['position']
                        assert sum((x-y)**2 for x,y in zip(b,host_position))<=1.,(role,slot,'Peer positions diverged',b,host_position)
                if args.fire_probe:
                    def ammo_total(player):
                        kinds={}
                        for slot in (player or {}).get('ammo',[]):
                            value=kinds.setdefault(slot['type'],[slot['reserve'],0])
                            value[1]+=slot['loaded']
                        return sum(sum(value) for value in kinds.values()) if kinds else None
                    if args.mission==0:
                        # Compare the handoff before movement: native Story
                        # grants/pickups along the route may change one player's
                        # ammo afterward. Firing below uses each owner's actual
                        # post-movement ammunition as its baseline.
                        for role,s in before.items():
                            local=s.get('local_player') or {}
                            assert local.get('equipped',[None,None])[1]==14,(role,'Opening firearm handoff incomplete',local)
                            assert ammo_total(local) is not None,(role,'Opening ammunition unavailable',local)
                            assert ammo_total(local)==ammo_total(before['host'].get('local_player')),(role,'Opening handoff duplicated or lost ammunition',local)
                    for role in runs:
                        # Mouse 1 is the common input model's default primary
                        # fire binding, delivered through the isolated state file.
                        append(role,keys=[1],hold_seconds=1,label='fire-own-player',wait=1,world_probe=True)
                    fired=wait_for(lambda:{role:captured(role,'fire-own-player') for role in runs}
                        if all(captured(role,'fire-own-player') for role in runs) else None,'Firing captures missing')
                    result['after_fire_input']=fired
                    result['fire_scope']='Owned firearm and ammunition consumption checked; hits and world synchronization need separate evidence'
                    for role,s in fired.items():
                        remaining=ammo_total(s.get('local_player'));initial=ammo_total(after[role].get('local_player'))
                        assert initial is not None and remaining is not None and remaining<initial,(role,'No firing ammunition consumed',s.get('local_player'))
                        assert s['scene']==before[role]['scene'] and s['network_phase']==15 and not s['paused'],(role,'Lost live Story during firing input',s)
                if args.vehicle_probe:
                    from scotland_vehicle_game import check_vehicle
                    result['vehicle']=check_vehicle(runs,append,wait_for)
                    assert not result['vehicle']['failures'],('Vehicle observer checks failed',result['vehicle']['failures'])
                if args.npc_observe_seconds:
                    time.sleep(args.npc_observe_seconds)
                    for role in runs:append(role,label='npc-observe-after',world_probe=True,wait=.2)
                    result['npc_observe_after']=wait_for(lambda:{role:captured(role,'npc-observe-after') for role in runs}
                        if all(captured(role,'npc-observe-after') for role in runs) else None,'Passive NPC observation capture missing')
                if args.aim_checkpoint_probe or args.scotland_checkpoint_probe or args.portcullis_probe:
                    def aim_checkpoint_capture(label,**step):
                        append('host',label=label,world_probe=True,**step)
                        return wait_for(lambda:captured('host',label),'Missing Tools checkpoint capture '+label)
                    aim_checkpoint_capture('aim-tools-open',keys=[112],wait=.4)
                    aim_checkpoint_capture('aim-tools-search',keys=[40]*6+[13],gap=.15,wait=.2)
                    if args.scotland_checkpoint_probe or args.portcullis_probe:
                        aim_checkpoint_capture('pickup-tools-god-query',keys=list(map(ord,'GOD'))+[13],gap=.12,wait=.2)
                        aim_checkpoint_capture('pickup-tools-god',keys=[40]*3+[13],gap=.15,wait=.2)
                        aim_checkpoint_capture('pickup-tools-search',keys=[38]*3+[13]+[8]*3,gap=.15,wait=.2)
                    aim_checkpoint_capture('aim-tools-query',keys=list(map(ord,'CHECKPOINT'))+[13],gap=.15,wait=.2)
                    aim_checkpoint_capture('aim-tools-checkpoint',keys=[40]*3+[13],gap=.15,wait=1)
                    if args.scotland_checkpoint_probe or args.portcullis_probe:
                        for role in runs:append(role,label='gate-closing',wait=1.25)
                        result['gate_closing']=wait_for(lambda:{role:captured(role,'gate-closing') for role in runs}
                            if all(captured(role,'gate-closing') for role in runs) else None,'Missing gate camera captures')
                        for role,state in result['gate_closing'].items():
                            view=state['local_player']['story_view']
                            assert view['state']==256 and view['camera_type']==17,('Gate camera was cancelled',role,view)
                    def aim_checkpoint_ready():
                        states={role:read_json(run/'current.json',{}) for role,run in runs.items()}
                        return states if all(s.get('game_state')==7 and s.get('context_states')==[2]*args.players and
                            s.get('network_phase')==15 and s.get('story_checkpoints')==[1]*args.players and
                            '[PC-STORY-RESTART]' in (runs[role]/'run0.err').read_text(errors='replace')
                            for role,s in states.items()) else None
                    result['aim_checkpoint_ready']=wait_for(aim_checkpoint_ready,'Tools checkpoint reload did not finish')
                    for label,delay in [('aim-checkpoint-early',.05),('aim-checkpoint-later',3)]:
                        for role in runs:append(role,label=label,world_probe=True,wait=delay)
                        result[label]=wait_for(lambda:{role:captured(role,label) for role in runs}
                            if all(captured(role,label) for role in runs) else None,'Missing checkpoint aim captures')
                        if args.aim_checkpoint_probe:result.setdefault('aim_pose_checks',{})[label]=check_aim_start(result[label])
                    if args.scotland_checkpoint_probe:
                        for role in runs:append(role,label='pickup-checkpoint-ready',world_probe=True,wait=.2)
                        result['pickup_ready']=wait_for(lambda:{role:captured(role,'pickup-checkpoint-ready') for role in runs}
                            if all(captured(role,'pickup-checkpoint-ready') for role in runs) else None,'Missing checkpoint pickup state')
                        from scotland_checkpoint_game import collect_landed_smg
                        result['scotland_pickup']=collect_landed_smg(runs,append,wait_for)
                    if args.portcullis_probe:
                        from scotland_portcullis_game import pull_portcullis
                        result['portcullis']=pull_portcullis(runs,append,wait_for)
                if args.restart_probe and not (args.aim_checkpoint_probe or args.scotland_checkpoint_probe or args.portcullis_probe):
                    def restart_capture(role,label,**step):
                        append(role,label=label,world_probe=True,**step)
                        return wait_for(lambda:captured(role,label),'Missing restart capture '+label)
                    # Guest Start opens only its own pause menu; the host owns
                    # reload. Capture both menus for visual authority review.
                    restart_capture('guest','guest-pause',keys=[27],wait=2)
                    restart_capture('guest','guest-unpause',keys=[27],wait=2)
                    result['restart_host_pause']=restart_capture('host','host-pause',keys=[27],wait=2)
                    # Restart Level precedes Checkpoint and Quit to Desktop.
                    # Original confirmation defaults to No; Up explicitly selects Yes.
                    restart_capture('host','host-restart-confirm',keys=[38,38,38,69],wait=2)
                    restart_capture('host','host-restart-yes',keys=[38,69],wait=2)
                    restart_deadline=time.monotonic()+80
                    prior_ticks={role:s['game_tick'] for role,s in fired.items()}
                    def restarted():
                        states={role:read_json(run/'current.json',{}) for role,run in runs.items()}
                        ready=all(s.get('scene')==before['host']['scene'] and s.get('network_phase')==15 and
                            s.get('game_state')==7 and s.get('context_states')==[2]*args.players and
                            s.get('result_flags')==0 and s.get('game_tick',2**32)<prior_ticks[role] and
                            (s.get('local_player') or {}).get('equipped')==before[role].get('local_player',{}).get('equipped') and
                            '[PC-STORY-RESTART]' in (runs[role]/'run0.err').read_text(errors='replace')
                            for role,s in states.items())
                        assert ready or time.monotonic()<restart_deadline,('Coordinated Story level restart did not become playable',states)
                        return states if ready else None
                    result['restart_ready_states']=wait_for(restarted,'Story reload did not finish')
                    if args.aim_pose_probe:
                        for label,delay in [('aim-restart-early',.05),('aim-restart-later',3)]:
                            for role in runs:append(role,label=label,wait=delay,world_probe=True)
                            result[label]=wait_for(lambda:{role:captured(role,label) for role in runs}
                                if all(captured(role,label) for role in runs) else None,'Checkpoint aim captures missing')
                            result.setdefault('aim_pose_checks',{})[label]=check_aim_start(result[label])
                    result['restart_after']={role:restart_capture(role,'restart-after',wait=2) for role in roles}
                    for role,s in result['restart_after'].items():
                        assert ammo_total(s.get('local_player'))==ammo_total(before[role].get('local_player')),(role,'Reload lost or duplicated opening ammo',s)
                if args.combat_probe:
                    # Inputs only: do not manufacture targets, teleport actors or
                    # write health. Preserve a failed search as missing evidence.
                    def extra_slot(s):
                        pointer=(s.get('local_player') or {}).get('player')
                        return next((a['slot'] for a in s['actors'] if a.get('context')==pointer),-1)
                    shooter=next(role for role in roles if role!='host' and extra_slot(fired[role])>=min(2,args.players-1))
                    shooter_slot=extra_slot(fired[shooter]);result['combat_shooter']=dict(role=shooter,slot=shooter_slot)
                    def command_capture(role,label,**step):
                        append(role,label=label,world_probe=True,**step)
                        return wait_for(lambda:captured(role,label),'Missing combat capture '+label)
                    current=command_capture(shooter,'combat-before',wait=.3)
                    target=None;walk=[];host_walk=[]
                    # The bounded route can stop against canyon geometry;
                    # report a missing target instead of claiming combat passed.
                    # These are ordinary input waypoints, never position writes.
                    waypoints=[(0,44),(18,50),(18,32),(30,21),(45,12),(63,0)]
                    waypoint=0
                    controls=read_json(runs[shooter]/'controls.json')['mouse'];sensitivity=controls['sensitivity']
                    for index in range(24):
                        world=current.get('world',{});npcs=[c for c in world.get('characters',[]) if not c.get('context')]
                        for c in npcs:
                            assert c.get('lookup_entities') and c['lookup_entities'][0]==c['entity'],('Original NPC ID decoder resolves a different entity',shooter,c)
                        enemies=[c for c in npcs if c.get('kind',[None])[0]==91 and c.get('health',0)>0 and
                                 (c.get('visibility_flags',0)&0x10) and math.dist(current['local_player']['position'],c['position'])<=10]
                        if enemies:
                            target=min(enemies,key=lambda c:math.dist(current['local_player']['position'],c['position']));break
                        if index==23:break
                        local=current['local_player'];position=local['position']
                        while waypoint<len(waypoints)-1 and math.dist((position[0],position[2]),waypoints[waypoint])<6:
                            waypoint+=1
                        point=waypoints[waypoint]
                        yaw=math.degrees(math.atan2(point[0]-position[0],point[1]-position[2]))
                        dx=round(math.remainder(local['look'][0]-yaw,360)/sensitivity)
                        dy=round(local['look'][1]/sensitivity)*(-1 if controls.get('invert_y') else 1)
                        current=command_capture(shooter,'combat-walk-'+str(index),mouse=[dx,dy],keys=[87],hold_seconds=1.5,sample_hold=True,wait=.3)
                        walk.append(current)
                        # A rotating host capture keeps corpse/attachment ownership
                        # evidence alongside the guest route without extra PNGs
                        # per step or any guest-state writes.
                        host_walk.append(command_capture('host','combat-host-world',wait=.1))
                    result['combat_walk']=walk
                    result['combat_host_world']=host_walk
                    assert target,('No living enemy found on bounded opening route; combat remains unverified',current)
                    result['combat_target_before']=target
                    controls=read_json(runs[shooter]/'controls.json')['mouse'];sensitivity=controls['sensitivity']
                    for attempt in range(3):
                        candidates=[c for c in current['world']['characters'] if c.get('network_id')==target['network_id'] and c.get('health',0)>0]
                        if not candidates:break
                        point=list(candidates[0]['position']);point[1]+=1.1
                        local=current['local_player'];delta=[a-b for a,b in zip(point,local['position'])]
                        yaw=math.degrees(math.atan2(delta[0],delta[2]));pitch=math.degrees(math.atan2(delta[1],math.hypot(delta[0],delta[2])))
                        dx=round(math.remainder(local['look'][0]-yaw,360)/sensitivity)
                        dy=round((local['look'][1]-pitch)/sensitivity)*( -1 if controls.get('invert_y') else 1)
                        current=command_capture(shooter,'combat-shot-'+str(attempt),mouse=[dx,dy],keys=[1],hold_seconds=1,wait=.3)
                    observations={role:command_capture(role,'combat-after',wait=1) for role in roles}
                    result['combat_after']=observations
                    # Attribute the host's actual damage application to this
                    # guest; an unrelated NPC fight is not a successful hit test.
                    trace=(runs['host']/'run0.err').read_text(errors='replace')
                    pattern=r'\[PC-STORY-HIT\] role=1 incoming=[1-9]\d* target='+str(target['network_id'])+r' slot=\d+ source='+str(shooter_slot)+r' damage=([^ ]+) hp=([^ ]+)->([^ ]+) result=(\d+)'
                    hits=[m.group(0) for m in re.finditer(pattern,trace) if float(m.group(2))>float(m.group(3))]
                    result['combat_host_hits']=hits
                    assert hits,('No host-accepted damage from the guest on the selected NPC',target,observations)
                    def npc_health(s):
                        c=next((c for c in s.get('world',{}).get('characters',[]) if c.get('network_id')==target['network_id']),None)
                        return c.get('health') if c else None
                    expected_health=npc_health(observations['host'])
                    for role,s in observations.items():
                        value=npc_health(s)
                        assert npc_health_agrees(expected_health,value),(role,'NPC health differs from host',value,expected_health)
                if args.checkpoint_probe:
                    probe_serial=0
                    def checkpoint_capture(role,label,**step):
                        nonlocal probe_serial
                        probe_serial+=1
                        append(role,label=label,world_probe=True,probe_serial=probe_serial,**step)
                        return wait_for(lambda:(c if (c:=captured(role,label)) and c.get('command',{}).get('probe_serial')==probe_serial else None),'Missing checkpoint capture '+label)
                    current=checkpoint_capture('host','checkpoint-walk',wait=.2)
                    controls=read_json(runs['host']/'controls.json')['mouse'];sensitivity=controls['sensitivity']
                    waypoint=0;route=[(-6,-6),(-6,15),(0,40),(30,50),(18,32),(30,21),(40,15),(54,16),(58,15)]
                    walk=[]
                    for index in range(48):
                        masks=current.get('story_checkpoints',[])
                        if masks and masks[0]:break
                        local=current.get('local_player') or {};position=local.get('position',[])
                        assert len(position)==3 and local.get('health',0)>0,('Host unavailable before checkpoint',current)
                        pads=[p for p in current.get('story_scene',{}).get('checkpoint_pads',[]) if (p.get('flags') or 0)&0x1800000]
                        # The flagged pairs are real checkpoints; initial starts
                        # lack that flag. The first trigger is only a route hint.
                        if len(pads)>=2 and len(route)==9:
                            route.append((pads[1]['position'][0],pads[1]['position'][2]))
                        while waypoint<len(route)-1 and math.dist((position[0],position[2]),route[waypoint])<6:waypoint+=1
                        enemies=[c for c in current.get('world',{}).get('characters',[]) if c.get('kind',[None])[0]==91 and
                            c.get('health',0)>0 and (c.get('visibility_flags',0)&0x10) and math.dist(position,c['position'])<10]
                        if enemies:
                            target=min(enemies,key=lambda c:math.dist(position,c['position']));delta=[a-b for a,b in zip(target['position'],position)];delta[1]+=1.1
                            yaw=math.degrees(math.atan2(delta[0],delta[2]));pitch=math.degrees(math.atan2(delta[1],math.hypot(delta[0],delta[2])))
                            dx=round(math.remainder(local['look'][0]-yaw,360)/sensitivity)
                            dy=round((local['look'][1]-pitch)/sensitivity)*(-1 if controls.get('invert_y') else 1)
                            current=checkpoint_capture('host','checkpoint-shot',mouse=[dx,dy],keys=[1],hold_seconds=1.5,wait=.2)
                            continue
                        point=route[waypoint];yaw=math.degrees(math.atan2(point[0]-position[0],point[1]-position[2]))
                        dx=round(math.remainder(local['look'][0]-yaw,360)/sensitivity)
                        dy=round(local['look'][1]/sensitivity)*(-1 if controls.get('invert_y') else 1)
                        # Keep a numeric walk history and one rotating screenshot.
                        current=checkpoint_capture('host','checkpoint-walk',mouse=[dx,dy],keys=[87],hold_seconds=1.5,wait=.2)
                        walk.append(dict(position=current.get('local_player',{}).get('position'),masks=current.get('story_checkpoints'),route=route,waypoint=waypoint))
                    result['checkpoint_walk']=walk
                    masks=current.get('story_checkpoints',[])
                    assert masks and masks[0],('First checkpoint not reached by bounded real-input route',walk[-3:])
                    expected=masks[0]
                    ready=wait_for(lambda:(states if all(s.get('story_checkpoints')==[expected]*args.players for s in states.values()) else None)
                        if (states:={role:read_json(run/'current.json',{}) for role,run in runs.items()}) else None,'Peers did not capture first checkpoint')
                    result['checkpoint_captured']=ready
                    result['checkpoint_pause']=checkpoint_capture('host','checkpoint-pause',keys=[27],wait=2)
                    checkpoint_capture('host','checkpoint-confirm',keys=[38,38,69],wait=2)
                    checkpoint_capture('host','checkpoint-yes',keys=[38,69],wait=2)
                    def checkpoint_ready():
                        states={role:read_json(run/'current.json',{}) for role,run in runs.items()}
                        return states if all(s.get('game_state')==7 and s.get('scene')==2 and s.get('context_states')==[2]*args.players and
                            s.get('story_checkpoints')==[expected]*args.players and '[PC-STORY-RESTART]' in (runs[role]/'run0.err').read_text(errors='replace') for role,s in states.items()) else None
                    result['checkpoint_restored']=wait_for(checkpoint_ready,'Checkpoint reload did not restore playable peers')
                    result['checkpoint_after']={role:checkpoint_capture(role,'checkpoint-after',wait=2) for role in roles}
                result['status']='load-probe-passed'
    except BaseException as error:
        result['status']='failed';result['error']=str(error)
        raise
    finally:
        # Signal runners, then let their existing finally blocks close ONLY
        # their own game/companion and recycle their known disposable disks.
        for role,child in children.items():
            if child.poll() is None and runs[role].exists():(runs[role]/'stop-request').write_text('stop\n')
        for role,child in children.items():
            try:child.wait(timeout=70)
            except subprocess.TimeoutExpired:
                result['status']='cleanup-pending';result['error']='Runner still live: '+role
            result['processes'][role]['exit_code']=child.poll()
            if child.poll() not in (None,0):result['status']='failed'
        # Preserve handles/PIDs in the evidence if shutdown is not terminal;
        # never kill unrelated Python/game processes or reset active profiles.
        directory.close()
        for output in streams:output.close()
        record.write_text(json.dumps(result,indent=2)+'\n')
    assert result['status']==('lobby-controls-passed' if args.lobby_only else 'load-probe-passed' if args.load_probe else 'lobby-precondition-passed'),result
    if args.lobby_only:
        print('PASS: bounded Story lobby controls; REVIEW fresh lobby captures; no gameplay checked.');return
    if args.vehicle_probe:
        print('PASS: native Scotland gunner headings and observer vehicle origins agree; REVIEW vehicle captures.');return
    if args.portcullis_probe:
        print('PASS: guest portcullis camera completed on both peers and host passed through the raised gate; REVIEW lever captures.');return
    if args.scotland_checkpoint_probe:
        print('PASS: native Scotland checkpoint reload, host/guest gate cameras and guest collection of the landed K-SMG; REVIEW gate-closing and pickup captures.');return
    print('PASS: experimental Story load and actor movement; REVIEW both load-before/after.png; full goal NOT certified.'
          if args.load_probe else 'PASS: two-instance Story lobby precondition; inspect both pair-wait.png captures. Story load/play NOT tested.')


if __name__=='__main__':main()
