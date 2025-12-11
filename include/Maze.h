#pragma once
#include <climits>
#include <iostream>
#include <vector>
#include <array>
#include <ctime>
#include <random>
#include <algorithm>
#include <queue>
#include <unordered_set>
using namespace std;   

const int WIDTH = 23;
const int HEIGHT = 11;

struct Cell { int x, y; };
struct Edge { Cell from, to; };

extern vector<Edge> edges;
extern int edge_count;

extern array<array<bool, WIDTH>, HEIGHT> maze;
extern array<int, 4> dx;
extern array<int, 4> dy;
extern vector<int> parent;

void init_maze();

void print_maze();

bool in_maze(int x, int y);
int cell_id(Cell c);
int find(int i);
void union_set(int i, int j);
void make_edges();
void shuffle_edges();
void remove_wall(Edge e);
void sparse_walls(float probability);

void kruskal_maze();
vector<vector<bool>> MakeMap();