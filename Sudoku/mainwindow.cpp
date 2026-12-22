#include "mainwindow.h"

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDialog>
#include <QTableWidget>
#include <QHeaderView>
#include <QFrame>
#include <QFont>
#include <QColor>
#include <QBrush>
#include <QPainter>
#include <QLinearGradient>
#include <QRadialGradient>
#include <QGraphicsDropShadowEffect>

// ============================================================
//  "Soft Aurora" design helpers (visual only, no game logic)
//
//  Palette
//    ink          #2D2A6E   main text
//    indigo       #4B3FD1   titles
//    violet       #6C5CE7   accent / user numbers
//    pink         #FF7EB6   accent gradient end
//    line         #DCD6F7   thin grid lines, borders
//    soft         #F3F0FF   fixed cells, hover
// ============================================================
namespace
{

// Pastel gradient background with soft glowing "aurora" blobs.
class AuroraBackground : public QWidget
{
public:
    explicit AuroraBackground(QWidget *parent = nullptr) : QWidget(parent) {}

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        const QRectF r = rect();

        QLinearGradient base(r.topLeft(), r.bottomRight());
        base.setColorAt(0.0, QColor("#E9E3FF"));
        base.setColorAt(0.5, QColor("#FFE7F3"));
        base.setColorAt(1.0, QColor("#DAF0FF"));
        p.fillRect(r, base);

        auto blob = [&p](const QPointF &center, qreal radius, QColor color)
        {
            QRadialGradient g(center, radius);
            color.setAlpha(150);
            g.setColorAt(0.0, color);
            color.setAlpha(0);
            g.setColorAt(1.0, color);
            p.setPen(Qt::NoPen);
            p.setBrush(g);
            p.drawEllipse(center, radius, radius);
        };

        blob(QPointF(r.width() * 0.12, r.height() * 0.08), r.width() * 0.60, QColor("#B9A8FF"));
        blob(QPointF(r.width() * 0.98, r.height() * 0.28), r.width() * 0.50, QColor("#FFB3D9"));
        blob(QPointF(r.width() * 0.18, r.height() * 0.96), r.width() * 0.60, QColor("#9ED8FF"));
        blob(QPointF(r.width() * 0.90, r.height() * 0.92), r.width() * 0.45, QColor("#CDB9FF"));
    }
};

void addShadow(QWidget *widget, int blur, int yOffset, const QColor &color)
{
    QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect(widget);
    shadow->setBlurRadius(blur);
    shadow->setOffset(0, yOffset);
    shadow->setColor(color);
    widget->setGraphicsEffect(shadow);
}

void spaceLetters(QLabel *label, qreal spacing)
{
    QFont f = label->font();
    f.setLetterSpacing(QFont::AbsoluteSpacing, spacing);
    label->setFont(f);
}

// Filled gradient button (primary actions / selected option)
QString primaryButtonStyle(int fontPx, int radius)
{
    return QString(
        "QPushButton {"
        "font-size: %1px;"
        "font-weight: bold;"
        "color: white;"
        "border: none;"
        "border-radius: %2px;"
        "background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #7C6CF0, stop:1 #FF7EB6);"
        "}"
        "QPushButton:hover {"
        "background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #6A59EA, stop:1 #FF69AB);"
        "}"
        "QPushButton:pressed {"
        "background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #5848D6, stop:1 #F0559A);"
        "padding-top: 2px;"
        "}"
    ).arg(fontPx).arg(radius);
}

// White button with a soft border (secondary actions / unselected option)
QString secondaryButtonStyle(int fontPx, int radius)
{
    return QString(
        "QPushButton {"
        "font-size: %1px;"
        "font-weight: bold;"
        "color: #4B3FD1;"
        "background-color: rgba(255, 255, 255, 235);"
        "border: 2px solid #DCD6F7;"
        "border-radius: %2px;"
        "}"
        "QPushButton:hover {"
        "background-color: #F3F0FF;"
        "border: 2px solid #B9AEFF;"
        "}"
        "QPushButton:pressed {"
        "background-color: #E7E1FF;"
        "padding-top: 2px;"
        "}"
    ).arg(fontPx).arg(radius);
}

QString optionButtonStyle(bool selected, int fontPx, int radius)
{
    return selected ? primaryButtonStyle(fontPx, radius)
                    : secondaryButtonStyle(fontPx, radius);
}

