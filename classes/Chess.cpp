#include "Chess.h"
#include "ChessSquare.h"
#include "Bit.h"
#include "BitHolder.h"
#include <sstream>
#include <cctype>
#include <cmath>
#include <vector>
#include <algorithm>

namespace ClassGame {

// =============================================================
// Bitboard Helper Types and Functions
// =============================================================
using U64 = uint64_t;

static inline int toIndex(int x, int y) {
    return y * 8 + x;
}

static U64 getOccupancyBitboard(Grid* grid) {
    U64 occ = 0;
    grid->forEachSquare([&](ChessSquare* sq, int x, int y) {
        if (sq && sq->bit()) {
            occ |= (1ULL << toIndex(x, y));
        }
    });
    return occ;
}

static U64 getPlayerOccupancyBitboard(Grid* grid, int playerNumber) {
    U64 occ = 0;
    grid->forEachSquare([&](ChessSquare* sq, int x, int y) {
        Bit* b = sq->bit();
        if (b && b->getOwner()->playerNumber() == playerNumber) {
            occ |= (1ULL << toIndex(x, y));
        }
    });
    return occ;
}

// Bitboard attacks (Basic lookups)
static U64 getRookAttacks(int square, U64 occupancy) {
    U64 attacks = 0;
    int r = square / 8;
    int f = square % 8;
    for (int y = r + 1; y < 8; y++) { U64 bit = (1ULL << (y * 8 + f)); attacks |= bit; if (occupancy & bit) break; }
    for (int y = r - 1; y >= 0; y--) { U64 bit = (1ULL << (y * 8 + f)); attacks |= bit; if (occupancy & bit) break; }
    for (int x = f + 1; x < 8; x++) { U64 bit = (1ULL << (r * 8 + x)); attacks |= bit; if (occupancy & bit) break; }
    for (int x = f - 1; x >= 0; x--) { U64 bit = (1ULL << (r * 8 + x)); attacks |= bit; if (occupancy & bit) break; }
    return attacks;
}

static U64 getBishopAttacks(int square, U64 occupancy) {
    U64 attacks = 0;
    int r = square / 8;
    int f = square % 8;
    for (int i = 1; r + i < 8 && f + i < 8; i++) { U64 bit = (1ULL << ((r + i) * 8 + (f + i))); attacks |= bit; if (occupancy & bit) break; }
    for (int i = 1; r + i < 8 && f - i >= 0; i++) { U64 bit = (1ULL << ((r + i) * 8 + (f - i))); attacks |= bit; if (occupancy & bit) break; }
    for (int i = 1; r - i >= 0 && f + i < 8; i++) { U64 bit = (1ULL << ((r - i) * 8 + (f + i))); attacks |= bit; if (occupancy & bit) break; }
    for (int i = 1; r - i >= 0 && f - i >= 0; i++) { U64 bit = (1ULL << ((r - i) * 8 + (f - i))); attacks |= bit; if (occupancy & bit) break; }
    return attacks;
}

static U64 getQueenAttacks(int square, U64 occupancy) {
    return getRookAttacks(square, occupancy) | getBishopAttacks(square, occupancy);
}


// =============================================================
// Constructor / Destructor
// =============================================================
Chess::Chess()
{
    _grid = new Grid(8, 8);
    // Initialize state variables used for Castling/EP
    _whiteKingMoved = false;
    _whiteRook0Moved = false;
    _whiteRook7Moved = false;
    _blackKingMoved = false;
    _blackRook0Moved = false;
    _blackRook7Moved = false;
    _epX = -1;
    _epY = -1;
}

Chess::~Chess()
{
    delete _grid;
}

// =============================================================
// Helpers
// =============================================================
ChessPiece Chess::tagToPiece(int tag) const
{
    int v = tag;
    if (v >= 128) v -= 128;
    switch (v) {
        case 1: return Pawn;
        case 2: return Knight;
        case 3: return Bishop;
        case 4: return Rook;
        case 5: return Queen;
        case 6: return King;
        default: return NoPiece;
    }
}

void Chess::setUpBoard()
{
    setNumberOfPlayers(2);
    _grid->initializeChessSquares(pieceSize, "boardsquare.png");
    
    // Reset Rights
    _whiteKingMoved = false;
    _whiteRook0Moved = false;
    _whiteRook7Moved = false;
    _blackKingMoved = false;
    _blackRook0Moved = false;
    _blackRook7Moved = false;
    _epX = -1;
    _epY = -1;

    FENtoBoard("RNBQKBNR/PPPPPPPP/8/8/8/8/pppppppp/rnbqkbnr");
    startGame();
}

void Chess::stopGame()
{
    _grid->forEachSquare([](ChessSquare* sq, int, int) {
        sq->destroyBit();
    });
}

// =============================================================
// FEN Loader
// =============================================================
static inline bool isPieceChar(char c) {
    return std::string("pnbrqkPNBRQK").find(c) != std::string::npos;
}

void Chess::FENtoBoard(const std::string &fen)
{
    stopGame();
    int x = 0, y = 0;
    for (char c : fen) {
        if (c == '/') { y++; x = 0; continue; }
        if (c >= '1' && c <= '8') { x += (c - '0'); continue; }
        if (!isPieceChar(c)) continue;
        bool white = std::isupper((unsigned char)c);
        ChessPiece p = NoPiece;
        switch (std::tolower((unsigned char)c)) {
            case 'p': p = Pawn; break; case 'n': p = Knight; break;
            case 'b': p = Bishop; break; case 'r': p = Rook; break;
            case 'q': p = Queen; break; case 'k': p = King; break;
        }
        Bit* bit = PieceForPlayer(white ? 0 : 1, p);
        ChessSquare* sq = _grid->getSquare(x, y);
        if (sq && bit) {
            ImVec2 pos = sq->getPosition();
            pos.x += pieceSize / 2; pos.y += pieceSize / 2;
            bit->setCenterPosition(pos);
            sq->setBit(bit);
        }
        x++;
    }
}

Bit* Chess::PieceForPlayer(const int playerNum, ChessPiece piece)
{
    const char* file = nullptr;
    if (playerNum == 0) { // White
        if (piece == Pawn) file="w_pawn.png"; else if (piece == Knight) file="w_knight.png";
        else if (piece == Bishop) file="w_bishop.png"; else if (piece == Rook) file="w_rook.png";
        else if (piece == Queen) file="w_queen.png"; else if (piece == King) file="w_king.png";
    } else { // Black
        if (piece == Pawn) file="b_pawn.png"; else if (piece == Knight) file="b_knight.png";
        else if (piece == Bishop) file="b_bishop.png"; else if (piece == Rook) file="b_rook.png";
        else if (piece == Queen) file="b_queen.png"; else if (piece == King) file="b_king.png";
    }
    Bit* bit = new Bit();
    bit->setOwner(getPlayerAt(playerNum));
    bit->setGameTag((playerNum == 0 ? 0 : 128) + (int)piece);
    bit->LoadTextureFromFile(file);
    bit->setSize(pieceSize, pieceSize);
    return bit;
}

// =============================================================
// State Save / Load
// =============================================================
std::string Chess::initialStateString() { return std::string(64, '0'); }

char Chess::pieceNotation(int x, int y) const
{
    ChessSquare* sq = _grid->getSquare(x, y);
    if (!sq || !sq->bit()) return '0';
    int tag = sq->bit()->gameTag();
    static const char* w="0PNBRQK";
    static const char* b="0pnbrqk";
    if (tag >= 128) return b[tag-128];
    return w[tag];
}

std::string Chess::stateString()
{
    std::string s;
    s.reserve(64);
    for (int y=0; y<8; y++) for (int x=0; x<8; x++) s.push_back(pieceNotation(x, y));
    return s;
}

void Chess::setStateString(const std::string &s)
{
    stopGame();
    int idx=0;
    for (int y=0; y<8; y++) for (int x=0; x<8; x++) {
        char c = s[idx++];
        if (c=='0') continue;
        bool white = std::isupper((unsigned char)c);
        ChessPiece p = NoPiece;
        switch (std::tolower((unsigned char)c)) {
            case 'p': p=Pawn; break; case 'n': p=Knight; break;
            case 'b': p=Bishop; break; case 'r': p=Rook; break;
            case 'q': p=Queen; break; case 'k': p=King; break;
        }
        ChessSquare* sq = _grid->getSquare(x, y);
        Bit* bit = PieceForPlayer(white?0:1, p);
        ImVec2 pos = sq->getPosition();
        pos.x += pieceSize/2; pos.y += pieceSize/2;
        bit->setCenterPosition(pos);
        sq->setBit(bit);
    }
}

// =============================================================
// Core Game Logic & Move Validation
// =============================================================
bool Chess::actionForEmptyHolder(BitHolder &) { return false; }

void Chess::holderToXY(BitHolder &h, int &x, int &y) const
{
    x=-1; y=-1;
    _grid->forEachSquare([&](ChessSquare* sq,int sx,int sy){
        if(&h == sq){ x=sx; y=sy; }
    });
}

bool Chess::canBitMoveFrom(Bit &bit, BitHolder &src)
{
    if (!src.bit()) return false;
    int pieceColor = (bit.gameTag() >= 128 ? 1 : 0);
    return pieceColor == getCurrentPlayer()->playerNumber();
}

bool Chess::canBitMoveFromTo(Bit &bit, BitHolder &src, BitHolder &dst)
{
    int sx,sy,dx,dy;
    holderToXY(src,sx,sy);
    holderToXY(dst,dx,dy);

    ChessPiece p = tagToPiece(bit.gameTag());
    int playerNum = getCurrentPlayer()->playerNumber();

    bool pseudoLegal = false;
    bool isEP = false;

    // Sliding Pieces
    if (p == Rook || p == Bishop || p == Queen) {
        U64 occ = getOccupancyBitboard(_grid);
        U64 attacks = 0;
        int srcIdx = toIndex(sx, sy);
        if (p == Rook)   attacks = getRookAttacks(srcIdx, occ);
        if (p == Bishop) attacks = getBishopAttacks(srcIdx, occ);
        if (p == Queen)  attacks = getQueenAttacks(srcIdx, occ);
        
        U64 friendly = getPlayerOccupancyBitboard(_grid, playerNum);
        attacks &= ~friendly;

        int dstIdx = toIndex(dx, dy);
        if ((attacks & (1ULL << dstIdx)) != 0) pseudoLegal = true;
    }
    else if (p == Pawn) {
        pseudoLegal = legalPawnMove(bit,sx,sy,dx,dy);
        // Check if this was an En Passant move
        if (pseudoLegal && dx != sx && !_grid->getSquare(dx, dy)->bit()) {
            isEP = true;
        }
    }
    else if (p == Knight) pseudoLegal = legalKnightMove(bit,sx,sy,dx,dy);
    else if (p == King)   pseudoLegal = legalKingMove(bit,sx,sy,dx,dy, playerNum);

    if (!pseudoLegal) return false;

    // Safety Check: Does this move leave my King in check?
    return isMoveSafe(sx, sy, dx, dy, p, playerNum, isEP);
}

// =============================================================
// Commit Move (Update State, En Passant, Castling, Promotion)
// =============================================================
void Chess::bitMovedFromTo(Bit &bit, BitHolder &src, BitHolder &dst)
{
    int sx,sy,dx,dy;
    holderToXY(src,sx,sy);
    holderToXY(dst,dx,dy);
    int playerNum = getCurrentPlayer()->playerNumber();
    ChessPiece p = tagToPiece(bit.gameTag());

    // 1. Handle En Passant Capture
    // If Pawn moved diagonally to an empty square, it must be EP.
    // The captured pawn is at (dx, sy).
    if (p == Pawn && dx != sx && !_grid->getSquare(dx, dy)->bit()) {
        // En Passant executed!
        // We know it's valid because canBitMoveFromTo checked it.
        // Remove the pawn at [dx, sy]
        ChessSquare* capturedSq = _grid->getSquare(dx, sy);
        if (capturedSq && capturedSq->bit()) {
            capturedSq->destroyBit(); // Remove enemy pawn
        }
    }

        // 2. Handle Castling Execution
        // If King moved 2 squares, we must move the Rook.
        if (p == King && std::abs(dx - sx) == 2) {
            int rookSrcX = (dx > sx) ? 7 : 0; // Kingside (7) or Queenside (0)
            int rookDstX = (dx > sx) ? 5 : 3; // Kingside (f1/f8) or Queenside (d1/d8)
            
            ChessSquare* rookSrc = _grid->getSquare(rookSrcX, sy);
            ChessSquare* rookDst = _grid->getSquare(rookDstX, sy);
            
            if (rookSrc && rookSrc->bit()) {
                // Move rook manually
                Bit* rook = rookSrc->bit();
                rookSrc->setBit(nullptr);
                rookDst->setBit(rook);

                ImVec2 pos = rookDst->getPosition();
                pos.x += pieceSize / 2;
                pos.y += pieceSize / 2;
                rook->setCenterPosition(pos);
            }
}

    // 3. Update Castling Rights
    if (p == King) {
        if (playerNum == 0) _whiteKingMoved = true;
        else _blackKingMoved = true;
    } else if (p == Rook) {
        if (playerNum == 0) {
            if (sx == 0 && sy == 0) _whiteRook0Moved = true;
            if (sx == 7 && sy == 0) _whiteRook7Moved = true;
        } else {
            if (sx == 0 && sy == 7) _blackRook0Moved = true;
            if (sx == 7 && sy == 7) _blackRook7Moved = true;
        }
    }

    // 4. Update En Passant Target
    // Only set if Pawn moves 2 squares. Otherwise reset.
    if (p == Pawn && std::abs(dy - sy) == 2) {
        _epX = sx;
        _epY = (sy + dy) / 2; // The square skipped
    } else {
        _epX = -1;
        _epY = -1;
    }

    // 5. Pawn Promotion
    // If Pawn reaches rank 0 or 7
    if (p == Pawn && (dy == 0 || dy == 7)) {
        // Auto-promote to Queen
        std::string texture = (playerNum == 0) ? "w_queen.png" : "b_queen.png";
        int newTag = (playerNum == 0 ? 0 : 128) + (int)Queen;
        
        bit.LoadTextureFromFile(texture.c_str());
        bit.setGameTag(newTag);
        bit.setSize(pieceSize, pieceSize); // <--- FIX: Ensure the new Queen sprite is sized correctly!
    }

    // Pass control to base Game class to switch turns
    Game::bitMovedFromTo(bit, src, dst);
}

void Chess::pieceTaken(Bit *bit)
{
    if (!bit) return;
    ChessPiece p = tagToPiece(bit->gameTag());
    if (p == Rook) {
        // Logic handled by position checks mainly, but can be added here if needed
    }
}

// =============================================================
// Helper: Check Safety (Lookahead)
// =============================================================
bool Chess::isMoveSafe(int sx, int sy, int dx, int dy, ChessPiece movingPiece, int playerNum, bool isEnPassant)
{
    int kx, ky;
    findKing(playerNum, kx, ky);

    if (movingPiece == King) {
        kx = dx; 
        ky = dy;
    }

    int enemy = (playerNum == 0) ? 1 : 0;
    
    // For En Passant, we must simulate that the captured pawn (at dx, sy) is GONE.
    int ignoreX2 = -1;
    int ignoreY2 = -1;
    if (isEnPassant) {
        ignoreX2 = dx; 
        ignoreY2 = sy;
    }

    if (isSquareAttacked(kx, ky, enemy, sx, sy, dx, dy, movingPiece, ignoreX2, ignoreY2)) {
        return false;
    }

    return true;
}

// =============================================================
// Attack Detection Logic
// =============================================================
void Chess::findKing(int playerNum, int &kx, int &ky)
{
    kx = -1; ky = -1;
    _grid->forEachSquare([&](ChessSquare* sq, int x, int y) {
        if (sq && sq->bit()) {
            int tag = sq->bit()->gameTag();
            int owner = (tag >= 128) ? 1 : 0;
            ChessPiece p = tagToPiece(tag);
            if (p == King && owner == playerNum) {
                kx = x; ky = y;
            }
        }
    });
}

// Returns true if (x,y) is attacked by enemy
// Considering hypothetical move: (sx,sy) empty, (tempX,tempY) has tempPiece
// Optional: (ignoreX2, ignoreY2) also empty (for EP capture)
bool Chess::isSquareAttacked(int x, int y, int enemyPlayer, 
                             int ignoreX, int ignoreY, 
                             int tempX, int tempY, ChessPiece tempPiece,
                             int ignoreX2, int ignoreY2)
{
    int rookDirs[4][2] = {{0,1}, {0,-1}, {1,0}, {-1,0}};
    int bishopDirs[4][2] = {{1,1}, {1,-1}, {-1,1}, {-1,-1}};
    int knightMoves[8][2] = {{1,2},{1,-2},{-1,2},{-1,-2},{2,1},{2,-1},{-2,1},{-2,-1}};

    // 1. Check Knight Attacks
    for (auto& m : knightMoves) {
        int tx = x + m[0]; int ty = y + m[1];
        if (!isInside(tx, ty)) continue;
        if (tx == ignoreX && ty == ignoreY) continue;
        if (tx == ignoreX2 && ty == ignoreY2) continue; // EP Captured square ignored
        
        bool isEnemy = false;
        ChessPiece p = NoPiece;
        
        if (tx == tempX && ty == tempY) {
            // My piece blocks.
        } else {
            Bit* b = _grid->getSquare(tx, ty)->bit();
            if (b) {
                p = tagToPiece(b->gameTag());
                if ((b->gameTag() >= 128 ? 1 : 0) == enemyPlayer) isEnemy = true;
            }
        }
        if (isEnemy && p == Knight) return true;
    }

    // 2. Check Sliding Attacks (Rook/Queen)
    for (auto& d : rookDirs) {
        for (int i = 1; i < 8; i++) {
            int tx = x + d[0] * i;
            int ty = y + d[1] * i;
            if (!isInside(tx, ty)) break;

            if (tx == tempX && ty == tempY) break; // Blocked by my piece
            if (tx == ignoreX && ty == ignoreY) continue; // Treated as empty
            if (tx == ignoreX2 && ty == ignoreY2) continue; // Treated as empty (EP)

            Bit* b = _grid->getSquare(tx, ty)->bit();
            if (b) {
                ChessPiece p = tagToPiece(b->gameTag());
                bool isEnemy = ((b->gameTag() >= 128 ? 1 : 0) == enemyPlayer);
                if (isEnemy && (p == Rook || p == Queen)) return true;
                break; // Blocked by any piece
            }
        }
    }

    // 3. Check Diagonal Attacks (Bishop/Queen)
    for (auto& d : bishopDirs) {
        for (int i = 1; i < 8; i++) {
            int tx = x + d[0] * i;
            int ty = y + d[1] * i;
            if (!isInside(tx, ty)) break;

            if (tx == tempX && ty == tempY) break; 
            if (tx == ignoreX && ty == ignoreY) continue;
            if (tx == ignoreX2 && ty == ignoreY2) continue;

            Bit* b = _grid->getSquare(tx, ty)->bit();
            if (b) {
                ChessPiece p = tagToPiece(b->gameTag());
                bool isEnemy = ((b->gameTag() >= 128 ? 1 : 0) == enemyPlayer);
                if (isEnemy && (p == Bishop || p == Queen)) return true;
                break;
            }
        }
    }

    // 4. Check Pawn Attacks
    // Enemy pawns attack (x, y) from (x +/- 1, y - forwardDir)
    int attackFromY = y - ((enemyPlayer == 0) ? 1 : -1); 
    int pawnXs[2] = {x-1, x+1};
    for(int px : pawnXs) {
        if(isInside(px, attackFromY)) {
            if (px == tempX && attackFromY == tempY) continue; // My piece
            if (px == ignoreX && attackFromY == ignoreY) continue; 
            if (px == ignoreX2 && attackFromY == ignoreY2) continue;

            Bit* b = _grid->getSquare(px, attackFromY)->bit();
            if(b && (b->gameTag() >= 128 ? 1 : 0) == enemyPlayer && tagToPiece(b->gameTag()) == Pawn)
                return true;
        }
    }

    // 5. Check King Attacks
    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            if (dx == 0 && dy == 0) continue;
            int tx = x + dx; int ty = y + dy;
            if (!isInside(tx, ty)) continue;
            if (tx == ignoreX && ty == ignoreY) continue;
            if (tx == ignoreX2 && ty == ignoreY2) continue;
            if (tx == tempX && ty == tempY) continue;
            
            Bit* b = _grid->getSquare(tx, ty)->bit();
            if (b) {
                if ((b->gameTag() >= 128 ? 1 : 0) == enemyPlayer && tagToPiece(b->gameTag()) == King) return true;
            }
        }
    }

    return false;
}

