// ============================================================================
// [TAG: INCLUDES] تضمين المكتبات القياسية ومكتبة Raylib للواجهة الرسومية
// ============================================================================
#include "raylib.h"
#include <array>
#include <string>
#include <vector>
#include <memory>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <limits>

// ============================================================================
// [TAG: CORE_TYPES] الأنواع الأساسية وحالات اللعبة واللوحة
// ============================================================================
enum class CellState {
    EMPTY = 0,
    X = 1,
    O = 2
};

enum class GameMode {
    PVP,
    PVC
};

enum class Difficulty {
    EASY,
    MEDIUM,
    HARD
};

enum class GameStatus {
    IN_PROGRESS,
    X_WINS,
    O_WINS,
    DRAW
};

struct Move {
    int row;
    int col;
};

// ============================================================================
// [TAG: ENCAPSULATION_BOARD] فئة Board — تمثل شبكة 3x3 وتتحقق من الفوز والتعادل
// ============================================================================
class Board {
private:
    std::array<std::array<CellState, 3>, 3> grid{};

public:
    Board() {
        reset();
    }

    void reset() {
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                grid[r][c] = CellState::EMPTY;
            }
        }
    }

    bool isCellEmpty(int row, int col) const {
        if (!isValidPosition(row, col)) return false;
        return grid[row][col] == CellState::EMPTY;
    }

    bool isValidPosition(int row, int col) const {
        return row >= 0 && row < 3 && col >= 0 && col < 3;
    }

    bool placeMark(int row, int col, CellState mark) {
        if (!isCellEmpty(row, col) || mark == CellState::EMPTY) {
            return false;
        }
        grid[row][col] = mark;
        return true;
    }

    void undoMove(int row, int col) {
        if (isValidPosition(row, col)) {
            grid[row][col] = CellState::EMPTY;
        }
    }

    CellState getCell(int row, int col) const {
        if (!isValidPosition(row, col)) return CellState::EMPTY;
        return grid[row][col];
    }

    bool isFull() const {
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                if (grid[r][c] == CellState::EMPTY) return false;
            }
        }
        return true;
    }

    std::vector<Move> getAvailableMoves() const {
        std::vector<Move> moves;
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                if (grid[r][c] == CellState::EMPTY) {
                    moves.push_back({r, c});
                }
            }
        }
        return moves;
    }

    CellState checkWinner() const {
        // الصفوف والأعمدة
        for (int i = 0; i < 3; ++i) {
            if (grid[i][0] != CellState::EMPTY &&
                grid[i][0] == grid[i][1] &&
                grid[i][1] == grid[i][2]) {
                return grid[i][0];
            }
            if (grid[0][i] != CellState::EMPTY &&
                grid[0][i] == grid[1][i] &&
                grid[1][i] == grid[2][i]) {
                return grid[0][i];
            }
        }

        // الأقطار
        if (grid[0][0] != CellState::EMPTY &&
            grid[0][0] == grid[1][1] &&
            grid[1][1] == grid[2][2]) {
            return grid[0][0];
        }
        if (grid[0][2] != CellState::EMPTY &&
            grid[0][2] == grid[1][1] &&
            grid[1][1] == grid[2][0]) {
            return grid[0][2];
        }

        return CellState::EMPTY;
    }

    GameStatus getStatus() const {
        CellState winner = checkWinner();
        if (winner == CellState::X) return GameStatus::X_WINS;
        if (winner == CellState::O) return GameStatus::O_WINS;
        if (isFull()) return GameStatus::DRAW;
        return GameStatus::IN_PROGRESS;
    }
};

// ============================================================================
// [TAG: STRATEGY_PATTERN] واجهة الاستراتيجية واستراتيجيات الذكاء الاصطناعي
// ============================================================================
class MoveStrategy {
public:
    virtual ~MoveStrategy() = default;
    virtual Move chooseMove(const Board& board, CellState aiMark) = 0;
};

// [TAG: STRATEGY_EASY] حركة عشوائية
class RandomStrategy : public MoveStrategy {
public:
    Move chooseMove(const Board& board, CellState aiMark) override {
        (void)aiMark;
        std::vector<Move> moves = board.getAvailableMoves();
        if (moves.empty()) return {-1, -1};
        int idx = std::rand() % static_cast<int>(moves.size());
        return moves[idx];
    }
};

