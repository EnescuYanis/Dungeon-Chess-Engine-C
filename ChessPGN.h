#ifndef CHESSPGN_H
#define CHESSPGN_H

// --- PGN recording (during play) ---

// Open (and write headers to) a new PGN file at 'path'.  All subsequent
// calls to pgn_record_move() will append moves.  When the game ends,
// call pgn_finalize(result) to write the result and close the file.
void pgn_init(const char* path,
              const char* event,
              const char* site,
              const char* date,
              const char* round,
              const char* white,
              const char* black);

// Record a move in coordinate notation: from (sr,sc) to (er,ec)
void pgn_record_move(int sr, int sc, int er, int ec);

// Write the final result ("1-0", "0-1", "1/2-1/2", etc.) and close file
void pgn_finalize(const char* result);


// --- Replay / Importing PGN ---

// Apply a single SAN (Standard Algebraic Notation) string to the board.
// whiteToMove indicates whose turn it is before the move.  Returns 1 on
// success, 0 on failure.
int applySAN(const char *san, int whiteToMove);

// Load a very simple single‐line PGN (skipping the [...] headers),
// apply every SAN in it in sequence, toggling *whiteToMove* each time.
// Returns 1 on success, 0 on failure.  On success the board will reflect
// the final position, *whiteToMove will have been toggled after the last move.
int loadPGNFile(const char *path, int *whiteToMove);

#endif // CHESSPGN_H