bool Chess::isInCheck(int playerNum)
{
    int kx, ky;
    findKing(playerNum, kx, ky);
    if (kx == -1) return false;
    int enemy = (playerNum == 0) ? 1 : 0;
    return isSquareAttacked(kx, ky, enemy);
}

// =============================================================
// Win/Draw Condition
// =============================================================
Player* Chess::checkForWinner()
{
    int currentP = getCurrentPlayer()->playerNumber();
    if (playerHasLegalMove(currentP)) return nullptr;
    if (isInCheck(currentP)) {
        int winner = (currentP == 0) ? 1 : 0;
        return getPlayerAt(winner);
    }
    return nullptr; 
}

bool Chess::playerHasLegalMove(int playerNum)
{
    bool found = false;
    _grid->forEachSquare([&](ChessSquare* sq, int sx, int sy) {
        if (found) return;
        if (!sq || !sq->bit()) return;
        int owner = (sq->bit()->gameTag() >= 128) ? 1 : 0;
        if (owner != playerNum) return;

        for (int dy=0; dy<8; dy++) {
            for (int dx=0; dx<8; dx++) {
                if (dx==sx && dy==sy) continue;
                ChessSquare* dst = _grid->getSquare(dx, dy);
                if (canBitMoveFromTo(*(sq->bit()), *sq, *dst)) {
                    found = true; return;
                }
            }
        }
    });
    return found;
}

