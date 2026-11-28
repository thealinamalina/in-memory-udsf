#include "api.hpp"
#include <iostream>
#include <random>
#include <string>

Api::Api(Storage& storage) : storage(storage) {}

void Api::register_routes() {
    server.Get(
        R"(/nudsf-dr/v1/([^/]+)/([^/]+)/records/([^/]+))",
        [this](const httplib::Request& req, httplib::Response& res) {
            handle_get_record(req, res);
        }
    );
    server.Put(
        R"(/nudsf-dr/v1/([^/]+)/([^/]+)/records/([^/]+))",
        [this](const httplib::Request& req, httplib::Response& res) {
            handle_put_record(req, res);
        }
    );
    server.Delete(
        R"(/nudsf-dr/v1/([^/]+)/([^/]+)/records/([^/]+))",
        [this](const httplib::Request& req, httplib::Response& res) {
            handle_delete_record(req, res);
        }
    );
    server.Get(
        R"(/nudsf-dr/v1/([^/]+)/([^/]+)/records/([^/]+)/blocks)",
        [this](const httplib::Request& req, httplib::Response& res) {
            handle_get_block_list(req, res);
        }
    );
    server.Get(
        R"(/nudsf-dr/v1/([^/]+)/([^/]+)/records/([^/]+)/blocks/([^/]+))",
        [this](const httplib::Request& req, httplib::Response& res) {
            handle_get_block(req, res);
        }
    );
    server.Delete(
        R"(/nudsf-dr/v1/([^/]+)/([^/]+)/records/([^/]+)/blocks/([^/]+))",
        [this](const httplib::Request& req, httplib::Response& res) {
            handle_delete_block(req, res);
        }
    );
    server.Put(
        R"(/nudsf-dr/v1/([^/]+)/([^/]+)/records/([^/]+)/blocks/([^/]+))",
        [this](const httplib::Request& req, httplib::Response& res) {
            handle_put_block(req, res);
        }
    );
}

void Api::handle_get_record(const httplib::Request& req,
    httplib::Response& res) {
    auto record = storage.get_record(req.matches[1], req.matches[2], req.matches[3]);
    if (record == std::nullopt) {
        nlohmann::json response = {
            {"detail", "Record not found"},
            {"status", 404}
        };
        res.status = 404;
        res.set_content(response.dump(), "application/json");
        return;
    }
    nlohmann::json response = {
        {"meta", record->meta},
    };
    if (!record->blocks.empty()) {
        nlohmann::json blocks = nlohmann::json::array();
        for (const auto& [block_id, block] : record->blocks) {
            blocks.push_back({
                {"Content-Id", block_id},
                {"Content-Type", block.content_type},
                {"content", block.content}
            });
            
        }
        response["blocks"] = blocks;
    }
    res.status = 200;
    res.set_content(response.dump(), "application/json");
    return;
}

void Api::run() {
    register_routes();
    server.listen("0.0.0.0", 8080);
}

void Api::handle_put_record(const httplib::Request& req,
    httplib::Response& res) {
    auto old_record = storage.get_record(req.matches[1], req.matches[2], req.matches[3]);
    Record record;
    try {
        nlohmann::json data = nlohmann::json::parse(req.body);
        if (!data.is_object() || !data.contains("meta") || data.at("meta").is_null()) {
            nlohmann::json response = {
                {"detail", "Bad Request"},
                {"status", 400}
            };
            res.status = 400;
            res.set_content(response.dump(), "application/json");
            return;
        }
        record.meta = data.at("meta");
        if (data.contains("blocks")) {
            if (data.at("blocks").is_array()) {
                for (const auto& item : data.at("blocks")) {
                    std::string block_id = item.at("Content-Id").get<std::string>();
                    Block block;
                    block.content_type = item.at("Content-Type").get<std::string>();
                    block.content = item.at("content").get<std::string>();
                    record.blocks[block_id] = block;
                }
            } else {
                nlohmann::json response = {
                    {"detail", "Bad Request"},
                    {"status", 400}
                };
                res.status = 400;
                res.set_content(response.dump(), "application/json");
                return;
            }
        }
    } catch (const nlohmann::json::exception& e) {
        std::cerr << "JSON error: " << e.what() << '\n';
        nlohmann::json response = {
            {"detail", "Bad Request"},
            {"status", 400}
        };
        res.status = 400;
        res.set_content(response.dump(), "application/json");
        return;
    }
    storage.put_record(req.matches[1], req.matches[2], req.matches[3], record);
    if (old_record == std::nullopt) {
        res.status = 201;
        res.set_header("Location", req.path);
    } else {
        res.status = 204;
    }
    return;
}

