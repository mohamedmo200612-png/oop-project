#include <windows.h>
#include <ctime>
#include <string>
#include "game.h"

enum { ID_PVP = 100, ID_PVC, ID_LEVEL, ID_SYMBOL, ID_FIRST, ID_NEW, ID_RESET, ID_CELL = 200 };

// Window, controls and event handlers
class GameGUI {
    Game game;
    HWND win, pvp, pvc, level, symbol, first, status, score, cells[9];
    HFONT big, normal;

    HWND add(const char* cls, const char* text, DWORD style, int x, int y, int w, int h, int id) {
        HWND c = CreateWindowA(cls, text, WS_CHILD | WS_VISIBLE | style, x, y, w, h,
                               win, (HMENU)(INT_PTR)id, NULL, NULL);
        SendMessage(c, WM_SETFONT, (WPARAM)normal, TRUE);
        return c;
    }
    HWND combo(int x, int y, int id, const char* a, const char* b, const char* c = NULL) {
        HWND h = add("COMBOBOX", "", CBS_DROPDOWNLIST, x, y, 110, 150, id);
        for (const char* s : {a, b, c})
            if (s) SendMessageA(h, CB_ADDSTRING, 0, (LPARAM)s);
        SendMessage(h, CB_SETCURSEL, 0, 0);
        return h;
    }
    int selected(HWND h) { return (int)SendMessage(h, CB_GETCURSEL, 0, 0); }
    bool vsComputer() { return SendMessage(pvc, BM_GETCHECK, 0, 0) == BST_CHECKED; }
    std::string name(int i) {
        if (vsComputer()) return i == 0 ? "You" : "Computer";
        return i == 0 ? "Player 1" : "Player 2";
    }
    Strategy* makeStrategy() {
        if (selected(level) == 0) return new RandomStrategy();
        if (selected(level) == 1) return new MediumStrategy();
        return new MinimaxStrategy();
    }
    // Builds players from the current settings
    void setup() {
        char s = selected(symbol) == 0 ? 'X' : 'O';
        Player* second = vsComputer()
            ? static_cast<Player*>(new ComputerPlayer(other(s), makeStrategy()))
            : new HumanPlayer(other(s));
        EnableWindow(level, vsComputer());
        game.setPlayers(new HumanPlayer(s), second, selected(first));
        refresh();
        schedule();
    }
    void schedule() {
        KillTimer(win, 1);
        if (!game.getBoard().isOver() && !game.current().isHuman()) SetTimer(win, 1, 400, NULL);
    }
    void refresh() {
        const Board& b = game.getBoard();
        for (int i = 0; i < 9; i++) InvalidateRect(cells[i], NULL, TRUE);
        std::string text;
        if (b.winner() != ' ') text = "Winner: " + name(game.currentIndex()) + " (" + b.winner() + ")";
        else if (b.isDraw()) text = "Draw!";
        else text = "Turn: " + name(game.currentIndex()) + " (" + game.current().getSymbol() + ")";
        SetWindowTextA(status, text.c_str());
        std::string sc = "Score - " + name(0) + ": " + std::to_string(game.getScore(0)) + "   " +
                         name(1) + ": " + std::to_string(game.getScore(1)) +
                         "   Draws: " + std::to_string(game.getScore(2));
        SetWindowTextA(score, sc.c_str());
    }
public:
    void create(HWND h) {
        win = h;
        normal = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
        big = CreateFontA(60, 0, 0, 0, FW_BOLD, 0, 0, 0, 0, 0, 0, 0, 0, "Segoe UI");
        add("STATIC", "Game mode", 0, 20, 10, 100, 18, 0);
        pvp = add("BUTTON", "Player vs Player", BS_AUTORADIOBUTTON | WS_GROUP, 20, 30, 150, 22, ID_PVP);
        pvc = add("BUTTON", "Player vs Computer", BS_AUTORADIOBUTTON, 180, 30, 160, 22, ID_PVC);
        SendMessage(pvc, BM_SETCHECK, BST_CHECKED, 0);
        add("STATIC", "Difficulty", 0, 20, 62, 110, 18, 0);
        add("STATIC", "Your symbol", 0, 140, 62, 110, 18, 0);
        add("STATIC", "Moves first", 0, 260, 62, 110, 18, 0);
        level = combo(20, 82, ID_LEVEL, "Easy", "Medium", "Hard");
        symbol = combo(140, 82, ID_SYMBOL, "X", "O");
        first = combo(260, 82, ID_FIRST, "You / P1", "Opponent");
        for (int i = 0; i < 9; i++)
            cells[i] = add("BUTTON", "", BS_OWNERDRAW, 60 + (i % 3) * 90, 120 + (i / 3) * 90, 85, 85, ID_CELL + i);
        status = add("STATIC", "", SS_CENTER, 20, 400, 350, 20, 0);
        score = add("STATIC", "", SS_CENTER, 20, 425, 350, 20, 0);
        add("BUTTON", "New Round", 0, 80, 455, 110, 30, ID_NEW);
        add("BUTTON", "Reset Score", 0, 200, 455, 110, 30, ID_RESET);
        setup();
    }
    void command(int id, int code) {
        if (id >= ID_CELL && id < ID_CELL + 9) {
            if (game.getBoard().isOver() || !game.current().isHuman()) return;
            static_cast<HumanPlayer&>(game.current()).setClick(id - ID_CELL);
            if (game.step()) { refresh(); schedule(); }
            else MessageBeep(MB_ICONWARNING);
        } else if (id == ID_PVP || id == ID_PVC) {
            game.resetScore();
            setup();
        } else if ((id == ID_LEVEL || id == ID_SYMBOL || id == ID_FIRST) && code == CBN_SELCHANGE) {
            setup();
        } else if (id == ID_NEW) {
            game.newRound();
            refresh();
            schedule();
        } else if (id == ID_RESET) {
            game.resetScore();
            refresh();
        }
    }
    void computerTurn() {
        KillTimer(win, 1);
        if (game.step()) refresh();
    }
    // X is blue, O is red
    void draw(const DRAWITEMSTRUCT* d) {
        char c = game.getBoard().at(d->CtlID - ID_CELL);
        char text[2] = {c, 0};
        RECT r = d->rcItem;
        FillRect(d->hDC, &r, (HBRUSH)GetStockObject(WHITE_BRUSH));
        FrameRect(d->hDC, &r, (HBRUSH)GetStockObject(GRAY_BRUSH));
        SelectObject(d->hDC, big);
        SetBkMode(d->hDC, TRANSPARENT);
        SetTextColor(d->hDC, c == 'X' ? RGB(30, 90, 220) : RGB(220, 50, 50));
        DrawTextA(d->hDC, text, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    void destroy() { DeleteObject(big); }
};

static GameGUI gui;

LRESULT CALLBACK WndProc(HWND h, UINT msg, WPARAM w, LPARAM l) {
    try {
        switch (msg) {
        case WM_CREATE: gui.create(h); return 0;
        case WM_COMMAND: gui.command(LOWORD(w), HIWORD(w)); return 0;
        case WM_TIMER: gui.computerTurn(); return 0;
        case WM_DRAWITEM: gui.draw((const DRAWITEMSTRUCT*)l); return TRUE;
        case WM_DESTROY: gui.destroy(); PostQuitMessage(0); return 0;
        }
    } catch (const std::exception& e) {
        MessageBoxA(h, e.what(), "Error", MB_ICONERROR);
        return 0;
    }
    return DefWindowProcA(h, msg, w, l);
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR, int show) {
    std::srand((unsigned)std::time(NULL));
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = inst;
    wc.lpszClassName = "TicTacToe";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    RegisterClassA(&wc);
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT r = {0, 0, 390, 500};
    AdjustWindowRect(&r, style, FALSE);
    HWND h = CreateWindowA("TicTacToe", "Tic-Tac-Toe", style, CW_USEDEFAULT, CW_USEDEFAULT,
                           r.right - r.left, r.bottom - r.top, NULL, NULL, inst, NULL);
    ShowWindow(h, show);
    MSG m;
    while (GetMessageA(&m, NULL, 0, 0) > 0) {
        DispatchMessageA(&m);
    }
    return 0;
}
