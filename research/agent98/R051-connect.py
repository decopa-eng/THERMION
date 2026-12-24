#!/usr/bin/env python3
"""Local nonblocking connect completion witness; no external endpoints."""
import errno, json, select, socket

def case(listen):
    with socket.socket() as bound, socket.socket() as client:
        bound.bind(('127.0.0.1',0))
        if listen: bound.listen(1)
        client.setblocking(False)
        initial=client.connect_ex(bound.getsockname())
        assert initial in (0,errno.EINPROGRESS,errno.ECONNREFUSED)
        if initial==errno.EINPROGRESS:
            _,w,x=select.select([], [client], [client], 2)
            assert w or x
            status=client.getsockopt(socket.SOL_SOCKET,socket.SO_ERROR)
            second=client.getsockopt(socket.SOL_SOCKET,socket.SO_ERROR)
        else:
            w=x=[]; status=initial; second=None
        assert status==(0 if listen else errno.ECONNREFUSED)
        if listen:
            bound.settimeout(2)
            peer,_=bound.accept()
            with peer:
                assert client.getpeername()[0]==peer.getpeername()[0]=='127.0.0.1'
        return dict(listen=listen,initial=initial,writable=bool(w),exceptional=bool(x),status=status,second=second)

if __name__=='__main__':
    rows=[case(mode) for mode in (False,True) for _ in range(12)]
    print(json.dumps(rows,indent=2))
