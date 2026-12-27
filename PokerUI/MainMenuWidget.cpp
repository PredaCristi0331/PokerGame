
#include "MainMenuWidget.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QMessageBox>
#include <QFrame>
#include <QList>
#include <QIcon>
#include <QPixmap>
#include <QSize>
#include <QPainter>
#include <QPainterPath>

MainMenuWidget::MainMenuWidget(QWidget* parent)
    : QWidget(parent),
    nameInput(nullptr),
    difficultyInput(nullptr),
    selectedAvatarPreview(nullptr),
    selectedAvatar(0)
{
    setMinimumSize(900, 650);

    setStyleSheet(R"(
        QWidget {
            background-color: #064b2c;
            color: #f5e6b3;
            font-family: Georgia;
        }

        QLabel#title {
            color: #f6d675;
            font-size: 38px;
            font-weight: bold;
            padding: 12px;
        }

        QLabel#sectionTitle {
            color: #f6d675;
            font-size: 23px;
            font-weight: bold;
        }

        QFrame#panel {
            background-color: #073d26;
            border: 2px solid #c99b35;
            border-radius: 15px;
        }

        QLineEdit, QComboBox {
            background-color: #092d1e;
            color: white;
            border: 2px solid #c99b35;
            border-radius: 7px;
            padding: 9px;
            font-size: 16px;
        }

        QPushButton {
            background-color: #174d35;
            color: white;
            border: 2px solid #c99b35;
            border-radius: 10px;
            padding: 10px;
            font-size: 16px;
        }

        QPushButton:hover {
            background-color: #28734d;
        }

        QPushButton#avatar {
            font-size: 35px;
            min-width: 76px;
            min-height: 76px;
            max-width: 76px;
            max-height: 76px;
            border-radius: 38px;
        }

        QPushButton#startButton {
            background-color: #087d32;
            border: 3px solid #e7c45d;
            font-size: 22px;
            font-weight: bold;
            padding: 15px 35px;
        }

        QPushButton#exitButton {
            background-color: #a51f1f;
            border: 3px solid #e7c45d;
            font-size: 18px;
            padding: 15px 35px;
        }
    )");

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(18);
    mainLayout->setContentsMargins(35, 20, 35, 25);

    auto* title = new QLabel("POKER GAME");
    title->setObjectName("title");
    title->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(title);

    auto* contentLayout = new QHBoxLayout();
    contentLayout->setSpacing(18);

    auto* profilePanel = new QFrame();
    profilePanel->setObjectName("panel");

    auto* profileLayout = new QVBoxLayout(profilePanel);
    profileLayout->setContentsMargins(20, 20, 20, 20);
    profileLayout->setSpacing(15);

    auto* profileTitle = new QLabel("PLAYER PROFILE");
    profileTitle->setObjectName("sectionTitle");
    profileTitle->setAlignment(Qt::AlignCenter);

    profileLayout->addWidget(profileTitle);

    selectedAvatarPreview = new QLabel("😎");
    selectedAvatarPreview->setAlignment(Qt::AlignCenter);
    selectedAvatarPreview->setStyleSheet(
        "background-color: #092d1e;"
        "border: 3px solid #c99b35;"
        "border-radius: 90px;"
    );
    selectedAvatarPreview->setFixedSize(180, 180);

    auto* previewLayout = new QHBoxLayout();
    previewLayout->addStretch();
    previewLayout->addWidget(selectedAvatarPreview);
    previewLayout->addStretch();

    profileLayout->addLayout(previewLayout);

    auto* nameLabel = new QLabel("Player name:");
    profileLayout->addWidget(nameLabel);

    nameInput = new QLineEdit();
    nameInput->setPlaceholderText("Enter your name...");
    nameInput->setText("Player");
    profileLayout->addWidget(nameInput);

    auto* difficultyLabel = new QLabel("Difficulty:");
    profileLayout->addWidget(difficultyLabel);

    difficultyInput = new QComboBox();
    difficultyInput->addItem("Easy", 0);
    difficultyInput->addItem("Medium", 1);
    difficultyInput->addItem("Hard", 2);
    difficultyInput->setCurrentIndex(0);
    profileLayout->addWidget(difficultyInput);

    profileLayout->addStretch();

    auto* avatarPanel = new QFrame();
    avatarPanel->setObjectName("panel");

    auto* avatarLayout = new QVBoxLayout(avatarPanel);
    avatarLayout->setContentsMargins(20, 20, 20, 20);

    auto* avatarTitle = new QLabel("CHOOSE YOUR AVATAR");
    avatarTitle->setObjectName("sectionTitle");
    avatarTitle->setAlignment(Qt::AlignCenter);
    avatarLayout->addWidget(avatarTitle);

    avatarPaths = {
    ":/avatars/avatar_01.png",
    ":/avatars/avatar_02.png",
    ":/avatars/avatar_03.png",
    ":/avatars/avatar_04.png",
    ":/avatars/avatar_05.png",
    ":/avatars/avatar_06.png",
    ":/avatars/avatar_07.png",
    ":/avatars/avatar_08.png",
    ":/avatars/avatar_09.png",
    ":/avatars/avatar_10.png"
    };

    avatarFallbacks = {
        "😎", "👩", "🐼", "🦁", "🧙",
        "💀", "🤠", "🐱", "👨‍🚀", "👽"
    };

    auto* avatarGrid = new QGridLayout();
    avatarGrid->setSpacing(12);

    for (int i = 0; i < avatarPaths.size(); ++i)
    {
        auto* button = new QPushButton();

        QPixmap avatar(avatarPaths[i]);

        if (!avatar.isNull())
        {
            button->setIcon(QIcon(
                avatar.scaled(76, 76,
                    Qt::KeepAspectRatio,
                    Qt::SmoothTransformation)
            ));

            button->setIconSize(QSize(68, 68));
        }
        else
        {
            button->setText(avatarFallbacks[i]);
        }
        button->setObjectName("avatar");
        button->setCheckable(true);

        connect(button, &QPushButton::clicked, this,
            [this, i]() {
                selectAvatar(i);
            });

        avatarButtons.append(button);
        avatarGrid->addWidget(button, i / 5, i % 5);
    }

    avatarLayout->addStretch();
    avatarLayout->addLayout(avatarGrid);
    avatarLayout->addStretch();

    contentLayout->addWidget(profilePanel, 1);
    contentLayout->addWidget(avatarPanel, 2);

    mainLayout->addLayout(contentLayout, 1);

    auto* buttonsLayout = new QHBoxLayout();
    buttonsLayout->addStretch();

    auto* startButton = new QPushButton("▶  START GAME");
    startButton->setObjectName("startButton");
    startButton->setCursor(Qt::PointingHandCursor);

    auto* exitButton = new QPushButton("EXIT");
    exitButton->setObjectName("exitButton");
    exitButton->setCursor(Qt::PointingHandCursor);

    buttonsLayout->addWidget(startButton);
    buttonsLayout->addWidget(exitButton);
    buttonsLayout->addStretch();

    mainLayout->addLayout(buttonsLayout);

    connect(startButton, &QPushButton::clicked,
        this, &MainMenuWidget::startGame);

    connect(exitButton, &QPushButton::clicked,
        this, [this]() {
            window()->close();
        });

    selectAvatar(0);
}


