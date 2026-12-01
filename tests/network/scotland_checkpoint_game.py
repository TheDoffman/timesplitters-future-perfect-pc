"""Native input acceptance for a settled NPC K-SMG after a checkpoint reload."""
import json
import math


def collect_landed_smg(runs, append, wait_for):
    serial=0

    def command(role,label,**step):
        nonlocal serial
        serial+=1
        expected=serial
        append(role,label=label,probe_serial=expected,world_probe=True,gap=.12,**step)
        def completed():
            try:rows=json.loads((runs[role]/'report.json').read_text())
            except (OSError,ValueError):return None
            return next((s for s in reversed(rows) if s['command'].get('probe_serial')==expected and
                s['command']['label']==label),None)
        result=wait_for(completed,'Missing pickup input '+label)
        print('Scotland pickup',role,label,'position',result['local_player']['position'],
            'inventory',result['local_player']['inventory_weapons'],flush=True)
        return result

    def aim(role,state,target):
        controls=json.loads((runs[role]/'controls.json').read_text())['mouse']
        player=state['local_player'];delta=[a-b for a,b in zip(target,player['position'])]
        yaw=math.degrees(math.atan2(delta[0],delta[2]))
        pitch=math.degrees(math.atan2(delta[1],math.hypot(delta[0],delta[2])))
        return [round(math.remainder(player['look'][0]-yaw,360)/controls['sensitivity']),
            round((pitch-player['look'][1])/controls['sensitivity'])*(1 if controls.get('invert_y') else -1)]

    def walk(role,state,target,seconds):
        return command(role,'pickup-walk',mouse=aim(role,state,target),keys=[87],
            hold_seconds=seconds,wait=.1)

    host=command('host','pickup-host-before',wait=.1)
    guest=command('guest','pickup-guest-before',wait=.1)
    assert 48 not in host['local_player']['inventory_weapons']
    assert 48 not in guest['local_player']['inventory_weapons']
    # Follow the demonstrated doorway/column route. Direct diagonals toward
    # the courtyard hit the stone corner at x29 or the pillar at x34,z11.
    # Keep the host at the checkpoint, as in the demonstration, so it cannot
    # collect the courtyard gun or block the guest's shot.
    path=([24,-26.0857,-2.5],[27,-26.0857,6],[30,-26.0857,9.7],
        [33,-26.0857,8.8],[40,-26.0857,9.6])
    for target in path:
        for _ in range(5):
            position=guest['local_player']['position']
            distance=math.hypot(target[0]-position[0],target[2]-position[2])
            if distance<.6:break
            guest=walk('guest',guest,target,min(2.5,max(.12,distance/6)))
    # NPC slots are recycled as earlier pistol guards leave the active list.
    # Select the courtyard guard by authored location, not its transient slot.
    candidates=[a for a in guest['world']['characters'] if a.get('slot',0)>=2 and
        (a.get('health') or 0)>0 and abs(a['position'][1]+27.73)<2]
    assert candidates,'No courtyard guard'
    target_slot=min(candidates,key=lambda a:math.dist(a['position'],[47,-27.73,11]))['slot']
    for _ in range(32):
        npc=next((a for a in guest['world']['characters'] if a.get('slot')==target_slot and
            (a.get('health') or 0)>0),None)
        if not npc:break
        target=list(npc['position']);target[1]+=1.2
        guest=command('guest','pickup-shoot-npc',mouse=aim('guest',guest,target),
            keys=[1],hold_seconds=.08,wait=.1)
    guest=command('guest','pickup-landed',wait=2)
    assert 48 not in guest['local_player']['inventory_weapons'],'Guest collected before the landing check'
    items=[a for a in guest['world']['pickups'] if a.get('weapon')==48 and a.get('source',0)>=2]
    assert items,('No uncollected NPC K-SMG drop',guest['local_player']['position'],
        [(a.get('slot'),a.get('position'),a.get('health')) for a in guest['world']['characters']])
    item=min(items,key=lambda a:math.dist(a['position'],guest['local_player']['position']))
    for _ in range(6):
        if not item['physics_body']:break
        guest=command('guest','pickup-landed',wait=1)
        item=next((a for a in guest['world']['pickups'] if a['network_id']==item['network_id']),item)
        assert 48 not in guest['local_player']['inventory_weapons'],'Guest collected before the landing check'
    assert item['pickup_callback']==0xc1850 and not item['physics_body'] and not item['last_picker'],('Gun is not an unclaimed landed pickup',item)
    target=list(item['position']);target[1]+=1.64
    for _ in range(12):
        if {48,49}.issubset(guest['local_player']['inventory_weapons']):break
        position=guest['local_player']['position']
        distance=math.hypot(target[0]-position[0],target[2]-position[2])
        guest=walk('guest',guest,target,min(1,max(.12,distance/6)))
    assert {48,49}.issubset(guest['local_player']['inventory_weapons']),('Guest missed landed K-SMG',item,
        guest['local_player']['position'])
    host=command('host','pickup-host-after',wait=.1)
    assert 48 not in host['local_player']['inventory_weapons'],'Host collected the test gun first'
    return dict(landed=item,guest=guest,host=host)
