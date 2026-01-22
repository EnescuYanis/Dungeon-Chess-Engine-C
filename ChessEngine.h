#ifndef CHESSENGINE_H
#define CHESSENGINE_H

extern int chessBoard[9][9];
extern int whiteKingMoved, blackKingMoved;
extern int whiteRookA_Moved, whiteRookH_Moved;
extern int blackRookA_Moved, blackRookH_Moved;

void initBoard(void);

int  getPiece(int row, int col);
void setPiece(int row, int col, int piece);

int  makeMove(int sr, int sc, int er, int ec);

int  saveGame(const char* path, int whiteTurn);
int  loadGame(const char* path, int* whiteTurn);
int     loadPGNFile(const char *path, int *whiteToMove);

int isSquareUnderAttack(int row, int col, int isWhite);
int isInCheck(int isWhite);
int isCheckmate(int isWhite);
int isStalemate(int isWhite);

#endif 