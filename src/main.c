#include "raylib.h"
#include <stdlib.h> 
#include <math.h> 

#define BOARD_SIZE 8

#define EMPTY 0
#define PAWN 1
#define KNIGHT 2
#define BISHOP 3
#define ROOK 4
#define QUEEN 5
#define KING 6

int board[64];
int turn = 1;
int enPassantTarget = -1; 
bool wKingMoved = false, wRookLMoved = false, wRookRMoved = false;
bool bKingMoved = false, bRookLMoved = false, bRookRMoved = false;
int gameState = 0; 
int appState = 0; 
int gameMode = 0; 

double aiTimer = 0.0;

Texture2D pieceTextures[15]; 
Texture2D menuBg; 
Sound sndMove, sndCapture, sndCheck, sndCastle, sndCheckmate, sndEnd;
Music bgMusic; // Biến dành riêng cho nhạc nền (Streaming)
bool endSoundPlayed = false;

typedef struct { int startRow, startCol, endRow, endCol; } Move;

void ResetGame() {
    int initialBoard[64] = {
        -4, -2, -3, -5, -6, -3, -2, -4,
        -1, -1, -1, -1, -1, -1, -1, -1,
         0,  0,  0,  0,  0,  0,  0,  0,
         0,  0,  0,  0,  0,  0,  0,  0,
         0,  0,  0,  0,  0,  0,  0,  0,
         0,  0,  0,  0,  0,  0,  0,  0,
         1,  1,  1,  1,  1,  1,  1,  1,
         4,  2,  3,  5,  6,  3,  2,  4 
    };
    for (int i = 0; i < 64; i++) board[i] = initialBoard[i];
    turn = 1; gameState = 0; enPassantTarget = -1; aiTimer = 0.0;
    wKingMoved = false; wRookLMoved = false; wRookRMoved = false;
    bKingMoved = false; bRookLMoved = false; bRookRMoved = false;
}

