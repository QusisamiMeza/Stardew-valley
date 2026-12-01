#include "characterscreen.h"

#include "ui_characterscreen.h"

namespace {
constexpr int kHatCount = 122;
constexpr int kHairCount = 63;
constexpr int kShirtCount = 128;
constexpr int kPantsCount = 16;

constexpr int kScale = 8;
}  // namespace

CharacterScreen::CharacterScreen(QWidget* parent): QWidget(parent), ui(new Ui::CharacterScreen) {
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
    const PlayerAppearance look{static_cast<uint8_t>(hatIndex), static_cast<uint8_t>(hairIndex),
                                static_cast<uint8_t>(shirtIndex), static_cast<uint8_t>(pantsIndex)};
    const QPixmap canvas = portrait.render(look);
    ui->characterPreview->setPixmap(
            canvas.scaled(canvas.size() * kScale, Qt::KeepAspectRatio, Qt::FastTransformation));
}

void CharacterScreen::onPlayClicked() {
    const QString name = ui->nameInput->text().trimmed();
    if (name.isEmpty()) {
        showError("Ingresá un nombre");
        return;
    }
    // cppcheck-suppress shadowFunction
    Q_EMIT characterConfigured(name, hatIndex, hairIndex, shirtIndex, pantsIndex);
}
