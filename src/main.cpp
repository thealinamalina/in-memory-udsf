#include "storage.hpp"
#include "api.hpp"

int main() {
    Storage storage;
    Record record;
    record.meta = {
        {"name", "test"},
        {"version", 1}
    };
    storage.put_record("realm1", "storage1", "record1", record);
    Api api(storage);
    api.run();
}