// ... [CÁC HÀM LUẬT CỜ (IsBasicMoveValid, IsSafeMove, Minimax...) GIỮ NGUYÊN NHƯ BẢN TRƯỚC] ...
// (Để code ngắn gọn tôi sẽ gộp nhanh, logic bên dưới không thay đổi)
bool IsPathClear(int sr, int sc, int er, int ec) {
    int rs = (er > sr) ? 1 : (er < sr) ? -1 : 0; int cs = (ec > sc) ? 1 : (ec < sc) ? -1 : 0;
    int cr = sr + rs; int cc = sc + cs;
    while (cr != er || cc != ec) { if (board[cr * 8 + cc] != EMPTY) return false; cr += rs; cc += cs; }
    return true;
}
bool IsBasicMoveValid(int sr, int sc, int er, int ec) {
    int p = board[sr * 8 + sc]; int t = board[er * 8 + ec];
    if (p == EMPTY || p * t > 0) return false; 
    int pt = abs(p);
    if (pt == KNIGHT) return (abs(ec - sc) == 1 && abs(er - sr) == 2) || (abs(ec - sc) == 2 && abs(er - sr) == 1);
    if (pt == PAWN) {
        int dir = (p > 0) ? -1 : 1; int stR = (p > 0) ? 6 : 1; 
        if (ec == sc) {
            if (er == sr + dir && t == EMPTY) return true;
            if (sr == stR && er == sr + 2 * dir && board[(sr + dir) * 8 + ec] == EMPTY && t == EMPTY) return true;
        } else if (abs(ec - sc) == 1 && er == sr + dir) {
            if (t != EMPTY || er * 8 + ec == enPassantTarget) return true;
        } return false;
    }
    if (pt == ROOK) return (sr == er || sc == ec) ? IsPathClear(sr, sc, er, ec) : false;
    if (pt == BISHOP) return (abs(sr - er) == abs(sc - ec)) ? IsPathClear(sr, sc, er, ec) : false;
    if (pt == QUEEN) return (sr == er || sc == ec || abs(sr - er) == abs(sc - ec)) ? IsPathClear(sr, sc, er, ec) : false;
    if (pt == KING) {
        if (abs(sr - er) <= 1 && abs(sc - ec) <= 1) return true;
        if (sr == er && abs(sc - ec) == 2) {
            if (p > 0) {
                if (wKingMoved) return false;
                if (ec == 6 && !wRookRMoved && board[61] == EMPTY && board[62] == EMPTY) return true;
                if (ec == 2 && !wRookLMoved && board[57] == EMPTY && board[58] == EMPTY && board[59] == EMPTY) return true;
            } else {
                if (bKingMoved) return false;
                if (ec == 6 && !bRookRMoved && board[5] == EMPTY && board[6] == EMPTY) return true;
                if (ec == 2 && !bRookLMoved && board[1] == EMPTY && board[2] == EMPTY && board[3] == EMPTY) return true;
            }
        }
    } return false;
}
bool IsSquareAttacked(int r, int c, int ac) {
    for (int i = 0; i < 64; i++) {
        if (board[i] != EMPTY && board[i] * ac > 0) {
            if (abs(board[i]) == KING) { if (abs(i/8 - r) <= 1 && abs(i%8 - c) <= 1) return true; }
            else if (IsBasicMoveValid(i/8, i%8, r, c)) return true;
        }
    } return false;
}
bool IsKingInCheck(int color) {
    int kr = -1, kc = -1, kp = (color > 0) ? KING : -KING;
    for (int i = 0; i < 64; i++) { if (board[i] == kp) { kr = i/8; kc = i%8; break; } }
    if (kr == -1) return false; return IsSquareAttacked(kr, kc, -color); 
}
bool IsSafeMove(int sr, int sc, int er, int ec) {
    if (!IsBasicMoveValid(sr, sc, er, ec)) return false;
    int op = board[sr * 8 + sc], tp = board[er * 8 + ec], color = (op > 0) ? 1 : -1;
    if (abs(op) == KING && abs(sc - ec) == 2) {
        if (IsKingInCheck(color)) return false;
        if (IsSquareAttacked(sr, sc + ((ec > sc) ? 1 : -1), -color)) return false; 
    }
    board[er * 8 + ec] = op; board[sr * 8 + sc] = EMPTY;
    int epCapIdx = -1, epPiece = EMPTY;
    if (abs(op) == PAWN && er * 8 + ec == enPassantTarget) {
        epCapIdx = sr * 8 + ec; epPiece = board[epCapIdx]; board[epCapIdx] = EMPTY;
    }
    bool inCheck = IsKingInCheck(color);
    board[sr * 8 + sc] = op; board[er * 8 + ec] = tp;
    if (epCapIdx != -1) board[epCapIdx] = epPiece;
    return !inCheck; 
}
int GetAllValidMoves(int color, Move moves[]) {
    int count = 0;
    for (int i = 0; i < 64; i++) {
        if (board[i] * color > 0) {
            for (int j = 0; j < 64; j++) {
                if (IsSafeMove(i/8, i%8, j/8, j%8)) moves[count++] = (Move){i/8, i%8, j/8, j%8};
            }
        }
    } return count;
}
bool HasValidMoves(int color) { Move temp[256]; return GetAllValidMoves(color, temp) > 0; }
int EvaluateBoard() {
    int score = 0;
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            int p = board[r * 8 + c]; if (p == EMPTY) continue;
            int type = abs(p), color = (p > 0) ? 1 : -1, val = 0;
            if (type == PAWN) val = 100; else if (type == KNIGHT) val = 300;
            else if (type == BISHOP) val = 310; else if (type == ROOK) val = 500;
            else if (type == QUEEN) val = 900; else if (type == KING) val = 9000;
            if (type == KNIGHT || type == BISHOP || type == PAWN) val += (int)((3.5f - fabs((float)r - 3.5f) + 3.5f - fabs((float)c - 3.5f)) * 5);
            if (type == PAWN) val += ((color == 1) ? (6 - r) : (r - 1)) * 5;
            score += (color == 1) ? val : -val;
        }
    } return score;
}
void ApplyMoveVirtual(Move m) {
    int p = board[m.startRow * 8 + m.startCol];
    board[m.endRow * 8 + m.endCol] = p; board[m.startRow * 8 + m.startCol] = EMPTY;
    if (abs(p) == PAWN && (m.endRow == 0 || m.endRow == 7)) board[m.endRow * 8 + m.endCol] = (p > 0) ? QUEEN : -QUEEN;
}
int Minimax(int depth, bool isMax, int alpha, int beta) {
    if (depth == 0) return EvaluateBoard();
    Move moves[256]; int moveCount = GetAllValidMoves(isMax ? 1 : -1, moves);
    if (moveCount == 0) return IsKingInCheck(isMax ? 1 : -1) ? (isMax ? -99999 : 99999) : 0; 
    
    int bestEval = isMax ? -100000 : 100000;
    for (int i = 0; i < moveCount; i++) {
        int backup[64]; for (int b=0; b<64; b++) backup[b] = board[b];
        ApplyMoveVirtual(moves[i]);
        int eval = Minimax(depth - 1, !isMax, alpha, beta);
        for (int b=0; b<64; b++) board[b] = backup[b];
        
        if (isMax) {
            if (eval > bestEval) bestEval = eval;
            if (eval > alpha) alpha = eval;
        } else {
            if (eval < bestEval) bestEval = eval;
            if (eval < beta) beta = eval;
        }
        if (beta <= alpha) break; 
    } return bestEval;
}
void MakeAIMove() {
    Move moves[256]; int moveCount = GetAllValidMoves(-1, moves); 
    if (moveCount == 0) return;
    int bestScore = 100000; Move bestMove = moves[0];
    for (int i = 0; i < moveCount; i++) {
        int backup[64]; for (int b=0; b<64; b++) backup[b] = board[b];
        ApplyMoveVirtual(moves[i]);
        int score = Minimax(3, true, -100000, 100000); 
        for (int b=0; b<64; b++) board[b] = backup[b];
        if (score < bestScore) { bestScore = score; bestMove = moves[i]; }
    }
    bool isCapture = (board[bestMove.endRow * 8 + bestMove.endCol] != EMPTY);
    ApplyMoveVirtual(bestMove); turn = 1; 
    if (!HasValidMoves(turn)) gameState = IsKingInCheck(turn) ? -turn : 2; 

    if (gameState != 0 && !endSoundPlayed) { PlaySound((gameState == 1 || gameState == -1) ? sndCheckmate : sndEnd); endSoundPlayed = true; } 
    else if (gameState == 0) PlaySound(IsKingInCheck(turn) ? sndCheck : (isCapture ? sndCapture : sndMove));
}