QString numberButtonStyle()
{
    return
        "QPushButton {"
        "font-size: 22px;"
        "font-weight: bold;"
        "background-color: white;"
        "color: #6C5CE7;"
        "border: 1px solid #DCD6F7;"
        "border-radius: 14px;"
        "}"
        "QPushButton:hover {"
        "background-color: #F3F0FF;"
        "border: 1px solid #B9AEFF;"
        "}"
        "QPushButton:pressed {"
        "background-color: #E7E1FF;"
        "}"
        "QPushButton:disabled {"
        "background-color: #DDF5E8;"
        "color: #2E9E6B;"
        "border: 1px solid #BDE8D0;"
        "}";
}

QString statPillStyle(const QString &color)
{
    return QString(
        "font-size: 16px;"
        "font-weight: bold;"
        "color: %1;"
        "background-color: rgba(255, 255, 255, 195);"
        "border: 1px solid rgba(255, 255, 255, 235);"
        "border-radius: 18px;"
        "padding: 8px 18px;"
    ).arg(color);
}

// Style of one Sudoku cell
QString cellStyle(int row, int col,
                  const QString &bg, const QString &hoverBg,
                  const QString &fg, bool wrong)
{
    const QString thin = "#DCD6F7";
    const QString thick = "#6C5CE7";

    QString decl = "font-size: 22px;";
    decl += "font-weight: bold;";
    decl += "background-color: " + bg + ";";
    decl += "color: " + fg + ";";

    // Thin lines between cells
    decl += "border: 1px solid " + thin + ";";

    // Thick borders between 3x3 blocks
    if (col % 3 == 0)
        decl += "border-left: 2px solid " + thick + ";";

    if (row % 3 == 0)
        decl += "border-top: 2px solid " + thick + ";";

    if (col == 8)
        decl += "border-right: 2px solid " + thick + ";";

    if (row == 8)
        decl += "border-bottom: 2px solid " + thick + ";";

    // Rounded outer corners of the board
    if (row == 0 && col == 0) decl += "border-top-left-radius: 12px;";
    if (row == 0 && col == 8) decl += "border-top-right-radius: 12px;";
    if (row == 8 && col == 0) decl += "border-bottom-left-radius: 12px;";
    if (row == 8 && col == 8) decl += "border-bottom-right-radius: 12px;";

    // Wrong cell
    if (wrong)
    {
        decl += "border: 2px solid #FF5C7A;";
        decl += "color: #E5484D;";
    }

    return QString("QPushButton {%1} QPushButton:hover {background-color: %2;}")
        .arg(decl, hoverBg);
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    sudoku = new Sudoku();
    setWindowTitle("Sudoku");
    resize(700, 860);

    // Application font (first installed family is used)
    QFont appFont;
    appFont.setFamilies({"Poppins", "Segoe UI", "SF Pro Display", "Helvetica Neue", "Arial"});
    appFont.setPointSize(10);
    setFont(appFont);

    screens = new QStackedWidget(this);
    setCentralWidget(screens);

    createStartScreen();

    gameScreen = new AuroraBackground();
    QVBoxLayout *mainLayout = new QVBoxLayout(gameScreen);

    mainLayout->setAlignment(Qt::AlignCenter);
    mainLayout->setSpacing(16);
    mainLayout->setContentsMargins(24, 20, 24, 24);

    // Title
    QLabel *title = new QLabel("SUDOKU");
    title->setAlignment(Qt::AlignCenter);
    spaceLetters(title, 8);
    title->setStyleSheet(
        "font-size: 34px;"
        "font-weight: bold;"
        "color: #4B3FD1;"
        "background: transparent;"
    );

    mainLayout->addWidget(title);

    // Timer
    timerLabel = new QLabel("00:00");
    timerLabel->setAlignment(Qt::AlignCenter);
    timerLabel->setMinimumWidth(120);
    timerLabel->setStyleSheet(statPillStyle("#5B4FE0"));

    gameTimer = new QTimer(this);
    connect(gameTimer, &QTimer::timeout,
        this, &MainWindow::updateTimer);

    // Game statistics
    mistakesLabel = new QLabel("Mistakes: 0");
    hintsLabel = new QLabel("Hints: 0");

    mistakesLabel->setAlignment(Qt::AlignCenter);
    hintsLabel->setAlignment(Qt::AlignCenter);
    mistakesLabel->setMinimumWidth(140);
    hintsLabel->setMinimumWidth(120);
    mistakesLabel->setStyleSheet(statPillStyle("#E0527A"));
    hintsLabel->setStyleSheet(statPillStyle("#2E8BD8"));

    // Statistics layout
    QHBoxLayout *statsLayout = new QHBoxLayout();
    statsLayout->setSpacing(14);

    statsLayout->addStretch();
    statsLayout->addWidget(timerLabel);
    statsLayout->addWidget(mistakesLabel);
    statsLayout->addWidget(hintsLabel);
    statsLayout->addStretch();

    mainLayout->addLayout(statsLayout);

    // Sudoku board
    QGridLayout *gridLayout = new QGridLayout();
    gridLayout->setSpacing(0);
    gridLayout->setContentsMargins(0, 0, 0, 0);

    for (int row = 0; row < 9; row++)
    {
        for (int col = 0; col < 9; col++)
        {
            QPushButton *cell = new QPushButton("");

            cell->setFixedSize(52, 52);
            cell->setCursor(Qt::PointingHandCursor);
            cell->setStyleSheet(
                cellStyle(row, col, "#FFFFFF", "#F7F4FF", "#6C5CE7", false));

            cells[row][col] = cell;

            connect(cell, &QPushButton::clicked,
                this, &MainWindow::selectCell);
            gridLayout->addWidget(cell, row, col);
        }
    }

    QWidget *board = new QWidget();
    board->setFixedSize(468, 468);
    board->setLayout(gridLayout);

    // White rounded card behind the board
    QFrame *boardCard = new QFrame();
    boardCard->setObjectName("boardCard");
    boardCard->setStyleSheet(
        "QFrame#boardCard {"
        "background-color: white;"
        "border-radius: 26px;"
        "}"
    );
    QVBoxLayout *cardLayout = new QVBoxLayout(boardCard);
    cardLayout->setContentsMargins(14, 14, 14, 14);
    cardLayout->addWidget(board);
    addShadow(boardCard, 40, 12, QColor(108, 92, 231, 70));

    mainLayout->addWidget(boardCard, 0, Qt::AlignCenter);

    // Number buttons
    QHBoxLayout *numberLayout = new QHBoxLayout();

    for (int number = 1; number <= 9; number++)
    {
        numberButtons[number - 1] = new QPushButton(QString::number(number));

        QPushButton *button = numberButtons[number - 1];

        button->setFixedSize(48, 48);
        button->setCursor(Qt::PointingHandCursor);
        button->setStyleSheet(numberButtonStyle());

        numberLayout->addWidget(button);

        connect(button, &QPushButton::clicked, this, [this, number]()
        {
            insertNumber(number);
        });
    }


    numberLayout->setSpacing(8);
    numberLayout->setAlignment(Qt::AlignCenter);

    mainLayout->addLayout(numberLayout);

    // Control buttons
    QHBoxLayout *controlLayout = new QHBoxLayout();

    QPushButton *newGameButton = new QPushButton("New Game");
    QPushButton *eraseButton = new QPushButton("Erase");
    QPushButton *hintButton = new QPushButton("Hint");


    connect(newGameButton, &QPushButton::clicked, this, [this]()
    {
        selectedCell = nullptr;
        screens->setCurrentWidget(startScreen);
    });

    connect(eraseButton, &QPushButton::clicked,
        this, &MainWindow::eraseCell);

    connect(hintButton, &QPushButton::clicked,
        this, &MainWindow::showHint);



    controlLayout->addWidget(newGameButton);
    controlLayout->addWidget(eraseButton);
    controlLayout->addWidget(hintButton);

    controlLayout->setSpacing(14);
    controlLayout->setAlignment(Qt::AlignCenter);

    newGameButton->setFixedSize(156, 50);
    eraseButton->setFixedSize(156, 50);
    hintButton->setFixedSize(156, 50);

    newGameButton->setCursor(Qt::PointingHandCursor);
    eraseButton->setCursor(Qt::PointingHandCursor);
    hintButton->setCursor(Qt::PointingHandCursor);

    newGameButton->setStyleSheet(primaryButtonStyle(16, 16));
    eraseButton->setStyleSheet(secondaryButtonStyle(16, 16));
    hintButton->setStyleSheet(secondaryButtonStyle(16, 16));

    mainLayout->addLayout(controlLayout);

    // Start a new game when the application opens
    screens->addWidget(gameScreen);
    screens->setCurrentWidget(startScreen);
}

