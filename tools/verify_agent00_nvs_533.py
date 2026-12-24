#!/usr/bin/env python3
"""Verify ESP-IDF v5.3.3 NVS source contracts against exact public commit."""
import json,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
IDF=Path(sys.argv[1])
E=json.loads((ROOT/"research/ota-nvs-533-contract-evidence.json").read_text())
def read(path):
    p=IDF/path
    assert p.is_file(),path
    return p.read_text()
def block(src,marker):
    i=src.index(marker);start=src.index("{",i);depth=0
    for j in range(start,len(src)):
        if src[j]=="{":depth+=1
        elif src[j]=="}":
            depth-=1
            if depth==0:return src[start+1:j]
    raise AssertionError("unterminated "+marker)
api=read("components/nvs_flash/src/nvs_api.cpp")
simple=read("components/nvs_flash/src/nvs_handle_simple.cpp")
storage=read("components/nvs_flash/src/nvs_storage.cpp")
page=read("components/nvs_flash/src/nvs_page.cpp")
pm=read("components/nvs_flash/src/nvs_pagemanager.cpp")
header=read("components/nvs_flash/include/nvs.h")
page_h=read("components/nvs_flash/src/nvs_page.hpp")
compressed=read("components/nvs_flash/src/compressed_enum_table.hpp")
b_commit=block(api,'extern "C" esp_err_t nvs_commit')
b_set=block(api,'extern "C" esp_err_t nvs_set_blob')
b_get=block(api,'extern "C" esp_err_t nvs_get_blob')
b_get_shared=block(api,'static esp_err_t nvs_get_str_or_blob')
b_set_simple=block(simple,'esp_err_t NVSHandleSimple::set_blob')
b_get_simple=block(simple,'esp_err_t NVSHandleSimple::get_blob')
b_commit_simple=block(simple,'esp_err_t NVSHandleSimple::commit')
b_multi=block(storage,'esp_err_t Storage::writeMultiPageBlob')
b_write=block(storage,'esp_err_t Storage::writeItem')
b_mismatch=block(storage,'void Storage::eraseMismatchedBlobIndexes')
b_orphan=block(storage,'void Storage::eraseOrphanDataBlobs')
b_init=block(storage,'esp_err_t Storage::init')
b_pm_load=block(pm,'esp_err_t PageManager::load')
b_pm_new=block(pm,'esp_err_t PageManager::requestNewPage')
b_page=block(page,'esp_err_t Page::writeItem')
b_page_load=block(page,'esp_err_t Page::load')
b_write_entry=block(page,'esp_err_t Page::writeEntry(')
b_write_data=block(page,'esp_err_t Page::writeEntryData(')
b_state_range=block(page,'esp_err_t Page::alterEntryRangeState(')
b_entry_load=block(page,'esp_err_t Page::mLoadEntryTable')
checks={
 "commit_api_explicit_noop":"no-op for now" in b_commit and "return handle->commit()" in b_commit,
 "commit_impl_only_validates_handle":"return ESP_OK;" in b_commit_simple and "mStoragePtr" not in b_commit_simple,
 "set_blob_c_api_dispatch":"handle->set_blob(key, value, length)" in b_set,
 "set_blob_writes_through":"mStoragePtr->writeItem(mNsIndex, nvs::ItemType::BLOB, key, blob, len)" in b_set_simple,
 "get_blob_c_api_shared_reader":"nvs_get_str_or_blob(c_handle, nvs::ItemType::BLOB, key, out_value, length)" in b_get,
 "get_blob_reads_storage":"mStoragePtr->readItem(mNsIndex, nvs::ItemType::BLOB, key, out_blob, len)" in b_get_simple,
 "blob_payload_precedes_index":b_multi.index("ItemType::BLOB_DATA")<b_multi.index("ItemType::BLOB_IDX"),
 "partial_failure_tracks_pages":"UsedPageNode" in b_multi and "eraseItem(nsIndex, ItemType::BLOB_DATA" in b_multi,
 "new_blob_before_old_erase":b_write.index("writeMultiPageBlob")<b_write.index("eraseMultiPageBlob"),
 "dual_version_index_toggle":"VER_0_OFFSET" in b_write and "VER_1_OFFSET" in b_write and "nextStart" in b_write,
 "mismatch_cleanup_void_best_effort":"p.eraseItem(" in b_mismatch and "if(p.eraseItem(" in b_mismatch,
 "orphan_cleanup_ignores_erase_status":"p.eraseItem(" in b_orphan and "if(p.eraseItem(" not in b_orphan,
 "startup_cleanup_before_active":b_init.index("eraseMismatchedBlobIndexes")<b_init.index("eraseOrphanDataBlobs")<b_init.index("StorageState::ACTIVE"),
 "nvs_entry_geometry":"ENTRY_SIZE  = 32" in page_h and "ENTRY_COUNT = 126" in page_h and "CHUNK_MAX_SIZE" in page_h,
 "api_docs_commit_expectation":"nvs_commit() must be called" in header,
 "blob_docs_describe_update_space":"In case of value update for existing key, space occupied by the existing value and 2 overhead entries" in header
}

