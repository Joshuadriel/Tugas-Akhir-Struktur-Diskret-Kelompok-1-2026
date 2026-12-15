// Library yang dibutuhkan program. Setiap header menyediakan fungsi/tipe tertentu.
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

// Agar kita bisa menulis cout, vector, string, dan sebagainya tanpa awalan std::.
using namespace std;

// Catatan data: setiap baris CSV merepresentasikan satu arah perjalanan dari satu node ke node lain.
// Satuan internal dibuat berupa bilangan bulat agar perhitungan rute tidak mudah terganggu pembulatan double.
// roads_for_cpp.csv harus sudah berisi sisi terarah.
// Satuan internal: biaya 0.001 rupiah, waktu detik, jarak meter.

// MEWAKILI 1 RUAS JALAN
// Edge = satu ruas jalan / satu sisi pada graph.
// Setiap Edge disimpan di adjacency list milik node asal.
// Untuk setiap komponen dari graf Djikstra akan direpresentasikan melalui struct dari C++
struct Edge
{
    int to;
    string edge_id;
    long long cost_millirupiah;
    long long time_seconds;
    long long distance_meters;
};

// INI BAGIAN BUAT KITA MENYIMPAN HASIL DARI DIJKSTRA
// Label = total bobot suatu rute dari source ke sebuah node.
// Program membandingkan rute secara berurutan: biaya dahulu, lalu waktu, lalu jarak.
// Nilai awal sangat besar (INF), artinya node tersebut belum memiliki rute yang diketahui.
struct Label
{
    long long cost = numeric_limits<long long>::max() / 4;
    long long time = numeric_limits<long long>::max() / 4;
    long long distance = numeric_limits<long long>::max() / 4;
};
// State = satu kandidat node yang sedang menunggu diproses oleh priority_queue.
// Berbeda dari Label, State juga menyimpan nomor node yang sedang dituju.
struct State
{
    long long cost, time, distance;
    int node;
    // Membuat State bisa dibandingkan oleh priority_queue dengan urutan tuple ini.
    // Membandingkan cost, time, distance, lalu node sebagai pemecah seri (tie-breaker).
    bool operator>(const State &other) const
    {
        return tie(cost, time, distance, node) > tie(other.cost, other.time, other.distance, other.node);
    }
};

// BUAT NYIMPAN PARENT SUPAYA TIDAK HILANG
// Previous menyimpan jejak asal sebuah node pada rute terbaik yang ditemukan.
// Informasi ini dipakai nanti untuk membangun kembali jalur dari tujuan ke source.
struct Previous
{
    int node = -1;
    string edge_id;
};

// BUAT NYIMPAN DATA MENTAH DARI CSV
// RawEdge menyimpan data jalan mentah sebagaimana dibaca dari CSV.
// Nilai jarak dan waktu masih berupa double dalam km dan menit.
struct RawEdge
{
    string edge_id, from, to;
    double distance_km, time_minutes;
};

const long long INF = numeric_limits<long long>::max() / 4;

// GUNANYA SUPAYA DIA BISA SIMPAN SATU LINE TERUS DIKASI TANDA " SUPAYA DIA TUH BISA MASUK KE VECTOR<string>
// Memecah satu baris CSV menjadi beberapa kolom.
// Fungsi ini tidak sekadar split berdasarkan koma: koma di dalam tanda kutip harus dianggap bagian dari isi kolom.
vector<string> parseCsvLine(const string &line)
{
    vector<string> fields;
    string field;
    // true berarti posisi parser sedang berada di dalam teks yang dibungkus tanda kutip CSV.
    bool quoted = false;
    for (size_t i = 0; i < line.size(); ++i)
    {
        char c = line[i];
        if (c == '"')
        {
            // Dalam CSV, dua tanda kutip berurutan ("") di dalam kolom bertanda kutip berarti satu tanda kutip literal.
            if (quoted && i + 1 < line.size() && line[i + 1] == '"')
            {
                field += '"';
                ++i;
            }
            // Waktu internal detik diubah kembali menjadi menit.
            else
                // Tanda kutip tunggal membuka atau menutup area teks yang dikutip.
                quoted = !quoted;
        }
        // Koma hanya memisahkan kolom jika parser sedang tidak berada di dalam tanda kutip.
        else if (c == ',' && !quoted)
        {
            fields.push_back(field);
            field.clear();
        }
        else if (c != '\r')
            field += c;
    }
    // Jika baris berakhir saat masih di dalam tanda kutip, format CSV-nya tidak valid.
    if (quoted)
        throw runtime_error("Tanda kutip CSV tidak berpasangan.");
    fields.push_back(field);
    return fields;
}

