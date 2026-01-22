#include "ChessPGN.h"
#include "ChessEngine.h"   // for getPiece(), makeMove(), setPiece()
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// -----------------------------------------------------------------------------
// PRIVATE HELPERS
// -----------------------------------------------------------------------------

// strip trailing + # ! ? from a SAN string
static void strip_annotations(char *s) {
    int L = strlen(s);
    while (L>0 && (s[L-1]=='+'||s[L-1]=='#'||s[L-1]=='!'||s[L-1]=='?'))
        s[--L] = '\0';
}

// map our piece codes → SAN letter
// index: 0 unused, 1=P,3=N,4=B,5=R,9=Q,10=K
static const char piece_letter[11] = {
    '?','P','?','N','B','R','?','?','?','Q','K'
};

// PGN file handle & state
static FILE* pgn_file = NULL;
static int   pgn_half = 0;  // 0 = next is White (so print "1. "), 1 = Black
static int   pgn_move = 1;  // move number

// write one move in SAN/coordinate fallback into pgn_file
static void write_san(int sr,int sc,int er,int ec) {
    if (!pgn_file) return;
    int piece = getPiece(sr,sc);
    int absP  = abs(piece);

    // print move number on White's turn
    if (pgn_half == 0) {
        fprintf(pgn_file, "%d. ", pgn_move);
    }

    char san[16] = {0};

    // --- Castling ---
    if (absP==10 && abs(ec-sc)==2) {
        // assume from e-file
        if (ec==6)      strcpy(san,"O-O");
        else if (ec==2) strcpy(san,"O-O-O");
    } else {
        char *p = san;

        // piece letter (omit for pawn)
        if (absP != 1) {
            *p++ = piece_letter[absP];
        }

        // capture?
        int dst = getPiece(er,ec);
        if ( dst!=0 || (absP==1 && sc!=ec) ) {
            *p++ = 'x';
        }

        // destination square
        *p++ = 'a' + ec;
        *p++ = '1' + er;
        *p   = '\0';
    }

    // fallback to coordinate notation if we built nothing
    if (san[0]=='\0') {
        snprintf(san,sizeof(san),"%c%d%c%d",
            'a'+sc, sr+1,
            'a'+ec, er+1);
    }

    fprintf(pgn_file, "%s", san);

    // after Black, break line
    if (pgn_half==1) {
        fprintf(pgn_file, "  \n");
        pgn_move++;
    } else {
        fprintf(pgn_file, " ");
    }

    pgn_half = 1 - pgn_half;
}

// -----------------------------------------------------------------------------
// PUBLIC: PGN RECORDING
// -----------------------------------------------------------------------------

void pgn_init(const char* path,
              const char* event,
              const char* site,
              const char* date,
              const char* round,
              const char* white,
              const char* black)
{
    pgn_file = fopen(path,"w");
    if (!pgn_file) {
        fprintf(stderr,"PGN: failed to open '%s' for writing\n",path);
        return;
    }
    fprintf(pgn_file,"[Event \"%s\"]\n",  event);
    fprintf(pgn_file,"[Site \"%s\"]\n",   site);
    fprintf(pgn_file,"[Date \"%s\"]\n",   date);
    fprintf(pgn_file,"[Round \"%s\"]\n",  round);
    fprintf(pgn_file,"[White \"%s\"]\n",  white);
    fprintf(pgn_file,"[Black \"%s\"]\n",  black);
    fprintf(pgn_file,"[Result \"*\"]\n\n");
    pgn_half = 0;
    pgn_move = 1;
}

void pgn_record_move(int sr, int sc, int er, int ec) {
    write_san(sr,sc,er,ec);
}

void pgn_finalize(const char* result) {
    if (!pgn_file) return;
    // if game ended on White half (half==1), add space
    if (pgn_half==1) fprintf(pgn_file," ");
    fprintf(pgn_file, "%s\n", result);
    fclose(pgn_file);
    pgn_file = NULL;
}

