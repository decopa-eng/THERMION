#!/usr/bin/env python3
"""Original host-only TCP readiness/EOF witness; loopback only."""
import hashlib, itertools, json, platform, select, socket, time
N=1048576
DATA=hashlib.shake_256(b'THERMION R051 independent synthetic stream').digest(N)

def run(snd,chunk,rep):
    with socket.socket() as ls, socket.socket() as tx:
        ls.bind(('127.0.0.1',0)); ls.listen(1)
        tx.setsockopt(socket.SOL_SOCKET,socket.SO_SNDBUF,snd)
        tx.settimeout(2); tx.connect(ls.getsockname()); rx,_=ls.accept()
        with rx:
            assert tx.getpeername()[0]==rx.getpeername()[0]=='127.0.0.1'
            tx.setblocking(False); rx.setblocking(False)
            # Empty receive side with peer open: would-block, not EOF.
            try: rx.recv(1); raise AssertionError('unexpected initial receive')
            except BlockingIOError: pass
            assert not select.select([rx],[],[],0.005)[0]
            pos=0; calls=0; partial=0; blocked=0
            def send_once():
                nonlocal pos,calls,partial,blocked
                n=min(chunk,N-pos); calls+=1
                try: k=tx.send(memoryview(DATA)[pos:pos+n])
                except BlockingIOError: blocked+=1; return False
                assert 0<k<=n; partial+=k<n; pos+=k; return True
            # Withhold reads until writable readiness times out after would-block.
            deadline=time.monotonic()+5; timeouts=0; pre_waits=0
            while pos<N:
                assert time.monotonic()<deadline
                if not send_once():
                    pre_waits+=1
                    if not select.select([], [tx], [], 0.02)[1]:
                        timeouts+=1; break
            assert blocked>0 and timeouts==1 and pos<N
            pre=pos; got=bytearray(); eof=False; shut=False; read_calls=0; read_block=0; select_calls=0; writable_events=0; readable_events=0
            deadline=time.monotonic()+10
            while not eof:
                assert time.monotonic()<deadline
                if pos==N and not shut: tx.shutdown(socket.SHUT_WR); shut=True
                rd,wr,_=select.select([rx], [] if shut else [tx], [], 0.2); select_calls+=1
                if wr: writable_events+=1; send_once()
                if rd:
                    readable_events+=1; read_calls+=1
                    try: b=rx.recv(8192)
                    except BlockingIOError: read_block+=1; continue
                    if not b: eof=True; assert shut and len(got)==N
                    else:
                        assert b==DATA[len(got):len(got)+len(b)]; got.extend(b)
            assert got==DATA and pos==N
            # FIN affects only one direction. Reverse payload still works.
            reply=b'R051-half-close-witness'; rx.settimeout(2); tx.settimeout(2)
            rx.sendall(reply); rx.shutdown(socket.SHUT_WR)
            back=bytearray()
            while True:
                b=tx.recv(128)
                if not b: break
                back.extend(b)
            assert back==reply
            return dict(snd=snd,effective=tx.getsockopt(socket.SOL_SOCKET,socket.SO_SNDBUF),chunk=chunk,rep=rep,pre=pre,pre_waits=pre_waits,write_timeouts=timeouts,send_calls=calls,partial=partial,blocked=blocked,read_calls=read_calls,read_block=read_block,select_calls=select_calls,writable_events=writable_events,readable_events=readable_events,received=len(got),sha256=hashlib.sha256(got).hexdigest(),reverse_bytes=len(back),eof=True)

def main():
    rows=[run(*x) for x in itertools.product((4096,16384),(16384,65536),range(3))]
    print(json.dumps(dict(kernel=platform.release(),python=platform.python_version(),payload_bytes=N,payload_sha256=hashlib.sha256(DATA).hexdigest(),rows=rows),indent=2))
if __name__=='__main__':main()
