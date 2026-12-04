#include <iostream>
#include <fstream>
#include <cstring>
using namespace std;

const int   SIZE             = 8;
const int   NAME_LEN         = 20;
const int   DIRS             = 8;
const int   INITIAL_CAPACITY = 8;
const char* SAVE_FILE        = "saves/game.dat";

const int dr[DIRS] = {-1, -1, -1,  0, 0,  1, 1, 1};
const int dc[DIRS] = {-1,  0,  1, -1, 1, -1, 0, 1};

enum Cell { EMPTY, BLACK, WHITE };

struct Move   { int row; int col; };
struct Player { char name[NAME_LEN]; Cell color; };
struct Board  { Cell grid[SIZE][SIZE]; };

struct Game {
    Board  board;
    Player p1;
    Player p2;
    Cell   turn;
    Move*  history;
    int    moveCount;
    int    capacity;
};
