#include "ChessEngine.h"
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <ctype.h>


int chessBoard[9][9];

// en‐passant target, castling flags as before…
static int epRow=0, epCol=0;
int whiteKingMoved, blackKingMoved;
int whiteRookA_Moved, whiteRookH_Moved;
int blackRookA_Moved, blackRookH_Moved;
// forward declarations
static int isValidPawnMove(int,int,int,int);
static int isValidRookMove(int,int,int,int);
static int isValidKnightMove(int,int,int,int);
static int isValidBishopMove(int,int,int,int);
static int isValidQueenMove(int,int,int,int);
static int isValidKingMove(int,int,int,int);



// Helper function to check if a square is under attack
int isSquareUnderAttack(int row, int col, int isWhite) {
    // Temporarily remove the piece at (row,col) to avoid self-check
    int originalPiece = chessBoard[row][col];
    chessBoard[row][col] = 0;
    
    // Check all opponent pieces that can attack this square
    for (int r = 1; r <= 8; r++) {
        for (int c = 1; c <= 8; c++) {
            int piece = chessBoard[r][c];
            if (piece == 0) continue;
            
            // Only consider opponent pieces
            if ((isWhite && piece > 0) || (!isWhite && piece < 0)) continue;
            
            // Check if this piece can attack the target square
            int valid = 0;
            switch (abs(piece)) {
                case 1:  valid = isValidPawnMove(r, c, row, col); break;
                case 3:  valid = isValidKnightMove(r, c, row, col); break;
                case 4:  valid = isValidBishopMove(r, c, row, col); break;
                case 5:  valid = isValidRookMove(r, c, row, col); break;
                case 9:  valid = isValidQueenMove(r, c, row, col); break;
                case 10: valid = isValidKingMove(r, c, row, col); break;
            }
            
            if (valid) {
                chessBoard[row][col] = originalPiece;
                return 1;
            }
        }
    }
    
    chessBoard[row][col] = originalPiece;
    return 0;
}

// Check if the king of specified color is in check
int isInCheck(int isWhite) {
    // Find the king's position
    int kingRow = 0, kingCol = 0;
    int kingPiece = isWhite ? 10 : -10;
    
    for (int r = 1; r <= 8; r++) {
        for (int c = 1; c <= 8; c++) {
            if (chessBoard[r][c] == kingPiece) {
                kingRow = r;
                kingCol = c;
                break;
            }
        }
        if (kingRow) break;
    }
    
    if (!kingRow) return 0; // Shouldn't happen in valid chess
    
    return isSquareUnderAttack(kingRow, kingCol, isWhite);
}

// Check if the player has any legal moves
int hasLegalMoves(int isWhite) {
    // Generate all possible moves
    for (int fromRow = 1; fromRow <= 8; fromRow++) {
        for (int fromCol = 1; fromCol <= 8; fromCol++) {
            int piece = chessBoard[fromRow][fromCol];
            if (piece == 0) continue;
            if ((isWhite && piece < 0) || (!isWhite && piece > 0)) continue;
            
            // Check all possible destination squares
            for (int toRow = 1; toRow <= 8; toRow++) {
                for (int toCol = 1; toCol <= 8; toCol++) {
                    if (fromRow == toRow && fromCol == toCol) continue;
                    
                    int valid = 0;
                    switch (abs(piece)) {
                        case 1:  valid = isValidPawnMove(fromRow, fromCol, toRow, toCol); break;
                        case 3:  valid = isValidKnightMove(fromRow, fromCol, toRow, toCol); break;
                        case 4:  valid = isValidBishopMove(fromRow, fromCol, toRow, toCol); break;
                        case 5:  valid = isValidRookMove(fromRow, fromCol, toRow, toCol); break;
                        case 9:  valid = isValidQueenMove(fromRow, fromCol, toRow, toCol); break;
                        case 10: valid = isValidKingMove(fromRow, fromCol, toRow, toCol); break;
                    }
                    
                    if (valid) {
                        // Try the move
                        int captured = chessBoard[toRow][toCol];
                        chessBoard[toRow][toCol] = piece;
                        chessBoard[fromRow][fromCol] = 0;
                        
                        // Check if king is still in check after the move
                        int stillInCheck = isInCheck(isWhite);
                        
                        // Undo the move
                        chessBoard[fromRow][fromCol] = piece;
                        chessBoard[toRow][toCol] = captured;
                        
                        if (!stillInCheck) {
                            return 1; // Found at least one legal move
                        }
                    }
                }
            }
        }
    }
    
    return 0; // No legal moves found
}