void Api::handle_delete_record(const httplib::Request& req,
    httplib::Response& res) {
    if (storage.delete_record(req.matches[1], req.matches[2], req.matches[3]) == false) {
        nlohmann::json response = {
            {"detail", "Record not found"},
            {"status", 404}
        };
        res.status = 404;
        res.set_content(response.dump(), "application/json");
        return;
    }
    res.status = 204;
    return;
}

void Api::stop() {
    server.stop();
}

void Api::handle_get_block_list(const httplib::Request& req,
    httplib::Response& res) {
    auto record = storage.get_record(req.matches[1], req.matches[2], req.matches[3]);
    if (record == std::nullopt) {
        nlohmann::json response = {
            {"detail", "Record not found"},
            {"status", 404}
        };
        res.status = 404;
        res.set_content(response.dump(), "application/json");
        return;
    }
    if (record->blocks.empty()) {
        nlohmann::json response = {
                {"detail", "Blocks not found"},
                {"status", 404}
            };
        res.status = 404;
        res.set_content(response.dump(), "application/json");
        return;
    }
    std::random_device rand;
    std::mt19937_64 generator(rand());
    std::string boundary;
    bool collision;
    do {
        boundary = "udsf_boundary_" + std::to_string(generator());
        collision = false;
        for (const auto& [block_id, block] : record->blocks) {
            if (block.content.find(boundary) != std::string::npos) {
                collision = true;
                break;
            }
        }
    } while (collision);
    std::string multipart;
    for (const auto& [block_id, block] : record->blocks) {
        multipart += "--" + boundary + "\r\n";
        multipart += "Content-Id: " + block_id + "\r\n";
        multipart += "Content-Type: " + block.content_type + "\r\n";
        multipart += "\r\n";
        multipart += block.content;
        multipart += "\r\n";
    }
    multipart += "--" + boundary + "--\r\n";
    res.status = 200;
    res.set_content(multipart, ("multipart/mixed; boundary=" + boundary).c_str());
    return;
}

void Api::handle_get_block(const httplib::Request& req,
    httplib::Response& res) {
    GetBlockResult result = storage.get_block(req.matches[1], req.matches[2], req.matches[3], req.matches[4]);
    if (result.status == StorageResult::RecordNotFound) {
        nlohmann::json response = {
            {"detail", "Record not found"},
            {"status", 404}
        };
        res.status = 404;
        res.set_content(response.dump(), "application/json");
        return;
    } else if (result.status == StorageResult::BlockNotFound) {
        nlohmann::json response = {
            {"detail", "Block not found"},
            {"status", 404}
        };
        res.status = 404;
        res.set_content(response.dump(), "application/json");
        return;
    } else if (result.status == StorageResult::Found) {
        res.status = 200;
        res.set_content(result.block->content, result.block->content_type.c_str());
        return;
    }
}

void Api::handle_delete_block(const httplib::Request& req,
    httplib::Response& res) {
    StorageResult result = storage.delete_block(req.matches[1], req.matches[2], req.matches[3], req.matches[4]);
    if (result == StorageResult::RecordNotFound) {
        nlohmann::json response = {
            {"detail", "Record not found"},
            {"status", 404}
        };
        res.status = 404;
        res.set_content(response.dump(), "application/json");
        return;
    } else if (result == StorageResult::BlockNotFound) {
        nlohmann::json response = {
            {"detail", "Block not found"},
            {"status", 404}
        };
        res.status = 404;
        res.set_content(response.dump(), "application/json");
        return;
    } else if (result == StorageResult::Deleted) {
        res.status = 204;
        return;
    }
}

void Api::handle_put_block(const httplib::Request& req,
    httplib::Response& res) {
    Block block;
    block.content = req.body;
    block.content_type = req.get_header_value("Content-Type");
    StorageResult result = storage.put_block(req.matches[1], req.matches[2], 
        req.matches[3], req.matches[4], block);
    if (result == StorageResult::RecordNotFound) {
        nlohmann::json response = {
            {"detail", "Record not found"},
            {"status", 404}
        };
        res.status = 404;
        res.set_content(response.dump(), "application/json");
        return;
    } else if (result == StorageResult::Created) {
        res.status = 201;
        res.set_header("Location", req.path);
        return;
    } else if (result == StorageResult::Modified) {
        res.status = 204;
        return;
    }
}
