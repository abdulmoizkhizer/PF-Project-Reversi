#include <iostream>
#include <fstream>
#include <cstring>
#include <iomanip>
#include <cstdlib>
#include <ctime>
using namespace std;

const int   SIZE             = 8;
const int   NAME_LEN         = 20;
const int   DIRS             = 8;
const int   INITIAL_CAPACITY = 8;
const char* SAVE_FILE        = "game.dat";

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
    Cell   humanColor;   // the color the human plays
    int    difficulty;   // 1 = easy, 2 = medium
};

// ---- Board rules ----
void  initBoard(Board* b);                                     // Azar
Cell  opponentOf(Cell p);                                      // Azar
int   getFlipMask(const Board* b, int r, int c, Cell p);       // Moiz
bool  isValidMove(const Board* b, int r, int c, Cell p);       // Azar
int   applyMove(Board* b, int r, int c, Cell p);               // Moiz
bool  hasAnyMove(const Board* b, Cell p);                      // Azar
int  findLegalMoves(const Board* b, Cell p, Move moves[]);   // Azar
bool chooseRandomMove(const Game* g, int* row, int* col);    // Azar
int   countDiscs(const Board* b, Cell p);                      // Moiz
bool  isBoardFull(const Board* b);                             // Azar

// ---- Game state ----
void  initGame(Game* g, const char* name1, const char* name2); // Moiz
void  freeGame(Game* g);                                       // Moiz
void  addHistory(Game* g, Move m);                             // Azar
void  switchTurn(Game* g);                                     // Azar
bool  isGameOver(const Game* g);                               // Moiz
Cell  getWinner(const Game* g);                                // Azar

// ---- Storage (binary file) ----
bool  saveGame(const Game* g, const char* file);               // Moiz
bool  loadGame(Game* g, const char* file);                     // Azar

// ---- User interface ----
bool chooseGreedyMove(const Game* g, int* row, int* col);   // Moiz
void computerTurn(Game* g);                                  // Moiz
void printBoard(const Game* g);                              // Moiz
void  showScore(const Game* g);                                 // Moiz
int   showMenu();                                               // Azar
char  readCommand(int* row, int* col);                          // Azar
char  playTurn(Game* g);                                       // Moiz
void  newGameSetup(Game* g);                                   // Moiz
void  runGame(Game* g);                                        // Moiz


void initBoard(Board* b) {
    // TODO (Azar): clear the grid, then set the 4 center discs.
    for (int r=0; r<SIZE; r++) {
        for (int c=0; c<SIZE; c++) {
            b->grid[r][c] = EMPTY;
        }
    }
    b->grid[3][3] = WHITE;
    b->grid[3][4] = BLACK;
    b->grid[4][3] = BLACK;
    b->grid[4][4] = WHITE;
}


Cell opponentOf(Cell p) {
    if (p==WHITE) {
        return BLACK;
    }
    else if (p==BLACK) {
        return WHITE;
    }
    else {
        return EMPTY;
    }
}

int getFlipMask(const Board* b, int r, int c, Cell p) {
    if (r < 0 || r >= SIZE || c < 0 || c >= SIZE) {
        return 0;
    }
    if (b->grid[r][c] != EMPTY) {
        return 0;
    }
    Cell opp = opponentOf(p);
    int mask = 0;
    // we walk in all 8 directions
    for (int d = 0; d < DIRS; d++) {
        int cr = r + dr[d];
        int cc = c + dc[d];
        int count = 0;
        // walking over opponent discs.
        while (cr >= 0 && cr < SIZE && cc >= 0 && cc < SIZE && b->grid[cr][cc] == opp) {
            cr += dr[d];
            cc += dc[d];
            count++;
        }
        // is the disc our own disc?
        if (count > 0 && cr >= 0 && cr < SIZE && cc >= 0 && cc < SIZE && b->grid[cr][cc] == p) {
            mask |= (1 << d);
            }
    }
    return mask;
}