// Check if the current player is in checkmate
int isCheckmate(int isWhite) {
    if (!isInCheck(isWhite)) {
        return 0; // Not in check, so can't be checkmate
    }
    
    return !hasLegalMoves(isWhite);
}

// Check if the current player is in stalemate
int isStalemate(int isWhite) {
    if (isInCheck(isWhite)) {
        return 0; // In check, so can't be stalemate
    }
    
    return !hasLegalMoves(isWhite);
}


void initBoard(void) {
    epRow = epCol = 0;
    whiteKingMoved = blackKingMoved = 0;
    whiteRookA_Moved = whiteRookH_Moved = 0;
    blackRookA_Moved = blackRookH_Moved = 0;

    // clear board
    for(int r=1;r<=8;r++)
        for(int c=1;c<=8;c++)
            chessBoard[r][c] = 0;

    // pawns
    for(int c=1;c<=8;c++){
        chessBoard[2][c] =  1;
        chessBoard[7][c] = -1;
    }
    // rooks
    chessBoard[1][1]=5;  chessBoard[1][8]=5;
    chessBoard[8][1]=-5; chessBoard[8][8]=-5;
    // knights
    chessBoard[1][2]=3;  chessBoard[1][7]=3;
    chessBoard[8][2]=-3; chessBoard[8][7]=-3;
    // bishops
    chessBoard[1][3]=4;  chessBoard[1][6]=4;
    chessBoard[8][3]=-4; chessBoard[8][6]=-4;
    // queens
    chessBoard[1][4]=9;  chessBoard[8][4]=-9;
    // kings
    chessBoard[1][5]=10; chessBoard[8][5]=-10;
}

int getPiece(int row, int col) {
    return chessBoard[row+1][col+1];
}

void setPiece(int row, int col, int piece) {
    chessBoard[row+1][col+1] = piece;
}

int makeMove(int sr, int sc, int er, int ec) {
    int rs = sr+1, cs = sc+1, rd = er+1, cd = ec+1;
    int piece = chessBoard[rs][cs];
    if (!piece) return 0;

    int absP = abs(piece), valid = 0;
    if      (absP==1)  valid = isValidPawnMove  (rs,cs,rd,cd);
    else if (absP==3)  valid = isValidKnightMove(rs,cs,rd,cd);
    else if (absP==4)  valid = isValidBishopMove(rs,cs,rd,cd);
    else if (absP==5)  valid = isValidRookMove  (rs,cs,rd,cd);
    else if (absP==9)  valid = isValidQueenMove (rs,cs,rd,cd);
    else if (absP==10) valid = isValidKingMove  (rs,cs,rd,cd);
    if (!valid) return 0;

    // Check if the move would leave the king in check
    int isWhite = piece > 0;
    int captured = chessBoard[rd][cd];
    
    // Make the move temporarily
    chessBoard[rd][cd] = piece;
    chessBoard[rs][cs] = 0;
    
    int inCheckAfterMove = isInCheck(isWhite);
    
    // Undo the move
    chessBoard[rs][cs] = piece;
    chessBoard[rd][cd] = captured;
    
    if (inCheckAfterMove) {
        return 0; // Move would leave king in check
    }

    // Castling
    if (absP==10 && cs==5 && (rs==1||rs==8)) {
        // kingside
        if (cd==7 && chessBoard[rs][6]==0 && chessBoard[rs][7]==0 &&
           ((piece>0 && !whiteKingMoved && !whiteRookH_Moved) ||
            (piece<0 && !blackKingMoved && !blackRookH_Moved)))
        {
            chessBoard[rs][7]=piece; chessBoard[rs][5]=0;
            chessBoard[rs][6]=chessBoard[rs][8]; chessBoard[rs][8]=0;
            if (piece>0) { whiteKingMoved=1; whiteRookH_Moved=1; }
            else         { blackKingMoved=1; blackRookH_Moved=1; }
            epRow=epCol=0;
            return 1;
        }
        // queenside
        if (cd==3 && chessBoard[rs][4]==0 && chessBoard[rs][3]==0 && chessBoard[rs][2]==0 &&
           ((piece>0 && !whiteKingMoved && !whiteRookA_Moved) ||
            (piece<0 && !blackKingMoved && !blackRookA_Moved)))
        {
            chessBoard[rs][3]=piece; chessBoard[rs][5]=0;
            chessBoard[rs][4]=chessBoard[rs][1]; chessBoard[rs][1]=0;
            if (piece>0) { whiteKingMoved=1; whiteRookA_Moved=1; }
            else         { blackKingMoved=1; blackRookA_Moved=1; }
            epRow=epCol=0;
            return 1;
        }
    }

    // En passant capture
    if (absP==1 && cs!=cd && chessBoard[rd][cd]==0 && rd==epRow && cd==epCol) {
        chessBoard[rs][cd] = 0;
    }

    // Pawn double-step en passant target
    if (absP==1 && abs(rd-rs)==2) {
        epRow = (rs+rd)/2; epCol = cs;
    } else {
        epRow = epCol = 0;
    }

    // Normal move
    chessBoard[rd][cd] = piece;
    chessBoard[rs][cs] = 0;

    // Update castling flags
    if (absP==10) {
        if (piece>0) whiteKingMoved=1;
        else         blackKingMoved=1;
    } else if (absP==5) {
        if (rs==1 && cs==1) whiteRookA_Moved=1;
        if (rs==1 && cs==8) whiteRookH_Moved=1;
        if (rs==8 && cs==1) blackRookA_Moved=1;
        if (rs==8 && cs==8) blackRookH_Moved=1;
    }

    return 1;
}

