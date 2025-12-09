#include "Maze.h"

// define globals declared extern in Maze.h
vector<Edge> edges;
int edge_count;

array<array<bool, WIDTH>, HEIGHT> maze;
array<int, 4> dx = {0, 0, 2, -2};
array<int, 4> dy = {2, -2, 0, 0};
vector<int> parent;

void init_maze() {
    for (int y = 0; y < HEIGHT; y++)
        for (int x = 0; x < WIDTH; x++)
            maze[y][x] = 1;
}

void print_maze() {
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++)
            cout << maze[y][x];
        cout << '\n';
    }
}

bool in_maze(int x, int y) { return x > 0 && x < WIDTH - 1 && y > 0 && y < HEIGHT - 1; }
int cell_id(Cell c) { return c.y / 2 * (WIDTH / 2) + c.x / 2; }
int find(int i) { 
    if (parent[i] != i) parent[i] = find(parent[i]); 
    return parent[i]; 
}
void union_set(int i, int j) { parent[find(j)] = find(i); }

void make_edges() {
    edges.clear();
    edge_count = 0;
    for (int y = 0; y < HEIGHT / 2; y++) {
        for (int x = 0; x < WIDTH / 2; x++) {
            Cell c = {x * 2 + 1, y * 2 + 1};
            if (x < WIDTH / 2 - 1)
                edges.push_back(Edge{c, {c.x + 2, c.y}});
            if (y < HEIGHT / 2 - 1)
                edges.push_back(Edge{c, {c.x, c.y + 2}});
        }
    }
    edge_count = static_cast<int>(edges.size());
}

void shuffle_edges() {
    static std::random_device rd;
    static std::mt19937 g(rd());
    shuffle(edges.begin(), edges.end(), g);
}

void remove_wall(Edge e) {
    maze[e.from.y][e.from.x] = 0;
    maze[e.to.y][e.to.x] = 0;
    maze[(e.from.y + e.to.y) / 2][(e.from.x + e.to.x) / 2] = ' ';
}

void sparse_walls(float probability) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_real_distribution<> dis(0.0, 1.0);

    for (int y = 1; y < HEIGHT - 1; y++) {
        for (int x = 1; x < WIDTH - 1; x++) {
            if (maze[y][x] == 1 && dis(gen) < probability)
                maze[y][x] = 0;
        }
    }
}

void kruskal_maze() {
    int cells_x = WIDTH / 2, cells_y = HEIGHT / 2;
    parent.resize(cells_x * cells_y);
    for (int i = 0; i < cells_x * cells_y; i++) parent[i] = i;

    srand(static_cast<unsigned int>(std::time(nullptr)));
    init_maze();

    make_edges();
    shuffle_edges();

    for (int i = 0; i < edge_count; i++) {
        Edge e = edges[i];
        int id1 = cell_id(e.from);
        int id2 = cell_id(e.to);
        if (find(id1) != find(id2)) {
            union_set(id1, id2);
            remove_wall(e);
        }
    }

    maze[1][0] = 0;                    // Left entrance
    maze[HEIGHT - 2][WIDTH - 1] = 0;  // Bottom-right exit

    // Optional: reduce walls — increase probability to further reduce wall count
    sparse_walls(0.5f);
}

// BFS 檢查圖的連通性
bool isConnected(const vector<vector<bool>>& maze) {
    if (maze.empty()) return false;
    
    int H = maze.size();
    int W = maze[0].size();
    vector<vector<bool>> visited(H, vector<bool>(W, false));
    
    // 找起始點（第一個通道）
    int start_y = -1, start_x = -1;
    for (int y = 0; y < H && start_y == -1; ++y) {
        for (int x = 0; x < W && start_x == -1; ++x) {
            if (!maze[y][x]) {
                start_y = y;
                start_x = x;
            }
        }
    }
    
    if (start_y == -1) return false;
    
    // BFS
    queue<pair<int, int>> q;
    q.push({start_y, start_x});
    visited[start_y][start_x] = true;
    int reachable = 1;
    
    int dy[] = {-1, 1, 0, 0};
    int dx[] = {0, 0, -1, 1};
    
    while (!q.empty()) {
        auto [y, x] = q.front();
        q.pop();
        
        for (int d = 0; d < 4; ++d) {
            int ny = y + dy[d];
            int nx = x + dx[d];
            
            if (ny >= 0 && ny < H && nx >= 0 && nx < W && !visited[ny][nx] && !maze[ny][nx]) {
                visited[ny][nx] = true;
                q.push({ny, nx});
                reachable++;
            }
        }
    }
    
    // 計算總通道數
    int total_paths = 0;
    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            if (!maze[y][x]) total_paths++;
        }
    }
    
    return reachable == total_paths;
}

// 應用四象限對稱性到迷宮（基於左上象限）
void applySingleSymmetry(vector<vector<bool>>& maze, int N, int M) {
    int new_N = 2 * N;
    int new_M = 2 * M;
    
    // 清除右半邊和下半邊
    for (int y = 0; y < N; ++y) {
        for (int x = M; x < new_M; ++x) {
            maze[y][x] = 1;
        }
    }
    for (int y = N; y < new_N; ++y) {
        for (int x = 0; x < new_M; ++x) {
            maze[y][x] = 1;
        }
    }
    
    // 左右對稱（右半邊 = 左半邊鏡像）
    for (int y = 0; y < N; ++y) {
        for (int x = 0; x < M; ++x) {
            maze[y][new_M - 1 - x] = maze[y][x];
        }
    }
    
    // 上下對稱（下半邊 = 上半邊鏡像）
    for (int y = 0; y < N; ++y) {
        for (int x = 0; x < new_M; ++x) {
            maze[new_N - 1 - y][x] = maze[y][x];
        }
    }
}

vector<vector<bool>> MakeMap() {
    kruskal_maze();
    
    if (maze.empty()) return {};
    
    int N = maze.size();
    int M = maze[0].size();
    int new_N = 2 * N;
    int new_M = 2 * M;

    // 初始化 2N x 2M 的新矩陣
    vector<vector<bool>> new_maze(new_N, vector<bool>(new_M, 0));

    // Step 1: 放左上原始迷宮
    for (int y = 0; y < N; ++y)
        for (int x = 0; x < M; ++x)
            new_maze[y][x] = maze[y][x];

    // Step 2: 應用四象限對稱性
    applySingleSymmetry(new_maze, N, M);

    // Step 3: 強制打通四塊地圖之間的接縫，確保完全連通
    // 打通中心垂直線（column M-1 和 M）
    for (int y = 1; y < new_N - 1; ++y) {
        new_maze[y][M - 1] = 0;
        new_maze[y][M] = 0;
    }
    
    // 打通中心水平線（row N-1 和 N）
    for (int x = 1; x < new_M - 1; ++x) {
        new_maze[N - 1][x] = 0;
        new_maze[N][x] = 0;
    }

    return new_maze;
}

