// Sudoku o'yini (konsol). Kompilyatsiya: g++ -O2 -o sudoku main.cpp
#include <algorithm>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>
using namespace std;

const int MAX_TRIES = 5;   // noto'g'ri urinishlar soni
const int CLUES = 30;      // boshida beriladigan raqamlar soni

// Katak holati
enum Kind { EMPTY, GIVEN, MINE, HINT, WRONG };

mt19937 rng(random_device{}());
int sol[81];    // to'liq yechim
int val[81];    // hozirgi raqamlar (0 = bo'sh)
int kind[81];   // har bir katakning holati
int tries;
bool over;

// ---------- Sudoku qoidalari ----------

// a[p] katakka x qo'yish mumkinmi? (qator, ustun, 3x3 blok)
bool allowed(const int* a, int p, int x) {
    int r = p / 9, c = p % 9;
    for (int i = 0; i < 9; i++) {
        int q = r * 9 + i;
        int s = i * 9 + c;
        int b = (r - r % 3 + i / 3) * 9 + (c - c % 3 + i % 3);
        if ((q != p && a[q] == x) || (s != p && a[s] == x) || (b != p && a[b] == x))
            return false;
    }
    return true;
}

// Eng kam variantli bo'sh katakni topadi. Bo'sh katak yo'q bo'lsa -1
int pick(const int* a, vector<int>& opts) {
    int best = -1;
    for (int p = 0; p < 81; p++) {
        if (a[p] != 0) continue;
        vector<int> o;
        for (int x = 1; x <= 9; x++)
            if (allowed(a, p, x)) o.push_back(x);
        if (best == -1 || o.size() < opts.size()) {
            best = p;
            opts = o;
            if (o.size() < 2) break;
        }
    }
    return best;
}

// ---------- Tasodifiy sudoku yaratish ----------

// Tasodifiy to'liq sudoku (backtracking)
bool makeSolution(int* a) {
    vector<int> opts;
    int p = pick(a, opts);
    if (p == -1) return true;
    shuffle(opts.begin(), opts.end(), rng);
    for (int x : opts) {
        a[p] = x;
        if (makeSolution(a)) return true;
        a[p] = 0;
    }
    return false;
}

// Yechimlar sonini sanaydi (limitgacha)
int countSolutions(int* a, int limit) {
    vector<int> opts;
    int p = pick(a, opts);
    if (p == -1) return 1;
    int n = 0;
    for (int x : opts) {
        a[p] = x;
        n += countSolutions(a, limit - n);
        a[p] = 0;
        if (n >= limit) break;
    }
    return n;
}

// Raqamlarni birma-bir olib tashlaydi, yechim yagona bo'lib qolsa bas
void makePuzzle() {
    fill(sol, sol + 81, 0);
    makeSolution(sol);
    copy(sol, sol + 81, val);

    vector<int> order(81);
    for (int i = 0; i < 81; i++) order[i] = i;
    shuffle(order.begin(), order.end(), rng);

    int left = 81;
    for (int p : order) {
        if (left <= CLUES) break;
        int old = val[p];
        val[p] = 0;
        if (countSolutions(val, 2) == 1) left--;
        else val[p] = old;
    }
    for (int p = 0; p < 81; p++) kind[p] = val[p] ? GIVEN : EMPTY;
}

// ---------- O'yin ----------

void newGame() {
    makePuzzle();
    tries = MAX_TRIES;
    over = false;
    cout << "\nYangi sudoku tayyor. Omad!\n";
}

void printBoard() {
    // rang kodlari: berilgan - oddiy, siz kiritgan - ko'k, yechim/maslahat - yashil, xato - qizil
    const char* RESET = "\033[0m";
    const char* BLUE = "\033[34m";
    const char* GREEN = "\033[32m";
    const char* RED = "\033[31m";
    const char* BOLD = "\033[1m";

    cout << "\n     1 2 3   4 5 6   7 8 9\n";
    for (int r = 0; r < 9; r++) {
        if (r % 3 == 0) cout << "   +-------+-------+-------+\n";
        cout << " " << r + 1 << " |";
        for (int c = 0; c < 9; c++) {
            int p = r * 9 + c;
            cout << ' ';
            if (val[p] == 0) cout << '.';
            else {
                switch (kind[p]) {
                    case GIVEN: cout << BOLD << val[p] << RESET; break;
                    case MINE:  cout << BLUE << val[p] << RESET; break;
                    case HINT:  cout << GREEN << val[p] << RESET; break;
                    default:    cout << RED << val[p] << RESET; break;
                }
            }
            if (c % 3 == 2) cout << " |";
        }
        cout << "\n";
    }
    cout << "   +-------+-------+-------+\n";
    cout << " Urinishlar: " << tries << " / " << MAX_TRIES << "\n";
}

