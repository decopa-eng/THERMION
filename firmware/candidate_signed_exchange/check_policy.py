"""Check the same first-party policy body and pinned dependency before build."""
import hashlib,json,pathlib,sys
root=pathlib.Path(sys.argv[1]).resolve()
fw=root.parent
original=(fw/"software_candidate/components/thm_auth/api_signature_grant.cpp").read_text()
alternate=(fw/"candidate_signed_target/main/sodium_signature_grant.cpp").read_text()
marker="bool ApiSignatureGrant::authorize("
assert original.count(marker)==alternate.count(marker)==1
assert original.split(marker,1)[1]==alternate.split(marker,1)[1], "authorization policy diverged"
print("THERMION_SIGNED_POLICY_IDENTICAL")
image_original=(fw/"software_candidate/components/thm_update/signed_image_verifier.cpp").read_text()
image_target=(root/"main/sodium_image_verifier.cpp").read_text()
image_marker="std::optional<VerifiedTransfer> SignedImageVerifier::current("
assert image_original.count(image_marker)==image_target.count(image_marker)==1
assert image_original.split(image_marker,1)[1]==image_target.split(image_marker,1)[1], "image verification policy diverged"
print("THERMION_IMAGE_POLICY_IDENTICAL")
if len(sys.argv)>2:
    import yaml
    lock=yaml.safe_load((root/"dependencies.lock").read_text())
    dep=lock["dependencies"]["espressif/libsodium"]
    assert dep["version"]=="1.0.22~1" and dep["component_hash"]=="d4066b373fc6d4c5196db42aeea7faef4ac7f3080af96c2b74e2476c08b78dc1",dep
    component=root/"managed_components/espressif__libsodium"
    def sha(p): return hashlib.sha256(p.read_bytes()).hexdigest()
    inventory={}
    for p in component.rglob("*"):
        assert not p.is_symlink(),p
        if p.is_file():inventory[p.relative_to(component).as_posix()]=sha(p)
    tree=hashlib.sha256(json.dumps(inventory,sort_keys=True,separators=(",",":")).encode()).hexdigest()
    assert len(inventory)==733 and tree=="4fd7b3e98dfb72d4c91dd1e4fdc3bcce698176a1e7392ba6f0862ac4e6cf94c2",tree
    assert all(inventory[k]=="508a76d186356c0dd807a670ef510964f8724557024796a2c426c6c0e19ab683" for k in ("LICENSE","libsodium/LICENSE"))
    print("THERMION_SIGNED_DEPENDENCY_PIN_VERIFIED "+tree)