// [TAG: STRATEGY_MEDIUM] فوز مباشر أو منع خصم، وإلا عشوائي
class MediumStrategy : public MoveStrategy {
private:
    CellState opponentMark(CellState mark) const {
        return (mark == CellState::X) ? CellState::O : CellState::X;
    }

    Move findWinningMove(const Board& board, CellState targetMark) const {
        Board copy = board;
        for (const auto& m : board.getAvailableMoves()) {
            copy.placeMark(m.row, m.col, targetMark);
            if (copy.checkWinner() == targetMark) {
                return m;
            }
            copy.undoMove(m.row, m.col);
        }
        return {-1, -1};
    }

public:
    Move chooseMove(const Board& board, CellState aiMark) override {
        Move winMove = findWinningMove(board, aiMark);
        if (winMove.row != -1) return winMove;

        Move blockMove = findWinningMove(board, opponentMark(aiMark));
        if (blockMove.row != -1) return blockMove;

        RandomStrategy fallback;
        return fallback.chooseMove(board, aiMark);
    }
};

// [TAG: STRATEGY_HARD_MINIMAX] خوارزمية Minimax المثالية
class MinimaxStrategy : public MoveStrategy {
private:
    CellState opponentMark(CellState mark) const {
        return (mark == CellState::X) ? CellState::O : CellState::X;
    }

    int minimax(Board& board, int depth, bool isMaximizing, CellState aiMark) {
        CellState humanMark = opponentMark(aiMark);
        CellState winner = board.checkWinner();

        if (winner == aiMark) return 10 - depth;
        if (winner == humanMark) return depth - 10;
        if (board.isFull()) return 0;

        if (isMaximizing) {
            int bestScore = std::numeric_limits<int>::min();
            for (const auto& m : board.getAvailableMoves()) {
                board.placeMark(m.row, m.col, aiMark);
                int score = minimax(board, depth + 1, false, aiMark);
                board.undoMove(m.row, m.col);
                bestScore = std::max(bestScore, score);
            }
            return bestScore;
        } else {
            int bestScore = std::numeric_limits<int>::max();
            for (const auto& m : board.getAvailableMoves()) {
                board.placeMark(m.row, m.col, humanMark);
                int score = minimax(board, depth + 1, true, aiMark);
                board.undoMove(m.row, m.col);
                bestScore = std::min(bestScore, score);
            }
            return bestScore;
        }
    }

public:
    Move chooseMove(const Board& board, CellState aiMark) override {
        Board workingBoard = board;
        int bestScore = std::numeric_limits<int>::min();
        Move bestMove = {-1, -1};

        for (const auto& m : workingBoard.getAvailableMoves()) {
            workingBoard.placeMark(m.row, m.col, aiMark);
            int score = minimax(workingBoard, 0, false, aiMark);
            workingBoard.undoMove(m.row, m.col);

            if (score > bestScore) {
                bestScore = score;
                bestMove = m;
            }
        }
        return bestMove;
    }
};

// ============================================================================
// [TAG: INHERITANCE_POLYMORPHISM] الفئة الأساسية Player والفئات المشتقة
// ============================================================================
class Player {
protected:
    CellState mark;
    std::string name;

public:
    Player(CellState mark, std::string name) : mark(mark), name(std::move(name)) {}
    virtual ~Player() = default;

    CellState getMark() const { return mark; }
    const std::string& getName() const { return name; }

    virtual bool isHuman() const = 0;
    virtual Move decideMove(const Board& board) = 0;
};

class HumanPlayer : public Player {
public:
    HumanPlayer(CellState mark, std::string name = "Human")
        : Player(mark, std::move(name)) {}

    bool isHuman() const override { return true; }

    Move decideMove(const Board& board) override {
        (void)board;
        return {-1, -1}; // يُحدَّد بالضغط على الشبكة في الواجهة الرسومية
    }
};

class ComputerPlayer : public Player {
private:
    std::unique_ptr<MoveStrategy> strategy;

public:
    ComputerPlayer(CellState mark, std::unique_ptr<MoveStrategy> strat, std::string name = "Computer")
        : Player(mark, std::move(name)), strategy(std::move(strat)) {}

