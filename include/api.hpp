#ifndef API_HPP_
#define API_HPP_

#include "storage.hpp"
#include <httplib.h>

class Api {
private:
    Storage& storage;
    httplib::Server server;

    void register_routes();
    void handle_get_record(
        const httplib::Request& req,
        httplib::Response& res
    );
    void handle_put_record(
        const httplib::Request& req,
        httplib::Response& res
    );
    void handle_delete_record(
        const httplib::Request& req,
        httplib::Response& res
    );
    void handle_get_block_list(
        const httplib::Request& req,
        httplib::Response& res
    );
    void handle_get_block(
        const httplib::Request& req,
        httplib::Response& res
    );
    void handle_delete_block(
        const httplib::Request& req,
        httplib::Response& res
    );
    void handle_put_block(
        const httplib::Request& req,
        httplib::Response& res
    );
public:
    explicit Api(Storage& storage);
    void run();
    void stop();
};

#endif // API_HPP_