// Validators
static int isValidPawnMove(int sr,int sc,int er,int ec){
    int dir = chessBoard[sr][sc]>0 ? 1 : -1;
    if (ec==sc && er==sr+dir && chessBoard[er][ec]==0) return 1;
    if (ec==sc && er==sr+2*dir && sr==(dir>0?2:7) && chessBoard[sr+dir][sc]==0 && chessBoard[er][ec]==0) return 1;
    if (abs(ec-sc)==1 && er==sr+dir && chessBoard[er][ec]*dir<0) return 1;
    return 0;
}
static int isValidRookMove(int sr,int sc,int er,int ec){
    if (sr!=er && sc!=ec) return 0;
    if (sr==er) for(int c=(sc<ec?sc+1:ec+1);c<=(sc<ec?ec-1:sc-1);c++) if(chessBoard[sr][c]) return 0;
    else        for(int r=(sr<er?sr+1:er+1);r<=(sr<er?er-1:sr-1);r++) if(chessBoard[r][sc]) return 0;
    return chessBoard[er][ec]==0 || chessBoard[er][ec]*chessBoard[sr][sc]<0;
}
static int isValidKnightMove(int sr,int sc,int er,int ec){int dr=abs(er-sr),dc=abs(ec-sc);return dr*dc==2;}
static int isValidBishopMove(int sr,int sc,int er,int ec){
    if(abs(er-sr)!=abs(ec-sc)) return 0;
    int dr=(er>sr?1:-1),dc=(ec>sc?1:-1);
    for(int r=sr+dr,c=sc+dc;r!=er;r+=dr,c+=dc) if(chessBoard[r][c]) return 0;
    return chessBoard[er][ec]==0 || chessBoard[er][ec]*chessBoard[sr][sc]<0;
}
static int isValidQueenMove(int sr,int sc,int er,int ec){return isValidRookMove(sr,sc,er,ec)||isValidBishopMove(sr,sc,er,ec);}   
static int isValidKingMove(int sr,int sc,int er,int ec){
    int dr=abs(er-sr),dc=abs(ec-sc);
    if(dr<=1&&dc<=1) return 1;
    if(dr==0&&dc==2&&sc==5) {
        if(sr==1&&(ec==7&&!whiteKingMoved&&!whiteRookH_Moved)) return 1;
        if(sr==1&&(ec==3&&!whiteKingMoved&&!whiteRookA_Moved)) return 1;
        if(sr==8&&(ec==7&&!blackKingMoved&&!blackRookH_Moved)) return 1;
        if(sr==8&&(ec==3&&!blackKingMoved&&!blackRookA_Moved)) return 1;
    }
    return 0;
}

// Binary save/load (legacy)
int saveGame(const char* path,int whiteTurn){
    FILE*f=fopen(path,"wb");if(!f)return 0;
    fwrite(&whiteTurn,sizeof(int),1,f);
    for(int r=1;r<=8;r++)for(int c=1;c<=8;c++) fwrite(&chessBoard[r][c],sizeof(int),1,f);
    fclose(f);return 1;
}
int loadGame(const char* path,int*whiteTurn){
    FILE*f=fopen(path,"rb");if(!f)return 0;
    if(fread(whiteTurn,sizeof(int),1,f)!=1){fclose(f);return 0;}
    for(int r=1;r<=8;r++)for(int c=1;c<=8;c++) fread(&chessBoard[r][c],sizeof(int),1,f);
    fclose(f);return 1;
}