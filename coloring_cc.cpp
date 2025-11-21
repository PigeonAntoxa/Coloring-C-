#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <chrono>

#ifdef _OPENMP
#include <omp.h>
#endif

using namespace std;

// CSR structure
struct CSR {
    int n;
    vector<int> row_ptr;
    vector<int> col_idx;
};

bool read_mtx_edges(const string& filename, int &n, vector<pair<int,int>> &edges) {
    ifstream f(filename);
    string line;
    bool coordinate = false;
    (void)coordinate; // убираем предупреждение

    while(getline(f, line)) {
        if(line.empty() || line[0]=='%') continue;
        stringstream ss(line);
        int u,v; double val;
        ss >> u >> v;
        if(!(ss >> val)) val = 0;
        edges.push_back({u-1, v-1});
        (void)val;
    }
    n = 0;
    for(auto &e : edges) n = max(n, max(e.first, e.second)+1);
    return true;
}

void build_csr(int n, const vector<pair<int,int>>& edges, CSR &G) {
    G.n = n;
    G.row_ptr.assign(n+1,0);
    G.col_idx.resize(edges.size()*2);

    for(auto &e : edges){
        G.row_ptr[e.first+1]++;
        G.row_ptr[e.second+1]++;
    }
    for(int i=1;i<=n;i++) G.row_ptr[i] += G.row_ptr[i-1];

    vector<int> temp = G.row_ptr;
    for(auto &e : edges){
        G.col_idx[temp[e.first]++] = e.second;
        G.col_idx[temp[e.second]++] = e.first;
    }
}

int cc_omp(const CSR &G, vector<int> &labels, int num_threads){
    int n = G.n;
    vector<int> new_labels(n);
    vector<char> active(n,1);
    for(int i=0;i<n;i++) labels[i]=i;
    bool any=true;
#ifdef _OPENMP
    omp_set_num_threads(num_threads);
#endif
    while(any){
        any = false;
#ifdef _OPENMP
#pragma omp parallel for schedule(dynamic,1024)
#endif
        for(int v=0; v<n; v++){
            for(int idx=G.row_ptr[v]; idx<G.row_ptr[v+1]; idx++){
                int u = G.col_idx[idx];
                int old = labels[v];
                int new_label = min(labels[v], labels[u]);
                if(new_label < old){
                    labels[v] = new_label;
#ifdef _OPENMP
#pragma omp atomic write
#endif
                    any = true;
                }
            }
        }
    }
    return 0;
}

int main(int argc, char* argv[]) {
    if(argc < 2){
        cerr << "Usage: " << argv[0] << " graph.mtx" << endl;
        return 1;
    }

    string filename = argv[1];
    int n;
    vector<pair<int,int>> edges;
    if(!read_mtx_edges(filename,n,edges)){
        cerr << "Failed to read graph" << endl;
        return 1;
    }

    CSR G;
    build_csr(n,edges,G);

    vector<int> labels(n);
    auto start = chrono::high_resolution_clock::now();
    cc_omp(G, labels, 8);
    auto end = chrono::high_resolution_clock::now();

    cout << "Labels of first 10 vertices:" << endl;
    for(int i=0;i<min(10,n);i++) cout << labels[i] << " ";
    cout << endl;

    auto duration = chrono::duration_cast<chrono::milliseconds>(end-start).count();
    cout << "Elapsed time: " << duration << " ms" << endl;

    return 0;
}