// =============================================================
// Movement Rules
// =============================================================
bool Chess::legalPawnMove(Bit &bit,int sx,int sy,int dx,int dy)
{
    int color = (bit.gameTag()>=128?1:0); 
    int dir   = (color==0 ? 1 : -1); 
    int start = (color==0 ? 1 : 6); 
    ChessSquare* dst = _grid->getSquare(dx, dy);

    // 1. Forward Move (1 square)
    if (dx==sx && dy==sy+dir)
        return !dst->bit();

    // 2. Double Move (2 squares)
    if (sx==dx && sy==start && dy==sy+2*dir) {
        ChessSquare* mid = _grid->getSquare(sx, sy+dir);
        return (!mid->bit() && !dst->bit());
    }

    // 3. Capture (Diagonal)
    if (dy==sy+dir && std::abs(dx-sx)==1) {
        // Normal capture
        if (dst->bit() && dst->bit()->getOwner()!=bit.getOwner()) return true;
        
        // En Passant Capture
        if (!dst->bit() && dx == _epX && dy == _epY) return true;
    }

    return false;
}

bool Chess::legalKnightMove(Bit &bit,int sx,int sy,int dx,int dy)
{
    int dxAbs = std::abs(dx-sx);
    int dyAbs = std::abs(dy-sy);
    if (!((dxAbs==1 && dyAbs==2) || (dxAbs==2 && dyAbs==1))) return false;
    ChessSquare* dst = _grid->getSquare(dx,dy);
    return (!dst->bit() || dst->bit()->getOwner()!=bit.getOwner());
}

