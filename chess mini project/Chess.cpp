#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <limits>
#include <algorithm>
#include <cctype>
#include <sstream>

using namespace std;

// Chess piece types
enum PieceType {
    EMPTY = 0,
    PAWN = 1,
    KNIGHT = 2,
    BISHOP = 3,
    ROOK = 4,
    QUEEN = 5,
    KING = 6
};

// Chess piece structure
struct Piece {
    PieceType type;
    bool isWhite;

    Piece() : type(EMPTY), isWhite(true) {}
    Piece(PieceType t, bool w) : type(t), isWhite(w) {}
};

// Move structure
struct Move {
    int fromRow, fromCol;
    int toRow, toCol;
    int score;

    Move() : fromRow(0), fromCol(0), toRow(0), toCol(0), score(0) {}
    Move(int fr, int fc, int tr, int tc)
        : fromRow(fr), fromCol(fc), toRow(tr), toCol(tc), score(0) {}
};

class ChessGame {
private:
    vector<vector<Piece>> board;
    bool isWhiteTurn;
    int aiDepth;
    vector<Piece> capturedWhite;
    vector<Piece> capturedBlack;

    // Piece values for AI evaluation
    const int pieceValues[7] = {0, 100, 320, 330, 500, 900, 20000};

    // Position tables for evaluation
    const int pawnTable[8][8] = {
        {0,  0,  0,  0,  0,  0,  0,  0},
        {50, 50, 50, 50, 50, 50, 50, 50},
        {10, 10, 20, 30, 30, 20, 10, 10},
        {5,  5, 10, 25, 25, 10,  5,  5},
        {0,  0,  0, 20, 20,  0,  0,  0},
        {5, -5,-10,  0,  0,-10, -5,  5},
        {5, 10, 10,-20,-20, 10, 10,  5},
        {0,  0,  0,  0,  0,  0,  0,  0}
    };

    // Helper function to get the full name of a piece type
    string getPieceFullName(const Piece& piece) {
        if (piece.type == EMPTY) return "";
        switch (piece.type) {
            case PAWN:   return "PAWN";
            case KNIGHT: return "KNIGHT";
            case BISHOP: return "BISHOP";
            case ROOK:   return "ROOK";
            case QUEEN:  return "QUEEN";
            case KING:   return "KING";
            default:     return "";
        }
    }

public:
    ChessGame() : isWhiteTurn(true), aiDepth(3) {
        initializeBoard();
    }

    void initializeBoard() {
        board = vector<vector<Piece>>(8, vector<Piece>(8));

        // Initialize black pieces
        board[0][0] = Piece(ROOK, false);
        board[0][1] = Piece(KNIGHT, false);
        board[0][2] = Piece(BISHOP, false);
        board[0][3] = Piece(KING, false);
        board[0][4] = Piece(QUEEN, false);
        board[0][5] = Piece(BISHOP, false);
        board[0][6] = Piece(KNIGHT, false);
        board[0][7] = Piece(ROOK, false);

        for (int i = 0; i < 8; i++) {
            board[1][i] = Piece(PAWN, false);
        }

        // Initialize white pieces
        for (int i = 0; i < 8; i++) {
            board[6][i] = Piece(PAWN, true);
        }

        board[7][0] = Piece(ROOK, true);
        board[7][1] = Piece(KNIGHT, true);
        board[7][2] = Piece(BISHOP, true);
        board[7][3] = Piece(QUEEN, true);
        board[7][4] = Piece(KING, true);
        board[7][5] = Piece(BISHOP, true);
        board[7][6] = Piece(KNIGHT, true);
        board[7][7] = Piece(ROOK, true);

        capturedWhite.clear();
        capturedBlack.clear();
    }