bool DrawCustomButton(Rectangle bounds, const char* text, Vector2 mousePos) {
    bool isHovered = CheckCollisionPointRec(mousePos, bounds);
    Rectangle renderRec = bounds;
    if (isHovered) { renderRec.x -= 5; renderRec.width += 10; renderRec.y -= 2; renderRec.height += 4; }
    DrawRectangleRounded((Rectangle){renderRec.x+3, renderRec.y+3, renderRec.width, renderRec.height}, 0.3f, 10, (Color){0, 0, 0, 100});
    DrawRectangleRounded(renderRec, 0.3f, 10, isHovered ? (Color){245, 245, 245, 255} : (Color){220, 220, 220, 255});
    int textWidth = MeasureText(text, 28);
    DrawText(text, renderRec.x + (renderRec.width - textWidth)/2, renderRec.y + (renderRec.height - 28)/2, 28, DARKGRAY);
    return isHovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

// ==========================================
// VÒNG LẶP CHÍNH CỰC KỲ LINH HOẠT
// ==========================================
int main(void)
{
    // Bật cờ cho phép RESIZE CỬA SỔ
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(800, 800, "VibeChess - Ban Masterpiece (Resizable & Music)");
    
    // Đặt cửa sổ tối thiểu để không bị thu nhỏ quá đà
    SetWindowMinSize(500, 500); 

    InitAudioDevice();      

    // TẢI HIỆU ỨNG VÀ NHẠC NỀN
    sndMove = LoadSound("assets/move.mp3"); sndCapture = LoadSound("assets/capture.mp3");
    sndCheck = LoadSound("assets/check.mp3"); sndCastle = LoadSound("assets/castle.mp3");       
    sndCheckmate = LoadSound("assets/checkmate.mp3"); sndEnd = LoadSound("assets/gameover.mp3");        
    
    // Tải Nhạc nền Streaming
    bgMusic = LoadMusicStream("assets/bgm.mp3");
    PlayMusicStream(bgMusic); // Bắt đầu phát
    SetMusicVolume(bgMusic, 0.4f); // Giảm âm lượng nhạc nền nhỏ xuống một chút để nghe tiếng đánh cờ

    menuBg = LoadTexture("assets/bg.png"); 
    SetTargetFPS(60);

    pieceTextures[1] = LoadTexture("assets/w_p.png"); pieceTextures[2] = LoadTexture("assets/w_n.png");
    pieceTextures[3] = LoadTexture("assets/w_b.png"); pieceTextures[4] = LoadTexture("assets/w_r.png");
    pieceTextures[5] = LoadTexture("assets/w_q.png"); pieceTextures[6] = LoadTexture("assets/w_k.png");
    pieceTextures[7] = LoadTexture("assets/b_p.png"); pieceTextures[8] = LoadTexture("assets/b_n.png");
    pieceTextures[9] = LoadTexture("assets/b_b.png"); pieceTextures[10] = LoadTexture("assets/b_r.png");
    pieceTextures[11] = LoadTexture("assets/b_q.png"); pieceTextures[12] = LoadTexture("assets/b_k.png");

    Color lightSquare = { 240, 217, 181, 255 }; Color darkSquare = { 181, 136, 99, 255 };
    int selectedSquare = -1;

    ResetGame();

    while (!WindowShouldClose())
    {
        // 1. CẬP NHẬT NHẠC NỀN LIÊN TỤC (RẤT QUAN TRỌNG)
        UpdateMusicStream(bgMusic);

        // 2. TÍNH TOÁN KÍCH THƯỚC ĐỘNG (RESPONSIVE)
        int screenW = GetScreenWidth();
        int screenH = GetScreenHeight();
        
        // Cạnh nhỏ nhất của màn hình sẽ quyết định kích thước bàn cờ
        int minDimension = (screenW < screenH) ? screenW : screenH;
        
        // Trừ đi một chút lề (margin) để bàn cờ không chạm sát viền màn hình
        int boardRenderSize = minDimension * 0.95; 
        int tileSize = boardRenderSize / 8;
        
        // Căn giữa bàn cờ ra giữa màn hình
        int offsetX = (screenW - (tileSize * 8)) / 2;
        int offsetY = (screenH - (tileSize * 8)) / 2;

        Vector2 mousePos = GetMousePosition();
        float time = GetTime(); 

        // ==========================================
        // VẼ MAIN MENU
        // ==========================================
        if (appState == 0) 
        {
            Rectangle btnPlayPvP = { screenW/2 - 150, screenH/2 - 60, 300, 55 };
            Rectangle btnPlayPvE = { screenW/2 - 150, screenH/2 + 10, 300, 55 };
            Rectangle btnQuit    = { screenW/2 - 150, screenH/2 + 80, 300, 55 };

            BeginDrawing();
            if (menuBg.id != 0) {
                // Background tự động scale theo màn hình
                DrawTexturePro(menuBg, (Rectangle){0, 0, menuBg.width, menuBg.height}, (Rectangle){0, 0, screenW, screenH}, (Vector2){0,0}, 0.0f, WHITE);
            } else ClearBackground((Color){20, 20, 30, 255}); 
            
            DrawRectangle(0, 0, screenW, screenH, (Color){0, 0, 0, 120});

            float titleY = screenH/2 - 200 + sin(time * 3.0f) * 15.0f; 
            const char* title = "PQP CHESS";
            DrawText(title, screenW/2 - MeasureText(title, 80)/2 + 4, titleY + 4, 80, BLACK);
            DrawText(title, screenW/2 - MeasureText(title, 80)/2, titleY, 80, GOLD);

            if (DrawCustomButton(btnPlayPvP, "Player vs Player", mousePos)) { ResetGame(); gameMode = 0; appState = 1; }
            if (DrawCustomButton(btnPlayPvE, "Player vs AI (Bot)", mousePos)) { ResetGame(); gameMode = 1; appState = 1; }
            if (DrawCustomButton(btnQuit, "Quit Game", mousePos)) break; 

            EndDrawing();
        }
        // ==========================================
        // VẼ BÀN CỜ
        // ==========================================
        else if (appState == 1) 
        {
            if (gameState == 0 && gameMode == 1 && turn == -1) {
                if (aiTimer == 0.0) aiTimer = GetTime() + 1.0; 
                else if (GetTime() >= aiTimer) { MakeAIMove(); aiTimer = 0.0; }
            }

            if (gameState == 0 && turn == 1 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            {
                // Quy đổi tọa độ chuột mới dựa trên Offset và tileSize
                if (mousePos.x >= offsetX && mousePos.x < offsetX + tileSize * 8 &&
                    mousePos.y >= offsetY && mousePos.y < offsetY + tileSize * 8) 
                {
                    int col = (mousePos.x - offsetX) / tileSize; 
                    int row = (mousePos.y - offsetY) / tileSize;
                    int currentClickedSquare = row * BOARD_SIZE + col;

                    if (selectedSquare == -1) {
                        int piece = board[currentClickedSquare];
                        if (piece != EMPTY && (piece * turn > 0)) selectedSquare = currentClickedSquare;
                    }
                    else {
                        int startRow = selectedSquare / BOARD_SIZE; int startCol = selectedSquare % BOARD_SIZE;
                        int piece = board[selectedSquare]; int pieceType = abs(piece);

                        if (IsSafeMove(startRow, startCol, row, col)) {
                            bool isCapture = (board[currentClickedSquare] != EMPTY) || (pieceType == PAWN && currentClickedSquare == enPassantTarget);
                            bool isCastle = (pieceType == KING && abs(col - startCol) == 2); 

                            if (pieceType == PAWN && currentClickedSquare == enPassantTarget) board[startRow * BOARD_SIZE + col] = EMPTY; 
                            if (pieceType == KING && abs(col - startCol) == 2) {
                                if (col == 6) { board[row * 8 + 5] = board[row * 8 + 7]; board[row * 8 + 7] = EMPTY; } 
                                else if (col == 2) { board[row * 8 + 3] = board[row * 8 + 0]; board[row * 8 + 0] = EMPTY; }
                            }

                            board[currentClickedSquare] = board[selectedSquare]; board[selectedSquare] = EMPTY;
                            if (pieceType == PAWN && (row == 0 || row == 7)) board[currentClickedSquare] = (piece > 0) ? QUEEN : -QUEEN;

                            if (piece == KING) wKingMoved = true; if (piece == -KING) bKingMoved = true;
                            if (piece == ROOK && startCol == 0 && startRow == 7) wRookLMoved = true;
                            if (piece == ROOK && startCol == 7 && startRow == 7) wRookRMoved = true;
                            if (piece == -ROOK && startCol == 0 && startRow == 0) bRookLMoved = true;
                            if (piece == -ROOK && startCol == 7 && startRow == 0) bRookRMoved = true;

                            if (pieceType == PAWN && abs(row - startRow) == 2) enPassantTarget = (startRow + (row - startRow) / 2) * BOARD_SIZE + col;
                            else enPassantTarget = -1;

                            turn = -turn; 
                            if (!HasValidMoves(turn)) { if (IsKingInCheck(turn)) gameState = -turn; else gameState = 2; }

                            if (gameState != 0 && !endSoundPlayed) { PlaySound((gameState == 1 || gameState == -1) ? sndCheckmate : sndEnd); endSoundPlayed = true; } 
                            else if (gameState == 0) PlaySound(IsKingInCheck(turn) ? sndCheck : (isCastle ? sndCastle : (isCapture ? sndCapture : sndMove)));
                        }
                        selectedSquare = -1; 
                    }
                } else {
                    // Click ra ngoài bàn cờ thì bỏ chọn
                    selectedSquare = -1;
                }
            }
            else if (gameState != 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                appState = 0; endSoundPlayed = false; 
            }

            BeginDrawing();
            // Nền phía sau bàn cờ (khi mở to cửa sổ sẽ thấy)
            ClearBackground((Color){40, 40, 45, 255}); 
            
            bool isCurrentKingInCheck = IsKingInCheck(turn);

            for (int row = 0; row < BOARD_SIZE; row++) {
                for (int col = 0; col < BOARD_SIZE; col++) {
                    bool isLightSquare = (row + col) % 2 == 0;
                    Color squareColor = isLightSquare ? lightSquare : darkSquare;
                    int piece = board[row * BOARD_SIZE + col];
                    
                    if (row * BOARD_SIZE + col == selectedSquare) squareColor = YELLOW;
                    else if (isCurrentKingInCheck && piece == (turn > 0 ? KING : -KING)) squareColor = RED;
                    
                    // Vẽ theo tọa độ động
                    int x = offsetX + col * tileSize; 
                    int y = offsetY + row * tileSize;
                    DrawRectangle(x, y, tileSize, tileSize, squareColor);

                    if (piece != EMPTY) {
                        int pieceType = abs(piece);
                        int texIndex = (piece > 0) ? pieceType : pieceType + 6;
                        if (pieceTextures[texIndex].id != 0) {
                            // Scale quân cờ chiếm 80% kích thước ô cờ hiện tại
                            float scale = (tileSize * 0.8f) / pieceTextures[texIndex].height; 
                            int nw = pieceTextures[texIndex].width * scale;
                            int nh = pieceTextures[texIndex].height * scale;
                            DrawTextureEx(pieceTextures[texIndex], (Vector2){x + (tileSize - nw) / 2, y + (tileSize - nh) / 2}, 0.0f, scale, WHITE);
                        } 
                    }
                }
            }

            // Hiển thị chữ "AI đang suy nghĩ" ở góc trên cùng bên trái để không che bàn cờ
            if (gameState == 0 && gameMode == 1 && turn == -1) {
                DrawText("Bot AI dang suy nghi...", 10, 10, 20, LIGHTGRAY);
            }

            if (gameState != 0) {
                DrawRectangle(0, 0, screenW, screenH, (Color){ 0, 0, 0, 150 });
                const char* winnerText = ""; Color textColor = WHITE;
                if (gameState == 1) winnerText = "TRANG THANG! (Chieu Het)"; 
                else if (gameState == -1) winnerText = "DEN THANG! (Chieu Het)"; 
                else if (gameState == 2) { winnerText = "HOA CO! (Bi Nuoc)"; textColor = LIGHTGRAY; }

                int textWidth = MeasureText(winnerText, 50);
                DrawText(winnerText, screenW / 2 - textWidth / 2, screenH / 2 - 50, 50, textColor);
                Color blinkColor = (Color){200, 200, 200, (unsigned char)(150 + sin(time*5)*100)};
                DrawText("Click de quay ve Menu", screenW / 2 - MeasureText("Click de quay ve Menu", 25)/2, screenH / 2 + 30, 25, blinkColor);
            }
            EndDrawing();
        }
    }

    StopMusicStream(bgMusic);
    UnloadMusicStream(bgMusic);
    UnloadSound(sndMove); UnloadSound(sndCapture); UnloadSound(sndCheck);
    UnloadSound(sndCastle); UnloadSound(sndCheckmate); UnloadSound(sndEnd);
    if (menuBg.id != 0) UnloadTexture(menuBg);
    CloseAudioDevice(); 
    for (int i = 1; i <= 12; i++) if (pieceTextures[i].id != 0) UnloadTexture(pieceTextures[i]);
    CloseWindow();
    return 0;
}