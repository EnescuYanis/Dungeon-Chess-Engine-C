#include"ChessAI.h"
#include "ChessPGN.h"
#include "ChessEngine.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_image.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

#define WIN_W       1024
#define WIN_H       768
#define MAX_MOVES   512
#define LOG_CAP     20
#define LOG_W       400
#define LOG_H       700
#define CAP_W       400
#define CAP_H       800
#define MAX_PGN_MOVES 1024
#define MAX_PATH     256

// Replay state variables
char replay_moves[MAX_PGN_MOVES][20];
int replay_move_count = 0;
int replay_index = -1;  // Current move index (-1 = initial position)

typedef enum {
    STATE_MENU,
    STATE_MODE,
    STATE_VIEW_MATCHES, // prompt PGN file path
    STATE_INFO,
    STATE_PROMPT,
    STATE_GAME,
    STATE_REPLAY,       // PGN-replay mode
    STATE_PROMOTE
} AppState;

typedef struct {
    SDL_Rect rect;
    SDL_Texture* label;
} Button;

// Render wrapped text; return its pixel-height
int render_line(SDL_Renderer* ren, TTF_Font* font,
                const char* text, int x, int y)
{
    SDL_Color white = {255,255,255,255};
    SDL_Surface* surf = TTF_RenderUTF8_Blended_Wrapped(font, text, white, WIN_W - 80);
    if (!surf) return 0;
    SDL_Texture* tex = SDL_CreateTextureFromSurface(ren, surf);
    int h = surf->h;
    SDL_FreeSurface(surf);
    SDL_Rect dst = { x, y, 0, 0 };
    SDL_QueryTexture(tex, NULL, NULL, &dst.w, &dst.h);
    SDL_RenderCopy(ren, tex, NULL, &dst);
    SDL_DestroyTexture(tex);
    return h;
}

void makeAIMove() {
    int move[4];
    get_best_move(0, move, 3);  // 0 = black's turn, depth=3
    pgn_record_move(move[0]-1, move[1]-1, move[2]-1, move[3]-1);
    makeMove(move[0]-1, move[1]-1, move[2]-1, move[3]-1);
}

// Create a texture from text
SDL_Texture* create_label(SDL_Renderer* ren, TTF_Font* font,
                          const char* text, SDL_Color color)
{
    SDL_Surface* surf = TTF_RenderUTF8_Blended(font, text, color);
    if (!surf) return NULL;
    SDL_Texture* tex = SDL_CreateTextureFromSurface(ren, surf);
    SDL_FreeSurface(surf);
    return tex;
}

