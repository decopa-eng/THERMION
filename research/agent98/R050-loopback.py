#!/usr/bin/env python3
"""Original Linux IPv4 loopback TCP experiment; no remote network or device access."""
import hashlib, itertools, json, platform, select, socket, time
N=262144
PAYLOAD=hashlib.shake_256(b'THERMION original R050 synthetic stream').digest(N)
EXPECTED=hashlib.sha256(PAYLOAD).hexdigest()
def case(snd,chunk,nodelay,budget,repeat):
    with socket.socket(socket.AF_INET,socket.SOCK_STREAM) as listener:
        listener.bind(('127.0.0.1',0)); listener.listen(1)
        with socket.socket(socket.AF_INET,socket.SOCK_STREAM) as tx:
            tx.setsockopt(socket.SOL_SOCKET,socket.SO_SNDBUF,snd)
            tx.setsockopt(socket.IPPROTO_TCP,socket.TCP_NODELAY,nodelay)
            tx.settimeout(2);tx.connect(listener.getsockname())
            rx,_=listener.accept()
            with rx:
                assert tx.getpeername()[0]==rx.getpeername()[0]=='127.0.0.1'
                tx.setblocking(False);rx.setblocking(False)
                effective=tx.getsockopt(socket.SOL_SOCKET,socket.SO_SNDBUF)
                pos=0;received=bytearray();closed=False;eof=False
                c=dict(sendCalls=0,sendPositive=0,sendPartial=0,sendWouldBlock=0,sendOfferedBytes=0,sendAcceptedBytes=0,recvCalls=0,recvPositive=0,recvWouldBlock=0,turns=0,selectWaits=0,maxOutstanding=0,maxPositivePerTurn=0)
                deadline=time.monotonic()+8
                while not eof:
                    assert time.monotonic()<deadline and c['turns']<100000
                    c['turns']+=1; progress=False;positive=0
                    for _ in range(budget):
                        if pos==N:break
                        n=min(chunk,N-pos);c['sendCalls']+=1;c['sendOfferedBytes']+=n
                        try:k=tx.send(memoryview(PAYLOAD)[pos:pos+n])
                        except BlockingIOError:c['sendWouldBlock']+=1;break
                        assert 0<k<=n
                        c['sendPositive']+=1;c['sendPartial']+=k<n;c['sendAcceptedBytes']+=k
                        pos+=k;positive+=1;progress=True
                        c['maxOutstanding']=max(c['maxOutstanding'],pos-len(received))
                    c['maxPositivePerTurn']=max(c['maxPositivePerTurn'],positive)
                    if pos==N and not closed:tx.shutdown(socket.SHUT_WR);closed=True;progress=True
                    c['recvCalls']+=1
                    try:
                        data=rx.recv(8192)
                        if not data:eof=True;assert closed and len(received)==N
                        else:
                            received.extend(data);c['recvPositive']+=1;progress=True
                            assert len(received)<=pos and received[-len(data):]==PAYLOAD[len(received)-len(data):len(received)]
                    except BlockingIOError:c['recvWouldBlock']+=1
                    if not progress and not eof:
                        c['selectWaits']+=1;select.select([rx],[] if closed else [tx],[],0.1)
                assert bytes(received)==PAYLOAD and pos==N
                assert c['sendCalls']==c['sendPositive']+c['sendWouldBlock']
                assert c['recvCalls']==c['recvPositive']+c['recvWouldBlock']+1
                assert c['maxPositivePerTurn']<=budget
                return dict(requestedSendBuffer=snd,effectiveSendBuffer=effective,chunk=chunk,nodelay=nodelay,budget=budget,repeat=repeat,receivedBytes=len(received),receivedSHA256=hashlib.sha256(received).hexdigest(),**c)
def main():
    rows=[case(*p) for p in itertools.product((4096,16384,65536),(16384,65536),(0,1),(1,8),range(2))]
    assert len(rows)==48 and all(r['receivedSHA256']==EXPECTED for r in rows)
    print(json.dumps(dict(kernel=platform.release(),python=platform.python_version(),payloadBytes=N,payloadSHA256=EXPECTED,rows=rows),indent=2))
if __name__=='__main__':main()
