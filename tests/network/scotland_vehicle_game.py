"""Scotland vehicle acceptance through ordinary mouse/E after Tools flight setup."""
import json
import math


def check_vehicle(runs,append,wait_for):
    serial=max((row.get('command',{}).get('probe_serial',0) for run in runs.values()
        for row in json.loads((run/'report.json').read_text())),default=0)

    def command(role,label='vehicle-setup',**step):
        nonlocal serial
        serial+=1;expected=serial
        step.setdefault('gap',.12)
        append(role,label=label,probe_serial=expected,world_probe=True,**step)
        def completed():
            try:rows=json.loads((runs[role]/'report.json').read_text())
            except (OSError,ValueError):return None
            return next((s for s in reversed(rows) if s.get('command',{}).get('probe_serial')==expected and
                s['command']['label']==label),None)
        state=wait_for(completed,'Missing vehicle input '+label)
        print('Vehicle',role,label,state['local_player']['position'],state['context_states'],flush=True)
        return state

    def aim(role,state,target):
        controls=json.loads((runs[role]/'controls.json').read_text())['mouse']
        player=state['local_player'];delta=[a-b for a,b in zip(target,player['position'])]
        yaw=math.degrees(math.atan2(delta[0],delta[2]))
        pitch=math.degrees(math.atan2(delta[1],math.hypot(delta[0],delta[2])))
        return [round(math.remainder(player['look'][0]-yaw,360)/controls['sensitivity']),
            round((pitch-player['look'][1])/controls['sensitivity'])*(1 if controls.get('invert_y') else -1)]

    def fly(role,target):
        state=command(role,keys=[78],wait=.15)
        for _ in range(18):
            distance=math.dist(state['local_player']['position'],target)
            if distance<.3:break
            motion=aim(role,state,target)
            while max(map(abs,motion))>4096:
                state=command(role,mouse=[max(-4000,min(4000,n)) for n in motion],wait=.1)
                motion=aim(role,state,target)
            state=command(role,mouse=motion,keys=[87],hold_seconds=min(1,max(.05,distance/8)),wait=.1)
        assert math.dist(state['local_player']['position'],target)<.6,('Vehicle flight setup failed',role,state['local_player'])
        return command(role,keys=[78],wait=.3)

    initial=[json.loads((run/'current.json').read_text()) for run in runs.values()]
    if not all(all(mask&3==3 for mask in state.get('story_checkpoints',[])) and state.get('story_checkpoints') for state in initial):
        # Use the same native Tools search path as the checkpoint/lever runner.
        # God mode bounds this presentation test independently of nearby combat.
        command('host',keys=[112],wait=.3)
        command('host',keys=[40]*6+[13],gap=.15,wait=.2)
        command('host',keys=list(map(ord,'GOD'))+[13],gap=.12,wait=.2)
        command('host',keys=[40]*3+[13],gap=.15,wait=.2)
        command('host',keys=[38]*3+[13]+[8]*3,gap=.15,wait=.2)
        command('host',keys=list(map(ord,'CHECKPOINT'))+[13],gap=.15,wait=.2)
        for checkpoint in range(2):
            expected_mask=(1<<(checkpoint+1))-1
            command('host',keys=([40]*3+[13]) if checkpoint==0 else [112,13],gap=.15,wait=1)
            def ready():
                try:states={role:json.loads((run/'current.json').read_text()) for role,run in runs.items()}
                except (OSError,ValueError):return None
                return states if all(s.get('game_state')==7 and s.get('context_states')==[2,2] and
                    bool(s.get('story_checkpoints')) and all(mask&expected_mask==expected_mask for mask in s['story_checkpoints']) for s in states.values()) else None
            states=wait_for(ready,'Native vehicle checkpoint setup did not finish')
            if all(all(mask&3==3 for mask in state['story_checkpoints']) for state in states.values()):break
    rounds={};failures=[]
    for owner_role,observer_role,slot in [('host','guest',0),('guest','host',1)]:
        observer=fly(observer_role,[42.865,-42.496,-47.211])
        survey=command(owner_role,'vehicle-entry-survey',wait=.2)
        assert survey['vehicles'],('Scotland vehicle absent at test setup',survey['scene'])
        vehicle=min(survey['vehicles'],key=lambda v:math.dist(v['position'],[48,-43,-50]))
        entry=vehicle['seats'][2]['entry_world']
        assert len(entry)==3,('Missing native gunner entry point',vehicle)
        print('Native gunner entry',owner_role,entry,'vehicle',vehicle,flush=True)
        outward=[entry[k]-vehicle['position'][k] for k in (0,2)]
        length=math.hypot(*outward)
        assert length>.1,('Degenerate native vehicle entry',entry)
        # 17D1D0 requires facing inward from within two units of the entry;
        # standing exactly on it makes its normalized facing test undefined.
        owner=fly(owner_role,[entry[0]+.6*outward[0]/length,-42.446,entry[2]+.6*outward[1]/length])
        owner=command(owner_role,f'vehicle-{owner_role}-board',mouse=aim(owner_role,owner,vehicle['position']),keys=[69],hold_seconds=.15,wait=1)
        actor=owner['actors'][slot]
        assert owner['context_states'][slot]==0x400 and actor['vehicle_seat']==2,('Native E did not board gunner seat',owner_role,owner['context_states'],actor['vehicle_seat'])
        observer=command(observer_role,f'vehicle-{owner_role}-observe',mouse=aim(observer_role,observer,owner['local_player']['position']),wait=.3)
        poses=[]
        for index,motion in enumerate([[300,0],[-600,0],[900,0],[-300,0],[0,100]]):
            own=command(owner_role,f'vehicle-{owner_role}-turn-{index}',mouse=motion,wait=.4)
            seen=command(observer_role,f'vehicle-{owner_role}-turn-{index}',wait=.3)
            heading=own['actors'][slot]['body_heading'];remote=seen['actors'][slot]['body_heading']
            if abs(math.remainder(heading-remote,360))>=2:
                failures.append(['body heading',owner_role,index,heading,remote])
            guns=[min(state['vehicles'],key=lambda v:math.dist(v['position'],vehicle['position']))['seats'][2] for state in (own,seen)]
            for field in ('gun_yaw','gun_pitch'):
                # Samples are taken sequentially while native aiming settles.
                # CPU codec fixtures separately require <.012-degree rounding.
                tolerance=.03 if field=='gun_yaw' else .3
                if abs(math.remainder(guns[0][field]-guns[1][field],360))>=tolerance:
                    failures.append([field,owner_role,index,guns])
            poses.append(dict(owner=own,observer=seen))
        assert abs(math.remainder(poses[0]['owner']['actors'][slot]['body_heading']-poses[1]['owner']['actors'][slot]['body_heading'],360))>5
        owner_guns=[min(pose['owner']['vehicles'],key=lambda v:math.dist(v['position'],vehicle['position']))['seats'][2] for pose in poses]
        assert abs(owner_guns[4]['gun_pitch']-owner_guns[3]['gun_pitch'])>1,('Native turret pitch input had no effect',owner_role,owner_guns)
        observer=command(observer_role,f'vehicle-{owner_role}-ground',mouse=aim(observer_role,seen,vehicle['position']),wait=.3)
        rest={role:command(role,f'vehicle-{owner_role}-rest',wait=2) for role in runs}
        for role,state in rest.items():
            v=min(state['vehicles'],key=lambda v:math.dist(v['position'],vehicle['position']))
            if not (v['physics_flags']&0x8000 and math.dist(v['position'],v['physics_position'])<.005):
                failures.append(['vehicle origin',role,v])
        rounds[owner_role]=dict(turns=poses,rest=rest)
        if owner_role=='host':
            # Reset the authored checkpoint between owner roles using the same
            # native pause route as the existing checkpoint acceptance test.
            before=(runs['host']/'run0.err').read_text(errors='replace').count('[PC-STORY-RESTART]')
            command('host','vehicle-checkpoint-pause',keys=[27],wait=.5)
            command('host','vehicle-checkpoint-confirm',keys=[38,38,69],wait=.5)
            command('host','vehicle-checkpoint-yes',keys=[38,69],wait=.5)
            def reset_ready():
                try:states={role:json.loads((run/'current.json').read_text()) for role,run in runs.items()}
                except (OSError,ValueError):return None
                restarted=(runs['host']/'run0.err').read_text(errors='replace').count('[PC-STORY-RESTART]')>before
                return states if restarted and all(s.get('game_state')==7 and s.get('scene')==4 and
                    s.get('network_phase')==15 and not s.get('paused') and s.get('context_states')==[2,2] for s in states.values()) else None
            rounds[owner_role]['checkpoint_reset']=wait_for(reset_ready,'Native checkpoint reset between gunner roles did not complete')
    return dict(setup='Native Tools bookmark mask3 and flight, ordinary E/mouse turret inputs; native pause checkpoint reset between owner roles',rounds=rounds,failures=failures)
