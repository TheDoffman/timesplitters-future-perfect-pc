"""Real socket chat delivery; no directory service or production traffic."""
import struct
import time
import pytest
from online_transport import Bridge, WIRE, WIRE_MAGIC, FORWARD, relay_packet
from online_chat import CHAT_SEND, CHAT_DELIVER, CHAT_ACK, HEADER, ROW, REQUEST, MAGIC, text_bytes
import hmac


@pytest.fixture
def room():
    host=Bridge('aa'*32,'bb'*16,bind=('127.0.0.1',0))
    guests=[Bridge('aa'*32,'bb'*16,peer_id=i,key=('%02x'%i)*32,host=host.wan.getsockname(),bind=('127.0.0.1',0)) for i in (2,3)]
    host.update_peers({str(g.peer_id):g.key.hex() for g in guests})
    for g in guests:
        host.peers[g.peer_id]['endpoint']=g.wan.getsockname();g.ready.set()
    peers=[host,*guests]
    yield peers
    for b in peers:b.close()


def pump(peers, seconds=.1):
    end=time.monotonic()+seconds
    while time.monotonic()<end:
        for b in peers:b.poll(0)
        time.sleep(.002)


def lines(b):return [(m.peer,m.raw.decode('latin-1')) for m in b.chat.history]


def test_bidirectional_lobby_and_match_chat_without_game_ports(room):
    room[1].chat.send('Hello lobby');pump(room)
    assert all(lines(b)==[(2,'Hello lobby')] for b in room)
    room[0].chat.send('Starting match');room[2].chat.send('Caf\xe9');pump(room)
    assert all(set(lines(b))=={(2,'Hello lobby'),(1,'Starting match'),(3,'Caf\xe9')} for b in room)
    assert all(not b.chat.pending for b in room)
    assert all(not b.ports for b in room) # Chat never registers a fake game socket.


def test_lost_request_delivery_and_ack_retry_without_duplicates(room):
    original=[b.send_wire for b in room];drops={CHAT_SEND:1,CHAT_DELIVER:1,CHAT_ACK:1}
    for b,send in zip(room,original):
        def loss(endpoint,key,kind,*args,_send=send,**kwargs):
            if drops.get(kind,0):drops[kind]-=1;return
            _send(endpoint,key,kind,*args,**kwargs)
        b.send_wire=loss
    room[1].chat.send('Once');pump(room,1.7)
    assert all(lines(b)==[(2,'Once')] for b in room)
    assert all(not b.chat.pending for b in room)


@pytest.mark.parametrize('value',['', 'a'*121, 'line\nbreak', '\x00', '\x0bM', '\x7f', '\x85', '\u2603'])
def test_unprintable_oversize_and_unsupported_text(value):
    with pytest.raises((ValueError,UnicodeError)):text_bytes(value)


def test_rate_limits_mute_and_stale_local_request(room):
    host=room[0];chat=host.chat
    for word in ('one','two','three'):chat.send(word)
    with pytest.raises(ValueError):chat.send('four')
    before=list(chat.history)
    chat.ipc_request(REQUEST.pack(MAGIC,chat.session+1,1,1,b'Wrong session'))
    assert list(chat.history)==before
    chat.ipc_request(REQUEST.pack(MAGIC,chat.session,1,1,b'/mute 1'))
    state=chat.snapshot();assert len(state)==5528
    count=HEADER.unpack_from(state)[3]
    assert all(ROW.unpack_from(state,24+i*172)[1]==0 for i in range(count))
    chat.ipc_request(REQUEST.pack(MAGIC,chat.session,2,1,b'/unmute 1'))
    assert 1 not in chat.muted
    chat.ipc_request(REQUEST.pack(MAGIC,chat.session,2,1,b'/clear'))
    assert list(chat.history)==before # Same sequence cannot replay a command.
    chat.ipc_request(REQUEST.pack(MAGIC,chat.session,3,1,b'/clear'))
    assert not chat.history


def test_forged_signature_and_wrong_sender_never_display(room):
    host,g,other=room
    def inject(source,key,sequence):
        body=WIRE.pack(WIRE_MAGIC,g.compatibility,g.room,sequence,source,1,0,0)+bytes((CHAT_SEND,))+b'x'*16+b'Forged'
        host.from_wire(body+hmac.digest(key,body,'sha256'),g.wan.getsockname())
    inject(3,g.key,1000);inject(2,other.key,1001)
    pump(room);assert all(not lines(b) for b in room)


def test_queued_message_survives_new_host_and_frozen_transport(room):
    old,new,guest=room
    guest.migration_frozen=True;guest.chat.send('After migration');pump(room)
    assert not any(lines(b) for b in room)
    new.host_peer=2;new.host=None;new.update_peers({'3':guest.key.hex()})
    new.peers[3]['endpoint']=guest.wan.getsockname()
    guest.host_peer=2;guest.host=new.wan.getsockname();guest.host_sequence=-1;guest.migration_frozen=False
    pump([new,guest],.7)
    assert lines(new)==lines(guest)==[(3,'After migration')]
    assert not guest.chat.pending


def test_new_host_flushes_own_outbox_and_timeout_is_bounded(room):
    _,g,_=room;g.chat.send('Promoted');g.host_peer=g.peer_id;g.chat.poll()
    assert lines(g)==[(2,'Promoted')]
    g.host_peer=1;g.chat.send('Offline');g.clock=lambda:time.monotonic()+30;g.chat.poll()
    assert not g.chat.pending and 'could not be delivered' in g.chat.notice