void printHelp() {
    cout << "\nBuyruqlar:\n"
         << "  qator ustun raqam   raqam kiritish, masalan: 1 3 4\n"
         << "  qator ustun 0       kiritgan raqamingizni o'chirish\n"
         << "  h                   maslahat (bitta katakni ochadi)\n"
         << "  c                   kiritgan raqamlarni tozalash\n"
         << "  s                   yechimni ko'rsatish\n"
         << "  n                   yangi sudoku\n"
         << "  ?                   yordam\n"
         << "  q                   chiqish\n"
         << "Qalin raqamlar berilgan, ularni o'zgartirib bo'lmaydi.\n";
}

// Qolgan hamma kataklarni yechim bilan to'ldiradi
void reveal() {
    for (int p = 0; p < 81; p++)
        if (kind[p] != GIVEN && val[p] != sol[p]) {
            val[p] = sol[p];
            kind[p] = HINT;
        }
}

bool checkWin() {
    for (int p = 0; p < 81; p++)
        if (val[p] != sol[p]) return false;
    over = true;
    cout << "\nTabriklaymiz, sudoku yechildi! Qolgan urinish: " << tries << ".\n";
    return true;
}

void move(int r, int c, int x) {
    if (over) { cout << "O'yin tugagan. Yangi o'yin uchun n ni kiriting.\n"; return; }
    if (r < 1 || r > 9 || c < 1 || c > 9 || x < 0 || x > 9) {
        cout << "Qator va ustun 1 dan 9 gacha, raqam 0 dan 9 gacha bo'lishi kerak.\n";
        return;
    }
    int p = (r - 1) * 9 + (c - 1);
    if (kind[p] == GIVEN) { cout << "Bu katak berilgan, uni o'zgartirib bo'lmaydi.\n"; return; }
    if (kind[p] == HINT)  { cout << "Bu katak allaqachon ochilgan.\n"; return; }

    if (x == 0) { val[p] = 0; kind[p] = EMPTY; return; }

    val[p] = x;
    if (x == sol[p]) {
        kind[p] = MINE;
        printBoard();
        checkWin();
    } else {
        kind[p] = WRONG;
        tries--;
        printBoard();
        if (tries == 0) {
            over = true;
            reveal();
            cout << "\nUrinishlar tugadi. Yechim:\n";
            printBoard();
            cout << "Yangi o'yin uchun n ni kiriting.\n";
        } else {
            cout << "Noto'g'ri raqam. Qolgan urinish: " << tries << ".\n";
        }
    }
}

void hint() {
    if (over) return;
    vector<int> need;
    for (int p = 0; p < 81; p++)
        if (kind[p] != GIVEN && val[p] != sol[p]) need.push_back(p);
    if (need.empty()) return;
    int p = need[rng() % need.size()];
    val[p] = sol[p];
    kind[p] = HINT;
    printBoard();
    cout << (p / 9 + 1) << "-qator, " << (p % 9 + 1) << "-ustun: " << sol[p] << "\n";
    checkWin();
}

int main() {
    cout << "=== SUDOKU ===\n";
    newGame();
    printBoard();
    printHelp();

    string line;
    while (true) {
        cout << "\n> ";
        if (!getline(cin, line)) break;
        istringstream in(line);
        string first;
        if (!(in >> first)) continue;

        if (first == "q") break;
        else if (first == "?") printHelp();
        else if (first == "n") { newGame(); printBoard(); }
        else if (first == "h") hint();
        else if (first == "c") {
            if (over) { cout << "O'yin tugagan.\n"; continue; }
            for (int p = 0; p < 81; p++)
                if (kind[p] == MINE || kind[p] == WRONG) { val[p] = 0; kind[p] = EMPTY; }
            printBoard();
        }
        else if (first == "s") {
            if (!over) { over = true; reveal(); }
            printBoard();
            cout << "Yangi o'yin uchun n ni kiriting.\n";
        }
        else {
            int r, c, x;
            istringstream in2(line);
            if (in2 >> r >> c >> x) { move(r, c, x); if (!over && x == 0) printBoard(); }
            else cout << "Tushunmadim. Yordam uchun ? ni kiriting.\n";
        }
    }
    cout << "Xayr!\n";
}