// Mengubah teks agar aman ditulis kembali sebagai satu kolom CSV.
// Jika ada koma, tanda kutip, atau baris baru, seluruh nilai perlu dibungkus tanda kutip.
string csvEscape(const string &value)
{
    string escaped;
    for (char c : value)
        escaped += (c == '"' ? "\"\"" : string(1, c));
    if (value.find_first_of(",\"\r\n") != string::npos)
        return "\"" + escaped + "\"";
    return escaped;
}

// INI BUAT AKSES KOLOM BERDASARKAN NAMA
// Membuat peta: nama kolom -> indeks kolom.
// Contoh: header "from_node" di posisi 1 akan disimpan sebagai header["from_node"] = 1.
unordered_map<string, size_t> headerMap(const vector<string> &header)
{
    unordered_map<string, size_t> result;
    for (size_t i = 0; i < header.size(); ++i)
        result[header[i]] = i;
    return result;
}
// Mengambil indeks kolom berdasarkan nama. Program berhenti dengan pesan error jika kolom tidak ditemukan.
size_t column(const unordered_map<string, size_t> &columns, const string &name, const string &file)
{
    auto it = columns.find(name);
    if (it == columns.end())
        throw runtime_error("Kolom " + name + " tidak ada di " + file);
    return it->second;
}
// Mengambil isi kolom ke-i dari satu baris CSV, sambil memeriksa agar indeksnya tidak di luar batas.
string fieldAt(const vector<string> &row, size_t i, const string &file)
{
    if (i >= row.size())
        throw runtime_error("Jumlah kolom salah di " + file);
    return row[i];
}
// Mengubah teks menjadi angka double dan memvalidasi hasilnya.
// Nilai kosong, teks nonangka, angka tak hingga/NaN, dan angka negatif akan ditolak.
double number(const string &text, const string &field, const string &file)
{
    size_t used = 0;
    double value;
    try
    {
        // stod mengubah string menjadi double. 'used' mencatat berapa karakter yang berhasil dibaca.
        value = stod(text, &used);
    }
    catch (...)
    {
        throw runtime_error("Nilai " + field + " bukan angka di " + file);
    }
    // Pastikan seluruh teks adalah angka yang valid, nilainya finite, dan tidak negatif.
    if (used != text.size() || !isfinite(value) || value < 0)
        throw runtime_error("Nilai " + field + " harus angka nonnegatif di " + file);
    return value;
}
// Membaca file ruas jalan.
// Hasilnya berupa daftar Edge mentah; graph belum dibentuk di fungsi ini.
vector<RawEdge> readRoads(const string &fileName)
{
    ifstream file(fileName);
    if (!file)
        throw runtime_error("Tidak bisa membuka " + fileName);
    string line;
    if (!getline(file, line))
        throw runtime_error("File kosong: " + fileName);

    // Baca baris pertama sebagai header, lalu buat peta nama kolom ke indeksnya.
    auto h = headerMap(parseCsvLine(line));
    size_t id = column(h, "edge_id", fileName);
    size_t from = column(h, "from_node", fileName);
    size_t to = column(h, "to_node", fileName);
    size_t distance = column(h, "distance_km", fileName);
    size_t time = column(h, "travel_time_minutes", fileName);
    vector<RawEdge> result;
    size_t lineNo = 1;

    // Baca sisa file satu baris demi satu baris.
    while (getline(file, line))
    {
        ++lineNo;
        if (line.empty() || line == "\r")
            continue;
        auto row = parseCsvLine(line);
        try
        {
            // Bentuk satu ruas jalan dari kolom CSV: ID sisi, node asal, node tujuan, jarak, dan waktu.
            RawEdge e{fieldAt(row, id, fileName), fieldAt(row, from, fileName), fieldAt(row, to, fileName), number(fieldAt(row, distance, fileName), "distance_km", fileName), number(fieldAt(row, time, fileName), "travel_time_minutes", fileName)};
            if (e.edge_id.empty() || e.from.empty() || e.to.empty())
                throw runtime_error("edge_id/from_node/to_node tidak boleh kosong");
            // Simpan ruas yang sudah lolos validasi ke daftar hasil.
            result.push_back(e);
        }
        // Tambahkan nama file dan nomor baris agar sumber data yang bermasalah mudah ditemukan.
        catch (const exception &ex)
        {
            throw runtime_error(fileName + " baris " + to_string(lineNo) + ": " + ex.what());
        }
    }
    return result;
}

