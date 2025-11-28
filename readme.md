# Chess Move Generation – Project Implementation

This project extends the existing board-game engine by implementing a fully
functional **Chess game** with correct **movement rules**, **FEN board setup**, 
and a complete **Move Generator** capable of producing the first 20 legal moves 
from any given position.

The work below reflects all changes and additions I made while completing the
assignment requirements.

---

## 📌 Features Implemented

### ✅ 1. FEN String Board Setup
- Implemented a `FENtoBoard()` function inside **Chess.cpp**.
- Supports loading the standard chess opening position:
  ```
  rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR
  ```
- Correctly places white and black pieces using textures:
  ```
  w_pawn.png, b_knight.png, w_queen.png, etc.
  ```
- Proper tag encoding using the original game engine's `gameTag()` system.

---

## ✅ 2. Chess Piece Movement Logic
Fully implemented movement rules for the following pieces:

### ♙ Pawn
- Move one square forward
- Move two squares from starting rank
- Captures diagonally
- Cannot move through pieces

### ♘ Knight
- L-shaped movement
- Can jump over other pieces

### ♔ King
- Move one square in any direction
- No castling (not required for this assignment)

Movement logic added in:
```
legalPawnMove()
legalKnightMove()
legalKingMove()
```

---

## ✅ 3. Turn-Based Player Enforcement
- Only the current player's pieces can be selected.
- Black and white alternate turns correctly.
- The game enforces owner checking through `gameTag()` and player IDs.

---

## ✅ 4. Move Generator (Assignment Requirement)
A complete move generator was added according to the assignment instructions.

### ✔ Implemented in:
```
Chess::runMoveGenerator()
Chess::generateMovesForPiece()
Chess::getGeneratedMovesText()
```

### ✔ Move Generator Behavior:
- Generates all legal moves for the **current player**.
- Collects up to **20 moves** (as required).
- Displays moves in algebraic coordinate format:
  ```
  a2 -> a3
  b1 -> c3
  g1 -> f3
  ...
  ```
- Does **not modify the chessboard** (correct assignment behavior).

---

## ✅ 5. UI Additions in Settings Panel

Added two new buttons inside **Application.cpp**:

### **Start Chess**
Initializes normal interactive chess mode.

### **Run Chess Move Generator**
- Loads the chessboard
- Runs the move generator immediately
- Displays the generated 20 moves in the Settings panel

Settings panel now shows:

```
Move Generator Output:
Generated 20 moves:
a2 -> a3
a2 -> a4
...
```


## 📁 File Modifications Summary

### **Chess.h**
- Added movement rule declarations
- Added move generator public and private functions
- Added generated text buffer for UI display

### **Chess.cpp**
- Full implementation:
  - FEN loader
  - Piece creation
  - Movement rules
  - Move generator
  - State string functions
  - Owner checking and grid mapping

### **Application.cpp**
- Added Start Chess button
- Added Run Chess Move Generator button
- Added move generator output display in UI
- Preserved all other games (TicTacToe, Checkers, Othello, Connect4)

---

## ✔ How to Run the Move Generator

1. Launch the program  
2. Open **Settings** panel  
3. Click **Run Chess Move Generator**  
4. View output (20 moves) on the right panel  

---

## 🎉 Final Result

✔ FEN chessboard setup  
✔ Pawn / Knight / King movement  
✔ Player turn rules  
✔ Capture logic  
✔ Move generator producing 20 moves  
✔ UI integration  
✔ Screenshots ready for submission  

---

In **PowerShell or CMD**, run the following from project root folder:

```bash
# Step 1: Generate Visual Studio project files
cmake -S . -B build -G "Visual Studio 17 2022" -A x64

# Step 2: Build in Release mode
cmake --build build --config Release

✅ After building, your executable will be located at:

build/Release/demo.exe