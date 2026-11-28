#include "storage.hpp"

std::optional<Record> Storage::get_record(const std::string& realm_id, const std::string& storage_id, 
    const std::string& record_id) const {
    auto realms_it = realms.find(realm_id);
    if (realms_it == realms.end()) {
        return std::nullopt;
    }
    auto storage_it = realms_it->second.find(storage_id);
    if (storage_it == realms_it->second.end()) {
        return std::nullopt;
    } 
    auto record_it = storage_it->second.find(record_id);
    if (record_it == storage_it->second.end()) {
        return std::nullopt;
    } 
    return record_it->second;
}

void Storage::put_record(const std::string& realm_id, const std::string& storage_id,
    const std::string& record_id, const Record& record) {
    realms[realm_id][storage_id][record_id] = record;
}

bool Storage::delete_record(const std::string& realm_id, const std::string& storage_id,
    const std::string& record_id) {
    auto realms_it = realms.find(realm_id);
    if (realms_it == realms.end()) {
        return false;
    }
    auto storage_it = realms_it->second.find(storage_id);
    if (storage_it == realms_it->second.end()) {
        return false;
    } 
    auto record_it = storage_it->second.find(record_id);
    if (record_it == storage_it->second.end()) {
        return false;
    }
    storage_it->second.erase(record_it);
    if (storage_it->second.empty()) {
        realms_it->second.erase(storage_it);
    }
    if (realms_it->second.empty()) {
        realms.erase(realms_it);
    }
    return true; 
}

GetBlockResult Storage::get_block(const std::string& realm_id, const std::string& storage_id,
    const std::string& record_id, const std::string& block_id) const {
    GetBlockResult result;
    auto realms_it = realms.find(realm_id);
    if (realms_it == realms.end()) {
        result.status = StorageResult::RecordNotFound;
        result.block = std::nullopt;
        return result;
    }
    auto storage_it = realms_it->second.find(storage_id);
    if (storage_it == realms_it->second.end()) {
        result.status = StorageResult::RecordNotFound;
        result.block = std::nullopt;
        return result;
    } 
    auto record_it = storage_it->second.find(record_id);
    if (record_it == storage_it->second.end()) {
        result.status = StorageResult::RecordNotFound;
        result.block = std::nullopt;
        return result;
    }
    auto block_it = record_it->second.blocks.find(block_id);
    if (block_it == record_it->second.blocks.end()) {
        result.status = StorageResult::BlockNotFound;
        result.block = std::nullopt;
        return result;
    }
    result.status = StorageResult::Found;
    result.block = block_it->second;
    return result; 
}

StorageResult Storage::put_block(const std::string& realm_id, const std::string& storage_id,
    const std::string& record_id, const std::string& block_id, const Block& block) {
    auto realms_it = realms.find(realm_id);
    if (realms_it == realms.end()) {
        return StorageResult::RecordNotFound;
    }
    auto storage_it = realms_it->second.find(storage_id);
    if (storage_it == realms_it->second.end()) {
        return StorageResult::RecordNotFound;
    } 
    auto record_it = storage_it->second.find(record_id);
    if (record_it == storage_it->second.end()) {
        return StorageResult::RecordNotFound;
    }
    auto block_it = record_it->second.blocks.find(block_id);
    if (block_it == record_it->second.blocks.end()) {
        record_it->second.blocks[block_id] = block;
        return StorageResult::Created;
    }
    block_it->second = block;
    return StorageResult::Modified; 
}

StorageResult Storage::delete_block(const std::string& realm_id, const std::string& storage_id,
    const std::string& record_id, const std::string& block_id) {
    auto realms_it = realms.find(realm_id);
    if (realms_it == realms.end()) {
        return StorageResult::RecordNotFound;
    }
    auto storage_it = realms_it->second.find(storage_id);
    if (storage_it == realms_it->second.end()) {
        return StorageResult::RecordNotFound;
    } 
    auto record_it = storage_it->second.find(record_id);
    if (record_it == storage_it->second.end()) {
        return StorageResult::RecordNotFound;
    }
    auto block_it = record_it->second.blocks.find(block_id);
    if (block_it == record_it->second.blocks.end()) {
        return StorageResult::BlockNotFound;
    }
    record_it->second.blocks.erase(block_it);
    return StorageResult::Deleted; 
}