    void displayBoard() {
        const int cellWidth = 11;

        // Helper to center text within a fixed width
        auto center = [&](const string& s, int width) {
            if (s.length() >= (size_t)width) return s.substr(0, width);
            int padding = width - s.length();
            int padLeft = padding / 2;
            int padRight = padding - padLeft;
            return string(padLeft, ' ') + s + string(padRight, ' ');
        };

        // Print top coordinates
        cout << "\n  ";
        for (int col = 0; col < 8; col++) {
            cout << center(string(1, 'A' + col), cellWidth + 1);
        }
        cout << "\n";

        string rowSeparator = "  +";
        for (int i = 0; i < 8; i++) rowSeparator += string(cellWidth, '-') + "+";

        cout << rowSeparator << "\n";

        for (int row = 0; row < 8; row++) {
            // First line in the cell (color or empty)
            cout << "  |";
            for (int col = 0; col < 8; col++) {
                Piece piece = board[row][col];
                string text = "";
                if (piece.type != EMPTY) {
                    text = piece.isWhite ? "WHITE" : "BLACK";
                }
                cout << center(text, cellWidth) << "|";
            }
            cout << "\n";

            // Second line in the cell (piece type or empty)
            cout << 8 - row << " |";
            for (int col = 0; col < 8; col++) {
                Piece piece = board[row][col];
                string text = getPieceFullName(piece); // Returns "" for EMPTY
                cout << center(text, cellWidth) << "|";
            }
            cout << " " << 8 - row << "\n";

            cout << rowSeparator << "\n";
        }

        // Print bottom coordinates
        cout << "  ";
        for (int col = 0; col < 8; col++) {
            cout << center(string(1, 'A' + col), cellWidth + 1);
        }
        cout << "\n\n";

        // Display captured pieces with full names
        if (!capturedWhite.empty()) {
            cout << "Captured white pieces: ";
            for (size_t i = 0; i < capturedWhite.size(); ++i) {
                cout << getPieceFullName(capturedWhite[i]) << (i == capturedWhite.size() - 1 ? "" : ", ");
            }
            cout << "\n";
        }

        if (!capturedBlack.empty()) {
            cout << "Captured black pieces: ";
            for (size_t i = 0; i < capturedBlack.size(); ++i) {
                cout << getPieceFullName(capturedBlack[i]) << (i == capturedBlack.size() - 1 ? "" : ", ");
            }
            cout << "\n";
        }

        cout << "\nCurrent turn: " << (isWhiteTurn ? "White" : "Black") << "\n";
    }

    bool isValidPosition(int row, int col) {
        return row >= 0 && row < 8 && col >= 0 && col < 8;
    }

    vector<Move> getPawnMoves(int row, int col) {
        vector<Move> moves;
        Piece piece = board[row][col];
        int direction = piece.isWhite ? -1 : 1;
        int startRow = piece.isWhite ? 6 : 1;

        // Move forward one square
        if (isValidPosition(row + direction, col) &&
            board[row + direction][col].type == EMPTY) {
            moves.push_back(Move(row, col, row + direction, col));

            // Move forward two squares from starting position
            if (row == startRow && board[row + 2 * direction][col].type == EMPTY) {
                moves.push_back(Move(row, col, row + 2 * direction, col));
            }
        }

        // Capture diagonally
        for (int dc = -1; dc <= 1; dc += 2) {
            int newRow = row + direction;
            int newCol = col + dc;
            if (isValidPosition(newRow, newCol) &&
                board[newRow][newCol].type != EMPTY &&
                board[newRow][newCol].isWhite != piece.isWhite) {
                moves.push_back(Move(row, col, newRow, newCol));
            }
        }

        return moves;
    }

    vector<Move> getKnightMoves(int row, int col) {
        vector<Move> moves;
        int knightMoves[][2] = {
            {-2, -1}, {-2, 1}, {-1, -2}, {-1, 2},
            {1, -2}, {1, 2}, {2, -1}, {2, 1}
        };

        for (auto& m : knightMoves) {
            int newRow = row + m[0];
            int newCol = col + m[1];
            if (isValidPosition(newRow, newCol)) {
                if (board[newRow][newCol].type == EMPTY ||
                    board[newRow][newCol].isWhite != board[row][col].isWhite) {
                    moves.push_back(Move(row, col, newRow, newCol));
                }
            }
        }

        return moves;
    }