int main(int argc, char* argv[]) {
    // 1) initialize engine
    initBoard();

    // 1b) start new PGN file
    pgn_init(
      "replay.pgn",
      "My Game",         // Event
      "Local",           // Site
      "2025.05.30",      // Date
      "1",               // Round
      "WhitePlayer",     // White
      "BlackPlayer"      // Black
    );
    
    // 2) init SDL/TTF/IMG
    if (SDL_Init(SDL_INIT_VIDEO) < 0) return 1;
    if (TTF_Init() < 0)      { SDL_Quit(); return 1; }
    if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) {
        TTF_Quit(); SDL_Quit(); return 1;
    }

    // 3) main window + renderer
    SDL_Window* win = SDL_CreateWindow("Dungeon Chess Quest",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        WIN_W, WIN_H, SDL_WINDOW_SHOWN);
    if (!win) goto cleanup_sdl;
    SDL_Renderer* ren = SDL_CreateRenderer(win, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) goto cleanup_window;
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);

    // 3b) move-log window + renderer (400×700)
    SDL_Window*   log_win = SDL_CreateWindow("Move Log",
        SDL_WINDOWPOS_CENTERED + WIN_W/2 - LOG_W/2,
        SDL_WINDOWPOS_CENTERED,
        LOG_W, LOG_H, SDL_WINDOW_SHOWN);
    SDL_Renderer* log_ren = log_win
        ? SDL_CreateRenderer(log_win, -1, SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC)
        : NULL;
    if (log_win && !log_ren)
        fprintf(stderr,"Warning: could not create log renderer: %s\n", SDL_GetError());

    // 3c) captured window + renderer (400×800)
    SDL_Window*   cap_win = SDL_CreateWindow("Captured Pieces",
        SDL_WINDOWPOS_CENTERED - WIN_W/2 - CAP_W/2,
        SDL_WINDOWPOS_CENTERED,
        CAP_W, CAP_H, SDL_WINDOW_SHOWN);
    SDL_Renderer* cap_ren = cap_win
        ? SDL_CreateRenderer(cap_win, -1, SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC)
        : NULL;
    if (cap_win && !cap_ren)
        fprintf(stderr,"Warning: could not create capture renderer: %s\n", SDL_GetError());

    // 3d) move-log background texture
    SDL_Texture* log_bg = NULL;
    if (log_ren) {
      log_bg = IMG_LoadTexture(log_ren, "assets/log_backround.png");
      if (!log_bg)
        fprintf(stderr,"Warning: could not load log_background.png: %s\n", IMG_GetError());
    }

    // 3e) load captured-window background
    SDL_Texture* cap_bg = NULL;
    if (cap_ren) {
      cap_bg = IMG_LoadTexture(cap_ren, "assets/captured_backround.png");
      if (!cap_bg)
        fprintf(stderr,"Warning: could not load captured_background.png: %s\n", IMG_GetError());
    }

    // 3f) load captured-piece textures on cap_ren
    SDL_Texture *cap_br=NULL,*cap_bn=NULL,*cap_bb=NULL,*cap_bq=NULL,
                *cap_bk=NULL,*cap_bp=NULL,
                *cap_wr=NULL,*cap_wn=NULL,*cap_wb=NULL,*cap_wq=NULL,
                *cap_wk=NULL,*cap_wp=NULL;
    if (cap_ren) {
      cap_br = IMG_LoadTexture(cap_ren, "assets/br.png");
      cap_bn = IMG_LoadTexture(cap_ren, "assets/bn.png");
      cap_bb = IMG_LoadTexture(cap_ren, "assets/bb.png");
      cap_bq = IMG_LoadTexture(cap_ren, "assets/bq.png");
      cap_bk = IMG_LoadTexture(cap_ren, "assets/bk.png");
      cap_bp = IMG_LoadTexture(cap_ren, "assets/bp.png");
      cap_wr = IMG_LoadTexture(cap_ren, "assets/wr.png");
      cap_wn = IMG_LoadTexture(cap_ren, "assets/wn.png");
      cap_wb = IMG_LoadTexture(cap_ren, "assets/wb.png");
      cap_wq = IMG_LoadTexture(cap_ren, "assets/wq.png");
      cap_wk = IMG_LoadTexture(cap_ren, "assets/wk.png");
      cap_wp = IMG_LoadTexture(cap_ren, "assets/wp.png");
    }

    // 4) load fonts
    TTF_Font* ui_font     = TTF_OpenFont("assets/Roboto-Regular.ttf",24);
    if (!ui_font)
        ui_font = TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",24);
    TTF_Font* title_font  = TTF_OpenFont("assets/PixelScriptRegular-4B83W.ttf",64);
    if (!title_font) title_font = ui_font;
    TTF_Font* button_font = TTF_OpenFont("assets/NeoblockdemoRegular-gwAO4.ttf",32);
    if (!button_font) button_font = ui_font;

    // 5) colors
    SDL_Color white   = {255,255,255,255};
    SDL_Color red     = {255,0,0,255};
    SDL_Color yellow  = {255,255,0,255}; // For highlighting current move
    SDL_Color btn_bg  = {0,0,0,128};
    SDL_Color btn_bd  = {255,255,255,200};
    SDL_Color back_bg = {200,70,70,128};

    // 6) load board/piece textures on ren
    SDL_Texture* bg       = IMG_LoadTexture(ren,"assets/menu_background.png");
    SDL_Texture* menu_pic = IMG_LoadTexture(ren,"assets/menu_picture.png");
    SDL_Texture* game_bg  = IMG_LoadTexture(ren,"assets/dungeon_backround.png");
    SDL_Texture* br = IMG_LoadTexture(ren,"assets/br.png");
    SDL_Texture* bn = IMG_LoadTexture(ren,"assets/bn.png");
    SDL_Texture* bb = IMG_LoadTexture(ren,"assets/bb.png");
    SDL_Texture* bq = IMG_LoadTexture(ren,"assets/bq.png");
    SDL_Texture* bk = IMG_LoadTexture(ren,"assets/bk.png");
    SDL_Texture* bp = IMG_LoadTexture(ren,"assets/bp.png");
    SDL_Texture* wr = IMG_LoadTexture(ren,"assets/wr.png");
    SDL_Texture* wn = IMG_LoadTexture(ren,"assets/wn.png");
    SDL_Texture* wb = IMG_LoadTexture(ren,"assets/wb.png");
    SDL_Texture* wq = IMG_LoadTexture(ren,"assets/wq.png");
    SDL_Texture* wk = IMG_LoadTexture(ren,"assets/wk.png");
    SDL_Texture* wp = IMG_LoadTexture(ren,"assets/wp.png");
    
    // NEW: Path background texture for view matches
    SDL_Texture* path_bg = IMG_LoadTexture(ren, "assets/path_background.png");
    if (!path_bg) {
        fprintf(stderr, "Warning: could not load path_background.png: %s\n", IMG_GetError());
    }

    // 7) promotion chooser
    SDL_Texture* prom_tex[4] = { wq, wr, wb, wn };
    Button prom_btns[4];
    int ps = 80;
    int px0 = (WIN_W - (ps*4 + 10*3)) / 2, py0 = (WIN_H - ps)/2;
    for(int i=0;i<4;i++){
      prom_btns[i].rect  = (SDL_Rect){ px0 + i*(ps+10), py0, ps, ps };
      prom_btns[i].label = prom_tex[i];
    }
    int promote_r=-1, promote_c=-1;

    // 8) UI labels
    SDL_Texture* title_lbl  = create_label(ren,title_font, "Dungeon Chess Quest", white);
    SDL_Texture* prompt_lbl = create_label(ren,button_font,"Load saved game?", white);

    // 9) buttons
    Button start_btn = {{ WIN_W/2-125, WIN_H/2-100,250,80}, create_label(ren,button_font,"Start",white)};
    Button mode1_btn = {{ WIN_W/2-150, WIN_H/2-140,300,60}, create_label(ren,button_font,"1 vs 1 Game",white)};
    Button mode2_btn = {{ WIN_W/2-150, WIN_H/2-60,300,60},  create_label(ren,button_font,"vs AI Game",white)};
    SDL_Texture* view_lbl = create_label(ren,button_font,"View Matches",white);
    Button view_btn = {{ WIN_W/2-150, WIN_H/2+20,300,60}, view_lbl};
    Button info_btn  = {{ WIN_W/2-125, WIN_H/2, 250,80}, create_label(ren,button_font,"Info",white)};
    Button exit_btn  = {{ WIN_W/2-125, WIN_H/2+100,250,80},create_label(ren,button_font,"Exit",white)};
    Button yes_btn   = {{ WIN_W/2-140, WIN_H/2, 120,60},  create_label(ren,button_font,"Yes",white)};
    Button no_btn    = {{ WIN_W/2+20,  WIN_H/2, 120,60},  create_label(ren,button_font,"No",white)};
    Button back_btn  = {{ 20,        WIN_H-80,120,60},  create_label(ren,button_font,"Back",white)};
    
    // Replay navigation buttons
    Button prev_btn = {{ WIN_W/2 - 150, WIN_H-100, 120, 60 }, create_label(ren, button_font, "Prev", white)};
    Button next_btn = {{ WIN_W/2 + 30,  WIN_H-100, 120, 60 }, create_label(ren, button_font, "Next", white)};

    Button* menu_buttons[]   = { &start_btn, &info_btn, &exit_btn };
    size_t   menu_count      = sizeof(menu_buttons)/sizeof(*menu_buttons);
    Button* mode_buttons[]   = { &mode1_btn, &mode2_btn, &view_btn, &back_btn };
    size_t   mode_count      = sizeof(mode_buttons)/sizeof(*mode_buttons);
    Button* prompt_buttons[] = { &yes_btn,   &no_btn   };
    size_t   prompt_count    = sizeof(prompt_buttons)/sizeof(*prompt_buttons);

    // 10) info text
    const char* info_txt[] = {
        "The board is 8by8 with columns ","labeled a-h and rows labeled 1-8.",
        "The objective is to checkmate the opponent's king.",
        "Pawn promotion: when a pawn reaches the opposite side"," you'll be prompted to choose a new piece.",
        "Piece movement basics:",
        "* Pawn: moves forward one square (or two on its first move).",
        "* Rook: moves horizontally or vertically any number of tiles.",
        "* Knight: moves in an L-shape .",
        "* Bishop: moves diagonally any number of squares.",
        "* Queen: combines the movements of rook and bishop.",
        "* King: moves one square in any direction.",
        NULL
    };

    // 11) board geometry
    const int sq = 70, bs = sq*8;
    const int bx = (WIN_W - bs)/2, by = (WIN_H - bs)/2;

    // move-log data & scroll
    char move_list[MAX_MOVES][20]; // Increased to 20 for SAN moves
    int  move_count = 0, log_scroll = 0;
    const int line_h = 35, max_log_lines = (LOG_H - 20) / line_h;

    // captured-pieces data
    int captured_codes[MAX_MOVES];
    int captured_count = 0;

    int whiteTurn = 1, start_r=-1, start_c=-1, aiMode=0;
    Uint32 invalid_time = 0;
    AppState state = STATE_MENU;
    SDL_Event ev;

    // buffer for PGN path + invalid feedback
    char pgnPath[256] = {0};
    Uint32 invalidPathTime = 0;

    // enable text input when viewing matches
    SDL_StartTextInput();

    // center labels
    int tw,th; SDL_QueryTexture(title_lbl,NULL,NULL,&tw,&th);
    SDL_Rect title_rc = { (WIN_W-tw)/2, 20, tw, th };
    int pw,ph; SDL_QueryTexture(prompt_lbl,NULL,NULL,&pw,&ph);
    SDL_Rect prompt_rc = { (WIN_W-pw)/2, WIN_H/2-ph-20, pw, ph };

    // ─── Main Loop ───
    while (1) {
      while (SDL_PollEvent(&ev)) {
        if (ev.type==SDL_QUIT) goto done;

        // scroll log
        if (ev.type == SDL_MOUSEWHEEL && log_ren) {
          log_scroll -= ev.wheel.y;
          if (log_scroll < 0) log_scroll = 0;
          if (log_scroll > move_count - max_log_lines)
            log_scroll = move_count - max_log_lines;
          continue;
        }


          if (state == STATE_GAME && aiMode && !whiteTurn) {
        makeAIMove();
        whiteTurn = 1;
        saveGame("save.dat", whiteTurn);
    }

        // Handle text input for PGN path
        if (state == STATE_VIEW_MATCHES) {
            if (ev.type == SDL_TEXTINPUT) {
                strncat(pgnPath, ev.text.text, sizeof(pgnPath) - strlen(pgnPath) - 1);
            } 
            else if (ev.type == SDL_KEYDOWN) {
                if (ev.key.keysym.sym == SDLK_BACKSPACE && strlen(pgnPath) > 0) {
                    pgnPath[strlen(pgnPath) - 1] = '\0';
                } 
                else if (ev.key.keysym.sym == SDLK_RETURN) {
                    FILE* f = fopen(pgnPath, "r");
                    if (f) {
                        // Clear existing replay data
                        replay_move_count = 0;
                        replay_index = -1;
                        
                        // Skip PGN headers
                        char line[256];
                        while (fgets(line, sizeof(line), f)) {
                            if (line[0] == '\n') break;  // End of headers
                        }
                        
                        // Read moves
                        char* token;
                        while (fgets(line, sizeof(line), f) && replay_move_count < MAX_PGN_MOVES) {
                            token = strtok(line, " \t\r\n");
                            while (token && replay_move_count < MAX_PGN_MOVES) {
                                // Skip move numbers and game results
                                if (!isdigit(token[0]) && 
                                    strcmp(token, "1-0") != 0 &&
                                    strcmp(token, "0-1") != 0 &&
                                    strcmp(token, "1/2-1/2") != 0) {
                                    strncpy(replay_moves[replay_move_count], token, 19);
                                    replay_moves[replay_move_count][19] = '\0';
                                    replay_move_count++;
                                }
                                token = strtok(NULL, " \t\r\n");
                            }
                        }
                        fclose(f);
                        
                        if (replay_move_count > 0) {
                            // Reset board and move log
                            initBoard();
                            move_count = replay_move_count;
                            for (int i = 0; i < replay_move_count; i++) {
                                strncpy(move_list[i], replay_moves[i], 19);
                                move_list[i][19] = '\0';
                            }
                            log_scroll = (move_count > max_log_lines) ? move_count - max_log_lines : 0;
                            replay_index = -1;
                            state = STATE_REPLAY;
                        } else {
                            invalidPathTime = SDL_GetTicks();
                        }
                    } else {
                        invalidPathTime = SDL_GetTicks();
                    }
                } 
                else if (ev.key.keysym.sym == SDLK_ESCAPE) {
                    state = STATE_MODE;
                    pgnPath[0] = '\0';
                }
            }
        }

        if (ev.type==SDL_MOUSEBUTTONDOWN && ev.button.button==SDL_BUTTON_LEFT){
          int mx = ev.button.x, my = ev.button.y;

          // ─── State handling ───
          if (state==STATE_MENU) {
            if (SDL_PointInRect(&(SDL_Point){mx,my},&start_btn.rect)) {
              state = STATE_MODE;
            }
            else if (SDL_PointInRect(&(SDL_Point){mx,my},&info_btn.rect)) {
              state = STATE_INFO;
            }
            else if (SDL_PointInRect(&(SDL_Point){mx,my},&exit_btn.rect)) {
              goto done;
            }
          }


          else if (state==STATE_MODE) {
            if (SDL_PointInRect(&(SDL_Point){mx,my},&mode1_btn.rect)) {
              aiMode = 0; state = STATE_PROMPT;
            }
            else if (SDL_PointInRect(&(SDL_Point){mx,my},&mode2_btn.rect)) {
              aiMode = 1; state = STATE_PROMPT;
            }
            else if (SDL_PointInRect(&(SDL_Point){mx,my},&view_btn.rect)) {
              state = STATE_VIEW_MATCHES;
            }
            else if (SDL_PointInRect(&(SDL_Point){mx,my},&back_btn.rect)) {
              state = STATE_MENU;
            }
          }
          else if (state==STATE_VIEW_MATCHES) {
            if (SDL_PointInRect(&(SDL_Point){mx,my},&back_btn.rect)) {
              state = STATE_MODE;
              pgnPath[0] = '\0';
            }
          }
          else if (state==STATE_INFO) {
            if (SDL_PointInRect(&(SDL_Point){mx,my},&back_btn.rect))
              state = STATE_MENU;
          }
          else if (state==STATE_PROMPT) {
            if (SDL_PointInRect(&(SDL_Point){mx,my},&yes_btn.rect)) {
              if (!loadGame("save.dat",&whiteTurn)) {
                initBoard(); whiteTurn=1;
              }
              state = STATE_GAME;
            }
            else if (SDL_PointInRect(&(SDL_Point){mx,my},&no_btn.rect)) {
              initBoard(); whiteTurn=1;
              saveGame("save.dat",whiteTurn);
              state = STATE_GAME;
            }
            else {
              state = STATE_MENU;
            }
          }
          else if (state==STATE_GAME) {
            if (SDL_PointInRect(&(SDL_Point){mx,my},&back_btn.rect)) {
              // finalize PGN before leaving
              pgn_finalize("1/2-1/2");

              state = STATE_MENU;
              start_r = start_c = -1;
              move_count = 0; log_scroll = 0;
              captured_count = 0;
            }
            else if (mx>=bx && mx<bx+bs && my>=by && my<by+bs) {
              int cell_r=(my-by)/sq, cell_c=(mx-bx)/sq;
              int r=7-cell_r, c=cell_c, p=getPiece(r,c);
              if (start_r<0) {
                if ((whiteTurn&&p>0)||(!whiteTurn&&p<0)) {
                  start_r = r; start_c = c;
                }
              } else {
                // record PGN move
                pgn_record_move(start_r, start_c, r, c);

                int dstPiece = getPiece(r,c);
                int ok = makeMove(start_r,start_c,r,c);
                if (ok) {
                  if (dstPiece!=0 && captured_count<MAX_MOVES)
                    captured_codes[captured_count++] = dstPiece;
                  if (move_count>=LOG_CAP) {
                    move_count = 0; log_scroll = 0;
                  }
                  sprintf(move_list[move_count], "%c%d%c%d",
                          'a'+start_c, start_r+1,
                          'a'+c,      r+1);
                  move_count++;
                  int moved = getPiece(r,c);
                  if (abs(moved)==1 && (r==0||r==7)) {
                    promote_r = r; promote_c = c;
                    state = STATE_PROMOTE;
                  } else {
                    whiteTurn = !whiteTurn;
                    saveGame("save.dat",whiteTurn);
                    invalid_time = 0;
                  }
                } else {
                  invalid_time = SDL_GetTicks();
                }
                start_r = start_c = -1;
              }
            }
          }
          else if (state==STATE_PROMOTE) {
            for (int i=0;i<4;i++){
              if (SDL_PointInRect(&(SDL_Point){mx,my},&prom_btns[i].rect)) {
                int code = (i==0?9 : i==1?5 : i==2?4 : 3);
                setPiece(promote_r,promote_c, whiteTurn? code : -code);
                whiteTurn = !whiteTurn;
                saveGame("save.dat",whiteTurn);
                invalid_time = 0;
                state = STATE_GAME;
              }
            }
          }
          else if (state == STATE_REPLAY) {
            // Replay navigation
            if (SDL_PointInRect(&(SDL_Point){mx, my}, &prev_btn.rect)) {
                if (replay_index >= 0) {
                    replay_index--;
                    // Reset board and apply moves up to current index
                    initBoard();
                    for (int i = 0; i <= replay_index; i++) {
                        applySAN(replay_moves[i], (i % 2) == 0);
                    }
                }
            } 
            else if (SDL_PointInRect(&(SDL_Point){mx, my}, &next_btn.rect)) {
                if (replay_index < replay_move_count - 1) {
                    replay_index++;
                    applySAN(replay_moves[replay_index], (replay_index % 2) == 0);
                }
            } 
            else if (SDL_PointInRect(&(SDL_Point){mx, my}, &back_btn.rect)) {
                state = STATE_VIEW_MATCHES;
            }
          }
        }
      }

      // ─── Draw Background ───
      if (state==STATE_GAME || state==STATE_REPLAY) {
        if (game_bg) SDL_RenderCopy(ren,game_bg,NULL,NULL);
      } else if (bg) {
        SDL_RenderCopy(ren,bg,NULL,NULL);
      } else {
        SDL_SetRenderDrawColor(ren,30,30,30,255);
        SDL_RenderClear(ren);
      }

      // ─── Render per state ───
      if (state==STATE_MENU) {
        if (menu_pic) {
          int mw,mh; SDL_QueryTexture(menu_pic,NULL,NULL,&mw,&mh);
          SDL_Rect pic_rc = { (WIN_W-mw)/2,50,mw,mh };
          SDL_RenderCopy(ren,menu_pic,NULL,&pic_rc);
          int tw2,th2; SDL_QueryTexture(title_lbl,NULL,NULL,&tw2,&th2);
          SDL_Rect tt_rc = { (WIN_W-tw2)/2,50+mh+10,tw2,th2 };
          SDL_RenderCopy(ren,title_lbl,NULL,&tt_rc);
        } else {
          SDL_RenderCopy(ren,title_lbl,NULL,&title_rc);
        }
        for(size_t i=0;i<menu_count;i++){
          Button* b = menu_buttons[i];
          SDL_SetRenderDrawColor(ren,btn_bg.r,btn_bg.g,btn_bg.b,btn_bg.a);
          SDL_RenderFillRect(ren,&b->rect);
          SDL_SetRenderDrawColor(ren,btn_bd.r,btn_bd.g,btn_bd.b,btn_bd.a);
          SDL_RenderDrawRect(ren,&b->rect);
          int w,h; SDL_QueryTexture(b->label,NULL,NULL,&w,&h);
          SDL_Rect d = { b->rect.x + (b->rect.w-w)/2, b->rect.y + (b->rect.h-h)/2, w, h };
          SDL_RenderCopy(ren,b->label,NULL,&d);
        }
      }
      else if (state==STATE_MODE) {
        for(size_t i=0;i<mode_count;i++){
          Button* b = mode_buttons[i];
          SDL_SetRenderDrawColor(ren,btn_bg.r,btn_bg.g,btn_bg.b,btn_bg.a);
          SDL_RenderFillRect(ren,&b->rect);
          SDL_SetRenderDrawColor(ren,btn_bd.r,btn_bd.g,btn_bd.b,btn_bd.a);
          SDL_RenderDrawRect(ren,&b->rect);
          int w,h; SDL_QueryTexture(b->label,NULL,NULL,&w,&h);
          SDL_Rect d = { b->rect.x + (b->rect.w-w)/2, b->rect.y + (b->rect.h-h)/2, w, h };
          SDL_RenderCopy(ren,b->label,NULL,&d);
        }
      }
      else if (state==STATE_VIEW_MATCHES) {
        // NEW: Use path background texture
        if (path_bg) {
            SDL_RenderCopy(ren, path_bg, NULL, NULL);
        } else {
            SDL_SetRenderDrawColor(ren,30,30,30,255);
            SDL_RenderClear(ren);
        }

        char prompt[300];
        snprintf(prompt,sizeof(prompt),"Enter PGN file path (Esc to cancel):\n%s",pgnPath);
        render_line(ren,button_font,prompt,20,60);

        if (invalidPathTime && SDL_GetTicks() - invalidPathTime < 2000) {
          SDL_Surface* surf = TTF_RenderUTF8_Blended(button_font,"Invalid path",red);
          SDL_Texture* tex = SDL_CreateTextureFromSurface(ren,surf);
          int twi = surf->w, thi = surf->h;
          SDL_FreeSurface(surf);
          SDL_Rect dst = { (WIN_W - twi)/2, WIN_H/2 - thi/2, twi, thi };
          SDL_RenderCopy(ren, tex, NULL, &dst);
          SDL_DestroyTexture(tex);
        } else if (invalidPathTime && SDL_GetTicks() - invalidPathTime >= 2000) {
          invalidPathTime = 0; pgnPath[0] = '\0';
        }

        SDL_SetRenderDrawColor(ren,back_bg.r,back_bg.g,back_bg.b,back_bg.a);
        SDL_RenderFillRect(ren,&back_btn.rect);
        SDL_SetRenderDrawColor(ren,btn_bd.r,btn_bd.g,btn_bd.b,btn_bd.a);
        SDL_RenderDrawRect(ren,&back_btn.rect);
        int w,h; SDL_QueryTexture(back_btn.label,NULL,NULL,&w,&h);
        SDL_Rect d = { back_btn.rect.x+(back_btn.rect.w-w)/2,
                       back_btn.rect.y+(back_btn.rect.h-h)/2, w, h };
        SDL_RenderCopy(ren, back_btn.label, NULL, &d);
      }
      else if (state==STATE_INFO) {
        // MODIFIED: Use button_font for info text
        int y=80;
        for(int i=0; info_txt[i]; i++){
          SDL_Texture* txt = create_label(ren,button_font,info_txt[i],white);
          int w,h; SDL_QueryTexture(txt,NULL,NULL,&w,&h);
          SDL_Rect rc = { (WIN_W-w)/2, y, w, h };
          SDL_RenderCopy(ren, txt, NULL, &rc);
          SDL_DestroyTexture(txt);
          y += h + 20;
        }
        SDL_SetRenderDrawColor(ren,back_bg.r,back_bg.g,back_bg.b,back_bg.a);
        SDL_RenderFillRect(ren,&back_btn.rect);
        SDL_SetRenderDrawColor(ren,btn_bd.r,btn_bd.g,btn_bd.b,btn_bd.a);
        SDL_RenderDrawRect(ren,&back_btn.rect);
        int w,h; SDL_QueryTexture(back_btn.label,NULL,NULL,&w,&h);
        SDL_Rect d = { back_btn.rect.x+(back_btn.rect.w-w)/2,
                       back_btn.rect.y+(back_btn.rect.h-h)/2, w, h };
        SDL_RenderCopy(ren, back_btn.label, NULL, &d);
      }
      else if (state==STATE_PROMPT) {
        SDL_RenderCopy(ren,prompt_lbl,NULL,&prompt_rc);
        for(size_t i=0;i<prompt_count;i++){
          Button* b = prompt_buttons[i];
          SDL_SetRenderDrawColor(ren,btn_bg.r,btn_bg.g,btn_bg.b,btn_bg.a);
          SDL_RenderFillRect(ren,&b->rect);
          SDL_SetRenderDrawColor(ren,btn_bd.r,btn_bd.g,btn_bd.b,btn_bd.a);
          SDL_RenderDrawRect(ren,&b->rect);
          int w,h; SDL_QueryTexture(b->label,NULL,NULL,&w,&h);
          SDL_Rect d = { b->rect.x+(b->rect.w-w)/2, b->rect.y+(b->rect.h-h)/2, w, h };
          SDL_RenderCopy(ren,b->label,NULL,&d);
        }
      }
      else if (state==STATE_GAME || state==STATE_REPLAY) {
        // Draw board
        for(int r=0;r<8;r++){
          int dr=7-r;
          for(int c=0;c<8;c++){
            SDL_Rect sqr={bx+c*sq,by+dr*sq,sq,sq};
            if ((r+c)&1) SDL_SetRenderDrawColor(ren,50,70,120,255);
            else          SDL_SetRenderDrawColor(ren,20,30,60,255);
            SDL_RenderFillRect(ren,&sqr);
          }
        }
        
        // Draw selection highlight
        if(start_r>=0 && state==STATE_GAME){
          int dr=7-start_r;
          SDL_Rect sel={bx+start_c*sq,by+dr*sq,sq,sq};
          SDL_SetRenderDrawColor(ren,255,255,255,200);
          SDL_RenderDrawRect(ren,&sel);
        }
        
        // Draw pieces
        for(int r=0;r<8;r++){
          int dr=7-r;
          for(int c=0;c<8;c++){
            int p=getPiece(r,c);
            if(!p) continue;
            SDL_Rect dst={bx+c*sq,by+dr*sq,sq,sq};
            switch(p){
              case  1: SDL_RenderCopy(ren,wp,NULL,&dst); break;
              case  3: SDL_RenderCopy(ren,wn,NULL,&dst); break;
              case  4: SDL_RenderCopy(ren,wb,NULL,&dst); break;
              case  5: SDL_RenderCopy(ren,wr,NULL,&dst); break;
              case  9: SDL_RenderCopy(ren,wq,NULL,&dst); break;
              case 10: SDL_RenderCopy(ren,wk,NULL,&dst); break;
              case -1: SDL_RenderCopy(ren,bp,NULL,&dst); break;
              case -3: SDL_RenderCopy(ren,bn,NULL,&dst); break;
              case -4: SDL_RenderCopy(ren,bb,NULL,&dst); break;
              case -5: SDL_RenderCopy(ren,br,NULL,&dst); break;
              case -9: SDL_RenderCopy(ren,bq,NULL,&dst); break;
              case-10: SDL_RenderCopy(ren,bk,NULL,&dst); break;
            }
          }
        }
        
        // Status message
        {
          Uint32 now = SDL_GetTicks();
          const char* msg;
          if (invalid_time && now - invalid_time < 1000) {
            msg = "Invalid move!";
          } else {
            if (invalid_time) invalid_time = 0;
            msg = whiteTurn? "White's turn" : "Black's turn";
          }
          
          // For replay state, show move position
          if (state == STATE_REPLAY) {
            char replay_msg[50];
            snprintf(replay_msg, sizeof(replay_msg), "Move %d/%d", 
                     replay_index+1, replay_move_count);
            SDL_Texture* lbl = create_label(ren,button_font,replay_msg,white);
            int lw,lh; SDL_QueryTexture(lbl,NULL,NULL,&lw,&lh);
            SDL_Rect lrc={(WIN_W-lw)/2,by-lh-10,lw,lh};
            SDL_RenderCopy(ren,lbl,NULL,&lrc);
            SDL_DestroyTexture(lbl);
          } else {
            SDL_Texture* lbl = create_label(ren,button_font,msg,white);
            int lw,lh; SDL_QueryTexture(lbl,NULL,NULL,&lw,&lh);
            SDL_Rect lrc={(WIN_W-lw)/2,by-lh-10,lw,lh};
            SDL_RenderCopy(ren,lbl,NULL,&lrc);
            SDL_DestroyTexture(lbl);
          }
        }
        
        // Back button
        SDL_SetRenderDrawColor(ren,back_bg.r,back_bg.g,back_bg.b,back_bg.a);
        SDL_RenderFillRect(ren,&back_btn.rect);
        SDL_SetRenderDrawColor(ren,btn_bd.r,btn_bd.g,btn_bd.b,btn_bd.a);
        SDL_RenderDrawRect(ren,&back_btn.rect);
        int bw,bh; SDL_QueryTexture(back_btn.label,NULL,NULL,&bw,&bh);
        SDL_Rect bd={back_btn.rect.x+(back_btn.rect.w-bw)/2,
                     back_btn.rect.y+(back_btn.rect.h-bh)/2,
                     bw,bh};
        SDL_RenderCopy(ren, back_btn.label, NULL, &bd);
        
        // Replay navigation buttons
        if (state == STATE_REPLAY) {
          // Prev button
          SDL_SetRenderDrawColor(ren, btn_bg.r, btn_bg.g, btn_bg.b, btn_bg.a);
          SDL_RenderFillRect(ren, &prev_btn.rect);
          SDL_SetRenderDrawColor(ren, btn_bd.r, btn_bd.g, btn_bd.b, btn_bd.a);
          SDL_RenderDrawRect(ren, &prev_btn.rect);
          int w,h; SDL_QueryTexture(prev_btn.label, NULL, NULL, &w, &h);
          SDL_Rect d = { 
            prev_btn.rect.x + (prev_btn.rect.w - w)/2,  
            prev_btn.rect.y + (prev_btn.rect.h - h)/2, w, h 
          };
          SDL_RenderCopy(ren, prev_btn.label, NULL, &d);
          
          // Next button
          SDL_SetRenderDrawColor(ren, btn_bg.r, btn_bg.g, btn_bg.b, btn_bg.a);
          SDL_RenderFillRect(ren, &next_btn.rect);
          SDL_SetRenderDrawColor(ren, btn_bd.r, btn_bd.g, btn_bd.b, btn_bd.a);
          SDL_RenderDrawRect(ren, &next_btn.rect);
          SDL_QueryTexture(next_btn.label, NULL, NULL, &w, &h);
          d = (SDL_Rect){ 
            next_btn.rect.x + (next_btn.rect.w - w)/2,
            next_btn.rect.y + (next_btn.rect.h - h)/2, w, h 
          };
          SDL_RenderCopy(ren, next_btn.label, NULL, &d);
        }
      }
      else if (state==STATE_PROMOTE) {
        SDL_SetRenderDrawColor(ren,0,0,0,200);
        SDL_RenderFillRect(ren,NULL);
        for(int i=0;i<4;i++){
          SDL_Rect r=prom_btns[i].rect;
          SDL_SetRenderDrawColor(ren,50,50,50,200);
          SDL_RenderFillRect(ren,&r);
          SDL_SetRenderDrawColor(ren,255,255,255,255);
          SDL_RenderDrawRect(ren,&r);
          SDL_RenderCopy(ren,prom_btns[i].label,NULL,&r);
        }
      }

      SDL_RenderPresent(ren);

      // ─── Move Log ───
      if (log_ren) {
        if (log_bg) SDL_RenderCopy(log_ren,log_bg,NULL,NULL);
        else        SDL_SetRenderDrawColor(log_ren,10,10,10,255),SDL_RenderClear(log_ren);
        int end = log_scroll + max_log_lines;
        if (end > move_count) end = move_count;
        for (int i=log_scroll; i<end; i++){
          // Highlight current move in replay mode
          SDL_Color color = white;
          if (state == STATE_REPLAY && i == replay_index) {
            color = yellow;
          }
          
          SDL_Texture* mv = create_label(log_ren,button_font,move_list[i], color);
          SDL_Rect dst = {10,10+(i-log_scroll)*line_h,0,0};
          SDL_QueryTexture(mv,NULL,NULL,&dst.w,&dst.h);
          SDL_RenderCopy(log_ren,mv,NULL,&dst);
          SDL_DestroyTexture(mv);
        }
        SDL_RenderPresent(log_ren);
      }

      // ─── Captured Pieces ───
      if (cap_ren) {
        if (cap_bg) SDL_RenderCopy(cap_ren,cap_bg,NULL,NULL);
        else        SDL_SetRenderDrawColor(cap_ren,20,20,20,255),SDL_RenderClear(cap_ren);
        for (int i=0; i<captured_count && i<32; i++){
          SDL_Texture* tex = NULL;
          switch (captured_codes[i]) {
            case  1: tex = cap_wp; break;
            case  3: tex = cap_wn; break;
            case  4: tex = cap_wb; break;
            case  5: tex = cap_wr; break;
            case  9: tex = cap_wq; break;
            case 10: tex = cap_wk; break;
            case -1: tex = cap_bp; break;
            case -3: tex = cap_bn; break;
            case -4: tex = cap_bb; break;
            case -5: tex = cap_br; break;
            case -9: tex = cap_bq; break;
            case-10: tex = cap_bk; break;
          }
          if (!tex) continue;
          int col = i % 4, row = i / 4;
          SDL_Rect cell = { col*(CAP_W/4), row*(CAP_H/8), CAP_W/4, CAP_H/8 };
          SDL_RenderCopy(cap_ren, tex, NULL, &cell);
        }
        SDL_RenderPresent(cap_ren);
      }

      SDL_Delay(16);
    }