bool Chess::legalKingMove(Bit &bit, int sx, int sy, int dx, int dy, int playerNum)
{
    int dxAbs = std::abs(dx - sx);
    int dyAbs = std::abs(dy - sy);

    // Normal Move
    if (dxAbs <= 1 && dyAbs <= 1) {
        if (dxAbs + dyAbs == 0) return false;
        ChessSquare* dst = _grid->getSquare(dx, dy);
        return (!dst->bit() || dst->bit()->getOwner() != bit.getOwner());
    }

    // Castling Move (2 squares horizontal)
    if (dyAbs == 0 && dxAbs == 2) {
        return canCastle(sx, sy, dx, dy);
    }

    return false;
}

bool Chess::canCastle(int sx, int sy, int dx, int dy)
{
    // 1. Cannot castle if currently in check
    int playerNum = getCurrentPlayer()->playerNumber();
    if (isInCheck(playerNum)) return false;

    // 2. Identify Rook and Rights
    bool kingSide = (dx > sx);
    
    if (playerNum == 0) { // White
        if (_whiteKingMoved) return false;
        if (kingSide) {
            if (_whiteRook7Moved) return false;
            // Check Path Empty: f1, g1
            if (_grid->getSquare(5,0)->bit() || _grid->getSquare(6,0)->bit()) return false;
            // Check Path Safe: f1 (5,0)
            if (isSquareAttacked(5, 0, 1)) return false;
        } else { // Queenside
            if (_whiteRook0Moved) return false;
            // Check Path Empty: b1, c1, d1
            if (_grid->getSquare(1,0)->bit() || _grid->getSquare(2,0)->bit() || _grid->getSquare(3,0)->bit()) return false;
            // Check Path Safe: d1 (3,0) -- Note: c1 (2,0) usually checked too? 
            // Standard Rule: King passes through c1? No, King goes e1->c1. Passes d1. 
            // Wait: King e1(4) -> c1(2). Path is d1(3).
            // King does not pass b1.
            // Squares king occupies/crosses: e1(safe), d1(safe), c1(safe).
            if (isSquareAttacked(3, 0, 1)) return false; // d1
            // Dest c1 is checked by isMoveSafe later? No, isMoveSafe checks dest.
            // But we check path here.
        }
    } else { // Black
        if (_blackKingMoved) return false;
        if (kingSide) {
            if (_blackRook7Moved) return false;
            // Path: f8, g8
            if (_grid->getSquare(5,7)->bit() || _grid->getSquare(6,7)->bit()) return false;
            if (isSquareAttacked(5, 7, 0)) return false;
        } else {
            if (_blackRook0Moved) return false;
            // Path: b8, c8, d8
            if (_grid->getSquare(1,7)->bit() || _grid->getSquare(2,7)->bit() || _grid->getSquare(3,7)->bit()) return false;
            // King passes d8 (3,7)
            if (isSquareAttacked(3, 7, 0)) return false;
        }
    }

    // Destination safety is checked by generic isMoveSafe called after this returns true
    return true;
}