    vector<Move> getBishopMoves(int row, int col) {
        vector<Move> moves;
        int directions[][2] = {{-1, -1}, {-1, 1}, {1, -1}, {1, 1}};

        for (auto& dir : directions) {
            for (int i = 1; i < 8; i++) {
                int newRow = row + dir[0] * i;
                int newCol = col + dir[1] * i;

                if (!isValidPosition(newRow, newCol)) break;

                if (board[newRow][newCol].type == EMPTY) {
                    moves.push_back(Move(row, col, newRow, newCol));
                } else {
                    if (board[newRow][newCol].isWhite != board[row][col].isWhite) {
                        moves.push_back(Move(row, col, newRow, newCol));
                    }
                    break;
                }
            }
        }

        return moves;
    }

    vector<Move> getRookMoves(int row, int col) {
        vector<Move> moves;
        int directions[][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};

        for (auto& dir : directions) {
            for (int i = 1; i < 8; i++) {
                int newRow = row + dir[0] * i;
                int newCol = col + dir[1] * i;

                if (!isValidPosition(newRow, newCol)) break;

                if (board[newRow][newCol].type == EMPTY) {
                    moves.push_back(Move(row, col, newRow, newCol));
                } else {
                    if (board[newRow][newCol].isWhite != board[row][col].isWhite) {
                        moves.push_back(Move(row, col, newRow, newCol));
                    }
                    break;
                }
            }
        }

        return moves;
    }

    vector<Move> getQueenMoves(int row, int col) {
        vector<Move> moves = getBishopMoves(row, col);
        vector<Move> rookMoves = getRookMoves(row, col);
        moves.insert(moves.end(), rookMoves.begin(), rookMoves.end());
        return moves;
    }

    vector<Move> getKingMoves(int row, int col) {
        vector<Move> moves;
        int kingMoves[][2] = {
            {-1, -1}, {-1, 0}, {-1, 1},
            {0, -1}, {0, 1},
            {1, -1}, {1, 0}, {1, 1}
        };

        for (auto& m : kingMoves) {
            int newRow = row + m[0];
            int newCol = col + m[1];
            if (isValidPosition(newRow, newCol)) {
                if (board[newRow][newCol].type == EMPTY ||
                    board[newRow][newCol].isWhite != board[row][col].isWhite) {
                    moves.push_back(Move(row, col, newRow, newCol));
                }
            }
        }

        return moves;
    }

    vector<Move> getValidMoves(int row, int col) {
        Piece piece = board[row][col];
        if (piece.type == EMPTY) return vector<Move>();

        vector<Move> moves;

        switch (piece.type) {
            case PAWN:   moves = getPawnMoves(row, col);   break;
            case KNIGHT: moves = getKnightMoves(row, col); break;
            case BISHOP: moves = getBishopMoves(row, col); break;
            case ROOK:   moves = getRookMoves(row, col);   break;
            case QUEEN:  moves = getQueenMoves(row, col);  break;
            case KING:   moves = getKingMoves(row, col);   break;
            default:     break;
        }

        // Filter out moves that would leave king in check
        vector<Move> validMoves;
        for (const auto& move : moves) {
            if (!wouldBeInCheck(move)) {
                validMoves.push_back(move);
            }
        }

        return validMoves;
    }

    bool wouldBeInCheck(const Move& move) {
        // Make temporary move
        Piece temp = board[move.toRow][move.toCol];
        board[move.toRow][move.toCol] = board[move.fromRow][move.fromCol];
        board[move.fromRow][move.fromCol] = Piece();

        bool inCheck = isKingInCheck(board[move.toRow][move.toCol].isWhite);

        // Undo move
        board[move.fromRow][move.fromCol] = board[move.toRow][move.toCol];
        board[move.toRow][move.toCol] = temp;

        return inCheck;
    }

