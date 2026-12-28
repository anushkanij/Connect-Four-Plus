#include "cmpt_error.h"
#include <iostream>
#include <string>
#include <vector>
#include <ctime>

using namespace std;

enum class Piece
{
    Empty,
    P1,
    P2,
    P1Anvil,
    P2Anvil
};

struct GameState
{
    // 6 rows, 7 columns
    Piece board[6][7];
    // these are to track if P1 and P2 already used their anvil
    bool p1AnvilUsed = false;
    bool p2AnvilUsed = false;
    // and this is for playing against computer
    string p1Name, p2Name;
    bool vsAI = false;
    int turn = 1;
    int count = 0; //tracks the number of cells that are occupied

    // added this part with Gemini cuz board was not empty when you hit play again
    GameState()
    {
        for (int r = 0; r < 6; r++)
        {
            for (int c = 0; c < 7; c++)
            {
                board[r][c] = Piece::Empty;
            }
        }
        count = 0;
    }
};

// handles the logic for placing a piece on the board
// also returns true if the move was allowed and false if move was invalid
bool makeMove(GameState &state, int col, bool useAnvil)
{
    // basic bounds check, cant place a piece outside of the board
    if (col < 0 || col > 6)
    {
        return false;
    }
    if (state.board[0][col] != Piece::Empty)
    {
        return false;
    }

    // check if player actually has an anvil left
    if (useAnvil)
    {       
        if (state.turn == 1 && state.p1AnvilUsed)
        {
            return false;
        }
        if (state.turn == 2 && state.p2AnvilUsed)
        {
            return false;
        }

        for (int r = 0; r < 6; r++)
        {
            if (state.board[r][col] != Piece::Empty){
                state.count--;
            }
        }
    }

    // determine which piece to drop player one or player two
    Piece toDrop;
    if (state.turn == 1)
    {
        if (useAnvil)
        {
            toDrop = Piece::P1Anvil;
        }
        else
        {
            toDrop = Piece::P1;
        }
    }
    else
    {
        if (useAnvil)
        {
            toDrop = Piece::P2Anvil;
        }
        else
        {
            toDrop = Piece::P2;
        }
    }

    // Anvil Logic: clear column (gemini)
    if (useAnvil)
    {
        for (int r = 0; r < 6; r++)
            state.board[r][col] = Piece::Empty;
        state.board[5][col] = toDrop;
        // mark the anvil as used for the current player
        if (state.turn == 1)
            state.p1AnvilUsed = true;
        else
            state.p2AnvilUsed = true;
    }
    // piece falls until it hits the base or another piece (help from gemini)
    else
    {
        for (int r = 5; r >= 0; r--)
        {
            if (state.board[r][col] == Piece::Empty)
            {
                state.board[r][col] = toDrop;
                break;
            }
        }
    }
    state.count++;
    return true;
}

// checks if the cell belongs to the player (piece and anvil) (help from gemini)
bool isPlayerPiece(Piece cell, int player)
{
    if (player == 1)
    {
        return (cell == Piece::P1 || cell == Piece::P1Anvil);
    }
    else
    {
        return (cell == Piece::P2 || cell == Piece::P2Anvil);
    }
}

// must scan for any possible 4 in a row combination for player or computer to win
bool checkWin(const GameState &state, int player)
{
    for (int r = 0; r < 6; r++)
    {
        for (int c = 0; c < 7; c++)
        {
            // horiontal win
            if (c + 3 < 7 &&
                isPlayerPiece(state.board[r][c], player) &&
                isPlayerPiece(state.board[r][c + 1], player) &&
                isPlayerPiece(state.board[r][c + 2], player) &&
                isPlayerPiece(state.board[r][c + 3], player))
            {
                return true;
            }

            // vertical Win
            if (r + 3 < 6 &&
                isPlayerPiece(state.board[r][c], player) &&
                isPlayerPiece(state.board[r + 1][c], player) &&
                isPlayerPiece(state.board[r + 2][c], player) &&
                isPlayerPiece(state.board[r + 3][c], player))
            {
                return true;
            }

            // diagonal down
            if (r + 3 < 6 && c + 3 < 7 &&
                isPlayerPiece(state.board[r][c], player) &&
                isPlayerPiece(state.board[r + 1][c + 1], player) &&
                isPlayerPiece(state.board[r + 2][c + 2], player) &&
                isPlayerPiece(state.board[r + 3][c + 3], player))
            {
                return true;
            }

            // diagonal up
            if (r - 3 >= 0 && c + 3 < 7 &&
                isPlayerPiece(state.board[r][c], player) &&
                isPlayerPiece(state.board[r - 1][c + 1], player) &&
                isPlayerPiece(state.board[r - 2][c + 2], player) &&
                isPlayerPiece(state.board[r - 3][c + 3], player))
            {
                return true;
            }
        }
    }
    return false;
}