// Select a Sudoku cell

void MainWindow::selectCell()
{
    QPushButton *clickedCell = qobject_cast<QPushButton *>(sender());

    if (clickedCell == nullptr)
        return;

    selectedCell = clickedCell;
    selectedNumber = 0;

    for (int i = 0; i < 9; i++)
    {
        for (int j = 0; j < 9; j++)
        {
            if (selectedCell == cells[i][j])
            {
                selectedNumber = sudoku->getCellValue(i, j);
                break;
            }
        }
    }

    updateBoardUI();
}



// Insert a number into selected cell
void MainWindow::insertNumber(int number)
{
    if (gameOver) return;
    if (selectedCell == nullptr)
        return;
    for(int i = 0; i < 9; i++){
        for(int j = 0; j < 9; j++){
            if(selectedCell == cells[i][j]){
                if(!sudoku->isFixedCell(i,j) && sudoku->isEmpty(i,j)){
                    if(!sudoku->setCellValue(i,j,number)){
                        sudoku->setMistakes();
                        wrongCells[i][j] = true;
                        cells[i][j]->setText(QString::number(number));

                        int mistakes = sudoku->getMistakes();
                        mistakesLabel->setText("Mistakes: " + QString::number(mistakes));

                        updateBoardUI();
                        if (mistakes >= 3)
                        {
                            gameOver = true;
                            gameTimer->stop();
                            showGameOverDialog();
                        }
                    }else{
                        wrongCells[i][j] = false;

                        updateBoardUI();
                        updateNumberButtons();
                            if(sudoku->isBoardSolved()){
                                gameOver = true;
                                gameTimer->stop();
                                showVictoryDialog();
                            }
                    }
                }
                break;
            }
        }
    }

}

