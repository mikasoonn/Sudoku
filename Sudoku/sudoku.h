#ifndef SUDOKU_H
#define SUDOKU_H

#include <random>

class Sudoku
{
public:
    Sudoku();

    void initializeGame();

    bool isValidMove(int row, int col, int number);

    bool isBoardComplete();

    bool isBoardSolved();

    bool solveSudoku();
    
    bool isEmpty(int row, int col);

    bool isFixedCell(int row, int col);

    bool setCellValue(int row, int col, int number);

    bool eraseCell(int row, int col);

    int getCellValue(int row, int col);

    int getMistakes();

    void setMistakes();

    void generateNewGame(int difficulty);
    //difficulty values
    //0 - easy: empty cells-35
    //1 - medium: empty cells-45
    //2 - hard-empty cells-50
    //3 - expert-empty cells-55

    int countSolutions();

    void countSolutionsRecursive(int &count);

    bool revealCell(int row, int col);

private:
    std::mt19937 rng;
    int board[9][9];
    int solution[9][9];
    bool fixedCells[9][9];
    int mistakes = 0;
    int hints = 3;
    
};

#endif // SUDOKU_H