bool isValidMove(const Board* b, int r, int c, Cell p){
    if (r < 0 || r >= SIZE || c < 0 || c >= SIZE)
        return false;
    
    if (b->grid[r][c] != EMPTY)
        return false;
    
    return getFlipMask(b, r, c, p) != 0;
}

int findLegalMoves(const Board* b, Cell p, Move moves[]) {
    int count = 0;
    for (int r = 0; r < SIZE; r++) {
        for (int c = 0; c < SIZE; c++) {
            if (isValidMove(b, r, c, p)) {
                moves[count].row = r;
                moves[count].col = c;
                count++;
            }
        }
    }
    return count;
}

bool chooseRandomMove(const Game* g, int* row, int* col) {
    Move moves[SIZE * SIZE];
    int count = findLegalMoves(&g->board, g->turn, moves);
    if (count == 0) {
        return false;
    }
    int pick = rand() % count;
    *row = moves[pick].row;
    *col = moves[pick].col;
    return true;
}


int applyMove(Board* b, int r, int c, Cell p) {
    int mask = getFlipMask(b, r, c, p);
    if (mask == 0) {
        return -1;
    }
    b -> grid[r][c] = p;
    Cell opp = opponentOf(p);
    int flipped = 0;

    for (int d = 0; d < DIRS; d++) {
        if (mask & (1 << d)) {
            int cr = r + dr[d];
            int cc = c + dc[d];
            // This mask proves that this walk ends on our own disc, inside the board.
            while (b->grid[cr][cc] == opp) {
                b->grid[cr][cc] = p;
                flipped++;
                cr += dr[d];
                cc += dc[d];
            }
        }
    }
    return flipped;
}

bool chooseGreedyMove(const Game* g, int* row, int* col) {
    int bestFlips = -1;
    for (int r = 0; r < SIZE; r++) {
        for (int c = 0; c < SIZE; c++) {
            if (isValidMove(&g->board, r, c, g->turn)) {
                Board copy = g->board;
                int flips = applyMove(&copy, r, c, g->turn);
                if (flips > bestFlips) {
                    bestFlips = flips;
                    *row = r;
                    *col = c;
                }
            }
        }
    }
    return bestFlips >= 0;
}

bool hasAnyMove(const Board* b, Cell p) {
     for (int r = 0; r < SIZE; r++){
        for (int c = 0; c < SIZE; c++){
            if (isValidMove(b, r, c, p))
                return true;
        }
    }
    return false; 
}

int countDiscs(const Board* b, Cell p) {
    int count = 0;
    for (int r = 0; r < SIZE; r++) {
        for (int c = 0; c < SIZE; c++) {
            if (b->grid[r][c] == p) {
                count++;
            }
        }
    }
    return count;
}

bool isBoardFull(const Board* b) {
    for (int r = 0; r < SIZE; r++) {
        for (int c = 0; c < SIZE; c++) {
            if (b->grid[r][c] == EMPTY)
                return false;
        }
    }
    return true;
}

void initGame(Game* g, const char* name1, const char* name2) {
    initBoard(&g->board);

    strncpy(g->p1.name, name1, NAME_LEN - 1);
    g->p1.name[NAME_LEN - 1] = '\0';

    strncpy(g->p2.name, name2, NAME_LEN - 1);
    g->p2.name[NAME_LEN - 1] = '\0';

    g->p1.color = BLACK;
    g->p2.color = WHITE;
    g->turn = BLACK;
    g->moveCount = 0;
    g->capacity = INITIAL_CAPACITY;
    g->history = new Move[INITIAL_CAPACITY];

    (void)g; (void)name1; (void)name2;
}

void freeGame(Game* g) {
    delete[] g->history;
    g->history = nullptr;
    g->moveCount = 0;
    g->capacity = 0;
}