    bool isKingInCheck(bool isWhite) {
        // Find king position
        int kingRow = -1, kingCol = -1;
        for (int row = 0; row < 8; row++) {
            for (int col = 0; col < 8; col++) {
                if (board[row][col].type == KING &&
                    board[row][col].isWhite == isWhite) {
                    kingRow = row;
                    kingCol = col;
                    break;
                }
            }
            if (kingRow != -1) break;
        }

        if (kingRow == -1) return false;

        // Check if any opponent piece can attack the king
        for (int row = 0; row < 8; row++) {
            for (int col = 0; col < 8; col++) {
                Piece piece = board[row][col];
                if (piece.type != EMPTY && piece.isWhite != isWhite) {
                    vector<Move> moves;
                    switch (piece.type) {
                        case PAWN:   moves = getPawnMoves(row, col);   break;
                        case KNIGHT: moves = getKnightMoves(row, col); break;
                        case BISHOP: moves = getBishopMoves(row, col); break;
                        case ROOK:   moves = getRookMoves(row, col);   break;
                        case QUEEN:  moves = getQueenMoves(row, col);  break;
                        case KING:   moves = getKingMoves(row, col);   break;
                        default:     break;
                    }

                    for (const auto& move : moves) {
                        if (move.toRow == kingRow && move.toCol == kingCol) {
                            return true;
                        }
                    }
                }
            }
        }

        return false;
    }

    vector<Move> getAllPossibleMoves(bool forWhite) {
        vector<Move> allMoves;

        for (int row = 0; row < 8; row++) {
            for (int col = 0; col < 8; col++) {
                if (board[row][col].type != EMPTY &&
                    board[row][col].isWhite == forWhite) {
                    vector<Move> moves = getValidMoves(row, col);
                    allMoves.insert(allMoves.end(), moves.begin(), moves.end());
                }
            }
        }

        return allMoves;
    }

    int evaluateBoard() {
        int score = 0;

        for (int row = 0; row < 8; row++) {
            for (int col = 0; col < 8; col++) {
                Piece piece = board[row][col];
                if (piece.type != EMPTY) {
                    int pieceValue = pieceValues[piece.type];

                    // Add position bonus for pawns
                    if (piece.type == PAWN) {
                        if (piece.isWhite) {
                            pieceValue += pawnTable[row][col];
                        } else {
                            pieceValue += pawnTable[7 - row][col];
                        }
                    }

                    // Center control bonus
                    if ((row == 3 || row == 4) && (col == 3 || col == 4)) {
                        pieceValue += 10;
                    }

                    score += piece.isWhite ? pieceValue : -pieceValue;
                }
            }
        }

        return score;
    }

    int minimax(int depth, int alpha, int beta, bool maximizingPlayer) {
        if (depth == 0) {
            return evaluateBoard();
        }

        vector<Move> moves = getAllPossibleMoves(maximizingPlayer);

        if (moves.empty()) {
            if (isKingInCheck(maximizingPlayer)) {
                return maximizingPlayer ? -100000 : 100000;
            }
            return 0; // Stalemate
        }

        if (maximizingPlayer) {
            int maxScore = -numeric_limits<int>::max();
            for (const auto& move : moves) {
                // Make move
                Piece temp = board[move.toRow][move.toCol];
                board[move.toRow][move.toCol] = board[move.fromRow][move.fromCol];
                board[move.fromRow][move.fromCol] = Piece();

                int score = minimax(depth - 1, alpha, beta, false);

                // Undo move
                board[move.fromRow][move.fromCol] = board[move.toRow][move.toCol];
                board[move.toRow][move.toCol] = temp;

                maxScore = max(maxScore, score);
                alpha = max(alpha, score);
                if (beta <= alpha) break;
            }
            return maxScore;
        } else {
            int minScore = numeric_limits<int>::max();
            for (const auto& move : moves) {
                // Make move
                Piece temp = board[move.toRow][move.toCol];
                board[move.toRow][move.toCol] = board[move.fromRow][move.fromCol];
                board[move.fromRow][move.fromCol] = Piece();

                int score = minimax(depth - 1, alpha, beta, true);

                // Undo move
                board[move.fromRow][move.fromCol] = board[move.toRow][move.toCol];
                board[move.toRow][move.toCol] = temp;

                minScore = min(minScore, score);
                beta = min(beta, score);
                if (beta <= alpha) break;
            }
            return minScore;
        }
    }

