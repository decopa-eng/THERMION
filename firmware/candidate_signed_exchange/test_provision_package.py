"""One end-to-end tool/firmware interoperability fixture, public test seed only."""
import json
import pathlib
import subprocess
import sys
import tempfile

tool = pathlib.Path(__file__).with_name("provision_package.py")
output = pathlib.Path(sys.argv[1]).resolve()

def run(*args, success=True):
    result = subprocess.run([str(x) for x in args], capture_output=True, check=False)
    if (result.returncode == 0) != success:
        raise RuntimeError(result.stderr.decode(errors="replace"))
    return result.stdout

with tempfile.TemporaryDirectory(prefix="thm-test-provision-") as directory:
    d = pathlib.Path(directory)
    record = {
        "scope": (bytes((1, 2, 3)) + bytes(29)).hex(), "generation": 2,
        "client_key": "d75a980182b10ab7d54bfed3c964073a0ee172f3daa62325af021a68f707511a",
        "epoch": (bytes((0x54, 2, 3)) + bytes(29)).hex(),
        "server_pin": "3d4017c3e843895a92b70aa74d1b7ebc9c982ccf2ec4968cc0cd55f12af4660c",
        "link": 1, "address": 1, "session": 1, "expiry": 10,
        "status": True, "stop": True,
    }
    (d / "record.json").write_text(json.dumps(record))
    # Public deterministic qualification seed, identical to native test.
    # This test key is never used for device provisioning.
    (d / "test.der").write_bytes(bytes.fromhex("302e020100300506032b657004220420") + bytes((0x71,))*32)
    public = run("openssl", "pkey", "-in", d / "test.der", "-inform", "DER",
                 "-pubout", "-outform", "DER")
    if len(public) != 44 or public[:12] != bytes.fromhex("302a300506032b6570032100"):
        raise RuntimeError("unexpected test public key")
    root = public[12:].hex()
    run(sys.executable, tool, "transcript", d / "record.json", d / "transcript")
    run("openssl", "pkeyutl", "-sign", "-inkey", d / "test.der", "-keyform", "DER",
        "-rawin", "-in", d / "transcript", "-out", d / "sig")
    run(sys.executable, tool, "assemble", d / "record.json", output,
        "--root", root, "--signature", d / "sig")
    package = output.read_bytes()
    if len(package) != 251 or package != (d / "transcript").read_bytes() + (d / "sig").read_bytes():
        raise RuntimeError("unexpected package")
    record["expiry"] = 11  # Signature no longer matches the exact record.
    (d / "record.json").write_text(json.dumps(record))
    run(sys.executable, tool, "assemble", d / "record.json", d / "refused",
        "--root", root, "--signature", d / "sig", success=False)
    if (d / "refused").exists():
        raise RuntimeError("invalid signature published")
    record["expiry"] = True
    (d / "record.json").write_text(json.dumps(record))
    run(sys.executable, tool, "transcript", d / "record.json", d / "refused", success=False)
    if (d / "refused").exists():
        raise RuntimeError("invalid record published")
    # Restore a valid signed record, so only the existing destination
    # causes the exclusive-create refusal.
    record["expiry"] = 10
    (d / "record.json").write_text(json.dumps(record))
    run(sys.executable, tool, "assemble", d / "record.json", output,
        "--root", root, "--signature", d / "sig", success=False)
    if output.read_bytes() != package:
        raise RuntimeError("existing package overwritten")
print("THERMION_PROVISION_PACKAGE_TOOL_VERIFIED")