void addHistory(Game* g, Move m) {
    if (g->moveCount == g->capacity) {
        int newCap = g->capacity * 2;
        Move* bigger = new Move[newCap];

        for (int i = 0; i < g->moveCount; i++) {
            bigger[i] = g->history[i];
        }
        delete[] g->history;
        g->history = bigger;
        g->capacity = newCap;
    }
    g->history[g->moveCount] = m;
    g->moveCount++;
}


void switchTurn(Game* g) {
    g->turn = opponentOf(g->turn);
    (void)g;
}

bool isGameOver(const Game* g) {
    if (isBoardFull(&g->board)) {
        return true;
    }
    if (!hasAnyMove(&g->board, BLACK) && !hasAnyMove(&g->board, WHITE)) {
        return true;
    }
    return false;
}


Cell getWinner(const Game* g) {
    int black = countDiscs(&g->board, BLACK);
    int white = countDiscs(&g->board, WHITE);

    if (black>white){ return BLACK;}
    if (white > black){ return WHITE;}
    return EMPTY;
}

// storage

bool saveGame(const Game* g, const char* file) {
    ofstream out(file, ios::binary);
    if (!out) return false;

    out.write(reinterpret_cast<const char*>(&g->board), sizeof(Board));
    out.write(reinterpret_cast<const char*>(&g->turn), sizeof(Cell));
    out.write(reinterpret_cast<const char*>(&g->p1), sizeof(Player));
    out.write(reinterpret_cast<const char*>(&g->p2), sizeof(Player));
    out.write(reinterpret_cast<const char*>(&g->humanColor), sizeof(Cell));
    out.write(reinterpret_cast<const char*>(&g->difficulty), sizeof(int));
    out.write(reinterpret_cast<const char*>(&g->moveCount), sizeof(int));
    out.write(reinterpret_cast<const char*>(g->history), g->moveCount * sizeof(Move));

    if (!out) return false;
    return true;
}

bool loadGame(Game* g, const char* file) {
    ifstream in(file, ios::binary);
    if (!in) return false;

    Game tmp;
    tmp.history = nullptr;

    in.read(reinterpret_cast<char*>(&tmp.board), sizeof(Board));
    in.read(reinterpret_cast<char*>(&tmp.turn), sizeof(Cell));
    in.read(reinterpret_cast<char*>(&tmp.p1), sizeof(Player));
    in.read(reinterpret_cast<char*>(&tmp.humanColor), sizeof(Cell));
    in.read(reinterpret_cast<char*>(&tmp.difficulty), sizeof(int));
    in.read(reinterpret_cast<char*>(&tmp.difficulty), sizeof(int));
    in.read(reinterpret_cast<char*>(&tmp.moveCount), sizeof(int));
    if (!in) return false;

    if (tmp.moveCount < 0 || tmp.moveCount > SIZE * SIZE) return false;
    if (tmp.turn != BLACK && tmp.turn != WHITE) return false;
    if (tmp.p1.color != BLACK && tmp.p1.color != WHITE) return false;
    if (tmp.p2.color != BLACK && tmp.p2.color != WHITE) return false;
    if (tmp.humanColor != BLACK && tmp.humanColor != WHITE) return false;
    if (tmp.difficulty != 1 && tmp.difficulty != 2) return false;

    for (int r = 0; r < SIZE; r++) {
        for (int c = 0; c < SIZE; c++) {
            Cell x = tmp.board.grid[r][c];
            if (x != EMPTY && x != BLACK && x != WHITE) return false;
        }
    }

    tmp.p1.name[NAME_LEN - 1] = '\0';
    tmp.p2.name[NAME_LEN - 1] = '\0';

    tmp.capacity = INITIAL_CAPACITY;
    if (tmp.moveCount * 2 > INITIAL_CAPACITY) {
        tmp.capacity = tmp.moveCount * 2;
    }
    tmp.history = new Move[tmp.capacity];

    in.read(reinterpret_cast<char*>(tmp.history), tmp.moveCount * sizeof(Move));
    if (!in) {
        delete[] tmp.history;
        return false;
    }
    delete[] g->history;
    *g = tmp;
    return true;
}
// user interface

