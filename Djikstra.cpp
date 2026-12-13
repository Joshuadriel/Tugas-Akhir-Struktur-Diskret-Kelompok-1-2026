#include <bits/stdc++.h>

using namespace std;
/*
    1. JARAK TERDEKAT
    2. HARGA RUTE
    3. WAKTU
*/
struct State{
    int biaya;
    int waktu;
    int jarak;
    int node;
}
struct Distance // INI BUAT PATOKAN AWAL KITA DEH JADI KAN ADA TERGANTUNG BIAYA, WAKTU, SAMA JARAK
{
    int biaya = INT_MAX;
    int waktu = INT_MAX;
    int jarak = INT_MAX;
};
struct Edge
{
    int tujuan;
    int jarak;
    int biaya; // FOKUS BIAYA DULU BARU JARAK SAMA WAKTU
    int waktu;
};
bool greaters>(Distance a, Distance b) // INI KITA INTINYA BERURUTAN GITU LAH, PERTAMA TERGANTUNG BIAYA DULU, LALU KALAU SAMA BERGANTUNG WAKTU, KALAU SAMA LAGI KITA BERGANTUNG JARAK
{
    return tie(a.biaya, a.waktu, a.jarak) < tie(b.biaya, b.waktu, b.jarak);
}

vector<Distance> dijkstra(vector<vector<Edge>> &adj, int src)
{
    // Mengambil jumlah node dalam graph
    int V = adj.size();

    // State menyimpan 4 informasi:
    // {biaya, waktu, jarak, node}
    using State = tuple<int, int, int, int>;

    // Priority queue dengan urutan terkecil di atas.
    // Perbandingan tuple dilakukan dari kiri ke kanan:
    // 1. Biaya terkecil
    // 2. Jika biaya sama, waktu terkecil
    // 3. Jika waktu sama, jarak terkecil
    // 4. Jika semuanya sama, node terkecil
    priority_queue<State, vector<State>, greater<State>> pq;

    // Menyimpan hasil terbaik sementara untuk setiap node
    vector<Distance> dist(V);

    // Titik awal tidak mengeluarkan biaya, waktu, maupun jarak
    dist[src] = {0, 0, 0};

    // Memasukkan titik awal ke priority queue
    // {biaya, waktu, jarak, node}
    pq.push({0, 0, 0, src});

    // Selama masih ada kandidat node yang harus diperiksa
    while (!pq.empty())
    {
        // Mengambil kandidat dengan prioritas tertinggi
        // b = biaya, w = waktu, j = jarak, u = node
        auto [b, w, j, u] = pq.top();
        pq.pop();

        // Membentuk Distance dari informasi yang diambil
        Distance nows = {b, w, j};

        // Mengecek apakah kandidat ini sudah tidak relevan.
        // Jika dist[u] lebih baik daripada nows,
        // berarti ada jalur yang lebih baik menuju node u.
        if (greaters(dist[u], nows))
        {
            continue;
        }

        // Memeriksa semua edge yang berangkat dari node u
        for (const auto &x : adj[u])
        {
            // Mengambil node tujuan
            int v = x.tujuan;

            // Menghitung total biaya, waktu, dan jarak
            // dari src sampai node v melalui node u
            Distance kandidat = {b + x.biaya, w + x.waktu, j + x.jarak};

            // Membandingkan kandidat dengan hasil terbaik
            // yang sudah diketahui untuk node v.
            // Jika kandidat lebih baik, perbarui dist[v].
            if (greaters(kandidat, dist[v]))
            {
                dist[v] = kandidat;

                // Masukkan kandidat baru ke priority queue
                pq.push({kandidat.biaya, kandidat.waktu, kandidat.jarak, v});
            }
        }
    }

    // Mengembalikan hasil terbaik dari src ke setiap node
    return dist;
}

int main()
{
    int V = 5;
    vector<vector<Edge>> adj(V);
    // Note ini contoh
    // {tujuan, jarak, biaya, waktu}
    adj[0].push_back({1, 10, 5000, 15});
    adj[0].push_back({2, 20, 3000, 10});
    adj[1].push_back({3, 15, 4000, 20});
    adj[2].push_back({3, 5, 2000, 8});

    // JALUR ALTERNATIF
    adj[0].push_back({3, 25, 5000, 12});
    vector<Distance> dist = dijkstra(adj, 0);

    for (int i = 0; i < V; i++)
    {
        cout << "Node " << i << ": ";

        if (dist[i].biaya == INT_MAX)
            cout << "Tidak terjangkau\n";
        else
            cout << "Biaya: " << dist[i].biaya << ", Waktu: " << dist[i].waktu << ", Jarak: " << dist[i].jarak << "\n";
    }

    return 0;
}
