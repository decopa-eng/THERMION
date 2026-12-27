"""Public-only offline THM-PROVISION-V1 package preparation.
No private key handling, automatic approval, device access or network.
The caller supplies an independently trusted root public key and signature.
"""
import argparse
import json
import pathlib
import re
import struct
import subprocess
import tempfile

DOMAIN = b"THM-PROVISION-V1"
SPKI = bytes.fromhex("302a300506032b6570032100")
FIELDS = {"scope", "generation", "client_key", "epoch", "server_pin",
          "link", "address", "session", "expiry", "status", "stop"}

def read_bounded(path, limit):
    with pathlib.Path(path).open("rb") as source:
        value = source.read(limit + 1)
    if len(value) > limit:
        raise ValueError("input too large")
    return value

def unique_pairs(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError("duplicate JSON field")
        result[key] = value
    return result

def key32(value):
    if not isinstance(value, str) or not re.fullmatch(r"[0-9a-fA-F]{64}", value):
        raise ValueError("expected 32-byte hexadecimal value")
    raw = bytes.fromhex(value)
    if not any(raw):
        raise ValueError("zero identity")
    return raw

def transcript(record):
    if not isinstance(record, dict) or set(record) != FIELDS:
        raise ValueError("unexpected or missing record fields")
    scope, client, epoch, pin = (key32(record[k]) for k in
                                 ("scope", "client_key", "epoch", "server_pin"))
    if client == pin:
        raise ValueError("peer keys must differ")
    nums = [record[k] for k in ("generation", "link", "address", "session", "expiry")]
    if any(type(v) is not int or not 0 < v < 2**64 for v in nums):
        raise ValueError("expected nonzero unsigned 64-bit integer")
    status, stop = record["status"], record["stop"]
    if type(status) is not bool or type(stop) is not bool or not (status or stop):
        raise ValueError("invalid permissions")
    result = (DOMAIN + scope + struct.pack(">Q", nums[0]) + client + epoch + pin
              + struct.pack(">QQQQ", *nums[1:]) + bytes((0, status, stop)))
    if len(result) != 187:
        raise ValueError("internal transcript size mismatch")
    return result

def assemble(record, signature, root_hex):
    data = transcript(record)
    root = key32(root_hex)
    if root in (key32(record["client_key"]), key32(record["server_pin"])):
        raise ValueError("root and peer keys must differ")
    if len(signature) != 64:
        raise ValueError("expected 64-byte detached Ed25519 signature")
    # Only public data is written to a temporary directory. Construct the
    # exact Ed25519 SubjectPublicKeyInfo, not an arbitrary PEM key type.
    with tempfile.TemporaryDirectory(prefix="thm-public-") as temporary:
        d = pathlib.Path(temporary)
        (d / "root.der").write_bytes(SPKI + root)
        (d / "transcript").write_bytes(data)
        (d / "signature").write_bytes(signature)
        result = subprocess.run(
            ["openssl", "pkeyutl", "-verify", "-pubin", "-keyform", "DER",
             "-inkey", str(d / "root.der"), "-rawin", "-in", str(d / "transcript"),
             "-sigfile", str(d / "signature")],
            capture_output=True, check=False, timeout=10)
        if result.returncode:
            raise ValueError("signature verification failed")
    return data + signature

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)
    for name in ("transcript", "assemble"):
        command = sub.add_parser(name)
        command.add_argument("record", type=pathlib.Path)
        command.add_argument("output", type=pathlib.Path)
        if name == "assemble":
            command.add_argument("--signature", type=pathlib.Path, required=True)
            command.add_argument("--root", required=True, help="trusted raw Ed25519 public key (hex)")
    args = parser.parse_args()
    try:
        record = json.loads(read_bounded(args.record, 4096), object_pairs_hook=unique_pairs)
        data = (transcript(record) if args.command == "transcript" else
                assemble(record, read_bounded(args.signature, 64), args.root))
        # Never overwrite an existing output; no device or persistent trust
        # storage is touched. Firmware independently performs admission.
        with args.output.open("xb") as destination:
            destination.write(data)
    except (OSError, ValueError, subprocess.SubprocessError) as exc:
        parser.exit(1, f"provision package refused: {exc}\n")

if __name__ == "__main__":
    main()
