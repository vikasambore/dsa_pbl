#include "ui/http_server.hpp"
#include "core/normalize.hpp"
#include "core/validator.hpp"
#include "ds/timeline.hpp"

#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
using SocketFd = SOCKET;
static constexpr SocketFd INVALID_FD = INVALID_SOCKET;
static void close_fd(SocketFd fd) { closesocket(fd); }
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
using SocketFd = int;
static constexpr SocketFd INVALID_FD = -1;
static void close_fd(SocketFd fd) { close(fd); }
#endif

static std::string json_escape(const std::string &s) {
    std::string out;
    out.reserve(s.size() + 4);
    for (char c : s) {
        if (c == '"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else out += c;
    }
    return out;
}

static std::string url_decode(const std::string &s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '+') {
            out += ' ';
        } else if (s[i] == '%' && i + 2 < s.size()) {
            int val = 0;
            std::istringstream is(s.substr(i + 1, 2));
            if (is >> std::hex >> val) {
                out += static_cast<char>(val);
                i += 2;
            }
        } else {
            out += s[i];
        }
    }
    return out;
}

static std::unordered_map<std::string, std::string> parse_params(const std::string &qs) {
    std::unordered_map<std::string, std::string> map;
    if (qs.empty()) return map;
    for (const auto &pair : str_split(qs, '&')) {
        size_t eq = pair.find('=');
        if (eq == std::string::npos) continue;
        map[url_decode(pair.substr(0, eq))] = url_decode(pair.substr(eq + 1));
    }
    return map;
}

static std::string get_param(const std::unordered_map<std::string, std::string> &m,
                             const std::string &key, const std::string &def = "") {
    auto it = m.find(key);
    return it == m.end() ? def : it->second;
}

static int get_int_param(const std::unordered_map<std::string, std::string> &m,
                         const std::string &key, int def = 0) {
    auto it = m.find(key);
    if (it == m.end() || it->second.empty()) return def;
    return std::atoi(it->second.c_str());
}

static std::string format_export_text(const TaalCycle &taal, const CompNode &node) {
    std::ostringstream out;
    ValidationResult v = validate_node(taal, node);
    out << "========================================\n";
    out << node.title << "\n";
    out << "========================================\n";
    out << "Form:      " << CompTree::kind_to_str(node.kind) << "\n";
    out << "Taal:      " << taal.name() << " (" << taal.total_matras() << " matras)\n";
    out << "Start:     Matra " << node.start_matra << "\n";
    out << "Layakari:  " << node.layakari << "x\n";
    if (node.kind == CompKind::Tihai) {
        out << "Tihai:     Repeat " << node.repeat_count << ", Gap " << node.gap_slots << "\n";
    }
    out << "Check:     " << v.message << "\n";
    out << "Bols:      " << node.bols.to_csv() << "\n\n";

    Timeline tl;
    tl.map_composition(taal, node);
    int cycle_slots = tl.total_matras() * tl.slots_per_matra();
    for (int a = 0; a < tl.avartans(); a++) {
        out << "Avartan " << (a + 1) << ":\n";
        int base = a * cycle_slots;
        out << "  Marker: ";
        for (int i = 0; i < cycle_slots; i++) {
            const SubBeatSlot *sl = tl.slot_at(base + i);
            if (sl->marker != BeatMarker::None && i > 0) out << "| ";
            out << std::left << std::setw(9) << sl->marker_label;
        }
        out << "|\n  Bol:    ";
        for (int i = 0; i < cycle_slots; i++) {
            const SubBeatSlot *sl = tl.slot_at(base + i);
            if (sl->marker != BeatMarker::None && i > 0) out << "| ";
            out << std::left << std::setw(9) << sl->symbol;
        }
        out << "|\n\n";
    }

    if (node.first_child) {
        out << "Variations:\n";
        for (const CompNode *c = node.first_child; c; c = c->next_sibling) {
            out << "  - [" << CompTree::kind_to_str(c->kind) << "] " << c->title
                << ": " << c->bols.to_csv() << "\n";
        }
    }
    return out.str();
}

