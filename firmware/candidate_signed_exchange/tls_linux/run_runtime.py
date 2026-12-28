"""Independent Python/OpenSSL loopback server; generated ephemeral test PKI only."""
import datetime as dt
import os
import pathlib
import socket
import ssl
import subprocess
import sys
import tempfile
import threading

def run(*args, cwd):
    subprocess.run(args, cwd=cwd, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)

def root(directory, name):
    run("openssl", "req", "-new", "-x509", "-newkey", "ec", "-pkeyopt", "ec_paramgen_curve:prime256v1",
        "-nodes", "-keyout", name+".key", "-out", name+".pem", "-days", "2",
        "-subj", "/CN="+name, "-addext", "basicConstraints=critical,CA:TRUE",
        "-addext", "keyUsage=critical,keyCertSign,cRLSign", cwd=directory)
    run("openssl", "x509", "-in", name+".pem", "-outform", "DER", "-out", name+".der", cwd=directory)

def issue(directory, name, start, end):
    run("openssl", "req", "-new", "-newkey", "ec", "-pkeyopt", "ec_paramgen_curve:prime256v1",
        "-nodes", "-keyout", name+".key", "-out", name+".csr", "-subj", "/CN=thermion.test", cwd=directory)
    fmt = "%Y%m%d%H%M%SZ"
    run("openssl", "ca", "-batch", "-notext", "-config", "ca.conf", "-in", name+".csr",
        "-out", name+".pem", "-startdate", start.strftime(fmt), "-enddate", end.strftime(fmt), cwd=directory)

def execute(binary, directory, mode):
    cert = "expired" if mode == "expired" else "valid"
    ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    ctx.minimum_version = ctx.maximum_version = ssl.TLSVersion.TLSv1_2
    ctx.load_cert_chain(directory/(cert+".pem"), directory/(cert+".key"))
    state = {"accepted": False, "handshake": False, "data": False}
    with socket.socket() as listener:
        listener.bind(("127.0.0.1", 0))
        listener.listen(1)
        listener.settimeout(4)
        def server():
            try:
                conn, peer = listener.accept()
                state["accepted"] = peer[0] == "127.0.0.1"
                with conn:
                    conn.settimeout(3)
                    with ctx.wrap_socket(conn, server_side=True) as secured:
                        state["handshake"] = True
                        state["data"] = bool(secured.recv(1))
            except (OSError, ssl.SSLError):
                pass
        thread = threading.Thread(target=server)
        thread.start()
        try:
            env = dict(os.environ, THM_TLS_CA=str(directory/("other.der" if mode=="ca" else "root.der")),
                       THM_TLS_PORT=str(listener.getsockname()[1]), THM_TLS_CASE=mode)
            proc = subprocess.run([str(binary)], env=env, timeout=8, capture_output=True, text=True)
            print(proc.stdout, end="")
            print(proc.stderr, end="", file=sys.stderr)
            if proc.returncode or "THERMION_TLS_RUNTIME_CASE "+mode+" flags=" not in proc.stdout:
                raise RuntimeError("client failed: "+mode)
        finally:
            thread.join(5)
        if thread.is_alive() or not state["accepted"] or state["data"]:
            raise RuntimeError("server evidence failed: "+mode)
        if mode=="valid" and not state["handshake"]:
            raise RuntimeError("server did not confirm TLS handshake")

def main():
    binary=pathlib.Path(sys.argv[1]).resolve(strict=True)
    with tempfile.TemporaryDirectory() as tmp:
        directory=pathlib.Path(tmp)
        root(directory,"root")
        root(directory,"other")
        (directory/"index").touch()
        (directory/"serial").write_text("01\n")
        (directory/"new").mkdir()
        (directory/"ca.conf").write_text("""[ca]
default_ca=local
[local]
database=index
serial=serial
new_certs_dir=new
certificate=root.pem
private_key=root.key
default_md=sha256
default_days=1
policy=policy
x509_extensions=leaf
unique_subject=no
[policy]
commonName=supplied
[leaf]
basicConstraints=critical,CA:FALSE
keyUsage=critical,digitalSignature
extendedKeyUsage=serverAuth
subjectAltName=DNS:thermion.test
""")
        now=dt.datetime.now(dt.timezone.utc)
        issue(directory,"valid",now-dt.timedelta(hours=1),now+dt.timedelta(days=1))
        issue(directory,"expired",now-dt.timedelta(days=2),now-dt.timedelta(days=1))
        for mode in ("valid","ca","name","expired"):
            execute(binary,directory,mode)
    print("THERMION_SDK_TLS_RUNTIME 4/4")
if __name__=="__main__":
    main()
