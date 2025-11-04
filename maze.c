#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define WIDTH  25
#define HEIGHT 13

typedef struct { int x, y; } Cell;
typedef struct { Cell from, to; } Edge;

char maze[HEIGHT][WIDTH];

typedef enum { DFS, PRIM, KRUSKAL } Algorithm;

/* ------------ 共用函式 ------------ */
void init_maze() {
    for(int y=0;y<HEIGHT;y++)
        for(int x=0;x<WIDTH;x++)
            maze[y][x] = '#';
}

void print_maze() {
    for(int y=0;y<HEIGHT;y++){
        for(int x=0;x<WIDTH;x++)
            putchar(maze[y][x]);
        putchar('\n');
    }
}

/* 隨機方向移動用 */
int dx[4] = {0, 0, 2, -2};
int dy[4] = {2, -2, 0, 0};

/* 判斷是否在迷宮內部 */
int in_maze(int x,int y) { return x>0 && x<WIDTH-1 && y>0 && y<HEIGHT-1; }

/* ------------ DFS 演算法 ------------ */
void dfs_maze(Cell c) {
    maze[c.y][c.x] = ' ';
    int dirs[4] = {0,1,2,3};
    // 打亂方向
    for(int i=3;i>0;i--){
        int j = rand() % (i+1);
        int tmp = dirs[i]; dirs[i] = dirs[j]; dirs[j] = tmp;
    }

    for(int i=0;i<4;i++){
        int nx = c.x + dx[dirs[i]];
        int ny = c.y + dy[dirs[i]];
        if(in_maze(nx,ny) && maze[ny][nx]=='#'){
            maze[c.y+dy[dirs[i]]/2][c.x+dx[dirs[i]]/2] = ' ';
            dfs_maze((Cell){nx,ny});
        }
    }
}

/* ------------ Prim 演算法 ------------ */
typedef struct { Edge *edges; int count; int capacity; } WallList;

WallList *create_walllist(int capacity) {
    WallList *list = malloc(sizeof(WallList));
    list->edges = malloc(sizeof(Edge)*capacity);
    list->count = 0;
    list->capacity = capacity;
    return list;
}

Edge pop_random_edge(WallList *list) {
    int idx = rand() % list->count;
    Edge e = list->edges[idx];
    list->edges[idx] = list->edges[list->count-1];
    list->count--;
    return e;
}

void add_walls(WallList *list, Cell c) {
    int dxs[4] = {2, -2, 0, 0};
    int dys[4] = {0, 0, 2, -2};
    for(int i=0;i<4;i++){
        int nx = c.x + dxs[i];
        int ny = c.y + dys[i];
        if(in_maze(nx,ny) && maze[ny][nx]=='#'){
            list->edges[list->count++] = (Edge){c, {nx,ny}};
        }
    }
}

void prim_maze(Cell start) {
    maze[start.y][start.x] = ' ';
    WallList *walls = create_walllist(WIDTH*HEIGHT);
    add_walls(walls,start);

    while(walls->count>0){
        Edge e = pop_random_edge(walls);
        Cell f = e.from;
        Cell t = e.to;
        if(maze[t.y][t.x]=='#'){
            maze[t.y][t.x] = ' ';
            maze[(f.y+t.y)/2][(f.x+t.x)/2] = ' ';
            add_walls(walls,t);
        }
    }
    free(walls->edges); free(walls);
}

/* ------------ Kruskal 演算法 ------------ */
int parent[(HEIGHT/2)*(WIDTH/2)];

int cell_id(Cell c){ return c.y/2*(WIDTH/2) + c.x/2; }
int find(int i){ if(parent[i]!=i) parent[i]=find(parent[i]); return parent[i]; }
void union_set(int i,int j){ parent[find(j)] = find(i); }

Edge edges[1000];
int edge_count;

void make_edges() {
    edge_count=0;
    for(int y=0;y<HEIGHT/2;y++){
        for(int x=0;x<WIDTH/2;x++){
            Cell c = {x*2+1,y*2+1};
            if(x<WIDTH/2-1)
                edges[edge_count++] = (Edge){c, {c.x+2,c.y}};
            if(y<HEIGHT/2-1)
                edges[edge_count++] = (Edge){c, {c.x,c.y+2}};
        }
    }
}

void shuffle_edges() {
    for(int i=edge_count-1;i>0;i--){
        int j = rand()%(i+1);
        Edge t = edges[i]; edges[i]=edges[j]; edges[j]=t;
    }
}

void remove_wall(Edge e){
    maze[e.from.y][e.from.x]=' ';
    maze[e.to.y][e.to.x]=' ';
    maze[(e.from.y+e.to.y)/2][(e.from.x+e.to.x)/2]=' ';
}

void kruskal_maze() {
    int cells_x = WIDTH/2, cells_y = HEIGHT/2;
    for(int i=0;i<cells_x*cells_y;i++) parent[i]=i;
    make_edges(); shuffle_edges();

    for(int i=0;i<edge_count;i++){
        Edge e = edges[i];
        int id1 = cell_id(e.from);
        int id2 = cell_id(e.to);
        if(find(id1)!=find(id2)){
            union_set(id1,id2);
            remove_wall(e);
        }
    }
}

/* ------------ 減少牆體------------ */
void sparse_walls(float probability) {
    for(int y=1;y<HEIGHT-1;y++)
        for(int x=1;x<WIDTH-1;x++)
            if(maze[y][x]=='#' && (rand()%100) < (int)(probability*100))
                maze[y][x] = ' ';
}

/* ------------ 主程式 ------------ */
int main() {
    srand(time(NULL));
    init_maze();

    Algorithm algo = KRUSKAL; // DFS / PRIM / KRUSKAL

    if(algo==DFS)
        dfs_maze((Cell){1,1});
    else if(algo==PRIM)
        prim_maze((Cell){1,1});
    else
        kruskal_maze();

    maze[1][0]=' ';                    // 左側入口
    maze[HEIGHT-2][WIDTH-1]=' ';       // 右下出口
    
    print_maze();
    // 減少牆體 (可選)
    sparse_walls(0.25);
    
    print_maze();
    return 0;
}


