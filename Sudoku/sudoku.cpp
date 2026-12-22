#include "sudoku.h"
#include <algorithm>
#include <QVBoxLayout>
#include <QStringList>
#include <QFrame>

Sudoku::Sudoku() : rng(std::random_device{}())
{
}

void Sudoku::initializeGame()
{
    for(int i = 0; i < 9; i++){
        for(int j = 0; j < 9; j++){
            board[i][j] = 0;
            fixedCells[i][j] = false;
        }
    }
}

bool Sudoku::isValidMove(int row, int col, int number)
{   
    //verification of the arguments
    if(row < 0 || row > 8 || col < 0 || col > 8 || number > 9 || number < 1){
        return false;
    }
    //check if empty
    if(!isEmpty(row,col))return false;

    //rows
    int count = 0;
    for(int i = 0; i < 9; i++){
        if(board[row][i] == number) count++; 
    }
    if(count > 0)return false;

    //cols
    count = 0;
    for(int i = 0; i < 9 ;i++){
        if(board[i][col] == number) count++;
    }
    if(count > 0)return false;

    //box
    count = 0;
    int rowCopy = row - row%3;
    int colCopy = col - col%3;
    for(int i = 0; i < 3; i++){
        for(int j = 0; j < 3; j++){
            if(board[rowCopy+i][colCopy+j] == number)count++;
        }
    }
    if(count > 0)return false;

    return true;
}

bool Sudoku::isBoardComplete()
{
    for(int i = 0; i < 9; i++){
        for(int j = 0; j < 9; j++){
            if(isEmpty(i,j))return false;
        }
    }
    return true;
}

bool Sudoku::isEmpty(int row, int col){
    if(board[row][col] == 0)return true;
    return false;
}

bool Sudoku::solveSudoku()
{
    if(isBoardComplete())return true;
    int emptyRow = 0;
    int emptyCol = 0;
    bool isFound = false;
    for(int i = 0; i < 9; i++){
        for(int j = 0; j < 9; j++){
            if(isEmpty(i,j)){
                emptyRow = i;
                emptyCol = j;
                isFound = true;
                break;
            }
        }
        if(isFound)break;
    }

    int numbers[9] = {1,2,3,4,5,6,7,8,9};
    std::shuffle(numbers,numbers+9,rng);
    for(int k = 0; k < 9; k++){
        int number = numbers[k];
        if(isValidMove(emptyRow,emptyCol,number)){
            board[emptyRow][emptyCol] = number;
            if(!solveSudoku()){board[emptyRow][emptyCol] = 0;}
            else return true;
        }
    }
    return false;
}

bool Sudoku::isFixedCell(int row, int col)
{
    if(row > 8 || row < 0 || col > 8 || col < 0){
        return false;
    }
    return fixedCells[row][col];
}

bool Sudoku::setCellValue(int row, int col, int number)
{
    if(row > 8 || row < 0 || col > 8 || col < 0 || number > 9 || number < 1){
        return false;
    }
    if(isFixedCell(row,col)) return false;
    if(!isValidMove(row,col,number))return false;
    if(solution[row][col] != number) return false;

    board[row][col] = number;

    return true;
}

bool Sudoku::eraseCell(int row, int col)
{
    if(row > 8 || row < 0 || col > 8 || col < 0 ){
        return false;
    }

    if(isFixedCell(row,col))return false;

    board[row][col] = 0;
    return true;
    
}

int Sudoku::getCellValue(int row, int col)
{
    if(row > 8 || row < 0 || col > 8 || col < 0 ){
        return -1;
    }
    return board[row][col];

}

int Sudoku::getMistakes()
{
    return mistakes;
}

void Sudoku::setMistakes(){
    mistakes++;
    return;
}

void Sudoku::generateNewGame(int difficulty)
{
    initializeGame();
    mistakes = 0;
    if( !solveSudoku())return;
    for(int i = 0; i < 9; i++){
        for(int j = 0; j < 9; j++){
            solution[i][j] = board[i][j];
        }
    }
    int emptyCells = 0;
    if(difficulty == 0){
        //easy
        emptyCells = 35;
    }else if(difficulty == 1){
        //medium
        emptyCells = 45;
    }else if(difficulty == 2){
        //hard
        emptyCells = 50;
    }else if(difficulty == 3){
        //expert
        emptyCells = 55;
    }

    std::uniform_int_distribution<int> distribution(0, 8);
    int index = 0;
    while(index < emptyCells){
        int row = distribution(rng);
        int col = distribution(rng);
        if(board[row][col] == 0) continue;

        int previusValue = board[row][col];
        board[row][col] = 0;
        int solutions = countSolutions();
        if(solutions == 1){
            index++;    
            continue;
        }
        else board[row][col] = previusValue;
    }
    for(int i = 0; i < 9; i++){
        for(int j = 0; j < 9; j++){
            if(board[i][j] != 0){
                fixedCells[i][j] = true;
            }
        }
    }
}

int Sudoku::countSolutions(){
    int copyBoard[9][9];
    for(int i = 0; i < 9; i++){
        for(int j = 0; j < 9; j++){
            copyBoard[i][j] = board[i][j];
        }
    }
    int solutionCount = 0;
    countSolutionsRecursive(solutionCount);
    for(int i = 0; i < 9; i++){
        for(int j = 0; j < 9; j++){
            board[i][j] = copyBoard[i][j];
        }
    }
    return solutionCount;
}

void Sudoku::countSolutionsRecursive(int &count){
    if(count >= 2)return;
    if(isBoardComplete()){
        count++;
        return;
    }
    int emptyRow = 0;
    int emptyCol = 0;
    bool isFound = false;
    for(int i = 0; i < 9; i++){
        for(int j = 0; j < 9;j++){
            if(isEmpty(i,j)){
                emptyRow = i;
                emptyCol = j;
                isFound = true;
                break;
            }
        }
        if(isFound)break;
    }
    int numbers[9] = {1,2,3,4,5,6,7,8,9};
    for(int i = 0; i < 9; i++){
        int number = numbers[i];
        if(isValidMove(emptyRow,emptyCol,number)){
            board[emptyRow][emptyCol] = number;
            countSolutionsRecursive(count);
            board[emptyRow][emptyCol] = 0;
        }
    }

}
bool Sudoku::isBoardSolved()
{
    for(int i = 0; i < 9; i++)
    {
        for(int j = 0; j < 9; j++)
        {
            if(board[i][j] != solution[i][j])
            {
                return false;
            }
        }
    }

    return true;
}

bool Sudoku::revealCell(int row, int col)
{
    if(row > 8 || row < 0 || col > 8 || col < 0){
        return false;
    }

    if(!isFixedCell(row,col)){
        if(isEmpty(row,col)){
            board[row][col] = solution[row][col];
            fixedCells[row][col] = true;
            return true;
        }else{
            return false;
        }
    }else{
        return false;
    }
}
