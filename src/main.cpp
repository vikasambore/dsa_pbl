#include "app/manager.hpp"
#include "core/validator.hpp"
#include "ui/http_server.hpp"

#include <cstdlib>
#include <cstring>
#include <iostream>

int main(int argc, char *argv[]) {
    AppManager app;
    if (!app.load_all()) {
        std::cerr << "Error: could not load data/taals.txt\n";
        return 1;
    }

    if (argc > 1 && std::strcmp(argv[1], "--check") == 0) {
        auto rq = app.query_range_strokes(1, 1, 8);
        std::cout << "Check OK: " << app.taal_count() << " taals, "
                  << app.tree().count_nodes() << " composition nodes, "
                  << app.hash_table().count() << " hash entries, "
                  << app.trie().node_count() << " trie nodes, "
                  << app.practice_heap().size() << " heap items, "
                  << "SegTree[1..8]=" << rq.sum << ".\n";
        return 0;
    }

    int port = 8080;
    if (argc > 2 && std::strcmp(argv[1], "--port") == 0) {
        int parsed = std::atoi(argv[2]);
        if (parsed > 0 && parsed <= 65535) port = parsed;
    }
    HttpServer server(app, port);
    return server.start() ? 0 : 1;
}
