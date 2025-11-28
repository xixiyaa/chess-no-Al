#pragma once

#include <string>
#include <vector>
#include "Game.h"
#include "Grid.h"
#include "Bit.h"
#include "BitHolder.h"

namespace ClassGame {

constexpr int pieceSize = 80;

enum ChessPiece
{
    NoPiece = 0,
    Pawn    = 1,
    Knight  = 2,
    Bishop  = 3,
    Rook    = 4,
    Queen   = 5,
    King    = 6
};

class Chess : public Game
{
public:
    Chess();
    ~Chess();

    // ============================
    // Game lifecycle
    // ============================
    void setUpBoard() override;
    void stopGame() override;

    bool actionForEmptyHolder(BitHolder &holder) override;
    bool canBitMoveFrom(Bit &bit, BitHolder &src) override;
    bool canBitMoveFromTo(Bit &bit, BitHolder &src, BitHolder &dst) override;
    void bitMovedFromTo(Bit &bit, BitHolder &src, BitHolder &dst) override;
    void pieceTaken(Bit *bit) override;

    Player* checkForWinner() override;
    bool checkForDraw() override { return false; }

    // ============================
    // State Save / Load
    // ============================
    std::string initialStateString() override;
    std::string stateString() override;
    void setStateString(const std::string &s) override;

    Grid* getGrid() override { return _grid; }

    // ============================
    // Move Generator Public API
    // ============================
    void runMoveGenerator();  
    const std::string& getGeneratedMovesText() const
    {
        return _generatedMovesText;
    }

private:
    // ============================
    // Game State Variables
    // ============================
    Grid* _grid;
    std::string _generatedMovesText;

    // Castling Rights
    bool _whiteKingMoved;
    bool _whiteRook0Moved; // a1
    bool _whiteRook7Moved; // h1
    bool _blackKingMoved;
    bool _blackRook0Moved; // a8
    bool _blackRook7Moved; // h8

    // En Passant Target (coordinates of the ghost square)
    int _epX;
    int _epY; 

private:
    // ============================
    // Helpers
    // ============================
    Bit* PieceForPlayer(const int playerNumber, ChessPiece piece);
    Player* ownerAt(int x,int y) const;
    void holderToXY(BitHolder &h, int &x, int &y) const;
    ChessPiece tagToPiece(int tag) const;
    bool isInside(int x,int y) const { return x>=0 && x<8 && y>=0 && y<8; }

    // ============================
    // Check & Attack Detection
    // ============================
    bool isSquareAttacked(int x, int y, int enemyPlayer, 
                          int ignoreX = -1, int ignoreY = -1, 
                          int tempX = -1, int tempY = -1, ChessPiece tempPiece = NoPiece,
                          int ignoreX2 = -1, int ignoreY2 = -1);
    
    bool isInCheck(int playerNum);
    bool isMoveSafe(int sx, int sy, int dx, int dy, ChessPiece movingPiece, int playerNum, bool isEnPassant = false);
    void findKing(int playerNum, int &kx, int &ky);

    // ============================
    // Movement Rules
    // ============================
    bool legalPawnMove(Bit &bit,int sx,int sy,int dx,int dy);
    bool legalKnightMove(Bit &bit,int sx,int sy,int dx,int dy);
    bool legalKingMove(Bit &bit, int sx, int sy, int dx, int dy, int playerNum);
    
    bool canCastle(int sx, int sy, int dx, int dy);

    // ============================
    // Move Generator Internal
    // ============================
    void generateMovesForPiece(
        int x,int y,
        Bit* bit,
        std::vector<std::string>& moves
    );
    bool playerHasLegalMove(int playerNum);

    void FENtoBoard(const std::string &fen);
    char pieceNotation(int x,int y) const;
};

}