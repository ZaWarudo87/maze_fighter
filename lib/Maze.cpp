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
void union_set(int i, int j) { parent[find(i)] = find(j); }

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
    //shuffle_edges();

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

    // 不知道哪來的洞，補一下
    new_maze[1][0] = 1;
    new_maze[1][new_M - 1] = 1;
    new_maze[new_N - 2][0] = 1;
    new_maze[new_N - 2][new_M - 1] = 1;

    // Step 3: 強制打通四塊地圖之間的接縫，確保完全連通
    // 打通中心垂直線（column M-1 和 M）
    /*for (int y = 1; y < new_N - 1; ++y) {
        new_maze[y][M - 1] = 0;
        new_maze[y][M] = 0;
    }
    
    // 打通中心水平線（row N-1 和 N）
    for (int x = 1; x < new_M - 1; ++x) {
        new_maze[N - 1][x] = 0;
        new_maze[N][x] = 0;
    }*/

    // 打通四個角落與中心點
    int cy = new_N / 2;
    int cx = new_M / 2;
    // 前四個為四位玩家（四角）
    std::vector<std::array<int,2>> corners = {
        {1, 1}, {1, new_M - 2}, {new_N - 2, 1}, {new_N - 2, new_M - 2}
    };

    int H = new_N, W = new_M;

    // 用來避免重複（玩家與已加入的寶物）
    std::unordered_set<int> used;
    for (auto &p : corners) used.insert(p[0] * W + p[1]);

    // 找到所有死胡同（四面中只有一個通道），作為寶物位置
    std::vector<std::array<int,2>> treasures;
    const int d4[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
    for (int y = 1; y < H - 1; ++y) {
        for (int x = 1; x < W - 1; ++x) {
            if (!new_maze[y][x]) { // path
                int open_cnt = 0;
                for (auto &d : d4) {
                    int ny = y + d[0], nx = x + d[1];
                    if (ny >= 0 && ny < H && nx >= 0 && nx < W && !new_maze[ny][nx]) open_cnt++;
                }
                if (open_cnt == 1) {
                    int id = y * W + x;
                    if (used.insert(id).second) treasures.push_back({y, x});
                }
            }
        }
    }

    // 確保每個象限至少有一個寶物（若沒有，則尋找象限內最近的通道格子作為寶物）
    /*std::vector<std::pair<int,int>> quadCenters = {
        {H/4, W/4}, {H/4, 3*W/4}, {3*H/4, W/4}, {3*H/4, 3*W/4}
    };
    for (auto &qc : quadCenters) {
        int sy = qc.first, sx = qc.second;
        // 若象限已經有寶物，跳過（檢查是否有 treasures 在該象限）
        bool has_in_quadrant = false;
        int y0 = (sy < H/2) ? 0 : H/2;
        int y1 = (sy < H/2) ? H/2 : H;
        int x0 = (sx < W/2) ? 0 : W/2;
        int x1 = (sx < W/2) ? W/2 : W;
        for (auto &t : treasures) {
            if (t[0] >= y0 && t[0] < y1 && t[1] >= x0 && t[1] < x1) { has_in_quadrant = true; break; }
        }
        if (has_in_quadrant) continue;

        // BFS 從象限中心或附近尋找最近的通道
        std::vector<std::vector<char>> vis(H, std::vector<char>(W, 0));
        std::queue<std::pair<int,int>> q;
        q.push({sy, sx});
        vis[sy][sx] = 1;
        bool found = false;
        while (!q.empty() && !found) {
            auto cur = q.front(); q.pop();
            int cyc = cur.first, cxc = cur.second;
            if (cyc >= y0 && cyc < y1 && cxc >= x0 && cxc < x1 && !new_maze[cyc][cxc]) {
                int id = cyc * W + cxc;
                if (used.insert(id).second) {
                    treasures.push_back({cyc, cxc});
                    found = true;
                    break;
                }
            }
            for (auto &d : d4) {
                int ny = cyc + d[0], nx = cxc + d[1];
                if (ny >= 0 && ny < H && nx >= 0 && nx < W && !vis[ny][nx]) {
                    vis[ny][nx] = 1;
                    q.push({ny, nx});
                }
            }
        }
    }*/

    // 把所有寶物加入 corners（四角玩家仍在前面）
    for (auto &t : treasures) corners.push_back(t);
    for(auto& corner : corners) {
        int y = corner[0];
        int x = corner[1];
        
        // 確保起點與終點是通道
        if (new_maze[y][x]) new_maze[y][x] = 0;
        if (new_maze[cy][cx]) new_maze[cy][cx] = 0;

        // 四向位移（上、下、左、右）
        const int dirs[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
        int H = new_N, W = new_M;

        // 嘗試連通直到成功或達到上限（避免無窮迴圈）
        int max_iter = H * W;
        int iter = 0;
        bool connected = false;

        while (!connected && iter++ < max_iter) {
            // BFS 從 (y,x) 能到達的所有格子（只走通道）
            vector<vector<char>> visited(H, vector<char>(W, 0));
            queue<pair<int,int>> q;
            visited[y][x] = 1;
            q.push({y, x});
            vector<pair<int,int>> reachable; // 記錄所有可到達的格子

            while (!q.empty()) {
            auto cur = q.front(); q.pop();
            reachable.push_back(cur);
            if (cur.first == cy && cur.second == cx) {
                connected = true;
                break;
            }
            for (auto &d : dirs) {
                int ny = cur.first + d[0];
                int nx = cur.second + d[1];
                if (ny >= 0 && ny < H && nx >= 0 && nx < W && !visited[ny][nx] && !new_maze[ny][nx]) {
                visited[ny][nx] = 1;
                q.push({ny, nx});
                }
            }
            }

            if (connected) break;

            // 找到 reachable 中，附近為牆且離 (cy,cx) 最近的牆，拆掉它
            int best_d = INT_MAX;
            int break_y = -1, break_x = -1;
            for (auto &cell : reachable) {
            int ry = cell.first;
            int rx = cell.second;
            for (auto &d : dirs) {
                int ny = ry + d[0];
                int nx = rx + d[1];
                if (ny >= 0 && ny < H && nx >= 0 && nx < W && new_maze[ny][nx]) {
                int dist = abs(ny - cy) + abs(nx - cx);
                if (dist < best_d) {
                    best_d = dist;
                    break_y = ny;
                    break_x = nx;
                }
                }
            }
            }

            // 若找不到任何可拆牆（不應該發生），則跳出避免無窮迴圈
            if (break_y == -1) break;

            // 拆牆（將牆變成通道），然後重試 BFS
            new_maze[break_y][break_x] = 0;
        }
    }

    return new_maze;
}
