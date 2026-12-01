"""Guest lever acceptance; isolated Tools flight positions the guest first."""
import json
import math


def pull_portcullis(runs,append,wait_for):
    serial=0

    def command(role,label='lever-approach',**step):
        nonlocal serial
        serial+=1;expected=serial
        append(role,label=label,probe_serial=expected,world_probe=True,gap=.12,**step)
        def completed():
            try:rows=json.loads((runs[role]/'report.json').read_text())
            except (OSError,ValueError):return None
            return next((s for s in reversed(rows) if s.get('command',{}).get('probe_serial')==expected and
                s['command']['label']==label),None)
        state=wait_for(completed,'Missing portcullis input '+label)
        print('Portcullis',role,label,state['local_player']['position'],state['local_player']['story_view'],flush=True)
        return state

    def aim(role,state,target):
        controls=json.loads((runs[role]/'controls.json').read_text())['mouse']
        player=state['local_player'];delta=[a-b for a,b in zip(target,player['position'])]
        yaw=math.degrees(math.atan2(delta[0],delta[2]))
        pitch=math.degrees(math.atan2(delta[1],math.hypot(delta[0],delta[2])))
        return [round(math.remainder(player['look'][0]-yaw,360)/controls['sensitivity']),
            round((pitch-player['look'][1])/controls['sensitivity'])*(1 if controls.get('invert_y') else -1)]

    # Flight is setup only. No native camera, lever, objective, checkpoint or
    # progression fields are written by the test. Disable flight before E.
    def fly(role,target):
        state=command(role,keys=[78],wait=.2)
        for _ in range(12):
            distance=math.dist(state['local_player']['position'],target)
            if distance<.3:break
            motion=aim(role,state,target)
            while max(map(abs,motion))>4096:
                state=command(role,mouse=[max(-4000,min(4000,n)) for n in motion],wait=.1)
                motion=aim(role,state,target)
            state=command(role,mouse=motion,keys=[87],hold_seconds=min(1,max(.05,distance/8)),wait=.1)
        assert math.dist(state['local_player']['position'],target)<.6,('Flight setup did not reach target',role,state['local_player'])
        state=command(role,keys=[78],wait=.3)
        assert abs(state['local_player']['position'][1]-target[1])<.6,('Player is not standing on the setup floor',role)
        return state
    guest=fly('guest',[17.73,-19.3015,-5.218])
    player=guest['local_player'];controls=json.loads((runs['guest']/'controls.json').read_text())['mouse']
    mouse=[round(math.remainder(player['look'][0]-271.7,360)/controls['sensitivity']),
        round((-4.1-player['look'][1])/controls['sensitivity'])*(1 if controls.get('invert_y') else -1)]
    before=command('guest','lever-before',mouse=mouse,wait=.2)
    # Sample the real guest interact and subsequent authored camera without
    # forcing an end, skipping it or sending any cinematic command directly.
    during=command('guest','lever-during',keys=[69],hold_seconds=.15,wait=.5,sample_wait=True)
    host_during=command('host','lever-during',wait=.1)
    for role,state in [('host',host_during),('guest',during)]:
        view=state['local_player']['story_view']
        assert view['state']==256 and view['camera_type']==17 and view['camera_flags']&1,('Guest lever camera failed',role,view)
    after={role:command(role,'lever-after',wait=8 if role=='host' else .2,sample_wait=True) for role in runs}
    for role,state in after.items():
        view=state['local_player']['story_view']
        assert state['context_states']==[2,2] and view['camera_type']==0 and view['camera_flags']&1,('Lever did not restore gameplay',role,view)
    # The native scene can warp Cortez toward the guest. Place him on the
    # original near side again, then require ordinary collision-aware passage.
    host=after['host'];near_side=[19.2734,-26.0857,1.24675]
    repositioned=math.dist(host['local_player']['position'],near_side)>1
    if repositioned:host=fly('host',near_side)
    target=[19,-26.0857,-8]
    moved=command('host','lever-through-gate',mouse=aim('host',host,target),keys=[87],hold_seconds=2,wait=.2)
    assert moved['local_player']['position'][2]<-6,('Portcullis still blocks progression',moved['local_player']['position'])
    return dict(setup='Native Tools flight to platform, disabled before ordinary guest E interaction',
        before=before,during={'host':host_during,'guest':during},after=after,
        host_repositioned_for_gate_check=repositioned,through_gate=moved)