void MainWindow::startTimer()
{
    elapsedSeconds = 0;

    gameTimer->stop();

    timerLabel->setText("00:00");

    gameTimer->start(1000);
}

void MainWindow::updateTimer()
{
    elapsedSeconds++;

    int minutes = elapsedSeconds / 60;
    int seconds = elapsedSeconds % 60;

    QString time = QString("%1:%2")
                       .arg(minutes, 2, 10, QChar('0'))
                       .arg(seconds, 2, 10, QChar('0'));

    timerLabel->setText(time);
}


void MainWindow::newGame()
{
    gameOver = false;
    int difficulty = selectedDifficulty;
    selectedCell = nullptr;

    for (int i = 0; i < 9; i++){
        for (int j = 0; j < 9; j++)
        {
            wrongCells[i][j] = false;
        }
    }

    sudoku->generateNewGame(difficulty);

    updateBoardUI();
    updateNumberButtons();

    mistakesLabel->setText("Mistakes: 0");
    hintsRemaining = 3;
    hintsLabel->setText("Hints: 3");
    gameTimer->stop();
    timerLabel->setText("00:00");
    startTimer();


}

void MainWindow::eraseCell()
{
    if (selectedCell == nullptr) return;
    for(int i = 0; i < 9; i++){
        for(int j = 0; j < 9; j++){
            if(selectedCell == cells[i][j]){
                if(wrongCells[i][j]){
                    wrongCells[i][j] = false;
                    cells[i][j]->setText("");
                    updateBoardUI();
                }else{
                    if(!sudoku->isFixedCell(i,j)){
                        sudoku->eraseCell(i,j);
                        updateBoardUI();
                    }
                }
                updateNumberButtons();
                break;
            }
        }

    }

}

void MainWindow::updateBoardUI()
{
    for(int i = 0; i < 9; i++){
        for(int j = 0; j < 9; j++){
            if (!wrongCells[i][j]){
                int value = sudoku->getCellValue(i, j);

                if (value == 0)
                    cells[i][j]->setText("");
                else
                    cells[i][j]->setText(QString::number(value));
            }
            if(sudoku->isFixedCell(i,j)){
                cells[i][j]->setProperty("fixed",true);
            }else{
                cells[i][j]->setProperty("fixed",false);
                }

            // Styling
            QString bg;
            QString hoverBg;
            QString fg;

            if (sudoku->isFixedCell(i, j))
            {
                // Fixed cells
                bg = "#F3F0FF";
                hoverBg = "#EAE4FF";
                fg = "#2D2A6E";
            }
            else
            {
                // Cells filled in by the player
                bg = "#FFFFFF";
                hoverBg = "#F7F4FF";
                fg = "#6C5CE7";
            }

            // Wrong cell
            if (wrongCells[i][j])
            {
                bg = "#FFE9EE";
                hoverBg = "#FFDDE5";
            }

            // Same number as the selected one
            if (selectedNumber != 0 &&
                sudoku->getCellValue(i, j) == selectedNumber)
            {
                bg = "#E3D9FF";
                hoverBg = bg;
            }

            // Selected cell
            if (selectedCell == cells[i][j]) {
                bg = "#BFD8FF";
                hoverBg = bg;
            }

            cells[i][j]->setCursor(Qt::PointingHandCursor);
            cells[i][j]->setStyleSheet(
                cellStyle(i, j, bg, hoverBg, fg, wrongCells[i][j]));
        }
    }

}