void printBoard(const Game* g) {
    const Board* b = &g->board;

    if (!isGameOver(g)) {
        const char* name = (g->turn == g->p1.color) ? g->p1.name : g->p2.name;
        const char* color = (g->turn == BLACK) ? "Black" : "White";
        cout << "\nTurn: " << name << " (" << color << ")" << endl;
    }

    cout << "  a b c d e f g h" << endl;
    for (int r = 0; r < SIZE; r++) {
        cout << (r + 1);
        for (int c = 0; c < SIZE; c++) {
            switch (b->grid[r][c]) {
                case BLACK: cout << " B"; break;
                case WHITE: cout << " W"; break;
                default:    cout << " ."; break;
            }
        }
        cout << endl;
    }
}

void showScore(const Game* g) {
    int p1Count = countDiscs(&g->board, g->p1.color);
    int p2Count = countDiscs(&g->board, g->p2.color);

    cout << g->p1.name << ": " << p1Count << endl;
    cout << g->p2.name << ": " << p2Count << endl;
}

int showMenu() {
            cout << "\n=== REVERSI ===\n";
    cout << "1) New game\n";
            cout << "2) Load game\n";
      cout << "3) Quit\n";
     cout << "Choose: ";
      int choice;
        cin >> choice;
     if (cin.fail()) {              
         cin.clear();
                 cin.ignore(1000, '\n');
          cout << "Please type a number.\n";
                return 0;
            }
             cin.ignore(1000, '\n');       
             switch (choice) {
                case 1:
                    return 1;              
                 case 2:
                     return 2;            
                  case 3:
                    return 3;            
                default:
                    cout << "Choose 1, 2 or 3.\n";
                    return 0;              
            }
        }

char readCommand(int* row, int* col) {
    char input[10];
    cin >> setw(10) >> input;
    if (cin.fail()) {
        cin.clear();
        cin.ignore(1000, '\n');
        return 0;
    }
    cin.ignore(1000, '\n');

    if (strcmp(input, "s") == 0 || strcmp(input, "S") == 0) return 'S';
    if (strcmp(input, "q") == 0 || strcmp(input, "Q") == 0) return 'Q';

    if (strlen(input) == 2) {
        char letter = input[0];
        if (letter >= 'A' && letter <= 'Z') {
            letter = letter - 'A' + 'a';
        }
        int cc = letter - 'a';
        int rr = input[1] - '1';

        if (cc >= 0 && cc < SIZE && rr >= 0 && rr < SIZE) {
            *col = cc;
            *row = rr;
            return 'M';
        }
    }
    return 0;
}


char playTurn(Game* g) {
    int row = 0;
    int col = 0;

    const char* name = (g->turn == g->p1.color) ? g->p1.name : g->p2.name;
    const char* color = (g->turn == BLACK) ? "Black" : "White";
    cout << name << " (" << color << "), your move: ";

    cout << "Enter a move (like d3), s to save, q to quit: ";
    char cmd = readCommand(&row, &col);

    switch (cmd) {
        case 'M':
            if (!isValidMove(&g->board, row, col, g->turn)) {
                cout << "That move is not allowed. Try another square." << endl;
                return 'X';
            }
            applyMove(&g->board, row, col, g->turn);
            {
                Move m;
                m.row = row;
                m.col = col;
                addHistory(g, m);
            }
            switchTurn(g);

            if (!hasAnyMove(&g->board, g->turn)) {
                const char* passed = (g->turn == g->p1.color) ? g->p1.name : g->p2.name;
                cout << passed << " has no legal move. Pass!" << endl;
                switchTurn(g);
            }
            return 'M';

        case 'S':
            if (saveGame(g, SAVE_FILE)) {
                cout << "Successfully saved!" << endl;
            } else {
                cout << "Saving failed!" << endl;
            }
            return 'S';

                case 'Q':
            cout << "Quit without saving? (y/n): ";
            {
                char answer;
                cin >> answer;
                cin.ignore(1000, '\n');
                if (answer == 'y' || answer == 'Y') {
                    return 'Q';
                }
            }
            return 'X';

        case 'H':
            cout << "Type a square like d3 to play." << endl;
            cout << "s = save, q = quit to menu, help = this message." << endl;
            return 'H';

        default:
            cout << "Invalid input. Try something like d3." << endl;
            return 'X';
    }
}