void MainMenuWidget::selectAvatar(int index)
{
    if (index < 0 ||
        index >= avatarButtons.size() ||
        index >= avatarPaths.size() ||
        index >= avatarFallbacks.size())
    {
        return;
    }

    selectedAvatar = index;

    QPixmap avatar(avatarPaths[index]);

    if (!avatar.isNull())
    {
        QPixmap squareAvatar = avatar.scaled(
            160, 160,
            Qt::KeepAspectRatioByExpanding,
            Qt::SmoothTransformation
        );

        int x = (squareAvatar.width() - 160) / 2;
        int y = (squareAvatar.height() - 160) / 2;

        squareAvatar = squareAvatar.copy(x, y, 160, 160);

        QPixmap circularAvatar(160, 160);
        circularAvatar.fill(Qt::transparent);

        QPainter painter(&circularAvatar);
        painter.setRenderHint(QPainter::Antialiasing);

        QPainterPath path;
        path.addEllipse(0, 0, 160, 160);

        painter.setClipPath(path);
        painter.drawPixmap(0, 0, squareAvatar);

        selectedAvatarPreview->setPixmap(circularAvatar);
        selectedAvatarPreview->setText("");
    }
    else
    {
        selectedAvatarPreview->setPixmap(QPixmap());
        selectedAvatarPreview->setText(avatarFallbacks[index]);
    }

    updateAvatarSelection();
}


void MainMenuWidget::updateAvatarSelection()
{
    for (int i = 0; i < avatarButtons.size(); ++i)
    {
        const bool selected = (i == selectedAvatar);

        avatarButtons[i]->setChecked(selected);

        avatarButtons[i]->setStyleSheet(selected
            ? "border: 4px solid #ffe36b; background-color: #286b42;"
            : "border: 2px solid #c99b35;");
    }
}

void MainMenuWidget::startGame()
{
    QString playerName = nameInput->text().trimmed();

    if (playerName.isEmpty())
    {
        QMessageBox::warning(
            this,
            "Player name",
            "Please enter your player name."
        );
        return;
    }

    emit startGameRequested(
        playerName,
        selectedAvatar,
        difficultyInput->currentIndex()
    );
}