void MainWindow::updateNumberButtons()
{
    for(int number = 1; number <= 9; number++)
    {
        int count = 0;

        for(int i = 0; i < 9; i++)
        {
            for(int j = 0; j < 9; j++)
            {
                if(sudoku->getCellValue(i, j) == number)
                {
                    count++;
                }
            }
        }

        if(count == 9)
        {
            numberButtons[number - 1]->setText("✓");
            numberButtons[number - 1]->setEnabled(false);
        }
        else
        {
            numberButtons[number - 1]->setText(QString::number(number));
            numberButtons[number - 1]->setEnabled(true);
        }
    }
}
// void MainWindow::showMessage(const QString &message)
// {
// }

// void MainWindow::changeDifficulty(int index)
// {
// }

void MainWindow::showHint()
{
    if(hintsRemaining <= 0) return;
    if(gameOver) return;
    if(selectedCell == nullptr) return;
     for(int i = 0; i < 9; i++){
        for(int j = 0; j < 9; j++){
            if(selectedCell == cells[i][j]){
                if(sudoku->revealCell(i,j)){
                    wrongCells[i][j] = false;
                    hintsRemaining--;
                    hintsLabel->setText("Hints: " + QString::number(hintsRemaining));
                    updateBoardUI();
                    updateNumberButtons();
                    if(sudoku->isBoardSolved()){
                        gameOver = true;
                        gameTimer->stop();
                        showVictoryDialog();
                    }
                }
                return;
            }
        }
     }

}

void MainWindow::createStartScreen()
{
    startScreen = new AuroraBackground();

    QVBoxLayout *layout = new QVBoxLayout(startScreen);
    layout->setContentsMargins(40, 30, 40, 30);
    layout->setSpacing(18);

    QLabel *title = new QLabel("SUDOKU");
    title->setAlignment(Qt::AlignCenter);
    spaceLetters(title, 12);
    title->setStyleSheet(
        "font-size: 54px;"
        "font-weight: bold;"
        "color: #4B3FD1;"
        "background: transparent;"
    );

    QLabel *subtitle = new QLabel("Choose your difficulty");
    subtitle->setAlignment(Qt::AlignCenter);
    subtitle->setStyleSheet(
        "font-size: 20px;"
        "font-weight: bold;"
        "color: #2D2A6E;"
        "background: transparent;"
    );

    layout->addStretch();
    layout->addWidget(title);

    // Card that holds the whole form
    QFrame *card = new QFrame();
    card->setObjectName("startCard");
    card->setFixedWidth(480);
    card->setStyleSheet(
        "QFrame#startCard {"
        "background-color: rgba(255, 255, 255, 228);"
        "border: 1px solid rgba(255, 255, 255, 240);"
        "border-radius: 30px;"
        "}"
    );
    QVBoxLayout *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(40, 32, 40, 32);
    cardLayout->setSpacing(12);
    addShadow(card, 50, 16, QColor(108, 92, 231, 55));

    // Player name input
    QLabel *subtitleName = new QLabel("Enter Your Name");
    subtitleName->setAlignment(Qt::AlignCenter);
    subtitleName->setStyleSheet(
        "font-size: 20px;"
        "font-weight: bold;"
        "color: #2D2A6E;"
        "background: transparent;"
    );

    nameInput = new QLineEdit();
    nameInput->setPlaceholderText("Enter your name");
    nameInput->setFixedWidth(400);
    nameInput->setFixedHeight(52);
    nameInput->setAlignment(Qt::AlignCenter);

    nameInput->setStyleSheet(
        "QLineEdit {"
        "font-size: 18px;"
        "color: #2D2A6E;"
        "padding: 8px 14px;"
        "border: 2px solid #DCD6F7;"
        "border-radius: 16px;"
        "background-color: white;"
        "selection-background-color: #C9BEFF;"
        "}"
        "QLineEdit:focus {"
        "border: 2px solid #7C6CF0;"
        "}"
    );
    cardLayout->addWidget(subtitleName);
    cardLayout->addWidget(nameInput, 0, Qt::AlignCenter);
    cardLayout->addSpacing(6);
    cardLayout->addWidget(subtitle);

    QStringList levels = {"Easy", "Medium", "Hard", "Expert"};

    for (int i = 0; i < 4; i++)
    {
        difficultyButtons[i] = new QPushButton(levels[i]);

        difficultyButtons[i]->setMinimumHeight(54);
        difficultyButtons[i]->setFixedWidth(400);
        difficultyButtons[i]->setCursor(Qt::PointingHandCursor);
        difficultyButtons[i]->setStyleSheet(optionButtonStyle(false, 20, 16));

        cardLayout->addWidget(difficultyButtons[i], 0, Qt::AlignCenter);

        connect(difficultyButtons[i], &QPushButton::clicked,
                this, [this, i]()
        {
            selectedDifficulty = i;

            for (int j = 0; j < 4; j++)
            {
                difficultyButtons[j]->setStyleSheet(
                    optionButtonStyle(j == selectedDifficulty, 20, 16));
            }
        });
    }

    // Show the default difficulty as selected
    difficultyButtons[selectedDifficulty]->setStyleSheet(
        optionButtonStyle(true, 20, 16));

    cardLayout->addSpacing(8);

    startButton = new QPushButton("START GAME");

    startButton->setMinimumHeight(62);
    startButton->setFixedWidth(400);
    startButton->setCursor(Qt::PointingHandCursor);
    startButton->setStyleSheet(primaryButtonStyle(22, 18));

    cardLayout->addWidget(startButton, 0, Qt::AlignCenter);
    QPushButton *historyButton = new QPushButton("SHOW HISTORY");

    historyButton->setMinimumHeight(54);
    historyButton->setFixedWidth(400);
    historyButton->setCursor(Qt::PointingHandCursor);

    historyButton->setStyleSheet(secondaryButtonStyle(18, 18));

    cardLayout->addWidget(historyButton, 0, Qt::AlignCenter);

    layout->addWidget(card, 0, Qt::AlignCenter);

    connect(historyButton, &QPushButton::clicked,
            this, &MainWindow::showHistoryDialog);
    layout->addStretch();

    connect(startButton, &QPushButton::clicked,
            this, &MainWindow::startGame);

    screens->addWidget(startScreen);
}