    bool isHuman() const override { return false; }

    void setStrategy(std::unique_ptr<MoveStrategy> strat) {
        strategy = std::move(strat);
    }

    Move decideMove(const Board& board) override {
        if (!strategy) return {-1, -1};
        return strategy->chooseMove(board, mark);
    }
};

// ============================================================================
// [TAG: GAME_CONTROLLER] فئة Game — إدارة حالة اللعبة والنقاط واللاعبين
// ============================================================================
class Game {
private:
    Board board;
    std::unique_ptr<Player> playerX;
    std::unique_ptr<Player> playerO;
    CellState currentTurn;
    CellState startingPlayer;
    GameMode mode;
    Difficulty difficulty;
    int scoreX;
    int scoreO;
    int scoreDraws;
    bool roundScored;

    std::unique_ptr<MoveStrategy> createStrategy(Difficulty diff) const {
        switch (diff) {
            case Difficulty::EASY:   return std::make_unique<RandomStrategy>();
            case Difficulty::MEDIUM: return std::make_unique<MediumStrategy>();
            case Difficulty::HARD:   return std::make_unique<MinimaxStrategy>();
        }
        return std::make_unique<MinimaxStrategy>();
    }

public:
    Game()
        : currentTurn(CellState::X),
          startingPlayer(CellState::X),
          mode(GameMode::PVC),
          difficulty(Difficulty::HARD),
          scoreX(0),
          scoreO(0),
          scoreDraws(0),
          roundScored(false) {
        configurePlayers();
    }

    void configurePlayers() {
        if (mode == GameMode::PVP) {
            playerX = std::make_unique<HumanPlayer>(CellState::X, "Player X");
            playerO = std::make_unique<HumanPlayer>(CellState::O, "Player O");
        } else {
            playerX = std::make_unique<HumanPlayer>(CellState::X, "Human (X)");
            playerO = std::make_unique<ComputerPlayer>(
                CellState::O,
                createStrategy(difficulty),
                "AI (O)"
            );
        }
        newRound();
    }

    void newRound() {
        board.reset();
        currentTurn = startingPlayer;
        roundScored = false;
    }

    void resetAll() {
        scoreX = 0;
        scoreO = 0;
        scoreDraws = 0;
        newRound();
    }

    void setMode(GameMode newMode) {
        mode = newMode;
        configurePlayers();
    }

    void setDifficulty(Difficulty newDiff) {
        difficulty = newDiff;
        if (mode == GameMode::PVC) {
            configurePlayers();
        }
    }

    void setStartingPlayer(CellState starter) {
        if (starter == CellState::X || starter == CellState::O) {
            startingPlayer = starter;
            newRound();
        }
    }

    GameMode getMode() const { return mode; }
    Difficulty getDifficulty() const { return difficulty; }
    CellState getCurrentTurn() const { return currentTurn; }
    CellState getStartingPlayer() const { return startingPlayer; }
    const Board& getBoard() const { return board; }
    GameStatus getStatus() const { return board.getStatus(); }
    int getScoreX() const { return scoreX; }
    int getScoreO() const { return scoreO; }
    int getScoreDraws() const { return scoreDraws; }

    Player* getCurrentPlayerPtr() const {
        return (currentTurn == CellState::X) ? playerX.get() : playerO.get();
    }

    bool makeHumanMove(int row, int col) {
        if (getStatus() != GameStatus::IN_PROGRESS) return false;
        Player* curr = getCurrentPlayerPtr();
        if (!curr || !curr->isHuman()) return false;

        if (!board.placeMark(row, col, currentTurn)) return false;

        updateAfterMove();
        return true;
    }

    bool updateComputerTurn() {
        if (getStatus() != GameStatus::IN_PROGRESS) return false;
        Player* curr = getCurrentPlayerPtr();
        if (!curr || curr->isHuman()) return false;

        Move aiMove = curr->decideMove(board);
        if (!board.placeMark(aiMove.row, aiMove.col, currentTurn)) return false;

        updateAfterMove();
        return true;
    }

private:
    void updateAfterMove() {
        GameStatus status = board.getStatus();
        if (status != GameStatus::IN_PROGRESS && !roundScored) {
            if (status == GameStatus::X_WINS) ++scoreX;
            else if (status == GameStatus::O_WINS) ++scoreO;
            else if (status == GameStatus::DRAW) ++scoreDraws;
            roundScored = true;
        } else if (status == GameStatus::IN_PROGRESS) {
            currentTurn = (currentTurn == CellState::X) ? CellState::O : CellState::X;
        }
    }
};