    Move getBestMove() {
        vector<Move> moves = getAllPossibleMoves(false); // AI plays as black
        Move bestMove;
        int bestScore = numeric_limits<int>::max();

        for (auto& move : moves) {
            // Make move
            Piece temp = board[move.toRow][move.toCol];
            board[move.toRow][move.toCol] = board[move.fromRow][move.fromCol];
            board[move.fromRow][move.fromCol] = Piece();

            int score = minimax(aiDepth - 1, -numeric_limits<int>::max(),
                                numeric_limits<int>::max(), true);

            // Undo move
            board[move.fromRow][move.fromCol] = board[move.toRow][move.toCol];
            board[move.toRow][move.toCol] = temp;

            if (score < bestScore) {
                bestScore = score;
                bestMove = move;
            }
        }

        return bestMove;
    }

    bool makeMove(const Move& move) {
        Piece piece = board[move.fromRow][move.fromCol];
        if (piece.type == EMPTY) return false;

        // Check if it's the correct player's turn
        if (piece.isWhite != isWhiteTurn) return false;

        // Check if move is valid
        vector<Move> validMoves = getValidMoves(move.fromRow, move.fromCol);
        bool isValid = false;
        for (const auto& m : validMoves) {
            if (m.toRow == move.toRow && m.toCol == move.toCol) {
                isValid = true;
                break;
            }
        }

        if (!isValid) return false;

        // Capture piece if present
        if (board[move.toRow][move.toCol].type != EMPTY) {
            if (board[move.toRow][move.toCol].isWhite) {
                capturedWhite.push_back(board[move.toRow][move.toCol]);
            } else {
                capturedBlack.push_back(board[move.toRow][move.toCol]);
            }
        }

        // Make the move
        board[move.toRow][move.toCol] = board[move.fromRow][move.fromCol];
        board[move.fromRow][move.fromCol] = Piece();

        // Handle pawn promotion
        if (piece.type == PAWN) {
            if ((piece.isWhite && move.toRow == 0) ||
                (!piece.isWhite && move.toRow == 7)) {
                board[move.toRow][move.toCol].type = QUEEN;
            }
        }

        isWhiteTurn = !isWhiteTurn;
        return true;
    }

    Move parseMove(const string& input) {
        Move move;
        if (input.length() != 4) {
            move.fromRow = -1;
            return move;
        }

        move.fromCol = input[0] - 'a';
        move.fromRow = 8 - (input[1] - '0');
        move.toCol = input[2] - 'a';
        move.toRow = 8 - (input[3] - '0');

        if (!isValidPosition(move.fromRow, move.fromCol) ||
            !isValidPosition(move.toRow, move.toCol)) {
            move.fromRow = -1;
        }

        return move;
    }