static void write_node_json(std::ostringstream &os, const AppManager &app, const CompNode *node) {
    os << "{\"id\":" << node->id
       << ",\"title\":\"" << json_escape(node->title) << "\""
       << ",\"kind\":\"" << CompTree::kind_to_str(node->kind) << "\""
       << ",\"taal\":\"" << json_escape(node->taal_name) << "\""
       << ",\"layakari\":" << node->layakari
       << ",\"start_matra\":" << node->start_matra
       << ",\"repeat_count\":" << node->repeat_count
       << ",\"gap_slots\":" << node->gap_slots
       << ",\"parent_id\":" << (node->parent ? node->parent->id : -1)
       << ",\"bols\":[";

    bool first = true;
    for (BolNode *b = node->bols.head(); b; b = b->next) {
        if (!first) os << ",";
        first = false;
        os << "{\"symbol\":\"" << json_escape(b->symbol)
           << "\",\"is_rest\":" << (b->is_rest ? "true" : "false")
           << ",\"duration\":" << b->duration_slots << "}";
    }
    os << "]";

    TaalCycle *taal = app.find_taal(node->taal_name);
    if (taal) {
        ValidationResult v = validate_node(*taal, *node);
        os << ",\"validation\":{\"valid\":" << (v.valid ? "true" : "false")
           << ",\"total_slots\":" << v.total_slots
           << ",\"cycle_slots\":" << v.cycle_slots
           << ",\"avartans\":" << v.avartans
           << ",\"landing_matra\":" << v.landing_matra
           << ",\"message\":\"" << json_escape(v.message) << "\"}";

        Timeline tl;
        tl.map_composition(*taal, *node);
        os << ",\"timeline\":{\"total_matras\":" << tl.total_matras()
           << ",\"slots_per_matra\":" << tl.slots_per_matra()
           << ",\"avartans\":" << tl.avartans()
           << ",\"slots\":[";
        for (int i = 0; i < tl.total_slots(); i++) {
            const SubBeatSlot *sl = tl.slot_at(i);
            if (i > 0) os << ",";
            os << "{\"m\":" << sl->matra_no
               << ",\"sub\":" << sl->sub_index
               << ",\"sym\":\"" << json_escape(sl->symbol) << "\""
               << ",\"rest\":" << (sl->is_rest ? "true" : "false")
               << ",\"mark\":\"" << json_escape(sl->marker_label) << "\""
               << ",\"is_vibhag\":" << (sl->marker != BeatMarker::None ? "true" : "false")
               << "}";
        }
        os << "]}";
    } else {
        os << ",\"validation\":{\"valid\":false,\"message\":\"Taal not found.\"}";
        os << ",\"timeline\":null";
    }

    os << ",\"children\":[";
    bool first_c = true;
    for (CompNode *c = node->first_child; c; c = c->next_sibling) {
        if (!first_c) os << ",";
        first_c = false;
        write_node_json(os, app, c);
    }
    os << "]}";
}

static std::string build_state_json(const AppManager &app) {
    std::ostringstream os;
    os << "{\"current_day\":" << app.current_day() << ",\"taals\":[";
    for (int i = 0; i < app.taal_count(); i++) {
        TaalCycle *t = app.taal_at(i);
        if (i > 0) os << ",";
        os << "{\"name\":\"" << json_escape(t->name()) << "\""
           << ",\"total_matras\":" << t->total_matras()
           << ",\"num_vibhags\":" << t->num_vibhags()
           << ",\"vibhags\":[";
        for (int v = 0; v < t->num_vibhags(); v++) {
            if (v > 0) os << ",";
            os << t->vibhag_size(v);
        }
        os << "],\"beats\":[";
        TaalNode *cur = t->sam();
        for (int m = 0; m < t->total_matras(); m++, cur = cur->next) {
            if (m > 0) os << ",";
            os << "{\"matra\":" << cur->matra_no
               << ",\"vibhag\":" << cur->vibhag_no
               << ",\"marker\":\"" << json_escape(t->marker_label(cur)) << "\""
               << ",\"bol\":\"" << json_escape(cur->theka_bol) << "\""
               << ",\"vilambit\":\"" << json_escape(cur->vilambit_bol) << "\""
               << ",\"is_vibhag\":" << (cur->marker != BeatMarker::None ? "true" : "false")
               << "}";
        }
        os << "]}";
    }
    os << "],\"tree\":[";
    for (int i = 0; i < app.tree().root_count(); i++) {
        if (i > 0) os << ",";
        write_node_json(os, app, app.tree().root_at(i));
    }
    os << "],\"practice\":[";
    auto ranking = app.practice_heap().top_n(50);
    for (size_t i = 0; i < ranking.size(); i++) {
        if (i > 0) os << ",";
        os << "{\"comp_id\":" << ranking[i].comp_id
           << ",\"name\":\"" << json_escape(ranking[i].name) << "\""
           << ",\"last_day\":" << ranking[i].last_practiced_day
           << ",\"count\":" << ranking[i].practice_count
           << ",\"difficulty\":" << ranking[i].difficulty
           << ",\"score\":" << ranking[i].priority_score << "}";
    }
    os << "],\"stats\":{"
       << "\"taal_count\":" << app.taal_count()
       << ",\"tree_nodes\":" << app.tree().count_nodes()
       << ",\"hash_count\":" << app.hash_table().count()
       << ",\"hash_buckets\":" << app.hash_table().bucket_count()
       << ",\"hash_load\":" << app.hash_table().load_factor()
       << ",\"hash_max_chain\":" << app.hash_table().max_chain_len()
       << ",\"trie_nodes\":" << app.trie().node_count()
       << ",\"undo_depth\":" << app.history().undo_depth()
       << ",\"redo_depth\":" << app.history().redo_depth()
       << ",\"heap_size\":" << app.practice_heap().size()
       << "}}";
    return os.str();
}

