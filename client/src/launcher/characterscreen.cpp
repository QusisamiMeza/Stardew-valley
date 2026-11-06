#include "characterscreen.h"

#include <QPainter>

#include "ui_characterscreen.h"

namespace {
constexpr int kHatCount = 122;
constexpr int kHairCount = 63;
constexpr int kShirtCount = 128;
constexpr int kPantsCount = 16;

constexpr int kCanvasWidth = 20;
constexpr int kCanvasHeight = 36;
constexpr QPoint kBody(2, 4);
constexpr int kScale = 8;
}  // namespace

CharacterScreen::CharacterScreen(QWidget* parent):
        QWidget(parent),
        ui(new Ui::CharacterScreen),
        baseSheet(":/images/farmer_base.png"),
        hatSheet(":/images/hats.png"),
        hairSheet(":/images/hairstyles.png"),
        shirtSheet(":/images/shirts.png"),
        pantsSheet(":/images/pants.png") {
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground, true);

    connect(ui->backButton, &QPushButton::clicked, this, &CharacterScreen::backRequested);
    connect(ui->playButton, &QPushButton::clicked, this, &CharacterScreen::onPlayClicked);
    connect(ui->nameInput, &QLineEdit::textChanged, ui->errorLabel, &QLabel::clear);

    connect(ui->prevHatButton, &QPushButton::clicked, this,
            [this]() { cycle(hatIndex, -1, kHatCount + 1); });
    connect(ui->nextHatButton, &QPushButton::clicked, this,
            [this]() { cycle(hatIndex, 1, kHatCount + 1); });
    connect(ui->prevHairButton, &QPushButton::clicked, this,
            [this]() { cycle(hairIndex, -1, kHairCount); });
    connect(ui->nextHairButton, &QPushButton::clicked, this,
            [this]() { cycle(hairIndex, 1, kHairCount); });
    connect(ui->prevShirtButton, &QPushButton::clicked, this,
            [this]() { cycle(shirtIndex, -1, kShirtCount); });
    connect(ui->nextShirtButton, &QPushButton::clicked, this,
            [this]() { cycle(shirtIndex, 1, kShirtCount); });
    connect(ui->prevPantsButton, &QPushButton::clicked, this,
            [this]() { cycle(pantsIndex, -1, kPantsCount); });
    connect(ui->nextPantsButton, &QPushButton::clicked, this,
            [this]() { cycle(pantsIndex, 1, kPantsCount); });

    updatePreview();
}

CharacterScreen::~CharacterScreen() { delete ui; }

void CharacterScreen::showError(const QString& message) { ui->errorLabel->setText(message); }

void CharacterScreen::cycle(int& index, int step, int count) {
    index = (index + step + count) % count;
    updatePreview();
}

void CharacterScreen::updatePreview() {
    QPixmap canvas(kCanvasWidth, kCanvasHeight);
    canvas.fill(Qt::transparent);

    QPainter painter(&canvas);
    painter.drawPixmap(kBody, baseSheet, QRect(0, 672, 16, 32));
    painter.drawPixmap(kBody, pantsSheet,
                       QRect((pantsIndex % 10) * 192, (pantsIndex / 10) * 688, 16, 32));
    painter.drawPixmap(kBody + QPoint(4, 16), shirtSheet,
                       QRect((shirtIndex % 16) * 8, (shirtIndex / 16) * 32, 8, 8));
    painter.drawPixmap(kBody, baseSheet, QRect(96, 672, 16, 32));  // brazos
    painter.drawPixmap(kBody + QPoint(0, 1), hairSheet,
                       QRect((hairIndex % 16) * 16, (hairIndex / 16) * 96, 16, 32));
    if (hatIndex > 0) {
        const int hat = hatIndex - 1;
        painter.drawPixmap(kBody + QPoint(-2, -4), hatSheet,
                           QRect((hat % 12) * 20, (hat / 12) * 80, 20, 20));
    }
    painter.end();

    ui->characterPreview->setPixmap(
            canvas.scaled(canvas.size() * kScale, Qt::KeepAspectRatio, Qt::FastTransformation));
}

void CharacterScreen::onPlayClicked() {
    const QString name = ui->nameInput->text().trimmed();
    if (name.isEmpty()) {
        showError("Enter a name");
        return;
    }
    // cppcheck-suppress shadowFunction
    Q_EMIT characterConfigured(name, hatIndex, hairIndex, shirtIndex, pantsIndex);
}