// Membaca daftar node lokasi yang matriks hasilnya ingin dibuat.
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

    // Dipakai untuk mencegah node yang sama dimasukkan berkali-kali.
    unordered_map<string, bool> seen;
    while (getline(file, line))
    {
        if (line.empty() || line == "\r")
            continue;
        auto row = parseCsvLine(line);
        string value = fieldAt(row, id, fileName);
        // Abaikan ID kosong dan hanya simpan kemunculan pertama dari setiap node.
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

// Penjumlahan dengan perlindungan overflow.
// Jika a + b akan melewati INF, kembalikan INF saja.
long long addSafe(long long a, long long b)
{
    return (b > 0 && a > INF - b) ? INF : a + b;
}

// Menulis salah satu matriks pasangan lokasi ke file CSV.
// kind menentukan metrik yang ditulis: 0 = biaya, 1 = jarak, 2 = waktu.
void writeMatrix(const string &fileName, const vector<string> &locations, const vector<vector<Label>> &labels, int kind)
{
    ofstream out(fileName);
    if (!out)
        throw runtime_error("Tidak bisa membuat " + fileName);
    out << "from_node";
    // Pastikan lokasi yang diminta tetap terdaftar, walaupun tidak muncul pada ruas jalan.
    for (const auto &id : locations)
        out << ',' << csvEscape(id);
    out << '\n'
        << fixed << setprecision(3);
    // Setiap iterasi menulis satu baris matriks: asal = locations[i].
    for (size_t i = 0; i < locations.size(); ++i)
    {
        out << csvEscape(locations[i]);
        for (size_t j = 0; j < locations.size(); ++j)
        {
            // Ambil hasil rute terbaik dari lokasi i menuju lokasi j.
            const Label &x = labels[i][j];
            out << ',';
            // Jika biaya masih INF, berarti tidak ada rute yang ditemukan; sel CSV dibiarkan kosong.
            if (x.cost == INF)
                continue;
            // Biaya disimpan internal dalam 0.001 rupiah, jadi dibagi 1000 saat ditulis.
            if (kind == 0)
                out << llround(static_cast<double>(x.cost) / 1000.0);
            // Jarak internal meter diubah kembali menjadi kilometer.
            else if (kind == 1)
                out << static_cast<double>(x.distance) / 1000.0;
            else
                out << static_cast<double>(x.time) / 60.0;
        }
        out << '\n';
    }
}
// Menggabungkan daftar ID menjadi satu string dengan pemisah " -> ".
// Dipakai agar jalur node dan jalur edge mudah dibaca dalam satu kolom CSV.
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
// Titik awal program.
// argc = jumlah argumen command line; argv = isi argumen tersebut.
// Kode akan dibaca dimulai dari main sembari memanggil object/function lainnya
int main(int argc, char *argv[])
{
    try
    {
        // Program mengharapkan 8 argumen setelah nama executable.
        if (argc != 9)
        {
            cerr << "Usage: dijkstra roads_for_cpp.csv locations.csv " << "cost_matrix.csv distance_matrix.csv time_matrix.csv paths.csv " << "fuel_efficiency_km_per_liter fuel_price_per_liter_idr\n";
            return 1;
        }
        // Ambil nama file input dan output dari argumen command line.
        string roadsFile = argv[1], locationsFile = argv[2], costFile = argv[3];
        string distanceFile = argv[4], timeFile = argv[5], pathsFile = argv[6];
        // Baca efisiensi kendaraan (km per liter) dan harga BBM per liter.
        double efficiency = number(argv[7], "fuel_efficiency", "arguments");
        double fuelPrice = number(argv[8], "fuel_price", "arguments");
        if (efficiency <= 0)
            throw runtime_error("Efisiensi BBM harus lebih besar dari 0.");

        // Baca data ruas jalan dan daftar lokasi dari dua file CSV.
        auto rawEdges = readRoads(roadsFile);
        auto locations = readLocations(locationsFile);
        // nodeIds menyimpan semua ID node dalam bentuk indeks integer.
        // Graph memakai indeks 0..N-1 agar akses vector lebih cepat daripada memakai string sebagai indeks.
        vector<string> nodeIds;
        // Kebalikan dari nodeIds: mengubah ID node berbentuk string menjadi indeks integer.
        unordered_map<string, int> indexOf;
        // Lambda untuk memastikan sebuah ID node sudah punya indeks.
        // Jika sudah ada, kembalikan indeks lama; jika belum, tambahkan ke nodeIds dan indexOf.
        auto addNode = [&](const string &id)
        {
            auto it = indexOf.find(id);
            if (it != indexOf.end())
                return it->second;
            // Indeks baru adalah ukuran nodeIds sebelum node baru dimasukkan.
            int i = static_cast<int>(nodeIds.size());
            nodeIds.push_back(id);
            indexOf[id] = i;
            return i;
        };
        // Masukkan semua node asal dan tujuan dari setiap ruas ke daftar node.
        for (const auto &e : rawEdges)
        {
            addNode(e.from);
            addNode(e.to);
        }
        for (const auto &id : locations)
            addNode(id);

        // Membuat adjacency list: graph[u] berisi semua sisi keluar dari node u.
        // Karena datanya terarah, sisi u -> v tidak otomatis membuat sisi v -> u.
        vector<vector<Edge>> graph(nodeIds.size());
        for (const auto &e : rawEdges)
        {
            // Konversi kilometer ke meter dan bulatkan ke bilangan bulat terdekat.
            long long meters = llround(e.distance_km * 1000.0);
            // Konversi menit ke detik.
            long long seconds = llround(e.time_minutes * 60.0);
            // Perkiraan biaya BBM = (jarak / efisiensi km per liter) * harga per liter.
            // Dikali 1000 agar biaya disimpan dalam satuan 0.001 rupiah.
            long long milliCost = llround((e.distance_km / efficiency * fuelPrice) * 1000.0);
            // Tambahkan sisi terarah dari node asal ke node tujuan pada adjacency list.
            graph[indexOf.at(e.from)].push_back(
                {indexOf.at(e.to), e.edge_id, milliCost, seconds, meters});
        }

        // Buka file untuk menulis detail rute setiap pasangan lokasi.
        ofstream paths(pathsFile);
        if (!paths)
            throw runtime_error("Tidak bisa membuat " + pathsFile);
        paths << "from_node,to_node,status,cost_rupiah,distance_km,"
                 "travel_time_minutes,estimated_fuel_liters,path_nodes,path_edges\n";
        paths << fixed << setprecision(3);

        // Menyimpan hasil terbaik semua pasangan lokasi.
        // Baris = lokasi asal, kolom = lokasi tujuan.
        vector<vector<Label>> all(locations.size(), vector<Label>(locations.size()));
        // Jalankan Dijkstra sekali untuk setiap lokasi sebagai source.
        // Dengan begitu, satu eksekusi menghasilkan rute dari setiap lokasi ke semua lokasi lainnya.
        for (size_t si = 0; si < locations.size(); ++si)
        {
            // Inisiasi dari Djikstranya
            // Ubah ID lokasi asal menjadi indeks node di graph.
            int source = indexOf.at(locations[si]);
            // best[v] menyimpan label/rangkuman rute terbaik yang saat ini diketahui dari source ke node v.
            // Semua awalnya INF, kecuali source yang jaraknya ke dirinya sendiri adalah nol.
            vector<Label> best(nodeIds.size());
            // previous[v] menyimpan node sebelum v dan ID ruas yang dipakai untuk mencapai v.
            vector<Previous> previous(nodeIds.size());
            // Min-priority queue: State dengan tuple (cost, time, distance, node) terkecil keluar lebih dahulu.
            // greater<State> memakai operator> yang didefinisikan di struct State.
            priority_queue<State, vector<State>, greater<State>> pq;
            // Jarak dari source ke dirinya sendiri adalah nol untuk biaya, waktu, dan jarak.
            best[source] = {0, 0, 0};
            // Masukkan kondisi awal source ke antrean prioritas.
            pq.push({0, 0, 0, source});

            // Proses kandidat sampai tidak ada lagi state yang perlu diperiksa.
            while (!pq.empty())
            {
                // Ambil kandidat dengan prioritas terkecil, lalu keluarkan dari antrean.
                State current = pq.top();
                pq.pop();
                // Ambil label terbaik terbaru yang tercatat untuk node kandidat ini.
                const Label &known = best[current.node];
                // Lazy deletion: abaikan state lama yang sudah kalah oleh rute lebih baik.
                // State lama bisa masih tertinggal di priority_queue setelah best[node] diperbarui.
                if (tie(current.cost, current.time, current.distance) !=
                    tie(known.cost, known.time, known.distance))
                    continue;

                // Coba semua ruas jalan yang bisa ditempuh langsung dari node current.node.
                for (const Edge &edge : graph[current.node])
                {
                    // Hitung label rute baru jika kita melewati edge ini.
                    // Ketiga metrik dijumlahkan secara terpisah.
                    Label candidate{
                        addSafe(current.cost, edge.cost_millirupiah),
                        addSafe(current.time, edge.time_seconds),
                        addSafe(current.distance, edge.distance_meters)};
                    // Label terbaik yang sebelumnya diketahui untuk node tujuan edge.to.
                    Label &old = best[edge.to];
                    // Perbarui hanya jika kandidat lebih baik secara leksikografis:
                    // biaya lebih kecil menang; jika sama, waktu lebih kecil menang; jika sama lagi, jarak lebih kecil menang.
                    if (tie(candidate.cost, candidate.time, candidate.distance) <
                        tie(old.cost, old.time, old.distance))
                    {
                        // Simpan label kandidat sebagai hasil terbaik baru untuk node tujuan.
                        old = candidate;
                        // Catat bahwa edge.to dicapai dari current.node melalui ruas edge.edge_id.
                        previous[edge.to] = {current.node, edge.edge_id};
                        // Masukkan versi state terbaru ke antrean agar nanti node tujuan diproses.
                        pq.push({candidate.cost, candidate.time, candidate.distance, edge.to});
                    }
                }
            }

            // Looping where Djikstra begins
            // Setelah Dijkstra dari source selesai, tulis hasil untuk setiap lokasi tujuan.
            for (size_t ti = 0; ti < locations.size(); ++ti)
            {
                int target = indexOf.at(locations[ti]);
                // Ambil hasil terbaik dari source menuju target.
                const Label &result = best[target];
                all[si][ti] = result;
                paths << csvEscape(locations[si]) << ',' << csvEscape(locations[ti]) << ',';
                // Jika masih INF, target tidak dapat dicapai dari source pada graph terarah ini.
                if (result.cost == INF)
                {
                    paths << "UNREACHABLE,,,,,,\n";
                    continue;
                }

                // Dua daftar untuk merekonstruksi rute:
                // nodePath berisi urutan node, sedangkan edgePath berisi ID ruas jalan yang dilewati.
                vector<string> nodePath, edgePath;
                // Mulai penelusuran balik dari tujuan menuju source menggunakan array previous.
                int cursor = target;
                // Rekonstruksi dari jalur Djikstra
                // Simpan ID node setelah mundur ke parent.
                nodePath.push_back(nodeIds[cursor]);
                // Mundur satu node setiap langkah sampai kembali ke source.
                while (cursor != source)
                {
                    // Pengaman: jika parent tidak ditemukan, jalur tidak bisa direkonstruksi dengan benar.
                    if (previous[cursor].node < 0)
                    {
                        nodePath.clear();
                        edgePath.clear();
                        break;
                    }
                    // Simpan ID ruas yang membawa kita dari parent menuju cursor.
                    edgePath.push_back(previous[cursor].edge_id);
                    // Geser cursor ke node sebelumnya (parent).
                    cursor = previous[cursor].node;
                    nodePath.push_back(nodeIds[cursor]);
                }
                // Penelusuran tadi berjalan dari tujuan ke asal, jadi balik agar urutannya source -> target.
                reverse(nodePath.begin(), nodePath.end());
                reverse(edgePath.begin(), edgePath.end());

                // Kembalikan satuan internal ke satuan yang akan ditulis: meter -> km, detik -> menit.
                double km = static_cast<double>(result.distance) / 1000.0;
                double minutes = static_cast<double>(result.time) / 60.0;
                // Ubah biaya dari 0.001 rupiah menjadi rupiah bulat.
                long long rupiah = llround(static_cast<double>(result.cost) / 1000.0);
                paths << "OK," << rupiah << ',' << km << ',' << minutes << ',' << km / efficiency << ',' << csvEscape(join(nodePath)) << ',' << csvEscape(join(edgePath)) << '\n';
            }
        }

        // Setelah seluruh source selesai diproses, tulis tiga matriks hasil.
        writeMatrix(costFile, locations, all, 0);
        writeMatrix(distanceFile, locations, all, 1);
        writeMatrix(timeFile, locations, all, 2);
        cout << "Dijkstra selesai. Lokasi: " << locations.size() << ", ruas terarah: " << rawEdges.size() << '\n';
        cout << "Dibuat: " << costFile << ", " << distanceFile << ", " << timeFile << ", " << pathsFile << '\n';
        return 0;
    }
    // Menangkap error validasi file, argumen, atau operasi I/O agar program tidak berhenti tanpa pesan.
    catch (const exception &e)
    {
        cerr << "Error: " << e.what() << '\n';
        return 2;
    }
}