void computerTurn(Game* g) {
    int row = 0;
    int col = 0;
    bool found = false;

    if (g->difficulty == 1) {
        found = chooseRandomMove(g, &row, &col);
    } else {
        found = chooseGreedyMove(g, &row, &col);
    }

    if (!found) {
        cout << "Computer has no legal move. Pass!" << endl;
        switchTurn(g);
        return;
    }

    applyMove(&g->board, row, col, g->turn);
    Move m;
    m.row = row;
    m.col = col;
    addHistory(g, m);
    cout << "Computer plays " << (char)('a' + col) << (row + 1) << endl;
    switchTurn(g);

    if (!hasAnyMove(&g->board, g->turn)) {
        cout << "You have no legal move. Pass!" << endl;
        switchTurn(g);
    }
}

void newGameSetup(Game* g) {
    char name[NAME_LEN];

    cout << "Your name: ";
    cin.getline(name, NAME_LEN);
    if (cin.fail()) {
        cin.clear();
        cin.ignore(1000, '\n');
    }

    cout << "Choose your color: 1) Black (you go first)  2) White: ";
    int side = 1;
    cin >> side;
    if (cin.fail()) {
        cin.clear();
        cin.ignore(1000, '\n');
        side = 1;
    }
    cin.ignore(1000, '\n');
    g->humanColor = (side == 2) ? WHITE : BLACK;

    cout << "Difficulty: 1) Easy  2) Medium: ";
    int level = 1;
    cin >> level;
    if (cin.fail()) {
        cin.clear();
        cin.ignore(1000, '\n');
        level = 1;
    }
    cin.ignore(1000, '\n');
    g->difficulty = (level == 2) ? 2 : 1;

    initGame(g, name, "Computer");
    g->p1.color = g->humanColor;
    g->p2.color = opponentOf(g->humanColor);
}

void runGame(Game* g) {
while (!isGameOver(g)) {
        printBoard(g);
        showScore(g);

        if (g->turn != g->humanColor) {
            computerTurn(g);
            continue;
        }

        char r = playTurn(g);
        if (r == 'Q') {
            return;
        }
    }
    printBoard(g);
    showScore(g);
    cout << "Game over!" << endl;
    
    Cell winner = getWinner(g);
    if (winner == EMPTY) {
        cout << "It's a tie!" << endl;
    } else if (winner == g->p1.color) {
        cout << "Winner: " << g->p1.name << endl;
    } else {
        cout << "Winner: " << g->p2.name << endl;
    }
}

//////////////////////////////////////////////////////////////////////////////////////

int main() {
     srand(time(0));
    Game game = {};

    ofstream create(SAVE_FILE, ios::binary | ios::app);
    create.close();

    while (true) {
        int choice = showMenu();

        if (cin.eof() || choice == 3) {
            break;
        }

        if (choice == 1) {
            freeGame(&game);
            newGameSetup(&game);
            runGame(&game);
        }
        else if (choice == 2) {
            if (loadGame(&game, SAVE_FILE)) {
                cout << "Game loaded!" << endl;
                runGame(&game);
            } else {
                cout << "Could not load a saved game." << endl;
            }
        }
    }

    freeGame(&game);
    cout << "Goodbye!" << endl;
    return 0;
}
