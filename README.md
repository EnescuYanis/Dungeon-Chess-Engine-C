# Dungeon Chess Quest (C + SDL2)

A fully functional Chess Engine written in C from scratch. This project features a custom move generation engine, a Minimax AI with Alpha-Beta pruning, and a unique multi-window graphical interface built using the SDL2 library.

## 📸 Gameplay Gallery

<p align="center">
  <img src="pic1.png" width="700" alt="Main Game Board" />
  <br><br>
  <img src="pic2.png" width="700" alt="Move Log Window" />
  <br><br>
  <img src="pic3.png" width="700" alt="Captured Pieces Window" /> 
</p>

*(The game runs in a synchronized multi-window setup, separating the Board, Move History, and Inventory).*

## ✨ Features
* **Custom Chess Engine:** Handles move validation, castling, en passant, and pawn promotion.
* **AI Opponent:** Implements Minimax algorithm with Alpha-Beta pruning (Depth 3) for single-player mode.
* **Multi-Window GUI:** A modular interface that manages three separate system windows simultaneously using SDL2.
* **Replay System:** Parse and replay matches from `.pgn` files.
* **Save/Load:** Ability to save game state to file and resume later.

## ⚙️ How it Works (Technical Details)
This project is built purely in **C (C11)** without any game engine, handling all logic and rendering manually.

### 1. The Engine
* **Board Representation:** The board is stored as an 8x8 integer array, where positive numbers represent White pieces and negative numbers represent Black pieces.
* **Move Validation:** The engine calculates pseudo-legal moves for every piece and filters them by simulating the board state to ensure the King is not left in check.

### 2. The AI (Artificial Intelligence)
* **Algorithm:** Uses **Minimax** with **Alpha-Beta Pruning** to efficiently search for the best move.
* **Evaluation:** Scores positions based on material advantage (piece values) and positional factors (center control).

### 3. The Graphics (SDL2)
* **Multi-Window Management:** Manages three distinct `SDL_Window` and `SDL_Renderer` contexts in a single thread, synchronizing state updates across the Main Board, Log, and Capture windows.
* **Event Loop:** A custom game loop handles polling for mouse clicks (gameplay) and keyboard input (PGN loading) while maintaining 60 FPS rendering.

## 🛠️ How to Build & Run (Linux)

**1. Install Dependencies**
You need the SDL2 development libraries installed on your system:
```bash
sudo apt update
sudo apt install libsdl2-dev libsdl2-ttf-dev libsdl2-image-dev fonts-roboto