// after each move the board is updated and shown
void displayBoard(const GameState &state)
{
    cout << "\n  0   1   2   3   4   5   6\n";
    cout << "------------------------------\n";

    for (int r = 0; r < 6; r++)
    {
        cout << "|"; // start of the row
        for (int c = 0; c < 7; c++)
        {
            Piece p = state.board[r][c];

            if (p == Piece::Empty)
            {
                cout << "   ";
            }
            else if (p == Piece::P1)
            {
                cout << " X ";
            }
            else if (p == Piece::P2)
            {
                cout << " O ";
            }
            else if (p == Piece::P1Anvil || p == Piece::P2Anvil)
            {
                cout << "[A]"; // the visual representation of the anvil piece
            }
            cout << "|"; // divider between columns
        }
        cout << "\n------------------------------\n"; // divider between rows
    }
    cout << "Legend: X = P1, O = P2, [A] = Anvil\n";
}

// for the computer it must check if:
//  1.it can win with the next move
//  2.the player is about to win and can block them
//  3. if none of the above then pick a random valid column
int getComputerMove(GameState state)
{
    // computer decided if they can win with this move
    for (int c = 0; c < 7; c++)
    {
        GameState temp = state;
        if (makeMove(temp, c, false))
        {
            if (checkWin(temp, 2))
            {
                return c;
            }
        }
    }

    // does the computer need to block the player
    for (int c = 0; c < 7; c++)
    {
        GameState temp = state;

        temp.turn = 1;
        if (makeMove(temp, c, false))
        {
            if (checkWin(temp, 1))
            {
                return c;
            }
        }
    }

    // pick random legal column
    int col = rand() % 7;
    while (state.board[0][col] != Piece::Empty)
    {
        col = rand() % 7;
    }
    return col;
}

void playerMoves (int p1, int p2, GameState game){
    for (int i = 0; i < 6; i++){
        for (int j = 0; j < 7; j++){
            if (isPlayerPiece(game.board[i][j], 1)){
                p1++;
            }
            else if (isPlayerPiece(game.board[i][j], 2)){
                p2++;
            }
        }
    }
    cout << game.p1Name << " placed: " << p1 << " pieces | " << game.p2Name << " placed: " << p2 << " pieces\n";

}

