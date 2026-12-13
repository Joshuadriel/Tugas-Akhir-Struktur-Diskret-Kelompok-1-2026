#include <bits/stdc++.h>

using namespace std;

/**
 * Class:
 * Edge
 * - Tujuan
 * - Jarak
 * - Biaya
 * - Waktu
 */
class Edge
{
    private:
        std::vector<std::string> tujuan;
        float jarak;
        float biaya;
        float waktu;

    public:
        // idx = tujuan yang ke berapa
        std::string getTujuan(int idx)
        {
            return tujuan[idx];
        }

        float getJarak()
        {
            return jarak;
        }

        float getBiaya()
        {
            return biaya;
        }

        float getWaktu()
        {
            return waktu;
        }
}
/*
    1. JARAK TERDEKAT
    2. HARGA RUTE
    3.
*/
vector<int> dijkstra(vector<vector<vector<int>>> &adj, int src)
{
    int V = adj.size();

    priority_queue<vector<int>, vector<vector<int>>, greater<vector<int>>> pq;

    vector<int> dist(V, INT_MAX);

    dist[src] = 0;
    pq.push({0, src});

    while(!pq.empty()){
        int d = pq.top()[0];
        int u = pq.top()[1];

        pq.pop();


        if(d>dist[u]){
            continue;
        }

        for(const auto &x : adj[u]){
            int v = x[0];
            int weight = x[1];

            if(dist[v]> d+weight){
                dist[v] = d+weight;
                pq.push({dist[v],v});
            }
        }
    }
    return dist;
}

int main(){
    int src = 0;
    return 0;
}