checks.update({
 "page_sequence_order_ascending":"otherSeqNumber > seqNumber" in b_pm_load and "mPageList.insert(pos, &mPages[i])" in b_pm_load,
 "restart_duplicate_latest_item":"power went out after a new item" in b_pm_load and "Page& lastPage = back()" in b_pm_load and "lastPage.findItem" in b_pm_load,
 "restart_duplicate_removes_prior_version":"it->eraseItem(item.nsIndex, item.datatype, item.key, item.chunkIndex)" in b_pm_load,
 "restart_blob_index_legacy_fallback":"item.datatype == ItemType::BLOB_IDX" in b_pm_load and "ItemType::BLOB, item.key, item.chunkIndex" in b_pm_load,
 "freeing_page_restart_recovery":"PageState::FREEING" in b_pm_load and "it->copyItems(*newPage)" in b_pm_load and "it->erase()" in b_pm_load,
 "compaction_order_mark_copy_erase":b_pm_new.index("markFreeing")<b_pm_new.index("copyItems")<b_pm_new.index("erasedPage->erase"),
 "same_page_duplicate_keeps_later_item":"duplicateIndex < i" in b_entry_load and "eraseEntryAndSpan(duplicateIndex)" in b_entry_load,
 "inconsistent_page_entries_rejected":"EntryState::ILLEGAL" in b_entry_load and "checkHeaderConsistency(i)" in b_entry_load
})
checks.update({
 "entry_write_calls_partition_then_state": "mPartition->write(phyAddr, &item, sizeof(item))" in b_write_entry and "alterEntryState(mNextFreeEntry, EntryState::WRITTEN)" in b_write_entry,
 "bulk_payload_one_write_then_state_range": "mPartition->write(phyAddr, data, size)" in b_write_data and "alterEntryRangeState(mNextFreeEntry, mNextFreeEntry + count, EntryState::WRITTEN)" in b_write_data,
 "state_table_word_packing": "ITEMS_PER_WORD = 32 / Nbits" in compressed and "return index / ITEMS_PER_WORD" in compressed,
 "state_range_flushes_word_at_boundaries": "if (nextWordIndex != wordIndex)" in b_state_range and "write_raw" in b_state_range,
 "partial_payload_tail_is_ff_padded": "std::fill_n(item.rawData, ENTRY_SIZE, 0xff)" in b_page,
})
for k,v in checks.items():assert v,k
print(f"PASS {len(checks)}/{len(checks)} ESP-IDF v5.3.3 NVS source-contract and recovery groups")
# Conditional 2,288-byte NVS BLOB entry/write-call arithmetic.
ENTRY=32
PAGE_ENTRIES=126
MAX_CHUNK=ENTRY*(PAGE_ENTRIES-1)
LENGTH=2288
payload_entries=(LENGTH+ENTRY-1)//ENTRY
bulk_bytes=LENGTH-(LENGTH%ENTRY)
tail_bytes=LENGTH%ENTRY
assert MAX_CHUNK==4000 and payload_entries==72 and bulk_bytes==2272 and tail_bytes==16
one_chunk_entries=payload_entries+1+1
assert one_chunk_entries==74 and PAGE_ENTRIES-one_chunk_entries==52
for start in range(PAGE_ENTRIES-one_chunk_entries+1):
    bulk_first=start+1
    bulk_last=start+payload_entries-1
    bulk_words=(bulk_last//16)-(bulk_first//16)+1
    state_word_writes=3+bulk_words
    assert start+one_chunk_entries<=PAGE_ENTRIES
    assert state_word_writes in (8,9)
print("PASS 53/53 conditional one-chunk page-entry placement cases")
for k in range(1,9):
    entries=payload_entries+k+1
    assert entries==73+k
print("PASS 8/8 conditional fragmentation metadata cases")
print("CONDITIONAL: exact helper payload length and NVS backend not proven from firmware")