// =============================================================
// MOVE GENERATOR
// =============================================================
void Chess::runMoveGenerator()
{
    _generatedMovesText.clear();
    std::vector<std::string> moves;
    moves.reserve(40);

    int playerColor = getCurrentPlayer()->playerNumber();
    _grid->forEachSquare([&](ChessSquare* sq, int x, int y) {
        if (!sq || !sq->bit()) return;
        int color = (sq->bit()->gameTag() >= 128 ? 1 : 0);
        if (color != playerColor) return;
        generateMovesForPiece(x, y, sq->bit(), moves);
    });

    std::stringstream ss;
    ss << "Generated " << moves.size() << " LEGAL moves:\n\n";
    for (auto &m : moves) ss << m << "\n";
    _generatedMovesText = ss.str();
}

void Chess::generateMovesForPiece(int x,int y, Bit* bit, std::vector<std::string>& moves)
{
    for(int dy=0; dy<8; dy++) {
        for(int dx=0; dx<8; dx++) {
            if (dx==x && dy==y) continue;
            ChessSquare* src = _grid->getSquare(x,y);
            ChessSquare* dst = _grid->getSquare(dx,dy);
            if (!src || !dst) continue;
            if (canBitMoveFromTo(*bit,*src,*dst)) {
                std::string m="";
                m += (char)('a'+x); m += (char)('1'+y); 
                m += " -> ";
                m += (char)('a'+dx); m += (char)('1'+dy);
                moves.push_back(m);
            }
        }
    }
}

}