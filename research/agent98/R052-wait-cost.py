#!/usr/bin/env python3
"""Original local TCP wait-cost experiment; no device, no remote network."""
import hashlib, itertools, json, platform, random, select, socket, statistics, threading, time

def trial(mode, delay_ms, size, repeat):
    data = hashlib.shake_256(b'THERMION R052 original workload').digest(size)
    with socket.socket() as listener, socket.socket() as rx:
        listener.bind(('127.0.0.1', 0)); listener.listen(1)
        rx.settimeout(2); rx.connect(listener.getsockname()); tx, _ = listener.accept()
        with tx:
            assert tx.getpeername()[0] == rx.getpeername()[0] == '127.0.0.1'
            rx.setblocking(False); tx.settimeout(2)
            ready = threading.Event(); start = threading.Event(); sent = {}; errors = []
            def producer():
                try:
                    ready.set(); assert start.wait(2)
                    time.sleep(delay_ms / 1000)
                    sent['before'] = time.perf_counter_ns()
                    tx.sendall(data); tx.shutdown(socket.SHUT_WR)
                except BaseException as exc:
                    errors.append(repr(exc))
            worker = threading.Thread(target=producer); worker.start()
            assert ready.wait(2)
            got = bytearray(); reads = blocked = waits = timeouts = sleeps = 0
            first = None; eof = False
            begin = time.perf_counter_ns(); cpu_begin = time.thread_time_ns(); start.set()
            try:
                while not eof:
                    assert time.perf_counter_ns() - begin < 3_000_000_000
                    if mode == 'select':
                        waits += 1
                        if not select.select([rx], [], [], 0.005)[0]:
                            timeouts += 1; continue
                    reads += 1
                    try: chunk = rx.recv(8192)
                    except BlockingIOError:
                        blocked += 1
                        if mode == 'sleep':
                            sleeps += 1; time.sleep(0.001)
                        continue
                    if chunk:
                        if first is None: first = time.perf_counter_ns()
                        assert chunk == data[len(got):len(got)+len(chunk)]
                        got.extend(chunk)
                    else: eof = True
                cpu = time.thread_time_ns() - cpu_begin; wall = time.perf_counter_ns() - begin
            finally:
                start.set(); worker.join(3)
            assert not worker.is_alive() and not errors, errors
            assert got == data and first is not None and first >= sent['before']
            return dict(mode=mode,delay_ms=delay_ms,size=size,repeat=repeat,wall_ns=wall,cpu_ns=cpu,first_after_send_start_ns=first-sent['before'],reads=reads,blocked=blocked,waits=waits,timeouts=timeouts,sleeps=sleeps,received=len(got),sha256=hashlib.sha256(got).hexdigest())

def main():
    cases=list(itertools.product(('busy','sleep','select'),(20,50),(64,4096),range(5)))
    random.Random(5201).shuffle(cases)
    rows=[trial(*x) for x in cases]
    assert len(rows)==60 and all(r['received']==r['size'] for r in rows)
    print(json.dumps(dict(kernel=platform.release(),python=platform.python_version(),seed=5201,rows=rows),indent=2))
if __name__=='__main__':main()
