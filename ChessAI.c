#include "ChessAI.h"
#include "ChessEngine.h"
#include <limits.h>
#include <stdlib.h>
#include <stdbool.h>

static bool is_valid_square(int row, int col) {
    return row >= 1 && row <= 8 && col >= 1 && col <= 8;
}

static bool can_capture(int piece, int target) {
    if (target == 0) return true; // Empty square
    return (piece > 0 && target < 0) || (piece < 0 && target > 0); // Opponent's piece
}

static int generate_moves(Move *moves, int whiteTurn) {
    int count = 0;
    int is_white_turn = (whiteTurn == 1);
    
    // Iterate through all squares on the board
    for (int from_row = 1; from_row <= 8; from_row++) {
        for (int from_col = 1; from_col <= 8; from_col++) {
            int piece = chessBoard[from_row][from_col];
            
            // Skip empty squares or opponent pieces
            if (piece == 0 || (piece > 0 && !is_white_turn) || (piece < 0 && is_white_turn)) {
                continue;
            }

            int piece_type = abs(piece);
            
            switch (piece_type) {
                case 1: { // Pawn
                    int forward = is_white_turn ? 1 : -1;
                    int start_row = is_white_turn ? 2 : 7;
                    
                    // Single move forward
                    int to_row = from_row + forward;
                    if (is_valid_square(to_row, from_col) && chessBoard[to_row][from_col] == 0) {
                        moves[count++] = (Move){from_row, from_col, to_row, from_col};
                        
                        // Double move from starting position
                        if (from_row == start_row) {
                            to_row += forward;
                            if (is_valid_square(to_row, from_col) && chessBoard[to_row][from_col] == 0) {
                                moves[count++] = (Move){from_row, from_col, to_row, from_col};
                            }
                        }
                    }
                    
                    // Captures
                    int capture_cols[2] = {from_col - 1, from_col + 1};
                    for (int i = 0; i < 2; i++) {
                        int to_row = from_row + forward;
                        int to_col = capture_cols[i];
                        
                        if (is_valid_square(to_row, to_col)) {
                            int target = chessBoard[to_row][to_col];
                            if (target != 0 && ((is_white_turn && target < 0) || (!is_white_turn && target > 0))) {
                                moves[count++] = (Move){from_row, from_col, to_row, to_col};
                            }
                            // En passant would go here
                        }
                    }
                    break;
                }
                
                case 3: { // Knight
                    int knight_moves[8][2] = {{-2,-1},{-2,1},{-1,-2},{-1,2},
                                            {1,-2},{1,2},{2,-1},{2,1}};
                    for (int i = 0; i < 8; i++) {
                        int to_row = from_row + knight_moves[i][0];
                        int to_col = from_col + knight_moves[i][1];
                        
                        if (is_valid_square(to_row, to_col)) {
                            int target = chessBoard[to_row][to_col];
                            if (target == 0 || ((is_white_turn && target < 0) || (!is_white_turn && target > 0))) {
                                moves[count++] = (Move){from_row, from_col, to_row, to_col};
                            }
                        }
                    }
                    break;
                }
                
                case 4: { // Bishop
                    int directions[4][2] = {{-1,-1},{-1,1},{1,-1},{1,1}};
                    for (int d = 0; d < 4; d++) {
                        for (int step = 1; step <= 7; step++) {
                            int to_row = from_row + step * directions[d][0];
                            int to_col = from_col + step * directions[d][1];
                            
                            if (!is_valid_square(to_row, to_col)) break;
                            
                            int target = chessBoard[to_row][to_col];
                            if (target == 0) {
                                moves[count++] = (Move){from_row, from_col, to_row, to_col};
                            } else {
                                if ((is_white_turn && target < 0) || (!is_white_turn && target > 0)) {
                                    moves[count++] = (Move){from_row, from_col, to_row, to_col};
                                }
                                break;
                            }
                        }
                    }
                    break;
                }
                
                case 5: { // Rook
                    int directions[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
                    for (int d = 0; d < 4; d++) {
                        for (int step = 1; step <= 7; step++) {
                            int to_row = from_row + step * directions[d][0];
                            int to_col = from_col + step * directions[d][1];
                            
                            if (!is_valid_square(to_row, to_col)) break;
                            
                            int target = chessBoard[to_row][to_col];
                            if (target == 0) {
                                moves[count++] = (Move){from_row, from_col, to_row, to_col};
                            } else {
                                if ((is_white_turn && target < 0) || (!is_white_turn && target > 0)) {
                                    moves[count++] = (Move){from_row, from_col, to_row, to_col};
                                }
                                break;
                            }
                        }
                    }
                    
                    // Castling - only if it's the player's turn and rook hasn't moved
                    if ((is_white_turn && piece > 0) || (!is_white_turn && piece < 0)) {
                        // Kingside castling (need to check if king has moved in makeMove)
                        if (from_col == 8) { // Original rook position
                            if (chessBoard[from_row][7] == 0 && chessBoard[from_row][6] == 0) {
                                moves[count++] = (Move){from_row, from_col, from_row, 6};
                            }
                        }
                        // Queenside castling
                        if (from_col == 1) {
                            if (chessBoard[from_row][2] == 0 && chessBoard[from_row][3] == 0 && chessBoard[from_row][4] == 0) {
                                moves[count++] = (Move){from_row, from_col, from_row, 4};
                            }
                        }
                    }
                    break;
                }
                
                case 9: { // Queen
                    int directions[8][2] = {{-1,-1},{-1,0},{-1,1},
                                          {0,-1},         {0,1},
                                          {1,-1}, {1,0}, {1,1}};
                    for (int d = 0; d < 8; d++) {
                        for (int step = 1; step <= 7; step++) {
                            int to_row = from_row + step * directions[d][0];
                            int to_col = from_col + step * directions[d][1];
                            
                            if (!is_valid_square(to_row, to_col)) break;
                            
                            int target = chessBoard[to_row][to_col];
                            if (target == 0) {
                                moves[count++] = (Move){from_row, from_col, to_row, to_col};
                            } else {
                                if ((is_white_turn && target < 0) || (!is_white_turn && target > 0)) {
                                    moves[count++] = (Move){from_row, from_col, to_row, to_col};
                                }
                                break;
                            }
                        }
                    }
                    break;
                }
                
                case 10: { // King
                    int directions[8][2] = {{-1,-1},{-1,0},{-1,1},
                                          {0,-1},         {0,1},
                                          {1,-1}, {1,0}, {1,1}};
                    for (int d = 0; d < 8; d++) {
                        int to_row = from_row + directions[d][0];
                        int to_col = from_col + directions[d][1];
                        
                        if (is_valid_square(to_row, to_col)) {
                            int target = chessBoard[to_row][to_col];
                            if (target == 0 || ((is_white_turn && target < 0) || (!is_white_turn && target > 0))) {
                                moves[count++] = (Move){from_row, from_col, to_row, to_col};
                            }
                        }
                    }
                    
                    // Castling - only if it's the player's turn and king hasn't moved
                    if ((is_white_turn && piece > 0) || (!is_white_turn && piece < 0)) {
                        // Kingside
                        if (from_col == 5 && ((from_row == 1 && is_white_turn) || (from_row == 8 && !is_white_turn))) {
                            if (chessBoard[from_row][6] == 0 && chessBoard[from_row][7] == 0) {
                                moves[count++] = (Move){from_row, from_col, from_row, 7};
                            }
                        }
                        // Queenside
                        if (from_col == 5) {
                            if (chessBoard[from_row][4] == 0 && chessBoard[from_row][3] == 0 && chessBoard[from_row][2] == 0) {
                                moves[count++] = (Move){from_row, from_col, from_row, 3};
                            }
                        }
                    }
                    break;
                }
            }
        }
    }
    return count;
}

// Evaluation function - simple material count
int evaluate_board(int whiteTurn) {
    // First check for terminal states
    if (isCheckmate(whiteTurn)) {
        return whiteTurn ? INT_MIN : INT_MAX; // Current player is checkmated
    }
    if (isCheckmate(!whiteTurn)) {
        return whiteTurn ? INT_MAX : INT_MIN; // Opponent is checkmated
    }
    if (isStalemate(whiteTurn)) {
        return 0; // Stalemate is a draw
    }

    // Original evaluation
    int score = 0;
    for (int i = 1; i <= 8; i++) {
        for (int j = 1; j <= 8; j++) {
            int piece = chessBoard[i][j];
            if (piece > 0) { // White piece
                score += (abs(piece) * 10) + (8 - i);
            } else if (piece < 0) { // Black piece
                score -= (abs(piece) * 10) + (i - 1);
            }
        }
    }
    return whiteTurn ? score : -score;
}

// Minimax algorithm with alpha-beta pruning
int minimax(int depth, int alpha, int beta, int is_white) {
    // Check for terminal states first
    if (isCheckmate(is_white)) {
        return is_white ? INT_MIN + depth : INT_MAX - depth; // Prefer faster mates
    }
    if (isCheckmate(!is_white)) {
        return is_white ? INT_MAX - depth : INT_MIN + depth; // Prefer faster mates
    }
    if (isStalemate(is_white)) {
        return 0;
    }
    if (depth == 0) {
        return evaluate_board(is_white);
    }
    Move moves[256];
    int move_count = generate_moves(moves, is_white);

    if (move_count == 0) {
        // Check for checkmate or stalemate
        return evaluate_board(is_white);
    }

    if (is_white == 1) {
        int max_eval = INT_MIN;
        for (int i = 0; i < move_count; i++) {
            // Make move
            int captured = chessBoard[moves[i].to_row][moves[i].to_col];
            chessBoard[moves[i].to_row][moves[i].to_col] = chessBoard[moves[i].from_row][moves[i].from_col];
            chessBoard[moves[i].from_row][moves[i].from_col] = 0;

            int eval = minimax(depth - 1, alpha, beta, 0);

            // Undo move
            chessBoard[moves[i].from_row][moves[i].from_col] = chessBoard[moves[i].to_row][moves[i].to_col];
            chessBoard[moves[i].to_row][moves[i].to_col] = captured;

            max_eval = eval > max_eval ? eval : max_eval;
            alpha = alpha > eval ? alpha : eval;
            if (beta <= alpha) break;
        }
        return max_eval;
    } else {
        int min_eval = INT_MAX;
        for (int i = 0; i < move_count; i++) {
            // Make move
            int captured = chessBoard[moves[i].to_row][moves[i].to_col];
            chessBoard[moves[i].to_row][moves[i].to_col] = chessBoard[moves[i].from_row][moves[i].from_col];
            chessBoard[moves[i].from_row][moves[i].from_col] = 0;

            int eval = minimax(depth - 1, alpha, beta, 1);

            // Undo move
            chessBoard[moves[i].from_row][moves[i].from_col] = chessBoard[moves[i].to_row][moves[i].to_col];
            chessBoard[moves[i].to_row][moves[i].to_col] = captured;

            min_eval = eval < min_eval ? eval : min_eval;
            beta = beta < eval ? beta : eval;
            if (beta <= alpha) break;
        }
        return min_eval;
    }
}void get_best_move(int whiteTurn, int move[4], int max_depth) {
    Move best_move = {0};
    int best_value = (whiteTurn == 1) ? INT_MIN : INT_MAX;
    
    for (int current_depth = 1; current_depth <= max_depth; current_depth++) {
        Move moves[256];
        int move_count = generate_moves(moves, whiteTurn);
        int legal_moves = 0;
        
        for (int i = 0; i < move_count; i++) {
            int captured = chessBoard[moves[i].to_row][moves[i].to_col];
            chessBoard[moves[i].to_row][moves[i].to_col] = chessBoard[moves[i].from_row][moves[i].from_col];
            chessBoard[moves[i].from_row][moves[i].from_col] = 0;

            if (!isInCheck(whiteTurn)) {
                legal_moves++;
                // FIX: Compute next turn correctly (0 for black, 1 for white)
                int next_turn = (whiteTurn == 1) ? 0 : 1;
                int value = minimax(current_depth - 1, INT_MIN, INT_MAX, next_turn);

                // Update best move based on turn
                if (whiteTurn == 1) {
                    if (value > best_value) {
                        best_value = value;
                        best_move = moves[i];
                    }
                } else {
                    if (value < best_value) {
                        best_value = value;
                        best_move = moves[i];
                    }
                }
            }

            // Undo move
            chessBoard[moves[i].from_row][moves[i].from_col] = chessBoard[moves[i].to_row][moves[i].to_col];
            chessBoard[moves[i].to_row][moves[i].to_col] = captured;
        }

        if (legal_moves == 0) break; // No legal moves, break early
    }
    
    // Fallback if no move found (e.g., checkmate)
    if (best_move.from_row == 0) {
        Move moves[256];
        int move_count = generate_moves(moves, whiteTurn);
        if (move_count > 0) best_move = moves[0];
    }
    
    move[0] = best_move.from_row;
    move[1] = best_move.from_col;
    move[2] = best_move.to_row;
    move[3] = best_move.to_col;
}