void MainWindow::startGame()
{
    playerName = nameInput->text().trimmed();

    if(playerName.isEmpty())
    {
        nameInput->setPlaceholderText("Please enter your name!");
        return;
    }

    screens->setCurrentWidget(gameScreen);
    newGame();
}
MainWindow::~MainWindow()
{
}

void MainWindow::showGameOverDialog()
{
    addHistoryEntry("Lost");
    // Create a dark overlay over the game screen
    QWidget *overlay = new QWidget(gameScreen);
    overlay->setObjectName("overlay");
    overlay->setStyleSheet(
        "QWidget#overlay {"
        "background-color: rgba(45, 42, 110, 130);"
        "}"
    );
    overlay->setGeometry(gameScreen->rect());
    overlay->show();
    overlay->raise();

    // Game Over panel
    QFrame *dialog = new QFrame(overlay);
    dialog->setObjectName("dialogCard");
    dialog->setFixedSize(400, 620);
    dialog->setStyleSheet(
        "QFrame#dialogCard {"
        "background-color: white;"
        "border-radius: 28px;"
        "}"
    );
    addShadow(dialog, 50, 16, QColor(20, 10, 80, 90));

    QVBoxLayout *layout = new QVBoxLayout(dialog);
    layout->setContentsMargins(32, 28, 32, 28);
    layout->setSpacing(12);

    // Game Over title
    QLabel *title = new QLabel("GAME OVER!");
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet(
        "font-size: 32px;"
        "font-weight: bold;"
        "color: #E0527A;"
        "border: none;"
        "background: transparent;"
    );
    layout->addWidget(title);

    // Mistakes information
    QLabel *mistakes = new QLabel("Mistakes: 3/3");
    mistakes->setAlignment(Qt::AlignCenter);
    mistakes->setStyleSheet(
        "font-size: 20px;"
        "color: #6B678F;"
        "border: none;"
        "background: transparent;"
    );
    layout->addWidget(mistakes);

    // Difficulty subtitle
    QLabel *subtitle = new QLabel("Choose your difficulty");
    subtitle->setAlignment(Qt::AlignCenter);
    subtitle->setStyleSheet(
        "font-size: 18px;"
        "font-weight: bold;"
        "color: #2D2A6E;"
        "border: none;"
        "background: transparent;"
    );
    layout->addWidget(subtitle);

    QStringList levels = {"Easy", "Medium", "Hard", "Expert"};

    gameOverSelectedDifficulty = selectedDifficulty;

    // Difficulty buttons
    for (int i = 0; i < 4; i++)
    {
        gameOverDifficultyButtons[i] = new QPushButton(levels[i]);
        gameOverDifficultyButtons[i]->setMinimumHeight(50);
        gameOverDifficultyButtons[i]->setCursor(Qt::PointingHandCursor);

        layout->addWidget(gameOverDifficultyButtons[i]);

        connect(gameOverDifficultyButtons[i],
                &QPushButton::clicked,
                overlay,
                [this, i, buttons = gameOverDifficultyButtons]()
        {
            gameOverSelectedDifficulty = i;

            for (int j = 0; j < 4; j++)
            {
                buttons[j]->setStyleSheet(
                    optionButtonStyle(j == gameOverSelectedDifficulty, 19, 14));
            }
        });
    }

    // Start New Game button
    QPushButton *startNewGameButton =
        new QPushButton("START NEW GAME");

    startNewGameButton->setMinimumHeight(56);
    startNewGameButton->setCursor(Qt::PointingHandCursor);
    startNewGameButton->setStyleSheet(primaryButtonStyle(20, 16));

    layout->addSpacing(10);
    layout->addWidget(startNewGameButton);
    QPushButton *homeButton = new QPushButton("GO TO HOME PAGE");

    homeButton->setFixedHeight(50);
    homeButton->setCursor(Qt::PointingHandCursor);

    homeButton->setStyleSheet(secondaryButtonStyle(18, 14));

    layout->addWidget(homeButton);

    // Highlight the previously selected difficulty
    for (int j = 0; j < 4; j++)
    {
        gameOverDifficultyButtons[j]->setStyleSheet(
            optionButtonStyle(j == gameOverSelectedDifficulty, 19, 14));
    }


    // Center the Game Over panel
    dialog->move(
        (overlay->width() - dialog->width()) / 2,
        (overlay->height() - dialog->height()) / 2
    );

    dialog->show();
    dialog->raise();

    // Start a new game
    connect(startNewGameButton,
            &QPushButton::clicked,
            this,
            [this, overlay]()
    {
        selectedDifficulty = gameOverSelectedDifficulty;

        overlay->deleteLater();

        newGame();
    });
    connect(homeButton, &QPushButton::clicked, this, [this, overlay]()
    {
        overlay->deleteLater();
        screens->setCurrentWidget(startScreen);
    });
}
void MainWindow::showVictoryDialog()
{
    addHistoryEntry("Won");
    // Create dark overlay
    QWidget *overlay = new QWidget(gameScreen);
    overlay->setObjectName("overlay");
    overlay->setStyleSheet(
        "QWidget#overlay {"
        "background-color: rgba(45, 42, 110, 130);"
        "}"
    );
    overlay->setGeometry(gameScreen->rect());
    overlay->show();
    overlay->raise();

    // Create the victory dialog
    QFrame *dialog = new QFrame(overlay);
    dialog->setObjectName("dialogCard");
    dialog->setFixedSize(400, 420);
    dialog->setStyleSheet(
        "QFrame#dialogCard {"
        "background-color: white;"
        "border-radius: 28px;"
        "}"
    );
    addShadow(dialog, 50, 16, QColor(20, 10, 80, 90));

    // Dialog layout
    QVBoxLayout *layout = new QVBoxLayout(dialog);
    layout->setContentsMargins(32, 32, 32, 32);
    layout->setSpacing(20);

    // Title
    QLabel *title = new QLabel("CONGRATULATIONS!");
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet(
        "font-size: 26px;"
        "font-weight: bold;"
        "color: #6C5CE7;"
        "background: transparent;"
    );
    layout->addWidget(title);

    // Player name and victory message
    QLabel *message = new QLabel(
        QString("%1!You did it!").arg(playerName)
    );
    message->setAlignment(Qt::AlignCenter);
    message->setWordWrap(true);
    message->setStyleSheet(
        "font-size: 22px;"
        "font-weight: bold;"
        "color: #2D2A6E;"
        "background: transparent;"
    );
    layout->addWidget(message);

    // Game time
    QLabel *timeLabel = new QLabel("Time: " + timerLabel->text());
    timeLabel->setAlignment(Qt::AlignCenter);
    timeLabel->setStyleSheet(
        "font-size: 18px;"
        "color: #6B678F;"
        "background: transparent;"
    );
    layout->addWidget(timeLabel);

    // Mistakes
    QLabel *mistakes = new QLabel(
        "Mistakes: " + QString::number(sudoku->getMistakes())
    );
    mistakes->setAlignment(Qt::AlignCenter);
    mistakes->setStyleSheet(
        "font-size: 18px;"
        "color: #6B678F;"
        "background: transparent;"
    );
    layout->addWidget(mistakes);

    layout->addStretch();

    // Home page button
    QPushButton *homeButton = new QPushButton("GO TO HOME PAGE");
    homeButton->setFixedHeight(54);
    homeButton->setCursor(Qt::PointingHandCursor);
    homeButton->setStyleSheet(primaryButtonStyle(17, 16));
    layout->addWidget(homeButton);

    // Center the dialog inside the overlay
    dialog->move(
        (overlay->width() - dialog->width()) / 2,
        (overlay->height() - dialog->height()) / 2
    );

    dialog->show();
    dialog->raise();

    // Return to the start screen
    connect(homeButton, &QPushButton::clicked, this, [this, overlay]() {
        overlay->deleteLater();
        screens->setCurrentWidget(startScreen);
    });
}
void MainWindow::showHistoryDialog()
{
    QDialog *dialog = new QDialog(startScreen);

    dialog->setWindowTitle("Game History");
    dialog->setFixedSize(700, 480);

    dialog->setStyleSheet(
        "QDialog {"
        "background: qlineargradient(x1:0, y1:0, x2:1, y2:1,"
        "stop:0 #E9E3FF, stop:0.5 #FFE7F3, stop:1 #DAF0FF);"
        "}"
    );

    QVBoxLayout *mainLayout = new QVBoxLayout(dialog);
    mainLayout->setContentsMargins(24, 20, 24, 24);
    mainLayout->setSpacing(14);

    // Top section: title and close button
    QHBoxLayout *topLayout = new QHBoxLayout();

    QLabel *title = new QLabel("GAME HISTORY");
    spaceLetters(title, 4);

    title->setStyleSheet(
        "font-size: 26px;"
        "font-weight: bold;"
        "color: #4B3FD1;"
        "background: transparent;"
    );

    QPushButton *closeButton = new QPushButton("×");

    closeButton->setFixedSize(38, 38);
    closeButton->setCursor(Qt::PointingHandCursor);
    closeButton->setStyleSheet(
        "QPushButton {"
        "font-size: 26px;"
        "font-weight: bold;"
        "color: #6C5CE7;"
        "background-color: rgba(255, 255, 255, 170);"
        "border: none;"
        "border-radius: 19px;"
        "}"
        "QPushButton:hover {"
        "background-color: white;"
        "color: #E0527A;"
        "}"
    );

    topLayout->addWidget(title);
    topLayout->addStretch();
    topLayout->addWidget(closeButton);

    mainLayout->addLayout(topLayout);

    // History table
    QTableWidget *table = new QTableWidget();

    table->setColumnCount(5);
    table->setHorizontalHeaderLabels(
        {"Name", "Difficulty", "Status", "Time", "Mistakes"}
    );

    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setAlternatingRowColors(true);
    table->setShowGrid(false);

    table->setStyleSheet(
        "QTableWidget {"
        "background-color: white;"
        "alternate-background-color: #F8F6FF;"
        "color: #2D2A6E;"
        "font-size: 15px;"
        "border: 1px solid #E4DEFA;"
        "selection-background-color: #E4DCFF;"
        "selection-color: #2D2A6E;"
        "}"
        "QHeaderView {"
        "background-color: #F1EDFF;"
        "border: none;"
        "}"
        "QHeaderView::section {"
        "background-color: #F1EDFF;"
        "color: #4B3FD1;"
        "font-size: 15px;"
        "font-weight: bold;"
        "padding: 10px 4px;"
        "border: none;"
        "}"
        "QTableCornerButton::section {"
        "background-color: #F1EDFF;"
        "border: none;"
        "}"
    );

    // Add saved history entries
    table->setRowCount(gameHistory.size());

    for (int i = 0; i < gameHistory.size(); i++){
        table->setItem(i, 0, new QTableWidgetItem(gameHistory[i].name));
        table->setItem(i, 1, new QTableWidgetItem(gameHistory[i].difficulty));

        QTableWidgetItem *statusItem = new QTableWidgetItem(gameHistory[i].status);
        statusItem->setForeground(QBrush(
            gameHistory[i].status == "Won" ? QColor("#2E9E6B") : QColor("#E0527A")));
        table->setItem(i, 2, statusItem);

        table->setItem(i, 3, new QTableWidgetItem(gameHistory[i].time));
        table->setItem(i, 4, new QTableWidgetItem(
            QString::number(gameHistory[i].mistakes)
        ));
    }

    mainLayout->addWidget(table);

    connect(closeButton, &QPushButton::clicked,
            dialog, &QDialog::close);

    dialog->exec();
}

void MainWindow::addHistoryEntry(const QString &status)
{
    GameHistoryEntry entry;

    entry.name = playerName;
    entry.difficulty = QStringList{"Easy", "Medium", "Hard", "Expert"}[selectedDifficulty];
    entry.status = status;
    entry.time = timerLabel->text();
    entry.mistakes = sudoku->getMistakes();

    gameHistory.append(entry);
}