    bool isGameOver() {
        vector<Move> moves = getAllPossibleMoves(isWhiteTurn);

        if (moves.empty()) {
            if (isKingInCheck(isWhiteTurn)) {
                cout << (isWhiteTurn ? "Black wins by checkmate!" : "White wins by checkmate!") << endl;
            } else {
                cout << "Stalemate! The game is a draw." << endl;
            }
            return true;
        }

        // Check if either king is captured (shouldn't happen with proper rules)
        bool whiteKingExists = false, blackKingExists = false;
        for (int row = 0; row < 8; row++) {
            for (int col = 0; col < 8; col++) {
                if (board[row][col].type == KING) {
                    if (board[row][col].isWhite) whiteKingExists = true;
                    else blackKingExists = true;
                }
            }
        }

        if (!whiteKingExists) {
            cout << "Black wins! White king captured." << endl;
            return true;
        }
        if (!blackKingExists) {
            cout << "White wins! Black king captured." << endl;
            return true;
        }

        return false;
    }

    void setDifficulty(int depth) {
        aiDepth = depth;
    }

    void playGame() {
        cout << "==========================================\n";
        cout << "    WELCOME TO OUR AI POWERED CHESS!\n";
        cout << "==========================================\n\n";
        cout << "You play as White.\n";
        cout << "The computer plays as Black.\n\n";
        cout << "Move format: [from][to] (e.g., e2e4)\n";
        cout << "Type 'quit' to exit\n";
        cout << "Type 'new' for a new game\n";
        cout << "Type 'help' for help\n\n";

        cout << "Select difficulty (1-5, default 3): ";
        string diffInput;
        getline(cin, diffInput);
        if (!diffInput.empty()) {
            try {
                int diff = stoi(diffInput);
                if (diff >= 1 && diff <= 5) {
                    aiDepth = diff;
                    cout << "Difficulty set to " << diff << "\n";
                }
            } catch (const std::invalid_argument& e) {
                 // Ignore invalid input, use default
            }
        }

        while (true) {
            displayBoard();

            if (isGameOver()) {
                cout << "\nGame Over! Type 'new' for a new game or 'quit' to exit: ";
                string input;
                getline(cin, input);
                if (input == "quit") break;
                if (input == "new") {
                    initializeBoard();
                    isWhiteTurn = true;
                    continue;
                }
            }

            if (isWhiteTurn) {
                cout << "\nYour move: ";
                string input;
                getline(cin, input);

                if (input == "quit") {
                    cout << "Thanks for playing!\n";
                    break;
                }

                if (input == "new") {
                    initializeBoard();
                    isWhiteTurn = true;
                    continue;
                }

                if (input == "help") {
                    cout << "\nHow to play:\n";
                    cout << "- Enter moves in format: e2e4 (from e2 to e4)\n";
                    cout << "- Lowercase letters a-h for columns\n";
                    cout << "- Numbers 1-8 for rows\n";
                    cout << "- Type 'quit' to exit\n";
                    cout << "- Type 'new' for new game\n\n";
                    continue;
                }

                Move move = parseMove(input);
                if (move.fromRow == -1) {
                    cout << "Invalid move format! Use format like: e2e4\n";
                    continue;
                }

                if (!makeMove(move)) {
                    cout << "Invalid move! Try again.\n";
                    continue;
                }

                if (isKingInCheck(false)) {
                    cout << "Check!\n";
                }
            } else {
                cout << "\nComputer is thinking...\n";
                Move aiMove = getBestMove();

                if (aiMove.fromRow == 0 && aiMove.fromCol == 0 &&
                    aiMove.toRow == 0 && aiMove.toCol == 0) {
                    // This condition may not be robust if (0,0) is a valid start for a move
                    // isGameOver() check at the start of the loop is the main safeguard
                    cout << "AI has no valid moves!\n";
                }

                cout << "Computer moves: " << char('a' + aiMove.fromCol)
                     << (8 - aiMove.fromRow) << char('a' + aiMove.toCol)
                     << (8 - aiMove.toRow) << "\n";

                makeMove(aiMove);

                if (isKingInCheck(true)) {
                    cout << "Check!\n";
                }
            }
        }
    }
};

int main() {
    ChessGame game;
    game.playGame();
    return 0;
}

