#ifndef CHESSAI_H
#define CHESSAI_H


// Structure to represent a move
typedef struct {
    int from_row, from_col;
    int to_row, to_col;
} Move;

//checkmate functions
int isCheckmate(int isWhite);
int isStalemate(int isWhite);

// AI functions
int minimax(int depth, int alpha, int beta, int maximizing_player);
Move find_best_move(int whiteTurn, int depth);
void get_best_move(int whiteTurn, int move[4], int max_depth);
int isInCheck(int isWhite);

int evaluate_board(int whiteTurn);

#endif