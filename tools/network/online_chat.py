"""Bounded room chat over the authenticated host/guest channel.

Sender IDs are authenticated peers; display names and team destinations come
from the host's game roster. Only chat retries; game datagrams keep their policy.
"""
from collections import OrderedDict, deque, namedtuple
import secrets
import struct
import threading

CHAT_SEND, CHAT_DELIVER, CHAT_ACK, CHAT_STATE, CHAT_REJECT = 6, 7, 8, 9, 10
Message = namedtuple("Message", "serial peer raw channel name team visible")
MAX_TEXT = 120
MAGIC = 0x31544843
REQUEST = struct.Struct('<4I128s')
HEADER = struct.Struct('<6I')
ROW = struct.Struct('<3I32s128s')
LIMIT = 32


def text_bytes(value):
    if not isinstance(value, str):
        raise ValueError('Invalid chat text')
    raw = value.encode('latin-1')
    if not raw or len(raw) > MAX_TEXT or any(c < 32 or 127 <= c < 160 for c in raw):
        raise ValueError('Use 1–120 printable Latin-1 characters')
    raw = raw.strip(b' ')
    if not raw:
        raise ValueError('Enter a message before sending')
    return raw


class RoomChat:
    def __init__(self, bridge):
        self.bridge = bridge
        self.lock = threading.RLock()
        self.session = secrets.randbits(32) or 1
        self.serial = self.request_serial = 0
        self.history = deque(maxlen=LIMIT)
        self.seen = OrderedDict()
        self.fanned = OrderedDict()
        self.host = bridge.host_peer
        self.pending = OrderedDict()
        self.rates = {}
        self.muted = set()
        self.notice = ''
        self.roster = {};self.roster_at = -10.
        self.remote_team = 0;self.remote_team_at = -10.;self.last_state = -10.

    def allowed(self, peer):
        now = self.bridge.clock()
        tokens, at = self.rates.get(peer, (3., now))
        tokens = min(3., tokens + max(0., now-at))
        self.rates[peer] = (tokens-1 if tokens >= 1 else tokens, now)
        return tokens >= 1

    def current_team(self):
        if self.bridge.peer_id == self.bridge.host_peer:
            return self.roster.get(self.bridge.peer_id, {}).get('team', 0) if self.bridge.clock()-self.roster_at <= 3 else 0
        return self.remote_team if self.bridge.clock()-self.remote_team_at <= 3 else 0

    def invalidate_roster(self):
        with self.lock:
            self.roster = {};self.roster_at = -10.;self.remote_team = 0;self.remote_team_at = -10.

    def configure_roster(self, info, native_map=None):
        b=self.bridge
        with self.lock:
            if b.peer_id != b.host_peer:return
            with b.lock:members=set(b.peers)|{b.peer_id}
            grouped={};native_map=native_map or {}
            for row in info['people']:
                native=row['native_id'];peer=row['peer'] or (b.peer_id if native==info['local_id'] else native_map.get(native,0))
                if peer not in members or (native in native_map and native_map[native]!=peer):continue
                grouped.setdefault(peer,[]).append(row)
            roster={}
            for peer,rows in grouped.items():
                teams={row['team'] for row in rows}
                roster[peer]=dict(name=rows[0]['name'],team=next(iter(teams)) if len(teams)==1 else 0)
            self.roster=roster;self.roster_at=b.clock();self.last_state=-10.

    def remember(self, peer, mid, raw, channel=0, name='', team=0, visible=True):
        key = (peer, mid)
        if key in self.seen:return False
        self.seen[key] = None
        if len(self.seen) > 512:self.seen.popitem(last=False)
        self.serial += 1
        self.history.append(Message(self.serial,peer,raw,channel,name,team,visible))
        return True

    def send(self, value, channel=0):
        raw = text_bytes(value)
        with self.lock:
            if channel not in (0,1):raise ValueError('Invalid chat channel')
            team=self.current_team() if channel else 0
            if channel and not team:raise ValueError('Team chat unavailable until the host reports your team')
            if not self.allowed(self.bridge.peer_id):raise ValueError('Please wait before sending another message')
            mid = secrets.token_bytes(16)
            if self.bridge.peer_id == self.bridge.host_peer:self.accept(self.bridge.peer_id,mid,raw,channel,team)
            else:self.queue(0,CHAT_SEND,mid,mid+bytes((channel,team))+raw)
            self.notice = ''

    def queue(self, peer, kind, mid, payload):
        key = (peer, kind, mid)
        if key not in self.pending:
            if len(self.pending) >= 128:
                raise ValueError('Chat is busy; try again shortly')
            self.pending[key] = [payload, self.bridge.clock(), -100.]

    def accept(self, peer, mid, raw, channel=0, requested_team=0):
        identity = (peer, mid)
        if identity in self.fanned:return
        current=self.roster if self.bridge.clock()-self.roster_at<=3 else {}
        team=current.get(peer,{}).get('team',0)
        if channel and (not team or team!=requested_team):raise ValueError('Team membership unavailable or changed')
        with self.bridge.lock:peers=list(self.bridge.peers)
        targets=[p for p in peers if not channel or current.get(p,{}).get('team',0)==team]
        if len(self.pending)+sum((target,CHAT_DELIVER,mid) not in self.pending for target in targets)>128:raise ValueError('Chat is busy; try again shortly')
        name=current.get(peer,{}).get('name','')
        name=text_bytes(name)[:31].decode('latin-1') if name.strip() else ''
        visible=not channel or self.current_team()==team
        self.remember(peer,mid,raw,channel,name,team,visible)
        payload=mid+bytes((peer,channel,team))+name.encode('latin-1').ljust(32,b'\0')+raw
        for target in targets:
            if target!=self.bridge.peer_id:self.queue(target,CHAT_DELIVER,mid,payload)
        self.fanned[identity]=None
        if len(self.fanned)>512:self.fanned.popitem(last=False)

    def packet(self, peer, kind, payload):
        b = self.bridge
        if peer == b.host_peer and b.peer_id != b.host_peer:
            endpoint, key = b.host, b.key
        else:
            with b.lock:
                member = b.peers.get(peer)
                if not member or not member['endpoint']:
                    return
                endpoint, key = member['endpoint'], member['key']
        if endpoint and key:
            b.send_wire(endpoint, key, kind, b.peer_id, peer, payload=payload)

    def receive(self, kind, source, target, payload):
        if kind not in (CHAT_SEND,CHAT_DELIVER,CHAT_ACK,CHAT_STATE,CHAT_REJECT):return False
        b=self.bridge
        if target!=b.peer_id:return True
        with self.lock:
            if kind==CHAT_STATE:
                if source==b.host_peer and b.peer_id!=b.host_peer and len(payload)==1 and payload[0]<=4:
                    self.remote_team=payload[0];self.remote_team_at=b.clock()
                return True
            if kind==CHAT_REJECT:
                if source==b.host_peer and b.peer_id!=b.host_peer and len(payload)==17 and (0,CHAT_SEND,payload[:16]) in self.pending:
                    self.pending.pop((0,CHAT_SEND,payload[:16]),None)
                    self.notice={1:'Team membership unavailable or changed; message was not sent',2:'Please wait before sending another message',3:'Chat is busy; message was not sent'}.get(payload[16],'Chat message was refused')
                return True
            if kind==CHAT_ACK:
                if len(payload)!=17:return True
                acknowledged,mid=payload[0],payload[1:]
                if acknowledged==CHAT_SEND and source==b.host_peer and b.peer_id!=b.host_peer:self.pending.pop((0,CHAT_SEND,mid),None)
                elif acknowledged==CHAT_DELIVER and b.peer_id==b.host_peer:self.pending.pop((source,CHAT_DELIVER,mid),None)
                return True
            request=kind==CHAT_SEND
            if (request and b.peer_id!=b.host_peer) or (not request and source!=b.host_peer):return True
            header=18 if request else 51
            if not header+1<=len(payload)<=header+MAX_TEXT:return True
            mid=payload[:16];sender=source if request else payload[16]
            channel=payload[16] if request else payload[17];team=payload[17] if request else payload[18]
            if channel not in (0,1) or team>4 or (channel and not team):return True
            raw=payload[header:]
            try:
                if not 1<=sender<=254 or text_bytes(raw.decode('latin-1'))!=raw:return True
                if request:
                    if (sender,mid) not in self.seen and not self.allowed(sender):
                        self.packet(source,CHAT_REJECT,mid+b'\2');return True
                    try:self.accept(sender,mid,raw,channel,team)
                    except ValueError:
                        self.packet(source,CHAT_REJECT,mid+bytes((1 if channel else 3,)));return True
                else:
                    name_bytes=payload[19:51]
                    if b'\0' not in name_bytes:return True
                    name=name_bytes.split(b'\0',1)[0].decode('latin-1')
                    if name and text_bytes(name).decode('latin-1')!=name:return True
                    self.remember(sender,mid,raw,channel,name,team)
                self.packet(source,CHAT_ACK,bytes((kind,))+mid)
            except (ValueError,UnicodeError):pass
        return True

    def poll(self):
        b = self.bridge
        if b.migration_frozen:
            return
        with self.lock:
            if self.host != b.host_peer:
                self.host = b.host_peer
                self.fanned.clear();self.invalidate_roster();self.last_state=-10.
            now = b.clock()
            if b.peer_id==b.host_peer and now-self.last_state>=1:
                with b.lock:peers=list(b.peers)
                for peer in peers:
                    team=self.roster.get(peer,{}).get('team',0) if now-self.roster_at<=3 else 0
                    self.packet(peer,CHAT_STATE,bytes((team,)))
                self.last_state=now
            for key, item in list(self.pending.items()):
                peer, kind, mid = key
                if now-item[1] > 12:
                    del self.pending[key]
                    self.notice = 'Some chat messages could not be delivered'
                    continue
                if now-item[2] < .5:
                    continue
                # A queued guest message can become local when that guest wins
                # migration. Existing history remains and no sender is renamed.
                if kind == CHAT_SEND and b.peer_id == b.host_peer:
                    del self.pending[key]
                    try:self.accept(b.peer_id,mid,item[0][18:],item[0][16],item[0][17])
                    except ValueError as error:self.notice=str(error)
                elif kind == CHAT_DELIVER and b.peer_id != b.host_peer:
                    del self.pending[key]
                else:
                    self.packet(b.host_peer if not peer else peer, kind, item[0])
                    item[2] = now

    def ipc_request(self, data):
        if len(data) != REQUEST.size:
            return
        magic, session, serial, command, value = REQUEST.unpack(data)
        with self.lock:
            if magic != MAGIC or session != self.session or serial <= self.request_serial or command not in (1,2) or b'\0' not in value:
                return
            self.request_serial = serial
            value = value.split(b'\0', 1)[0].decode('latin-1')
            try:
                if value == '/clear':
                    self.history.clear()
                    self.notice = ''
                elif value.startswith(('/mute ', '/unmute ')):
                    command, peer = value.split(' ', 1);peer = int(peer)
                    if not 1 <= peer <= 254:
                        raise ValueError('Use /mute N or /unmute N, with a player number')
                    if command == '/mute': self.muted.add(peer)
                    else: self.muted.discard(peer)
                    self.notice = 'Player '+str(peer)+(' muted' if command == '/mute' else ' unmuted')
                elif value.startswith('/'):
                    raise ValueError('Commands: /mute N, /unmute N, /clear')
                else:
                    self.send(value,channel=command-1)
            except (ValueError, UnicodeError) as error:
                self.notice = str(error)

    def snapshot(self):
        with self.lock:
            rows=[m for m in self.history if m.visible and m.peer not in self.muted][-32:]
            if self.notice:rows=rows[-31:]+[Message(0,0,self.notice.encode('latin-1','replace')[:120],0,'',0,True)]
            return HEADER.pack(MAGIC,1,self.session,len(rows),self.request_serial,self.current_team())+b''.join(
                ROW.pack(m.serial,m.peer,m.channel,m.name.encode('latin-1').ljust(32,b'\0'),m.raw.ljust(128,b'\0')) for m in rows)+bytes((32-len(rows))*ROW.size)

    def observer(self):
        """Unmuted room feed for the authenticated operator, never local notices."""
        with self.lock:
            return dict(stream=f'{self.session:08x}',messages=[dict(id=m.serial,peer=m.peer,text=m.raw.decode('latin-1'),
                channel='team' if m.channel else 'all',name=m.name,team=m.team) for m in self.history])
