#ifndef GAME_H
#define GAME_H
#include <cstdlib>
#include <memory>
#include <stdexcept>
#include <vector>

// 3x3 grid; its state changes only through validated methods
class Board {
    char cells[9];
public:
    Board() { reset(); }
    void reset() { for (char& c : cells) c = ' '; }
    char at(int i) const {
        if (i < 0 || i > 8) throw std::out_of_range("Cell index must be 0-8");
        return cells[i];
    }
    bool isFree(int i) const { return at(i) == ' '; }
    void place(int i, char s) {
        if (s != 'X' && s != 'O') throw std::invalid_argument("Symbol must be X or O");
        if (!isFree(i)) throw std::invalid_argument("Cell is already taken");
        cells[i] = s;
    }
    void clear(int i) { at(i); cells[i] = ' '; }
    std::vector<int> freeCells() const {
        std::vector<int> f;
        for (int i = 0; i < 9; i++) if (cells[i] == ' ') f.push_back(i);
        return f;
    }
    char winner() const {
        static const int L[8][3] = {{0,1,2},{3,4,5},{6,7,8},{0,3,6},{1,4,7},{2,5,8},{0,4,8},{2,4,6}};
        for (const auto& l : L)
            if (cells[l[0]] != ' ' && cells[l[0]] == cells[l[1]] && cells[l[1]] == cells[l[2]])
                return cells[l[0]];
        return ' ';
    }
    bool isDraw() const { return winner() == ' ' && freeCells().empty(); }
    bool isOver() const { return winner() != ' ' || freeCells().empty(); }
};

inline char other(char s) { return s == 'X' ? 'O' : 'X'; }

// Interface: how the computer picks a move
class Strategy {
public:
    virtual ~Strategy() {}
    virtual int pickMove(Board board, char symbol) = 0;
};

// Easy: random free cell
class RandomStrategy : public Strategy {
public:
    int pickMove(Board board, char) override {
        std::vector<int> f = board.freeCells();
        if (f.empty()) throw std::logic_error("No free cells");
        return f[std::rand() % f.size()];
    }
};

// Medium: win if possible, else block, else random
class MediumStrategy : public RandomStrategy {
public:
    int pickMove(Board board, char symbol) override {
        for (char s : {symbol, other(symbol)})
            for (int i : board.freeCells()) {
                board.place(i, s);
                bool wins = board.winner() == s;
                board.clear(i);
                if (wins) return i;
            }
        return RandomStrategy::pickMove(board, symbol);
    }
};

// Hard: Minimax search (never loses)
class MinimaxStrategy : public Strategy {
    // Score for the side to move; faster wins score higher
    int search(Board& b, char turn) {
        if (b.winner() != ' ') return -(1 + (int)b.freeCells().size());
        if (b.freeCells().empty()) return 0;
        int best = -100;
        for (int i : b.freeCells()) {
            b.place(i, turn);
            int score = -search(b, other(turn));
            b.clear(i);
            if (score > best) best = score;
        }
        return best;
    }
public:
    int pickMove(Board board, char symbol) override {
        int best = -100, move = -1;
        for (int i : board.freeCells()) {
            board.place(i, symbol);
            int score = -search(board, other(symbol));
            board.clear(i);
            if (score > best) { best = score; move = i; }
        }
        if (move < 0) throw std::logic_error("No free cells");
        return move;
    }
};

// Abstract player
class Player {
    char symbol;
public:
    explicit Player(char s) : symbol(s) {}
    virtual ~Player() {}
    char getSymbol() const { return symbol; }
    virtual bool isHuman() const = 0;
    // Returns -1 when no move is ready yet
    virtual int chooseMove(const Board& board) = 0;
};

// Move comes from a mouse click
class HumanPlayer : public Player {
    int clicked;
public:
    explicit HumanPlayer(char s) : Player(s), clicked(-1) {}
    bool isHuman() const override { return true; }
    void setClick(int i) { clicked = i; }
    int chooseMove(const Board& board) override {
        int m = clicked;
        clicked = -1;
        return (m >= 0 && m < 9 && board.isFree(m)) ? m : -1;
    }
};

// Move comes from a replaceable strategy
class ComputerPlayer : public Player {
    std::unique_ptr<Strategy> strategy;
public:
    ComputerPlayer(char s, Strategy* st) : Player(s), strategy(st) {}
    bool isHuman() const override { return false; }
    void setStrategy(Strategy* st) { strategy.reset(st); }
    int chooseMove(const Board& board) override { return strategy->pickMove(board, getSymbol()); }
};

// Alternates turns and keeps the score
class Game {
    Board board;
    std::unique_ptr<Player> players[2];
    int turn, first;
    int score[3];
public:
    Game() : turn(0), first(0) { resetScore(); }
    void setPlayers(Player* a, Player* b, int starter) {
        players[0].reset(a);
        players[1].reset(b);
        first = starter;
        newRound();
    }
    void newRound() { board.reset(); turn = first; }
    void resetScore() { score[0] = score[1] = score[2] = 0; }
    // Plays one turn; false if nothing happened
    bool step() {
        if (board.isOver()) return false;
        int m = current().chooseMove(board);
        if (m < 0) return false;
        board.place(m, current().getSymbol());
        if (board.winner() != ' ') score[turn]++;
        else if (board.isDraw()) score[2]++;
        else turn = 1 - turn;
        return true;
    }
    Player& current() { return *players[turn]; }
    int currentIndex() const { return turn; }
    const Board& getBoard() const { return board; }
    int getScore(int i) const { return score[i]; }
};
#endif