static std::string read_file_bytes(const std::string &path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return "";
    std::ostringstream os;
    os << in.rdbuf();
    return os.str();
}

static void send_response(SocketFd client, int status, const std::string &status_text,
                          const std::string &content_type, const std::string &body,
                          const std::string &extra_headers = "") {
    std::ostringstream hdr;
    hdr << "HTTP/1.1 " << status << " " << status_text << "\r\n"
        << "Content-Type: " << content_type << "\r\n"
        << extra_headers
        << "Content-Length: " << body.size() << "\r\n"
        << "Connection: close\r\n\r\n";
    std::string resp = hdr.str() + body;
    size_t sent = 0;
    while (sent < resp.size()) {
        int n = send(client, resp.data() + sent, static_cast<int>(resp.size() - sent), 0);
        if (n <= 0) break;
        sent += static_cast<size_t>(n);
    }
}

static std::string read_http_request(SocketFd client) {
    std::string req;
    char buf[4096];
    size_t header_end = std::string::npos;
    size_t content_len = 0;

    while (true) {
        int n = recv(client, buf, sizeof(buf), 0);
        if (n <= 0) break;
        req.append(buf, static_cast<size_t>(n));

        if (header_end == std::string::npos) {
            header_end = req.find("\r\n\r\n");
            if (header_end != std::string::npos) {
                std::string hdrs = str_to_lower(req.substr(0, header_end));
                size_t cl = hdrs.find("content-length:");
                if (cl != std::string::npos) {
                    content_len = static_cast<size_t>(std::atoi(hdrs.c_str() + cl + 15));
                }
            }
        }
        if (header_end != std::string::npos && req.size() >= header_end + 4 + content_len) {
            break;
        }
    }
    return req;
}

static std::string slugify(const std::string &s) {
    std::string out;
    for (char c : s) {
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) {
            out += c;
        } else if (c == ' ' || c == '-' || c == '_') {
            out += '_';
        }
    }
    return out.empty() ? "composition" : out;
}

