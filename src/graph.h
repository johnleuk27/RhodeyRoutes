#ifndef RHODEYROUTES_GRAPH_H
#define RHODEYROUTES_GRAPH_H

#include <cstddef>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace rr {

struct Edge {
    int to;
    double weight;  // meters
};

struct Node {
    double lat;
    double lon;
};

struct Graph {
    std::vector<Node> nodes;
    std::vector<std::vector<Edge>> adj;  // adj[u] = roads leaving u

    std::size_t edge_rows_read = 0;
    std::size_t duplicates_merged = 0;

    std::size_t node_count() const { return nodes.size(); }

    std::size_t edge_count() const {
        std::size_t total = 0;
        for (const auto& out : adj) total += out.size();
        return total;
    }
};

namespace detail {

inline std::ifstream open_or_throw(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("cannot open " + path +
                                 " (paths are relative to the working directory)");
    }
    return file;
}

// The CSVs are LF in git, but a Windows checkout has CRLF on disk. Windows
// text mode hides the \r; a Linux build reading that same checkout does not.
inline void strip_cr(std::string& line) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
}

inline std::string where(const std::string& path, std::size_t row) {
    return path + ":" + std::to_string(row) + ": ";
}

inline std::string next_field(std::istringstream& ss, const std::string& path, std::size_t row) {
    std::string field;
    if (!std::getline(ss, field, ',')) {
        throw std::runtime_error(where(path, row) + "too few columns");
    }
    return field;
}

inline int field_to_int(const std::string& s, const std::string& path, std::size_t row) {
    try {
        return std::stoi(s);
    } catch (const std::exception&) {
        throw std::runtime_error(where(path, row) + "expected an integer, got \"" + s + "\"");
    }
}

inline double field_to_double(const std::string& s, const std::string& path, std::size_t row) {
    try {
        return std::stod(s);
    } catch (const std::exception&) {
        throw std::runtime_error(where(path, row) + "expected a number, got \"" + s + "\"");
    }
}

inline void load_nodes(const std::string& path, Graph& g) {
    std::ifstream file = open_or_throw(path);

    std::string line;
    if (!std::getline(file, line)) throw std::runtime_error(path + ": file is empty");

    std::size_t row = 1;  // row 1 is the id,lat,lon header
    while (std::getline(file, line)) {
        ++row;
        strip_cr(line);
        if (line.empty()) continue;

        std::istringstream ss(line);
        const int id = field_to_int(next_field(ss, path, row), path, row);
        const double lat = field_to_double(next_field(ss, path, row), path, row);
        const double lon = field_to_double(next_field(ss, path, row), path, row);

        // Row order is the node index. Checked rather than assumed: if a
        // regenerated export ever broke this, coordinates would attach to the
        // wrong intersections and only A*'s heuristic would misbehave.
        if (id != static_cast<int>(g.nodes.size())) {
            throw std::runtime_error(where(path, row) + "expected id " +
                                     std::to_string(g.nodes.size()) + ", got " +
                                     std::to_string(id));
        }
        g.nodes.push_back(Node{lat, lon});
    }
}

inline void load_edges(const std::string& path, Graph& g) {
    std::ifstream file = open_or_throw(path);

    std::string line;
    if (!std::getline(file, line)) throw std::runtime_error(path + ": file is empty");

    g.adj.assign(g.nodes.size(), {});
    const int n = static_cast<int>(g.nodes.size());

    std::size_t row = 1;  // row 1 is the u,v,length header
    while (std::getline(file, line)) {
        ++row;
        strip_cr(line);
        if (line.empty()) continue;

        std::istringstream ss(line);
        const int u = field_to_int(next_field(ss, path, row), path, row);
        const int v = field_to_int(next_field(ss, path, row), path, row);
        const double length = field_to_double(next_field(ss, path, row), path, row);

        if (u < 0 || u >= n || v < 0 || v >= n) {
            throw std::runtime_error(where(path, row) + "endpoint out of range for " +
                                     std::to_string(n) + " nodes: " + std::to_string(u) +
                                     "," + std::to_string(v));
        }
        if (length < 0.0) {
            throw std::runtime_error(where(path, row) + "negative length breaks Dijkstra");
        }

        ++g.edge_rows_read;

        // Directed: this row is u->v only, never v->u.
        // Duplicate u,v rows exist, so keep the cheaper one. Out-degree on a
        // road network is single digits, so the scan is effectively constant.
        std::vector<Edge>& out = g.adj[u];
        bool merged = false;
        for (Edge& e : out) {
            if (e.to == v) {
                if (length < e.weight) e.weight = length;
                ++g.duplicates_merged;
                merged = true;
                break;
            }
        }
        if (!merged) out.push_back(Edge{v, length});
    }
}

}  // namespace detail

// Loads data/<region>/{nodes,edges}.csv. Throws std::runtime_error on any
// missing file or malformed row.
inline Graph load_region(const std::string& dir) {
    Graph g;
    detail::load_nodes(dir + "/nodes.csv", g);
    detail::load_edges(dir + "/edges.csv", g);
    return g;
}

}  // namespace rr

#endif  // RHODEYROUTES_GRAPH_H