done:
    SDL_StopTextInput();
    // cleanup captured textures & windows
    if (cap_wp) SDL_DestroyTexture(cap_wp);
    if (cap_wn) SDL_DestroyTexture(cap_wn);
    if (cap_wb) SDL_DestroyTexture(cap_wb);
    if (cap_wr) SDL_DestroyTexture(cap_wr);
    if (cap_wq) SDL_DestroyTexture(cap_wq);
    if (cap_wk) SDL_DestroyTexture(cap_wk);
    if (cap_bp) SDL_DestroyTexture(cap_bp);
    if (cap_bn) SDL_DestroyTexture(cap_bn);
    if (cap_bb) SDL_DestroyTexture(cap_bb);
    if (cap_br) SDL_DestroyTexture(cap_br);
    if (cap_bq) SDL_DestroyTexture(cap_bq);
    if (cap_bk) SDL_DestroyTexture(cap_bk);
    if (cap_bg) SDL_DestroyTexture(cap_bg);
    if (cap_ren) SDL_DestroyRenderer(cap_ren);
    if (cap_win) SDL_DestroyWindow(cap_win);

    if (log_bg)  SDL_DestroyTexture(log_bg);
    if (log_ren) SDL_DestroyRenderer(log_ren);
    if (log_win) SDL_DestroyWindow(log_win);

    // Cleanup replay buttons
    SDL_DestroyTexture(prev_btn.label);
    SDL_DestroyTexture(next_btn.label);
    
    SDL_DestroyTexture(view_lbl);
    SDL_DestroyTexture(menu_pic);
    SDL_DestroyTexture(game_bg);
    SDL_DestroyTexture(path_bg); // NEW: Cleanup path background
    SDL_DestroyRenderer(ren);

cleanup_window:
    SDL_DestroyWindow(win);
cleanup_sdl:
    IMG_Quit();
    TTF_Quit();
    SDL_Quit();
    return 0;
}