static std::string handle_api(AppManager &app, const std::string &method,
                              const std::string &path, const std::string &query,
                              const std::string &body) {
    auto params = parse_params(method == "GET" ? query : body);

    if (path == "/api/state") {
        return build_state_json(app);
    }
    if (path == "/api/autocomplete") {
        std::string q = get_param(params, "q");
        auto bols = app.trie().autocomplete(q, 15);
        auto ids = app.trie().search_comps_by_prefix(q, 15);
        std::ostringstream os;
        os << "{\"bols\":[";
        for (size_t i = 0; i < bols.size(); i++) {
            if (i > 0) os << ",";
            os << "\"" << json_escape(bols[i]) << "\"";
        }
        os << "],\"comps\":[";
        bool first = true;
        for (int id : ids) {
            CompNode *n = app.tree().find_by_id(id);
            if (!n) continue;
            if (!first) os << ",";
            first = false;
            os << "{\"id\":" << n->id << ",\"title\":\"" << json_escape(n->title) << "\"}";
        }
        os << "]}";
        return os.str();
    }
    if (path == "/api/lookup") {
        std::string name = get_param(params, "name");
        int bucket = -1;
        CompNode *n = app.hash_table().find(name, &bucket);
        std::ostringstream os;
        if (!n) {
            os << "{\"found\":false,\"bucket\":" << bucket << "}";
        } else {
            os << "{\"found\":true,\"id\":" << n->id
               << ",\"title\":\"" << json_escape(n->title)
               << "\",\"taal\":\"" << json_escape(n->taal_name)
               << "\",\"bucket\":" << bucket << "}";
        }
        return os.str();
    }
    if (path == "/api/tihai-calc") {
        std::string taal_name = get_param(params, "taal", "Teentaal");
        TaalCycle *t = app.find_taal(taal_name);
        if (!t) return "{\"options\":[]}";
        int start = get_int_param(params, "start", 1);
        int avartans = get_int_param(params, "avartans", 2);
        int gap = get_int_param(params, "gap", 4);
        int k = get_int_param(params, "k", 1);
        auto opts = calculate_tihai(*t, start, avartans, gap, 1, k);
        std::ostringstream os;
        os << "{\"options\":[";
        for (size_t i = 0; i < opts.size(); i++) {
            if (i > 0) os << ",";
            os << "{\"avartans\":" << opts[i].avartans
               << ",\"palla\":" << opts[i].palla_slots
               << ",\"gap\":" << opts[i].gap_slots << "}";
        }
        os << "]}";
        return os.str();
    }
    if (path == "/api/range-query") {
        int comp_id = get_int_param(params, "comp_id");
        int l = get_int_param(params, "l", 1);
        int r = get_int_param(params, "r", 4);
        RangeQueryResult q = app.query_range_strokes(comp_id, l, r);
        if (!q.ok) return "{\"ok\":false,\"error\":\"Invalid range or composition\"}";
        std::ostringstream os;
        os << "{\"ok\":true,\"total_matras\":" << q.total_matras
           << ",\"l\":" << q.l << ",\"r\":" << q.r
           << ",\"sum\":" << q.sum << ",\"per_matra\":[";
        for (size_t i = 0; i < q.per_matra.size(); i++) {
            if (i > 0) os << ",";
            os << q.per_matra[i];
        }
        os << "]}";
        return os.str();
    }
    if (path == "/api/taal/create" && method == "POST") {
        TaalCycle *t = app.add_taal(get_param(params, "name"),
                                    get_int_param(params, "total"),
                                    get_param(params, "vibhags"),
                                    get_param(params, "markers"),
                                    get_param(params, "theka"),
                                    get_param(params, "vilambit"));
        if (!t) {
            return "{\"ok\":false,\"error\":\"Check name, vibhag sum = total matras, markers count, and theka count.\"}";
        }
        return "{\"ok\":true,\"name\":\"" + json_escape(t->name()) + "\"}";
    }
    if (path == "/api/taal/vilambit" && method == "POST") {
        bool ok = app.update_taal_vilambit(get_param(params, "name"),
                                           get_param(params, "vilambit"));
        return ok ? "{\"ok\":true}" : "{\"ok\":false,\"error\":\"Bol count must match the taal's matra count.\"}";
    }
    if (path == "/api/bol/insert" && method == "POST") {
        bool ok = app.insert_bol(get_int_param(params, "comp_id"),
                                 get_int_param(params, "pos"),
                                 get_param(params, "symbol", "Dha"),
                                 get_int_param(params, "dur", 1));
        return ok ? "{\"ok\":true}" : "{\"ok\":false,\"error\":\"Insert failed\"}";
    }
    if (path == "/api/bol/edit" && method == "POST") {
        bool ok = app.edit_bol(get_int_param(params, "comp_id"),
                               get_int_param(params, "pos"),
                               get_param(params, "symbol", "Dha"),
                               get_int_param(params, "dur", -1));
        return ok ? "{\"ok\":true}" : "{\"ok\":false,\"error\":\"Edit failed\"}";
    }
    if (path == "/api/bol/delete" && method == "POST") {
        bool ok = app.delete_bol(get_int_param(params, "comp_id"),
                                 get_int_param(params, "pos"));
        return ok ? "{\"ok\":true}" : "{\"ok\":false,\"error\":\"Delete failed\"}";
    }
    if (path == "/api/comp/create" && method == "POST") {
        CompNode *n = app.create_composition(
            get_param(params, "title"),
            CompTree::str_to_kind(get_param(params, "kind", "KAYADA")),
            get_param(params, "taal", "Teentaal"),
            get_param(params, "bols", "Dha"),
            get_int_param(params, "start", 1),
            get_int_param(params, "layakari", 1),
            get_int_param(params, "repeat", 1),
            get_int_param(params, "gap", 0),
            get_int_param(params, "difficulty", 2),
            get_int_param(params, "parent_id", -1));
        if (!n) return "{\"ok\":false,\"error\":\"Invalid input or duplicate name\"}";
        return "{\"ok\":true,\"id\":" + std::to_string(n->id) + "}";
    }
    if (path == "/api/comp/update" && method == "POST") {
        bool ok = app.update_composition_meta(
            get_int_param(params, "comp_id"),
            get_int_param(params, "start", 1),
            get_int_param(params, "layakari", 1),
            get_int_param(params, "repeat", 1),
            get_int_param(params, "gap", 0));
        return ok ? "{\"ok\":true}" : "{\"ok\":false,\"error\":\"Invalid composition settings\"}";
    }
    if (path == "/api/comp/delete" && method == "POST") {
        bool ok = app.delete_composition(get_int_param(params, "comp_id"));
        return ok ? "{\"ok\":true}" : "{\"ok\":false,\"error\":\"Composition not found\"}";
    }
    if (path == "/api/undo" && method == "POST") {
        return app.undo() ? "{\"ok\":true}" : "{\"ok\":false,\"error\":\"Undo stack empty\"}";
    }
    if (path == "/api/redo" && method == "POST") {
        return app.redo() ? "{\"ok\":true}" : "{\"ok\":false,\"error\":\"Redo stack empty\"}";
    }
    if (path == "/api/practice/mark" && method == "POST") {
        bool ok = app.mark_practiced(get_int_param(params, "comp_id"));
        return ok ? "{\"ok\":true}" : "{\"ok\":false,\"error\":\"Item not in heap\"}";
    }
    if (path == "/api/save" && method == "POST") {
        return app.save_all() ? "{\"ok\":true}" : "{\"ok\":false,\"error\":\"Save failed\"}";
    }

    return "{\"error\":\"Unknown endpoint\"}";
}

