#!/usr/bin/env python3
"""Pinned ESP-IDF NVS source contract checks and bounded abstract blob cut points."""
import itertools,json
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
IDF=Path(__import__("sys").argv[1])
E=json.loads((ROOT/"research/ota-nvs-blob-transaction-evidence.json").read_text())
def read(path):
    p=IDF/path
    assert p.is_file(),path
    return p.read_text()
def block(src,marker):
    i=src.index(marker)
    start=src.index("{",i)
    depth=0
    for j in range(start,len(src)):
        if src[j]=="{": depth+=1
        elif src[j]=="}":
            depth-=1
            if depth==0:return src[start+1:j]
    raise AssertionError("unterminated "+marker)
api=read("components/nvs_flash/src/nvs_api.cpp")
simple=read("components/nvs_flash/src/nvs_handle_simple.cpp")
storage=read("components/nvs_flash/src/nvs_storage.cpp")
page=read("components/nvs_flash/src/nvs_page.cpp")
part=read("components/nvs_flash/src/nvs_partition.cpp")
constants=read("components/nvs_flash/private_include/nvs_constants.h")
b_api=block(api,'extern "C" esp_err_t nvs_set_blob')
b_commit=block(api,'extern "C" esp_err_t nvs_commit')
b_simple=block(simple,'esp_err_t NVSHandleSimple::set_blob')
b_commit_impl=block(simple,'esp_err_t NVSHandleSimple::commit')
b_multi=block(storage,'esp_err_t Storage::writeMultiPageBlob')
b_write=block(storage,'esp_err_t Storage::writeItem')
b_init=block(storage,'esp_err_t Storage::init')
b_mismatch=block(storage,'void Storage::eraseMismatchedBlobIndexes')
b_orphans=block(storage,'void Storage::eraseOrphanDataBlobs')
b_page=block(page,'esp_err_t Page::writeItem')
b_part=block(part,'esp_err_t NVSPartition::write(')
checks={
 "public_set_blob_dispatch":"handle->set_blob(key, value, length)" in b_api,
 "set_blob_write_through":"mStoragePtr->writeItem(mNsIndex, nvs::ItemType::BLOB, key, blob, len" in b_simple,
 "commit_api_is_locked_and_no_op_note":"no-op for now" in b_commit and "return handle->commit()" in b_commit,
 "commit_impl_returns_ok":"return ESP_OK;" in b_commit_impl and "mStoragePtr" not in b_commit_impl,
 "blob_data_before_index":b_multi.index("ItemType::BLOB_DATA")<b_multi.index("ItemType::BLOB_IDX"),
 "partial_chunk_cleanup_after_failure":b_multi.rfind("if(err != ESP_OK)")>b_multi.index("BLOB_IDX") and "eraseEntryAndSpan" in b_multi,
 "pinned_nvs_geometry":all(x in constants for x in ("NVS_CONST_PAGE_SIZE 4096","NVS_CONST_ENTRY_SIZE 32","NVS_CONST_ENTRY_COUNT 126","NVS_CONST_CHUNK_MAX_SIZE (NVS_CONST_ENTRY_SIZE * (NVS_CONST_ENTRY_COUNT - 1))")),
 "old_blob_removed_after_new_write":b_write.index("writeMultiPageBlob")<b_write.index("eraseMultiPageBlob"),
 "dual_version_toggle":"nextStart" in b_write and "VER_1_OFFSET" in b_write and "VER_0_OFFSET" in b_write,
 "recovery_helpers_best_effort":b_mismatch.count("p.eraseItem(")==1 and "if(p.eraseItem(" in b_mismatch and "p.eraseItem(" in b_orphans and "if(p.eraseItem(" not in b_orphans,
 "startup_repairs_before_active":b_init.index("eraseMismatchedBlobIndexes")<b_init.index("eraseOrphanDataBlobs")<b_init.index("StorageState::ACTIVE"),
 "page_header_then_payload":b_page.index("err = writeEntry(item)")<b_page.index("writeEntryData("),
 "partition_write_through":"esp_partition_write(mESPPartition, dst_offset, src, size)" in b_part
}
for k,v in checks.items():assert v,k
print(f"PASS {len(checks)}/{len(checks)} pinned NVS source-contract groups")
# Deliberately abstract: visible-version expectations require each index entry's validity
# to be determined by NVS's actual page-entry CRC/state rules, which are NOT simulated here.
for s in E["scenarios"]:
    if s["cut"] in ("before_new_blob","during_blob_chunks","all_chunks_before_index"):
        assert s["expected_visible"]=="old" and s["old_index"] and not s["new_index"]
    if s["cut"] in ("new_index_written_before_old_delete","old_cleanup_interrupted","after_old_delete"):
        assert s["expected_visible"]=="new" and s["new_index"]
    assert s["new_chunks"]>=0
print(f"PASS {len(E['scenarios'])}/{len(E['scenarios'])} bounded journal update cut-point classifications")
