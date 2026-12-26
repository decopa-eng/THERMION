"""Create a disposable link-only overlay; never modify canonical target sources."""
import hashlib
import pathlib
import shutil
import sys

def blob(path):
    data=path.read_bytes()
    return hashlib.sha1(b"blob "+str(len(data)).encode()+b"\0"+data).hexdigest()

def main():
    if len(sys.argv)!=2:
        raise SystemExit("usage: prepare_target_indicator_witness.py NEW_DIRECTORY")
    root=pathlib.Path(__file__).resolve().parents[1]
    out=pathlib.Path(sys.argv[1]).resolve()
    if out.exists() or out.is_relative_to(root):
        raise SystemExit("destination must be a new directory outside the checkout")
    source=root/"firmware/target_mock/main/unavailable_composition.cpp"
    native=root/"firmware/target_mock/native_check.py"
    if blob(source)!="48058526dadef4c7143109b6c6b63e7d2e6708aa" or blob(native)!="ea422a31c6fa317bad759858689d71b0ab1e4cec":
        raise SystemExit("canonical composition/native harness changed; review overlay")
    out.mkdir()
    shutil.copytree(root/"firmware/host",out/"host")
    shutil.copytree(root/"firmware/target_mock",out/"target_mock")
    composition=out/"target_mock/main/unavailable_composition.cpp"
    text=composition.read_text()
    anchor='    std::printf("THERMION_TARGET_MOCK_CHECKS %u/%u\\n",n-failed,n);'
    if text.count(anchor)!=1:
        raise SystemExit("composition anchor mismatch")
    text='#include "unavailable_indicator_witness.hpp"\n'+text.replace(anchor,'    check(thm::unavailable_indicator_witness()==0,"unavailable indicator witness");\n'+anchor)
    composition.write_text(text)
    harness=out/"target_mock/native_check.py"
    text=harness.read_text()
    anchor='"-fsanitize=address,undefined","-fno-omit-frame-pointer"'
    if text.count(anchor)!=1:
        raise SystemExit("native sanitizer anchor mismatch")
    harness.write_text(text.replace(anchor,anchor+',"-no-pie"'))
    print("THERMION_TARGET_INDICATOR_OVERLAY "+blob(composition))
    print("THERMION_TARGET_INDICATOR_CANONICAL_UNCHANGED "+blob(source))

if __name__=="__main__":
    main()