HttpServer::HttpServer(AppManager &app, int port) : app_(app), port_(port) {}

bool HttpServer::start() {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        std::cerr << "Error: WSAStartup failed.\n";
        return false;
    }
#endif

    SocketFd server = socket(AF_INET, SOCK_STREAM, 0);
    if (server == INVALID_FD) {
        std::cerr << "Error: could not create socket.\n";
        return false;
    }

    int opt = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char *>(&opt), sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<unsigned short>(port_));
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    if (bind(server, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) != 0) {
        std::cerr << "Error: bind failed on port " << port_ << ".\n";
        close_fd(server);
        return false;
    }

    if (listen(server, 16) != 0) {
        std::cerr << "Error: listen failed.\n";
        close_fd(server);
        return false;
    }

    std::cout << "Tabla Composition Manager GUI running at http://localhost:" << port_ << "\n";
    std::cout << "Press Ctrl+C to stop.\n";

    while (true) {
        SocketFd client = accept(server, nullptr, nullptr);
        if (client == INVALID_FD) continue;

        std::string req = read_http_request(client);
        size_t line_end = req.find("\r\n");
        if (line_end == std::string::npos) {
            close_fd(client);
            continue;
        }

        std::istringstream first(req.substr(0, line_end));
        std::string method, target;
        first >> method >> target;

        std::string path = target;
        std::string query;
        size_t qpos = target.find('?');
        if (qpos != std::string::npos) {
            path = target.substr(0, qpos);
            query = target.substr(qpos + 1);
        }

        size_t body_pos = req.find("\r\n\r\n");
        std::string body = (body_pos != std::string::npos) ? req.substr(body_pos + 4) : "";

        if (path == "/api/comp/export") {
            auto params = parse_params(query);
            int id = get_int_param(params, "id");
            CompNode *node = app_.tree().find_by_id(id);
            TaalCycle *taal = node ? app_.find_taal(node->taal_name) : nullptr;
            if (!node || !taal) {
                send_response(client, 404, "Not Found", "text/plain", "Composition not found");
            } else {
                std::string txt = format_export_text(*taal, *node);
                std::string hdr = "Content-Disposition: attachment; filename=\"" +
                                  slugify(node->title) + ".txt\"\r\n";
                send_response(client, 200, "OK", "text/plain; charset=utf-8", txt, hdr);
            }
        } else if (path.rfind("/api/", 0) == 0) {
            std::string json = handle_api(app_, method, path, query, body);
            send_response(client, 200, "OK", "application/json; charset=utf-8", json);
        } else if (path == "/" || path == "/index.html") {
            std::string html = read_file_bytes("web/index.html");
            send_response(client, html.empty() ? 404 : 200, html.empty() ? "Not Found" : "OK",
                          "text/html; charset=utf-8", html.empty() ? "Missing web/index.html" : html);
        } else if (path == "/style.css") {
            std::string css = read_file_bytes("web/style.css");
            send_response(client, 200, "OK", "text/css; charset=utf-8", css);
        } else if (path == "/app.js") {
            std::string js = read_file_bytes("web/app.js");
            send_response(client, 200, "OK", "application/javascript; charset=utf-8", js);
        } else {
            send_response(client, 404, "Not Found", "text/plain", "Not Found");
        }
        close_fd(client);
    }

    close_fd(server);
#ifdef _WIN32
    WSACleanup();
#endif
    return true;
}
