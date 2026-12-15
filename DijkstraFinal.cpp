#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <queue>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <unordered_map>
#include <vector>

using namespace std;

// roads_for_cpp.csv harus sudah berisi sisi terarah.
// Satuan internal: biaya 0.001 rupiah, waktu detik, jarak meter.
struct Edge
{
    int to;
    string edge_id;
    long long cost_millirupiah;
    long long time_seconds;
    long long distance_meters;
};
struct Label
{
    long long cost = numeric_limits<long long>::max() / 4;
    long long time = numeric_limits<long long>::max() / 4;
    long long distance = numeric_limits<long long>::max() / 4;
};
struct State
{
    long long cost, time, distance;
    int node;
    bool operator>(const State &other) const
    {
        return tie(cost, time, distance, node) > tie(other.cost, other.time, other.distance, other.node);
    }
};
struct Previous
{
    int node = -1;
    string edge_id;
};
struct RawEdge
{
    string edge_id, from, to;
    double distance_km, time_minutes;
};

const long long INF = numeric_limits<long long>::max() / 4;

vector<string> parseCsvLine(const string &line)
{
    vector<string> fields;
    string field;
    bool quoted = false;
    for (size_t i = 0; i < line.size(); ++i)
    {
        char c = line[i];
        if (c == '"')
        {
            if (quoted && i + 1 < line.size() && line[i + 1] == '"')
            {
                field += '"';
                ++i;
            }
            else
                quoted = !quoted;
        }
        else if (c == ',' && !quoted)
        {
            fields.push_back(field);
            field.clear();
        }
        else if (c != '\r')
            field += c;
    }
    if (quoted)
        throw runtime_error("Tanda kutip CSV tidak berpasangan.");
    fields.push_back(field);
    return fields;
}
string csvEscape(const string &value)
{
    string escaped;
    for (char c : value)
        escaped += (c == '"' ? "\"\"" : string(1, c));
    if (value.find_first_of(",\"\r\n") != string::npos)
        return "\"" + escaped + "\"";
    return escaped;
}
unordered_map<string, size_t> headerMap(const vector<string> &header)
{
    unordered_map<string, size_t> result;
    for (size_t i = 0; i < header.size(); ++i)
        result[header[i]] = i;
    return result;
}
size_t column(const unordered_map<string, size_t> &columns, const string &name, const string &file)
{
    auto it = columns.find(name);
    if (it == columns.end())
        throw runtime_error("Kolom " + name + " tidak ada di " + file);
    return it->second;
}
string fieldAt(const vector<string> &row, size_t i, const string &file)
{
    if (i >= row.size())
        throw runtime_error("Jumlah kolom salah di " + file);
    return row[i];
}
double number(const string &text, const string &field, const string &file)
{
    size_t used = 0;
    double value;
    try
    {
        value = stod(text, &used);
    }
    catch (...)
    {
        throw runtime_error("Nilai " + field + " bukan angka di " + file);
    }
    if (used != text.size() || !isfinite(value) || value < 0)
        throw runtime_error("Nilai " + field + " harus angka nonnegatif di " + file);
    return value;
}
vector<RawEdge> readRoads(const string &fileName)
{
    ifstream file(fileName);
    if (!file)
        throw runtime_error("Tidak bisa membuka " + fileName);
    string line;
    if (!getline(file, line))
        throw runtime_error("File kosong: " + fileName);
    auto h = headerMap(parseCsvLine(line));
    size_t id = column(h, "edge_id", fileName);
    size_t from = column(h, "from_node", fileName);
    size_t to = column(h, "to_node", fileName);
    size_t distance = column(h, "distance_km", fileName);
    size_t time = column(h, "travel_time_minutes", fileName);
    vector<RawEdge> result;
    size_t lineNo = 1;
    while (getline(file, line))
    {
        ++lineNo;
        if (line.empty() || line == "\r")
            continue;
        auto row = parseCsvLine(line);
        try
        {
            RawEdge e{fieldAt(row, id, fileName), fieldAt(row, from, fileName), fieldAt(row, to, fileName), number(fieldAt(row, distance, fileName), "distance_km", fileName), number(fieldAt(row, time, fileName), "travel_time_minutes", fileName)};
            if (e.edge_id.empty() || e.from.empty() || e.to.empty())
                throw runtime_error("edge_id/from_node/to_node tidak boleh kosong");
            result.push_back(e);
        }
        catch (const exception &ex)
        {
            throw runtime_error(fileName + " baris " + to_string(lineNo) + ": " + ex.what());
        }
    }
    return result;
}
vector<string> readLocations(const string &fileName)
{
    ifstream file(fileName);
    if (!file)
        throw runtime_error("Tidak bisa membuka " + fileName);
    string line;
    if (!getline(file, line))
        throw runtime_error("File kosong: " + fileName);
    auto h = headerMap(parseCsvLine(line));
    size_t id = column(h, "node_id", fileName);
    vector<string> result;
    unordered_map<string, bool> seen;
    while (getline(file, line))
    {
        if (line.empty() || line == "\r")
            continue;
        auto row = parseCsvLine(line);
        string value = fieldAt(row, id, fileName);
        if (!value.empty() && !seen[value])
        {
            result.push_back(value);
            seen[value] = true;
        }
    }
    if (result.empty())
        throw runtime_error("Tidak ada lokasi di " + fileName);
    return result;
}
long long addSafe(long long a, long long b)
{
    return (b > 0 && a > INF - b) ? INF : a + b;
}
void writeMatrix(const string &fileName, const vector<string> &locations, const vector<vector<Label>> &labels, int kind)
{
    ofstream out(fileName);
    if (!out)
        throw runtime_error("Tidak bisa membuat " + fileName);
    out << "from_node";
    for (const auto &id : locations)
        out << ',' << csvEscape(id);
    out << '\n'
        << fixed << setprecision(3);
    for (size_t i = 0; i < locations.size(); ++i)
    {
        out << csvEscape(locations[i]);
        for (size_t j = 0; j < locations.size(); ++j)
        {
            const Label &x = labels[i][j];
            out << ',';
            if (x.cost == INF)
                continue;
            if (kind == 0)
                out << llround(static_cast<double>(x.cost) / 1000.0);
            else if (kind == 1)
                out << static_cast<double>(x.distance) / 1000.0;
            else
                out << static_cast<double>(x.time) / 60.0;
        }
        out << '\n';
    }
}
string join(const vector<string> &values)
{
    ostringstream out;
    for (size_t i = 0; i < values.size(); ++i)
    {
        if (i)
            out << " -> ";
        out << values[i];
    }
    return out.str();
}
int main(int argc, char *argv[])
{
    try
    {
        if (argc != 9)
        {
            cerr << "Usage: dijkstra roads_for_cpp.csv locations.csv " << "cost_matrix.csv distance_matrix.csv time_matrix.csv paths.csv " << "fuel_efficiency_km_per_liter fuel_price_per_liter_idr\n";
            return 1;
        }
        string roadsFile = argv[1], locationsFile = argv[2], costFile = argv[3];
        string distanceFile = argv[4], timeFile = argv[5], pathsFile = argv[6];
        double efficiency = number(argv[7], "fuel_efficiency", "arguments");
        double fuelPrice = number(argv[8], "fuel_price", "arguments");
        if (efficiency <= 0)
            throw runtime_error("Efisiensi BBM harus lebih besar dari 0.");

        auto rawEdges = readRoads(roadsFile);
        auto locations = readLocations(locationsFile);
        vector<string> nodeIds;
        unordered_map<string, int> indexOf;
        auto addNode = [&](const string &id)
        {
            auto it = indexOf.find(id);
            if (it != indexOf.end())
                return it->second;
            int i = static_cast<int>(nodeIds.size());
            nodeIds.push_back(id);
            indexOf[id] = i;
            return i;
        };
        for (const auto &e : rawEdges)
        {
            addNode(e.from);
            addNode(e.to);
        }
        for (const auto &id : locations)
            addNode(id);

        vector<vector<Edge>> graph(nodeIds.size());
        for (const auto &e : rawEdges)
        {
            long long meters = llround(e.distance_km * 1000.0);
            long long seconds = llround(e.time_minutes * 60.0);
            long long milliCost = llround((e.distance_km / efficiency * fuelPrice) * 1000.0);
            graph[indexOf.at(e.from)].push_back(
                {indexOf.at(e.to), e.edge_id, milliCost, seconds, meters});
        }

        ofstream paths(pathsFile);
        if (!paths)
            throw runtime_error("Tidak bisa membuat " + pathsFile);
        paths << "from_node,to_node,status,cost_rupiah,distance_km,"
                 "travel_time_minutes,estimated_fuel_liters,path_nodes,path_edges\n";
        paths << fixed << setprecision(3);

        vector<vector<Label>> all(locations.size(), vector<Label>(locations.size()));
        for (size_t si = 0; si < locations.size(); ++si)
        {
            int source = indexOf.at(locations[si]);
            vector<Label> best(nodeIds.size());
            vector<Previous> previous(nodeIds.size());
            priority_queue<State, vector<State>, greater<State>> pq;
            best[source] = {0, 0, 0};
            pq.push({0, 0, 0, source});

            while (!pq.empty())
            {
                State current = pq.top();
                pq.pop();
                const Label &known = best[current.node];
                if (tie(current.cost, current.time, current.distance) !=
                    tie(known.cost, known.time, known.distance))
                    continue;

                for (const Edge &edge : graph[current.node])
                {
                    Label candidate{
                        addSafe(current.cost, edge.cost_millirupiah),
                        addSafe(current.time, edge.time_seconds),
                        addSafe(current.distance, edge.distance_meters)};
                    Label &old = best[edge.to];
                    if (tie(candidate.cost, candidate.time, candidate.distance) <
                        tie(old.cost, old.time, old.distance))
                    {
                        old = candidate;
                        previous[edge.to] = {current.node, edge.edge_id};
                        pq.push({candidate.cost, candidate.time, candidate.distance, edge.to});
                    }
                }
            }

            for (size_t ti = 0; ti < locations.size(); ++ti)
            {
                int target = indexOf.at(locations[ti]);
                const Label &result = best[target];
                all[si][ti] = result;
                paths << csvEscape(locations[si]) << ',' << csvEscape(locations[ti]) << ',';
                if (result.cost == INF)
                {
                    paths << "UNREACHABLE,,,,,,\n";
                    continue;
                }

                vector<string> nodePath, edgePath;
                int cursor = target;
                nodePath.push_back(nodeIds[cursor]);
                while (cursor != source)
                {
                    if (previous[cursor].node < 0)
                    {
                        nodePath.clear();
                        edgePath.clear();
                        break;
                    }
                    edgePath.push_back(previous[cursor].edge_id);
                    cursor = previous[cursor].node;
                    nodePath.push_back(nodeIds[cursor]);
                }
                reverse(nodePath.begin(), nodePath.end());
                reverse(edgePath.begin(), edgePath.end());

                double km = static_cast<double>(result.distance) / 1000.0;
                double minutes = static_cast<double>(result.time) / 60.0;
                long long rupiah = llround(static_cast<double>(result.cost) / 1000.0);
                paths << "OK," << rupiah << ',' << km << ',' << minutes << ',' << km / efficiency << ',' << csvEscape(join(nodePath)) << ',' << csvEscape(join(edgePath)) << '\n';
            }
        }

        writeMatrix(costFile, locations, all, 0);
        writeMatrix(distanceFile, locations, all, 1);
        writeMatrix(timeFile, locations, all, 2);
        cout << "Dijkstra selesai. Lokasi: " << locations.size() << ", ruas terarah: " << rawEdges.size() << '\n';
        cout << "Dibuat: " << costFile << ", " << distanceFile << ", " << timeFile << ", " << pathsFile << '\n';
        return 0;
    }
    catch (const exception &e)
    {
        cerr << "Error: " << e.what() << '\n';
        return 2;
    }
}