int main()
{                   // gemini guided us through some of the "main" function as we were very lost
    srand(time(0)); // random
    string playAgain;

    
    do
    {
        //timer that tracks how long the game took 
        time_t gameStart = time(0);

        GameState game; // initialized via constructor

        //"title screen" with instructions
        cout << "============================================" << endl;
        cout << "         CONNECT FOUR (PLUS!)               " << endl;
        cout << "============================================" << endl;
        cout << endl;
        cout << "HOW TO PLAY:" << endl;
        cout << "  - Two players take turns dropping pieces" << endl;
        cout << "    into a 7-column, 6-row grid." << endl;
        cout << "  - A piece falls to the lowest available" << endl;
        cout << "    row in the chosen column." << endl;
        cout << "  - First player to connect 4 pieces in a" << endl;
        cout << "    row (horizontal, vertical, or diagonal)" << endl;
        cout << "    wins!" << endl;
        cout << "  - If the board fills up with no winner," << endl;
        cout << "    the game is a tie." << endl;
        cout << endl;
        cout << "THE ANVIL PIECE:" << endl;
        cout << "  - Each player gets one anvil per game." << endl;
        cout << "  - When dropped, it destroys ALL pieces" << endl;
        cout << "    in that column, then sits at the bottom" << endl;
        cout << "    as your piece." << endl;
        cout << "  - Cannot be dropped in a full column." << endl;
        cout << "  - Use it wisely -- it can turn the tide!" << endl;
        cout << endl;
        cout <<"THE TIMER:" <<endl;
        cout <<"  - The timer will be displayed once the game" <<endl;
        cout <<"    is over. This timer will track the duration" <<endl;
        cout <<"    of the game played" <<endl;
        cout <<endl;

        //prompt user to choose game type
        cout << "1. vs Human" << endl;
        cout << "2. vs Computer" << endl;
        cout << "Choice: ";
        int chooseGameType;

        //if the input in invalid, re-prompt user to input until they input a valid one
        while (!(cin >> chooseGameType) || (chooseGameType != 1 && chooseGameType != 2))
        {
            //clear the input
            cin.clear();
            char discard;
            //reset all characters in the input 
                //(i.e. if input = 98, reset 9 and 8 -- one character at a time)
            while (cin.get(discard) && discard != '\n');
            //prompt user to re-enter
            cout << "Invalid input! Try again: ";
        }
        game.vsAI = (chooseGameType == 2);

        // player name setup
        cout << "Enter Player 1 Name: ";
        cin >> game.p1Name;

        if (!game.vsAI) {
            cout << "Enter Player 2 Name: ";
            cin >> game.p2Name;
        }
        else {
            cout <<"Player 2 Name: Computer\n\n";
            game.p2Name = "Computer";
        }

        // randomly decide which player starts first
        game.turn = (rand() % 2) + 1;
        //display who is going first
        if (game.turn == 1)
        {
            cout << game.p1Name << " goes first!\n";
        }
        else
        {
            cout << game.p2Name << " goes first!\n";
        }

        bool gameOver = false;
        //while the game is running
        while (!gameOver)
        {
            displayBoard(game);

            int col;
            bool anvilChoice = false;

            //if it's the computer's move, make that move
            if (game.vsAI && game.turn == 2)
            {
                col = getComputerMove(game);
                cout << "Computer chooses column " << col << endl;
            }
            else
            {
                //if it's not the computer's move, let the correct player take their turn
                if (game.turn == 1)
                {
                    cout << game.p1Name << ", choose col (0-6): ";
                }
                else
                {
                    cout << game.p2Name << ", choose col (0-6): ";
                }

                //if the input in invalid, re-prompt user to input until they input a valid one
                while (!(cin >> col) || col > 6 || col < 0)
                {
                    //clear the input
                    cin.clear();
                    char discard;
                    //reset all characters in the input 
                        //(i.e. if input = 98, reset 9 and 8 -- one character at a time)
                    while (cin.get(discard) && discard != '\n');
                    //prompt user to re-enter
                    cout << "Invalid input! Try again: ";
                }

                // if the anvil has not been used, offer it 
                bool canAnvil;
                if (game.turn == 1) {
                    canAnvil = !game.p1AnvilUsed;
                } else {
                    canAnvil = !game.p2AnvilUsed;
                }

                if (canAnvil)
                {
                    cout << "Use Anvil? (1 = yes, 0 = no): ";
                    //if the input in invalid, re-prompt user to input until they input a valid one
                    while (!(cin >> anvilChoice) || (anvilChoice != 1 && anvilChoice != 0)){
                        //clear the input
                        cin.clear();
                        char discard;
                        //reset all characters in the input 
                            //(i.e. if input = 98, reset 9 and 8 -- one character at a time)
                        while (cin.get(discard) && discard != '\n');
                        //prompt user to re-enter
                        cout << "Invalid input! Try again: ";                    
                    }
                }
            }

            // execute the move, if the column is full or the move is invalid then repeat turn
            if (!makeMove(game, col, anvilChoice))
            {
                cout << "MOVE FAILED! Try again: \n";
                continue;
            }

            
            int p1Count = 0;
            int p2Count = 0;
            
            // check if the move get a win
                //if someoneone won
            if (checkWin(game, game.turn))
            {
                //print the final board
                displayBoard(game);

                //display who won the game
                if (game.turn == 1) {
                    cout << game.p1Name << " Wins!\n";
    
                } else {
                    cout << game.p2Name << " Wins!\n";

                }
                
                cout <<"GAME RECAP: \n";
                playerMoves(p1Count, p2Count, game);
                //calculate game duration and then end game
                    // weird syntax: subtracts start time from current time to get total seconds
                cout << "Game duration: " << (int)(time(0) - gameStart) << "s" <<endl;
                
                gameOver = true;
            } else if (game.count == 42) {
                displayBoard(game);
                cout <<"You tied! Game over." <<endl;
                
                cout <<"\nGAME RECAP: \n";
                playerMoves(p1Count, p2Count, game);
                
                //calculate game duration and then end game
                    // weird syntax: subtracts start time from current time to get total seconds
                cout << "Game duration: " << (int)(time(0) - gameStart) << "s" <<endl;
                
                gameOver = true; 
                //else, if there is no winner and there is no tie, keep playing
            } else {
                //switch player turns
                if (game.turn == 1) {
                    game.turn = 2;
                } else {
                    game.turn = 1;
                } 
            } 
        }

        // game over prompt
        cout << "Play again? (y/n): ";
        cin >> playAgain;
        //promt user to re-enter until entry is valid
        while (playAgain != "y" && playAgain != "Y" && playAgain != "N" && playAgain != "n")
        {
            cout << "Invalid input! Try again: ";
            cin >> playAgain;
        }

        //formatting
        cout << endl << endl;
    } while (playAgain == "y");

    return 0;
}