// -----------------------------------------------------------------------------
// PUBLIC: PGN REPLAY (SIMPLE SINGLE‐LINE IMPORT)
// -----------------------------------------------------------------------------

int applySAN(const char *orig, int whiteToMove) {
    char san[32];
    strncpy(san,orig,31);
    san[31]='\0';
    strip_annotations(san);

    // 1) Castling
    if (!strcmp(san,"O-O") || !strcmp(san,"0-0")) {
        return whiteToMove
            ? makeMove(0,4, 0,6)
            : makeMove(7,4, 7,6);
    }
    if (!strcmp(san,"O-O-O") || !strcmp(san,"0-0-0")) {
        return whiteToMove
            ? makeMove(0,4, 0,2)
            : makeMove(7,4, 7,2);
    }

    // 2) Promotion marker?
    char promotion = 0;
    char *eq = strchr(san,'=');
    if (eq) {
        promotion = toupper(eq[1]);
        *eq = '\0';
    }

    // 3) strip 'x'
    char *xx = strchr(san,'x');
    if (xx) memmove(xx,xx+1,strlen(xx+1)+1);

    // 4) piece type
    int pieceType = 1;  // pawn
    char *p = san;
    if (isupper((unsigned char)p[0]) && p[0]!='P') {
        switch(p[0]) {
          case 'N': pieceType=3; break;
          case 'B': pieceType=4; break;
          case 'R': pieceType=5; break;
          case 'Q': pieceType=9; break;
          case 'K': pieceType=10;break;
        }
        p++;
    }

    // 5) destination
    int L = strlen(p);
    if (L<2) return 0;
    int dc = p[L-2]-'a';
    int dr = p[L-1]-'1';

    // 6) disambiguation
    int srcFile=-1, srcRank=-1;
    if (L>2) {
        char d = p[0];
        if (d>='a'&&d<='h') srcFile = d-'a';
        else if (d>='1'&&d<='8') srcRank = d-'1';
    }

    // 7) find matching piece
    for (int r=0;r<8;r++){
      for(int c=0;c<8;c++){
        int pc = getPiece(r,c);
        if (pc == (whiteToMove ? pieceType : -pieceType)) {
          if (srcFile>=0 && c!=srcFile) continue;
          if (srcRank>=0 && r!=srcRank) continue;
          if (!makeMove(r,c,dr,dc)) continue;
          if (promotion) {
            int code = promotion=='Q'?9:
                       promotion=='R'?5:
                       promotion=='B'?4:
                       promotion=='N'?3:1;
            setPiece(dr,dc, whiteToMove ? code : -code);
          }
          return 1;
        }
      }
    }
    return 0;
}

int loadPGNFile(const char *path, int *whiteToMove) {
    FILE *f = fopen(path,"r");
    if (!f) return 0;

    // read whole file into buffer
    fseek(f,0,SEEK_END);
    long sz = ftell(f);
    fseek(f,0,SEEK_SET);
    char *buf = malloc(sz+1);
    fread(buf,1,sz,f);
    buf[sz]='\0';
    fclose(f);

    // skip headers [ ... ]
    char *p = buf;
    while (*p && *p!='\n') { p = strchr(p,'\n'); if (!p) break; p++; }
    if (!p) { free(buf); return 0; }

    // now tokenize SANs
    char *tok = strtok(p," \t\r\n");
    while (tok) {
        // skip move numbers like "1." or "23..."
        if (isdigit((unsigned char)*tok)) {
            // if it ends with '.', skip it
            if (strchr(tok,'.')) { tok = strtok(NULL," \t\r\n"); continue; }
        }
        if (!applySAN(tok,*whiteToMove)) {
            fprintf(stderr,"PGN import: failed to apply SAN \"%s\"\n",tok);
            free(buf);
            return 0;
        }
        *whiteToMove = !*whiteToMove;
        tok = strtok(NULL," \t\r\n");
    }

    free(buf);
    return 1;
}
