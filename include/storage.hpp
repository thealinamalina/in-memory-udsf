#ifndef STORAGE_HPP_
#define STORAGE_HPP_

#include <string>
#include <unordered_map>
#include <nlohmann/json.hpp>
#include <optional>

struct Block {
    std::string content_type;
    std::string content;
};

struct Record {
    nlohmann::json meta;
    std::unordered_map<std::string, Block> blocks;
};

using RecordMap = std::unordered_map<std::string, Record>;
using StorageMap = std::unordered_map<std::string, RecordMap>;
using RealmMap = std::unordered_map<std::string, StorageMap>;

enum class StorageResult {
    RecordNotFound,
    BlockNotFound,
    Created,
    Modified,
    Deleted,
    Found
};

struct GetBlockResult {
    StorageResult status;
    std::optional<Block> block;
};

class Storage {
private:
    RealmMap realms;
public:
    std::optional<Record> get_record(const std::string& realm_id, const std::string& storage_id,
                                        const std::string& record_id) const;
    bool delete_record(const std::string& realm_id, const std::string& storage_id,
                        const std::string& record_id);
    void put_record(const std::string& realm_id, const std::string& storage_id,
                    const std::string& record_id, const Record& record);
    GetBlockResult get_block(const std::string& realm_id, const std::string& storage_id,
              const std::string& record_id, const std::string& block_id) const;
    StorageResult put_block(const std::string& realm_id, const std::string& storage_id,
              const std::string& record_id, const std::string& block_id, const Block& block);
    StorageResult delete_block(const std::string& realm_id, const std::string& storage_id,
              const std::string& record_id, const std::string& block_id);
};

#endif // STORAGE_HPP_
