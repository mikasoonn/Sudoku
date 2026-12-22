#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPushButton>
#include <QTimer>
#include <QLabel>
#include <QComboBox>
#include <QWidget>
#include <QStackedWidget>
#include <QDialog>
#include <QLineEdit>
#include <QVector>

#include "sudoku.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    struct GameHistoryEntry
    {
        QString name;
        QString status;
        QString difficulty;
        QString time;
        int mistakes;
    };

    QVector<GameHistoryEntry> gameHistory;

    // Sudoku object
    Sudoku *sudoku;

    // Board UI
    QPushButton *cells[9][9];
    QPushButton *numberButtons[9];
    QPushButton *selectedCell = nullptr;
    int selectedNumber = 0;
    bool wrongCells[9][9] = {};
    bool gameOver = false;

    // Timer
    QLabel *timerLabel;
    QTimer *gameTimer;
    int elapsedSeconds = 0;

    // Statistics
    QLabel *mistakesLabel;
    QLabel *hintsLabel;
    QLabel *scoreLabel;
    int hintsRemaining = 3;


    // Start screen
    QWidget *startScreen;
    QLineEdit *nameInput;
    QString playerName;
    QPushButton *difficultyButtons[4];
    int selectedDifficulty = 0;
    int gameOverSelectedDifficulty = 0;
    QPushButton *startButton;
    QWidget *gameScreen;
    QStackedWidget *screens;
    QPushButton *gameOverDifficultyButtons[4];




    void createStartScreen();
    void startGame();

    // UI functions
    void selectCell();
    void insertNumber(int number);
    void updateBoardUI();
    void showMessage(const QString &message);

    // Timer functions
    void startTimer();
    void updateTimer();

    // Game actions
    void newGame();
    void eraseCell();
    void showHint();
    void checkBoard();
    void changeDifficulty(int index);
    void showGameOverDialog();
    void showVictoryDialog();

    void updateNumberButtons();

    //history 
    void showHistoryDialog();
    void addHistoryEntry(const QString &status);
};

#endif // MAINWINDOW_H