// ============================================================================
// [TAG: RAYLIB_UI] الواجهة الرسومية والرسم والتحكم بالماوس عبر Raylib
// ============================================================================
static bool DrawButton(Rectangle rect, const char* label, bool active, Color accentColor) {
    Vector2 mouse = GetMousePosition();
    bool hovered = CheckCollisionPointRec(mouse, rect);
    bool clicked = hovered && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);

    Color bgColor = active ? accentColor : (hovered ? Color{65, 72, 92, 255} : Color{45, 50, 65, 255});
    Color borderColor = active ? RAYWHITE : Color{95, 105, 130, 255};

    DrawRectangleRounded(rect, 0.2f, 8, bgColor);
    DrawRectangleRoundedLinesEx(rect, 0.2f, 8, 2.0f, borderColor);

    int fontSize = 18;
    int textWidth = MeasureText(label, fontSize);
    int textX = static_cast<int>(rect.x + (rect.width - textWidth) / 2.0f);
    int textY = static_cast<int>(rect.y + (rect.height - fontSize) / 2.0f);
    DrawText(label, textX, textY, fontSize, RAYWHITE);

    return clicked;
}

static std::string GetStatusMessage(const Game& game) {
    switch (game.getStatus()) {
        case GameStatus::X_WINS:
            return "Winner: Player X!";
        case GameStatus::O_WINS:
            return (game.getMode() == GameMode::PVC) ? "Winner: Computer (O)!" : "Winner: Player O!";
        case GameStatus::DRAW:
            return "Match Drawn!";
        case GameStatus::IN_PROGRESS: {
            if (game.getCurrentTurn() == CellState::X) {
                return "Turn: X";
            } else {
                return (game.getMode() == GameMode::PVC) ? "Turn: Computer (O)..." : "Turn: O";
            }
        }
    }
    return "";
}