def test_authenticated_relay_envelope_carries_chat_unchanged(room):
    # The directory relay forwards an opaque signed inner packet. Exercise the
    # client's actual outer authentication and inner host/guest validation.
    from online_transport import relay_endpoint
    peers={b.peer_id:b for b in room};sequence=[1000]
    for b in room:
        b.relay=('127.0.0.1',41821);b.relay_key=bytes((b.peer_id,))*32
        b.last_registration=b.clock();b.last_hello=b.clock();b.last_ping=b.clock()
        if b.peer_id==1:
            for peer,value in b.peers.items():value['endpoint']=relay_endpoint(peer)
        else:b.host=relay_endpoint(1)
        def forward(kind,target=0,payload=b'',source=b):
            assert kind==FORWARD
            recipient=peers[target];sequence[0]+=1
            packet=relay_packet(source.room,sequence[0],source.peer_id,target,FORWARD,recipient.relay_key,payload)
            recipient.from_relay(packet,recipient.relay)
        b.send_relay=forward
    room[1].chat.send('Through relay')
    for b in room:b.chat.poll()
    for b in room:b.chat.poll()
    assert all(lines(b)==[(2,'Through relay')] for b in room)


def test_duplicate_requests_do_not_rebuild_fanout_or_exhaust_queue(room):
    host,g,_=room;mid=b'k'*16
    for _ in range(1000):host.chat.receive(CHAT_SEND,2,1,mid+b'\0\0one')
    assert len(host.chat.history)==1 and len(host.chat.pending)==2


def test_reconnecting_uses_new_session_and_discards_old_outbox(room):
    old=room[1];old.chat.send('Old room')
    fresh=Bridge('aa'*32,'cc'*16,peer_id=2,key='02'*32,host=room[0].wan.getsockname())
    try:
        fresh.chat.ipc_request(REQUEST.pack(MAGIC,old.chat.session,99,1,b'Old request'))
        assert fresh.chat.session!=old.chat.session and not fresh.chat.pending and not fresh.chat.history
    finally:fresh.close()


def test_host_observer_is_negotiated_bounded_throttled_and_excludes_local_commands(room):
    from online_arcade_client import NativeArcade
    b=room[0];native=NativeArcade(b)
    native.status=dict(host_peer=1,epoch=1,match_id='cc'*16,phase='lobby')
    assert 'live_chat' not in native.body('aa'*32)

    b.chat.send('Hello operator');b.chat.notice='private local feedback';b.chat.muted.add(1)
    native.status['chat_observer']=True
    value=native.body('aa'*32)['live_chat']
    assert value['messages']==[dict(id=1,peer=1,text='Hello operator',channel='all',name='',team=0)]
    assert value['round_id']=='cc'*16 and 'notice' not in value
    assert 'live_chat' not in native.body('aa'*32)
    native.chat_report_at=-10;native.status['host_peer']=2
    assert 'live_chat' not in native.body('aa'*32)


def configure_teams(room, teams):
    people=[dict(native_id=i,slot=i,peer=b.peer_id,team=teams[b.peer_id],name=['Alpha','Bravo','Charlie'][i]) for i,b in enumerate(room)]
    room[0].chat.configure_roster(dict(local_id=0,people=people))
    return people


def test_team_chat_reaches_only_host_confirmed_teammates_and_operator(room):
    configure_teams(room,{1:2,2:1,3:1});pump(room)
    assert room[1].chat.current_team()==1
    room[1].chat.send('Only teammates',channel=1);pump(room)
    assert lines(room[1])==lines(room[2])==[(2,'Only teammates')]
    assert not [m for m in room[0].chat.history if m.visible]
    assert HEADER.unpack_from(room[0].chat.snapshot())[3]==0
    message=room[0].chat.observer()['messages'][0]
    assert message['channel']=='team' and message['name']=='Bravo' and message['team']==1
    room[0].chat.send('All players');pump(room)
    assert all((1,'All players') in lines(b) for b in room)


def test_team_change_after_client_capability_never_falls_back_to_all(room):
    configure_teams(room,{1:2,2:1,3:1});pump(room)
    configure_teams(room,{1:2,2:2,3:1})
    room[1].chat.send('Old team',channel=1);pump(room)
    assert not any(lines(b) for b in room)
    assert 'not sent' in room[1].chat.notice and not room[1].chat.pending


def test_missing_stale_and_split_screen_ambiguous_team_are_unavailable(room):
    with pytest.raises(ValueError):room[1].chat.send('No teams',channel=1)
    people=configure_teams(room,{1:1,2:1,3:2})
    people.append(dict(people[1],slot=5,team=2))
    room[0].chat.configure_roster(dict(local_id=0,people=people));pump(room)
    assert room[1].chat.current_team()==0
    room[0].clock=lambda:time.monotonic()+5
    assert room[0].chat.current_team()==0
    with pytest.raises(ValueError):room[0].chat.send('Stale team',channel=1)


def test_team_chat_from_host_does_not_reach_opponents(room):
    configure_teams(room,{1:1,2:1,3:2});pump(room)
    room[0].chat.send('Host team',channel=1);pump(room)
    assert lines(room[0])==lines(room[1])==[(1,'Host team')]
    assert not lines(room[2])


def test_authenticated_peer_identity_names_come_from_host_roster(room):
    configure_teams(room,{1:1,2:1,3:2});pump(room)
    room[1].chat.send('My label is content, not identity');pump(room)
    assert all(b.chat.history[0].name=='Bravo' for b in room)


def test_local_mute_command_works_in_team_input_without_team_membership(room):
    chat=room[1].chat
    chat.ipc_request(REQUEST.pack(MAGIC,chat.session,1,2,b'/mute 3'))
    assert 3 in chat.muted and not chat.pending