// ============================================================================
// [TAG: ENTRY_POINT] نقطة البداية وحلقة النافذة الرئيسية
// ============================================================================
int main() {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    const int screenWidth = 900;
    const int screenHeight = 620;
    InitWindow(screenWidth, screenHeight, "Tic-Tac-Toe (X-O) Game - OOP in C++17");
    SetTargetFPS(60);

    Game game;

    // أبعاد شبكة 3x3 على اليسار
    const Rectangle boardArea = {50.0f, 90.0f, 420.0f, 420.0f};
    const float cellSize = boardArea.width / 3.0f;

    while (!WindowShouldClose()) {
        // تنفيذ حركة الكمبيوتر تلقائياً عندما يكون دوره
        if (game.getStatus() == GameStatus::IN_PROGRESS &&
            game.getCurrentPlayerPtr() &&
            !game.getCurrentPlayerPtr()->isHuman()) {
            game.updateComputerTurn();
        }

        // معالجة نقر الماوس على شبكة اللعبة
        if (game.getStatus() == GameStatus::IN_PROGRESS &&
            game.getCurrentPlayerPtr() &&
            game.getCurrentPlayerPtr()->isHuman() &&
            IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            Vector2 mouse = GetMousePosition();
            if (CheckCollisionPointRec(mouse, boardArea)) {
                int col = static_cast<int>((mouse.x - boardArea.x) / cellSize);
                int row = static_cast<int>((mouse.y - boardArea.y) / cellSize);
                game.makeHumanMove(row, col);
            }
        }

        BeginDrawing();
        ClearBackground(Color{26, 30, 40, 255});

        // العنوان وحالة الجولة
        DrawText("Tic-Tac-Toe (X-O) - OOP C++17", 50, 25, 28, RAYWHITE);
        std::string statusText = GetStatusMessage(game);
        Color statusColor = (game.getStatus() == GameStatus::X_WINS) ? Color{80, 200, 120, 255}
                          : (game.getStatus() == GameStatus::O_WINS) ? Color{255, 120, 120, 255}
                          : (game.getStatus() == GameStatus::DRAW)   ? Color{255, 200, 80, 255}
                                                                     : SKYBLUE;
        DrawText(statusText.c_str(), 50, 58, 20, statusColor);

        // رسم خلفية الشبكة والخطوط والرموز X / O
        DrawRectangleRounded(boardArea, 0.05f, 8, Color{36, 42, 56, 255});
        for (int i = 1; i < 3; ++i) {
            float xPos = boardArea.x + i * cellSize;
            float yPos = boardArea.y + i * cellSize;
            DrawLineEx({xPos, boardArea.y + 12}, {xPos, boardArea.y + boardArea.height - 12}, 4.0f, Color{110, 120, 145, 255});
            DrawLineEx({boardArea.x + 12, yPos}, {boardArea.x + boardArea.width - 12, yPos}, 4.0f, Color{110, 120, 145, 255});
        }

        const Board& b = game.getBoard();
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                CellState cell = b.getCell(r, c);
                float cx = boardArea.x + c * cellSize + cellSize / 2.0f;
                float cy = boardArea.y + r * cellSize + cellSize / 2.0f;
                float pad = cellSize * 0.24f;

                if (cell == CellState::X) {
                    DrawLineEx({cx - pad, cy - pad}, {cx + pad, cy + pad}, 7.0f, Color{70, 175, 255, 255});
                    DrawLineEx({cx + pad, cy - pad}, {cx - pad, cy + pad}, 7.0f, Color{70, 175, 255, 255});
                } else if (cell == CellState::O) {
                    DrawRing({cx, cy}, pad * 0.72f, pad, 0.0f, 360.0f, 36, Color{255, 105, 120, 255});
                }
            }
        }

        // لوحة التحكم والنقاط على اليمين
        const int panelX = 505;
        DrawText("Mode:", panelX, 90, 20, LIGHTGRAY);
        if (DrawButton({(float)panelX, 118, 165, 38}, "PvP", game.getMode() == GameMode::PVP, BLUE)) {
            game.setMode(GameMode::PVP);
        }
        if (DrawButton({(float)panelX + 180, 118, 165, 38}, "PvC (AI)", game.getMode() == GameMode::PVC, BLUE)) {
            game.setMode(GameMode::PVC);
        }

        DrawText("AI Difficulty:", panelX, 172, 20, LIGHTGRAY);
        if (DrawButton({(float)panelX, 200, 110, 36}, "Easy", game.getDifficulty() == Difficulty::EASY, DARKGREEN)) {
            game.setDifficulty(Difficulty::EASY);
        }
        if (DrawButton({(float)panelX + 117, 200, 110, 36}, "Medium", game.getDifficulty() == Difficulty::MEDIUM, ORANGE)) {
            game.setDifficulty(Difficulty::MEDIUM);
        }
        if (DrawButton({(float)panelX + 234, 200, 111, 36}, "Hard", game.getDifficulty() == Difficulty::HARD, MAROON)) {
            game.setDifficulty(Difficulty::HARD);
        }

        DrawText("Starter:", panelX, 252, 20, LIGHTGRAY);
        if (DrawButton({(float)panelX, 280, 165, 36}, "X Starts", game.getStartingPlayer() == CellState::X, PURPLE)) {
            game.setStartingPlayer(CellState::X);
        }
        if (DrawButton({(float)panelX + 180, 280, 165, 36}, "O Starts", game.getStartingPlayer() == CellState::O, PURPLE)) {
            game.setStartingPlayer(CellState::O);
        }

        // جدول النقاط
        std::string scoreLine1 = "X Wins: " + std::to_string(game.getScoreX()) +
                               "   |   O Wins: " + std::to_string(game.getScoreO());
        std::string scoreLine2 = "Draws: " + std::to_string(game.getScoreDraws());
        DrawText(scoreLine1.c_str(), panelX, 340, 20, RAYWHITE);
        DrawText(scoreLine2.c_str(), panelX, 368, 20, LIGHTGRAY);

        // أزرار التحكم بالجولة والنقاط
        if (DrawButton({(float)panelX, 415, 165, 44}, "New Round", false, Color{0, 150, 136, 255})) {
            game.newRound();
        }
        if (DrawButton({(float)panelX + 180, 415, 165, 44}, "Reset Score", false, RED)) {
            game.resetAll();
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}