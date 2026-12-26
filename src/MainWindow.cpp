#include "MainWindow.h"
#include "TendiesArchive.h"
#include <QFileDialog>
#include <QFile>
#include <QDir>
#include <QSettings>
#include <QLineEdit>
#include <QMimeData>
#include <QDragEnterEvent>
#include <QUrl>
#include <QTextCursor>
#include <QTextDocument>
#include <QFileInfo>
#include <QDialog>
#include <QDialogButtonBox>
#include <QPlainTextEdit>
#include <QShortcut>
#include <QKeySequence>
#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>
#include <QPixmap>
#include <QTransform>
#include <QtMath>

namespace {
QPushButton* makeButton(const QString& text, const QString& objectName = {}) {
    auto* button = new QPushButton(text);
    button->setObjectName(objectName);
    button->setCursor(Qt::PointingHandCursor);
    button->setMinimumHeight(38);
    return button;
}

QImage cropImage(const QImage& source, const QSize& target, double zoom, int horizontal, int vertical) {
    if (source.isNull() || target.isEmpty()) return {};
    QImage fitted = source.scaled(target, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    const double safeZoom = qMax(1.0, zoom);
    const QSize zoomedSize(qMax(target.width(), qRound(fitted.width() * safeZoom)),
                           qMax(target.height(), qRound(fitted.height() * safeZoom)));
    if (fitted.size() != zoomedSize)
        fitted = fitted.scaled(zoomedSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);

    const int extraX = qMax(0, fitted.width() - target.width());
    const int extraY = qMax(0, fitted.height() - target.height());
    const double xAnchor = qBound(0.0, 0.5 + horizontal / 200.0, 1.0);
    const double yAnchor = qBound(0.0, 0.5 + vertical / 200.0, 1.0);
    const int cropX = qBound(0, qRound(extraX * xAnchor), extraX);
    const int cropY = qBound(0, qRound(extraY * yAnchor), extraY);
    return fitted.copy(cropX, cropY, target.width(), target.height());
}
}

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("PosterTendies");
    resize(1380, 860);
    setMinimumSize(1050, 680);
    buildUi();
    loadSettings();
    setAcceptDrops(true);
    connect(&motionTimer_, &QTimer::timeout, this, [this] {
        motionPhase_ = (motionPhase_ + 1) % 120;
        updatePreview();
    });
}

void MainWindow::buildUi() {
    setStyleSheet(R"(
        QMainWindow, QWidget { background: #101216; color: #eef0e9; }
        QFrame#TopBar, QFrame#Sidebar, QFrame#Inspector { background: #171a20; border: none; }
        QLabel#Brand { color: #e5f3c4; font-size: 17px; font-weight: 800; letter-spacing: 2px; }
        QLabel#Muted { color: #8d929c; font-size: 11px; }
        QLabel#Section { color: #9da38f; font-size: 10px; font-weight: 700; letter-spacing: 2px; }
        QPushButton { background: #242932; border: 1px solid #343b46; border-radius: 8px; padding: 8px 12px; color: #e9ecdf; text-align: left; }
        QPushButton:hover { background: #303943; border-color: #9dbb70; }
        QPushButton#Primary { background: #d9eea5; color: #171b12; border: none; font-weight: 800; text-align: center; }
        QPushButton#Primary:hover { background: #e8f7c4; }
        QPushButton#NavActive { background: #293323; color: #d9eea5; border: 1px solid #435238; }
        QFrame#Canvas { background: #1a1e25; border: 1px solid #303743; border-radius: 12px; }
        QLabel#Preview { background: #252a33; border: 3px solid #535b68; border-radius: 22px; }
        QSlider::groove:horizontal { height: 5px; background: #343b45; border-radius: 2px; }
        QSlider::handle:horizontal { background: #d9eea5; width: 14px; margin: -5px 0; border-radius: 7px; }
    )");

    auto* root = new QWidget(this);
    auto* outer = new QVBoxLayout(root);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    auto* top = new QFrame;
    top->setObjectName("TopBar");
    top->setFixedHeight(68);
    auto* topLayout = new QHBoxLayout(top);
    topLayout->setContentsMargins(22, 8, 22, 8);
    auto* brandBox = new QVBoxLayout;
    auto* brand = new QLabel("POSTER TENDIES");
    brand->setObjectName("Brand");
    auto* subtitle = new QLabel("C++ DESKTOP EDITION  ·  0.4.0");
    subtitle->setObjectName("Muted");
    brandBox->addWidget(brand);
    brandBox->addWidget(subtitle);
    topLayout->addLayout(brandBox);
    topLayout->addStretch();
    auto* exportAllButton = makeButton("Export all presets");
    exportAllButton->setFixedWidth(150);
    topLayout->addWidget(exportAllButton);
    auto* exportButton = makeButton("Export PNG", "Primary");
    exportButton->setFixedWidth(130);
    topLayout->addWidget(exportButton);

    auto* body = new QHBoxLayout;
    body->setSpacing(0);
    body->setContentsMargins(0, 0, 0, 0);

    auto* sidebar = new QFrame;
    sidebar->setObjectName("Sidebar");
    sidebar->setFixedWidth(205);
    auto* sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(14, 24, 14, 16);
    sideLayout->setSpacing(9);
    auto* workspaceTitle = new QLabel("WORKSPACE");
    workspaceTitle->setObjectName("Section");
    sideLayout->addWidget(workspaceTitle);
    auto* imageNav = makeButton("  Image Studio", "NavActive");
    auto* motionNav = makeButton("  Motion Studio");
    auto* builderNav = makeButton("  Tendies Builder");
    sideLayout->addWidget(imageNav);
    sideLayout->addWidget(motionNav);
    sideLayout->addWidget(builderNav);
    auto* divider = new QFrame;
    divider->setFrameShape(QFrame::HLine);
    divider->setStyleSheet("color:#343b45; margin-top:12px; margin-bottom:12px;");
    sideLayout->addWidget(divider);
    auto* projectTitle = new QLabel("PROJECT");
    projectTitle->setObjectName("Section");
    sideLayout->addWidget(projectTitle);
    auto* importButton = makeButton("＋  Import image");
    auto* openButton = makeButton("▧  Open .tendies");
    sideLayout->addWidget(importButton);
    sideLayout->addWidget(openButton);
    sideLayout->addStretch();
    auto* engineNote = new QLabel("LOCAL WORKSPACE\nProcessing stays on this PC.");
    engineNote->setObjectName("Muted");
    engineNote->setWordWrap(true);
    sideLayout->addWidget(engineNote);

    auto* center = new QWidget;
    auto* centerLayout = new QVBoxLayout(center);
    centerLayout->setContentsMargins(26, 24, 26, 12);
    centerLayout->setSpacing(16);
    auto* heading = new QHBoxLayout;
    auto* headingText = new QVBoxLayout;
    auto* eyebrow = new QLabel("CREATIVE WORKSPACE");
    eyebrow->setObjectName("Section");
    auto* title = new QLabel("Image Studio");
    title->setStyleSheet("font-size:25px; font-weight:800;");
    auto* description = new QLabel("Compose, crop and prepare your iPhone wallpaper.");
    description->setObjectName("Muted");
    headingText->addWidget(eyebrow);
    headingText->addWidget(title);
    headingText->addWidget(description);
    heading->addLayout(headingText);
    heading->addStretch();
    auto* presetBox = new QVBoxLayout;
    auto* presetCaption = new QLabel("DEVICE PRESET");
    presetCaption->setObjectName("Section");
    devicePreset_ = new QComboBox;
    devicePreset_->addItem("iPhone 11 · 828 × 1792", QSize(828, 1792));
    devicePreset_->addItem("iPhone SE 2 / 3 · 750 × 1334", QSize(750, 1334));
    devicePreset_->addItem("iPhone 12 mini / 13 mini · 1080 × 2340", QSize(1080, 2340));
    devicePreset_->addItem("iPhone 11 Pro · 1125 × 2436", QSize(1125, 2436));
    devicePreset_->addItem("iPhone 12 / 13 / 14 · 1170 × 2532", QSize(1170, 2532));
    devicePreset_->addItem("iPhone 14 Pro · 1179 × 2556", QSize(1179, 2556));
    devicePreset_->addItem("iPhone 15 Pro Max · 1290 × 2796", QSize(1290, 2796));
    devicePreset_->addItem("iPhone 16 Pro · 1206 × 2622", QSize(1206, 2622));
    devicePreset_->addItem("iPhone 15 Pro / 16 · 1179 × 2556", QSize(1179, 2556));
    devicePreset_->addItem("iPhone 16 Plus · 1290 × 2796", QSize(1290, 2796));
    devicePreset_->addItem("iPhone 16 Pro Max · 1320 × 2868", QSize(1320, 2868));
    devicePreset_->setMinimumWidth(220);
    devicePreset_->setMinimumHeight(36);
    devicePreset_->setStyleSheet("QComboBox { background:#242932; border:1px solid #343b46; border-radius:8px; padding:6px 9px; color:#e9ecdf; } QComboBox QAbstractItemView { background:#20252d; color:#e9ecdf; selection-background-color:#3a4930; }");
    resolutionLabel_ = new QLabel("EXPORT · 828 × 1792");
    resolutionLabel_->setObjectName("Muted");
    presetBox->addWidget(presetCaption);
    presetBox->addWidget(devicePreset_);
    heading->addLayout(presetBox);
    heading->addSpacing(14);
    heading->addWidget(resolutionLabel_, 0, Qt::AlignVCenter);
    centerLayout->addLayout(heading);
    connect(devicePreset_, &QComboBox::currentIndexChanged, this, [this](int index) {
        const QSize size = devicePreset_->itemData(index).toSize();
        resolutionLabel_->setText(QString("EXPORT · %1 × %2").arg(size.width()).arg(size.height()));
        saveSettings();
    });

    auto* canvas = new QFrame;
    canvas->setObjectName("Canvas");
    auto* canvasLayout = new QVBoxLayout(canvas);
    canvasLayout->setContentsMargins(14, 12, 14, 12);
    auto* canvasHeader = new QHBoxLayout;
    auto* canvasLabel = new QLabel("PREVIEW CANVAS");
    canvasLabel->setObjectName("Section");
    auto* canvasState = new QLabel("LIVE PREVIEW");
    canvasState->setObjectName("Muted");
    canvasHeader->addWidget(canvasLabel);
    canvasHeader->addStretch();
    canvasHeader->addWidget(canvasState);
    canvasLayout->addLayout(canvasHeader);

    auto* stage = new QWidget;
    stage->setMinimumHeight(300);
    stage->setStyleSheet("background:#1d222a; border-radius:8px;");
    auto* stageLayout = new QVBoxLayout(stage);
    stageLayout->setAlignment(Qt::AlignCenter);
    previewLabel_ = new QLabel("Import an image to start");
    previewLabel_->setObjectName("Preview");
    previewLabel_->setAlignment(Qt::AlignCenter);
    previewLabel_->setFixedSize(250, 542);
    previewLabel_->setWordWrap(true);
    previewLabel_->setStyleSheet("QLabel#Preview { color:#aeb5a0; padding:16px; }");
    stageLayout->addWidget(previewLabel_);
    canvasLayout->addWidget(stage, 1);
    auto* footer = new QLabel("Portrait preview  ·  Export size follows the selected device preset");
    footer->setObjectName("Muted");
    canvasLayout->addWidget(footer);
    centerLayout->addWidget(canvas, 1);
    statusLabel_ = new QLabel("Ready · No image loaded");
    statusLabel_->setObjectName("Muted");
    centerLayout->addWidget(statusLabel_);

    auto* inspector = new QFrame;
    inspector->setObjectName("Inspector");
    inspector->setFixedWidth(260);
    auto* inspectorLayout = new QVBoxLayout(inspector);
    inspectorLayout->setContentsMargins(18, 24, 18, 18);
    inspectorLayout->setSpacing(12);
    auto* inspectorTitle = new QLabel("INSPECTOR");
    inspectorTitle->setObjectName("Section");
    inspectorLayout->addWidget(inspectorTitle);
    auto* sourceTitle = new QLabel("IMAGE SOURCE");
    sourceTitle->setObjectName("Section");
    inspectorLayout->addWidget(sourceTitle);
    auto* chooseImage = makeButton("Choose image");
    inspectorLayout->addWidget(chooseImage);
    imageInfoLabel_ = new QLabel("No image selected");
    imageInfoLabel_->setObjectName("Muted");
    imageInfoLabel_->setWordWrap(true);
    inspectorLayout->addWidget(imageInfoLabel_);

    auto* transformTitle = new QLabel("TRANSFORM");
    transformTitle->setObjectName("Section");
    inspectorLayout->addWidget(transformTitle);
    auto* zoomLabel = new QLabel("Scale");
    zoomLabel->setObjectName("Muted");
    inspectorLayout->addWidget(zoomLabel);
    zoomSlider_ = new QSlider(Qt::Horizontal);
    zoomSlider_->setRange(100, 250);
    zoomSlider_->setValue(100);
    inspectorLayout->addWidget(zoomSlider_);

    auto* horizontalLabel = new QLabel("Horizontal position");
    horizontalLabel->setObjectName("Muted");
    inspectorLayout->addWidget(horizontalLabel);
    horizontalPositionSlider_ = new QSlider(Qt::Horizontal);
    horizontalPositionSlider_->setRange(-100, 100);
    horizontalPositionSlider_->setValue(0);
    inspectorLayout->addWidget(horizontalPositionSlider_);

    auto* verticalLabel = new QLabel("Vertical position");
    verticalLabel->setObjectName("Muted");
    inspectorLayout->addWidget(verticalLabel);
    verticalPositionSlider_ = new QSlider(Qt::Horizontal);
    verticalPositionSlider_->setRange(-100, 100);
    verticalPositionSlider_->setValue(0);
    inspectorLayout->addWidget(verticalPositionSlider_);

    auto* transformButtons = new QHBoxLayout;
    auto* rotateButton = makeButton("↻ Rotate");
    auto* flipHorizontalButton = makeButton("⇆ Flip H");
    auto* flipVerticalButton = makeButton("⇅ Flip V");
    auto* resetButton = makeButton("Reset");
    transformButtons->addWidget(rotateButton);
    transformButtons->addWidget(flipHorizontalButton);
    transformButtons->addWidget(flipVerticalButton);
    transformButtons->addWidget(resetButton);
    inspectorLayout->addLayout(transformButtons);

    auto* adjustmentTitle = new QLabel("IMAGE ADJUSTMENTS");
    adjustmentTitle->setObjectName("Section");
    inspectorLayout->addWidget(adjustmentTitle);
    auto* brightnessLabel = new QLabel("Brightness · 0");
    brightnessLabel->setObjectName("Muted");
    inspectorLayout->addWidget(brightnessLabel);
    brightnessSlider_ = new QSlider(Qt::Horizontal);
    brightnessSlider_->setRange(-100, 100);
    brightnessSlider_->setValue(0);
    inspectorLayout->addWidget(brightnessSlider_);
    auto* contrastLabel = new QLabel("Contrast · 100%");
    contrastLabel->setObjectName("Muted");
    inspectorLayout->addWidget(contrastLabel);
    contrastSlider_ = new QSlider(Qt::Horizontal);
    contrastSlider_->setRange(50, 150);
    contrastSlider_->setValue(100);
    inspectorLayout->addWidget(contrastSlider_);
    auto* saturationLabel = new QLabel("Saturation · 100%");
    saturationLabel->setObjectName("Muted");
    inspectorLayout->addWidget(saturationLabel);
    saturationSlider_ = new QSlider(Qt::Horizontal);
    saturationSlider_->setRange(0, 200);
    saturationSlider_->setValue(100);
    inspectorLayout->addWidget(saturationSlider_);

    auto* motionTitle = new QLabel("MOTION PREVIEW");
    motionTitle->setObjectName("Section");
    inspectorLayout->addWidget(motionTitle);
    auto* motionButton = makeButton("▶  Toggle motion preview");
    inspectorLayout->addWidget(motionButton);
    auto* packageTitle = new QLabel("TENDIES PACKAGE");
    packageTitle->setObjectName("Section");
    inspectorLayout->addWidget(packageTitle);
    auto* packageHint = new QLabel("Inspect ZIP contents, package layout and file sizes. Editing and export are the next milestone.");
    packageHint->setObjectName("Muted");
    packageHint->setWordWrap(true);
    inspectorLayout->addWidget(packageHint);
    inspectorLayout->addStretch();

    body->addWidget(sidebar);
    body->addWidget(center, 1);
    body->addWidget(inspector);
    outer->addWidget(top);
    outer->addLayout(body, 1);
    setCentralWidget(root);

    connect(importButton, &QPushButton::clicked, this, &MainWindow::importImage);
    connect(chooseImage, &QPushButton::clicked, this, &MainWindow::importImage);
    connect(exportButton, &QPushButton::clicked, this, &MainWindow::exportPng);
    connect(exportAllButton, &QPushButton::clicked, this, &MainWindow::exportAllPresets);
    connect(openButton, &QPushButton::clicked, this, &MainWindow::openTendies);
    connect(builderNav, &QPushButton::clicked, this, &MainWindow::openTendies);

    const auto toggleMotion = [this, motionButton] {
        motionEnabled_ = !motionEnabled_;
        if (motionEnabled_) motionTimer_.start(40); else motionTimer_.stop();
        motionButton->setText(motionEnabled_ ? "Ⅱ  Pause motion preview" : "▶  Toggle motion preview");
        setStatus(motionEnabled_ ? "Motion preview enabled" : "Motion preview paused");
    };
    connect(motionNav, &QPushButton::clicked, this, toggleMotion);
    connect(motionButton, &QPushButton::clicked, this, toggleMotion);

    connect(zoomSlider_, &QSlider::valueChanged, this, &MainWindow::updatePreview);
    connect(horizontalPositionSlider_, &QSlider::valueChanged, this, &MainWindow::updatePreview);
    connect(verticalPositionSlider_, &QSlider::valueChanged, this, &MainWindow::updatePreview);
    connect(zoomSlider_, &QSlider::valueChanged, this, [this] { saveSettings(); });
    connect(horizontalPositionSlider_, &QSlider::valueChanged, this, [this] { saveSettings(); });
    connect(verticalPositionSlider_, &QSlider::valueChanged, this, [this] { saveSettings(); });
    connect(brightnessSlider_, &QSlider::valueChanged, this, [this, brightnessLabel](int value) {
        brightnessLabel->setText(QString("Brightness · %1").arg(value));
        updatePreview();
        saveSettings();
    });
    connect(contrastSlider_, &QSlider::valueChanged, this, [this, contrastLabel](int value) {
        contrastLabel->setText(QString("Contrast · %1%").arg(value));
        updatePreview();
        saveSettings();
    });
    connect(saturationSlider_, &QSlider::valueChanged, this, [this, saturationLabel](int value) {
        saturationLabel->setText(QString("Saturation · %1%").arg(value));
        updatePreview();
        saveSettings();
    });
    const auto rotateTransform = [this] {
        rotationDegrees_ = (rotationDegrees_ + 90) % 360;
        updatePreview();
        setStatus(QString("Image rotated · %1°").arg(rotationDegrees_));
        saveSettings();
    };
    const auto resetTransform = [this] {
        zoomSlider_->setValue(100);
        horizontalPositionSlider_->setValue(0);
        verticalPositionSlider_->setValue(0);
        brightnessSlider_->setValue(0);
        contrastSlider_->setValue(100);
        saturationSlider_->setValue(100);
        rotationDegrees_ = 0;
        flipHorizontal_ = false;
        flipVertical_ = false;
        updatePreview();
        setStatus("Transform reset");
        saveSettings();
    };
    connect(rotateButton, &QPushButton::clicked, this, rotateTransform);
    connect(flipHorizontalButton, &QPushButton::clicked, this, [this] {
        flipHorizontal_ = !flipHorizontal_;
        updatePreview();
        setStatus(flipHorizontal_ ? "Horizontal mirror enabled" : "Horizontal mirror disabled");
        saveSettings();
    });
    connect(flipVerticalButton, &QPushButton::clicked, this, [this] {
        flipVertical_ = !flipVertical_;
        updatePreview();
        setStatus(flipVertical_ ? "Vertical mirror enabled" : "Vertical mirror disabled");
        saveSettings();
    });
    connect(resetButton, &QPushButton::clicked, this, resetTransform);

    auto* importShortcut = new QShortcut(QKeySequence::Open, this);
    auto* exportShortcut = new QShortcut(QKeySequence::Save, this);
    auto* rotateShortcut = new QShortcut(QKeySequence("Ctrl+R"), this);
    auto* resetShortcut = new QShortcut(QKeySequence("Ctrl+Shift+R"), this);
    auto* flipHorizontalShortcut = new QShortcut(QKeySequence("Ctrl+Alt+H"), this);
    auto* flipVerticalShortcut = new QShortcut(QKeySequence("Ctrl+Alt+V"), this);
    auto* batchExportShortcut = new QShortcut(QKeySequence("Ctrl+Shift+S"), this);
    connect(importShortcut, &QShortcut::activated, this, &MainWindow::importImage);
    connect(exportShortcut, &QShortcut::activated, this, &MainWindow::exportPng);
    connect(rotateShortcut, &QShortcut::activated, this, rotateTransform);
    connect(resetShortcut, &QShortcut::activated, this, resetTransform);
    connect(flipHorizontalShortcut, &QShortcut::activated, flipHorizontalButton, &QPushButton::click);
    connect(flipVerticalShortcut, &QShortcut::activated, flipVerticalButton, &QPushButton::click);
    connect(batchExportShortcut, &QShortcut::activated, this, &MainWindow::exportAllPresets);
    setStatus("Ready · Import an image to begin");
}

void MainWindow::importImage() {
    const QString fileName = QFileDialog::getOpenFileName(this, "Import wallpaper", {},
        "Images (*.png *.jpg *.jpeg *.bmp *.webp)");
    if (!fileName.isEmpty()) loadImageFromPath(fileName);
}

bool MainWindow::loadImageFromPath(const QString& fileName) {
    QImage loaded(fileName);
    if (loaded.isNull()) {
        QMessageBox::warning(this, "Import failed", "The selected file is not a supported or readable image.");
        return false;
    }
    sourceImage_ = loaded;
    zoomSlider_->setValue(100);
    horizontalPositionSlider_->setValue(0);
    verticalPositionSlider_->setValue(0);
    brightnessSlider_->setValue(0);
    contrastSlider_->setValue(100);
    saturationSlider_->setValue(100);
    rotationDegrees_ = 0;
    flipHorizontal_ = false;
    flipVertical_ = false;
    saveSettings();
    const QFileInfo fileInfo(fileName);
    imageInfoLabel_->setText(QString("%1\n%2 × %3\n%4 KB")
        .arg(fileInfo.fileName()).arg(sourceImage_.width()).arg(sourceImage_.height())
        .arg(fileInfo.size() / 1024));
    setStatus("Imported: " + fileInfo.fileName());
    updatePreview();
    return true;
}

void MainWindow::dragEnterEvent(QDragEnterEvent* event) {
    if (event->mimeData()->hasUrls()) {
        for (const QUrl& url : event->mimeData()->urls()) {
            if (url.isLocalFile()) {
                event->acceptProposedAction();
                return;
            }
        }
    }
    event->ignore();
}

void MainWindow::dropEvent(QDropEvent* event) {
    for (const QUrl& url : event->mimeData()->urls()) {
        if (!url.isLocalFile()) continue;
        const QString path = url.toLocalFile();
        const QString suffix = QFileInfo(path).suffix().toLower();
        if (QStringList{"png", "jpg", "jpeg", "bmp", "webp"}.contains(suffix)) {
            if (loadImageFromPath(path)) event->acceptProposedAction();
            return;
        }
    }
    event->ignore();
}

void MainWindow::exportAllPresets() {
    if (sourceImage_.isNull()) {
        QMessageBox::information(this, "Nothing to export", "Import an image first.");
        return;
    }
    const QString folder = QFileDialog::getExistingDirectory(this, "Choose export folder");
    if (folder.isEmpty()) return;

    const int previousIndex = devicePreset_->currentIndex();
    QStringList exported;
    QStringList failed;
    for (int i = 0; i < devicePreset_->count(); ++i) {
        const QSize size = devicePreset_->itemData(i).toSize();
        const QString deviceName = devicePreset_->itemText(i).section(" · ", 0, 0)
            .replace('/', '-').replace(' ', '_');
        const QString outputPath = QDir(folder).filePath(deviceName + "-Wallpaper.png");
        const QImage output = renderWallpaper(size);
        if (!output.isNull() && output.save(outputPath, "PNG"))
            exported.append(QFileInfo(outputPath).fileName());
        else
            failed.append(deviceName);
    }
    devicePreset_->setCurrentIndex(previousIndex);
    if (!failed.isEmpty())
        QMessageBox::warning(this, "Batch export finished",
            QString("Exported %1 presets. Failed: %2").arg(exported.size()).arg(failed.join(", ")));
    else
        QMessageBox::information(this, "Batch export complete",
            QString("Created %1 wallpapers in:\n%2").arg(exported.size()).arg(folder));
    setStatus(QString("Batch export · %1 of %2 succeeded").arg(exported.size()).arg(devicePreset_->count()));
}

void MainWindow::saveSettings() const {
    QSettings settings("s1nnrockk", "PosterTendies");
    settings.setValue("devicePreset", devicePreset_ ? devicePreset_->currentIndex() : 0);
    settings.setValue("zoom", zoomSlider_ ? zoomSlider_->value() : 100);
    settings.setValue("horizontalPosition", horizontalPositionSlider_ ? horizontalPositionSlider_->value() : 0);
    settings.setValue("verticalPosition", verticalPositionSlider_ ? verticalPositionSlider_->value() : 0);
    settings.setValue("rotation", rotationDegrees_);
    settings.setValue("flipHorizontal", flipHorizontal_);
    settings.setValue("flipVertical", flipVertical_);
    settings.setValue("brightness", brightnessSlider_ ? brightnessSlider_->value() : 0);
    settings.setValue("contrast", contrastSlider_ ? contrastSlider_->value() : 100);
    settings.setValue("saturation", saturationSlider_ ? saturationSlider_->value() : 100);
}

void MainWindow::loadSettings() {
    QSettings settings("s1nnrockk", "PosterTendies");
    const int preset = settings.value("devicePreset", 0).toInt();
    const int zoom = settings.value("zoom", 100).toInt();
    const int horizontal = settings.value("horizontalPosition", 0).toInt();
    const int vertical = settings.value("verticalPosition", 0).toInt();
    const int brightness = settings.value("brightness", 0).toInt();
    const int contrast = settings.value("contrast", 100).toInt();
    const int saturation = settings.value("saturation", 100).toInt();
    rotationDegrees_ = settings.value("rotation", 0).toInt() % 360;
    flipHorizontal_ = settings.value("flipHorizontal", false).toBool();
    flipVertical_ = settings.value("flipVertical", false).toBool();
    if (devicePreset_) devicePreset_->setCurrentIndex(qBound(0, preset, devicePreset_->count() - 1));
    if (zoomSlider_) zoomSlider_->setValue(qBound(100, zoom, 250));
    if (horizontalPositionSlider_) horizontalPositionSlider_->setValue(qBound(-100, horizontal, 100));
    if (verticalPositionSlider_) verticalPositionSlider_->setValue(qBound(-100, vertical, 100));
    if (brightnessSlider_) brightnessSlider_->setValue(qBound(-100, brightness, 100));
    if (contrastSlider_) contrastSlider_->setValue(qBound(50, contrast, 150));
    if (saturationSlider_) saturationSlider_->setValue(qBound(0, saturation, 200));
    saveSettings();
}

QSize MainWindow::targetResolution() const {
    if (!devicePreset_) return QSize(828, 1792);
    const QSize selected = devicePreset_->currentData().toSize();
    return selected.isValid() ? selected : QSize(828, 1792);
}

QImage MainWindow::renderWallpaper(const QSize& size) const {
    if (sourceImage_.isNull()) return {};
    QImage oriented = sourceImage_;
    if (rotationDegrees_ != 0 || flipHorizontal_ || flipVertical_) {
        QTransform transform;
        transform.rotate(rotationDegrees_);
        transform.scale(flipHorizontal_ ? -1.0 : 1.0, flipVertical_ ? -1.0 : 1.0);
        oriented = oriented.transformed(transform, Qt::SmoothTransformation);
    }
    QImage output = cropImage(oriented, size, zoomSlider_->value() / 100.0,
        horizontalPositionSlider_->value(), verticalPositionSlider_->value());
    const int brightness = brightnessSlider_ ? brightnessSlider_->value() : 0;
    const double contrast = contrastSlider_ ? contrastSlider_->value() / 100.0 : 1.0;
    const double saturation = saturationSlider_ ? saturationSlider_->value() / 100.0 : 1.0;
    if (output.isNull() || (brightness == 0 && qFuzzyCompare(contrast, 1.0) && qFuzzyCompare(saturation, 1.0)))
        return output;

    output = output.convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < output.height(); ++y) {
        auto* line = reinterpret_cast<QRgb*>(output.scanLine(y));
        for (int x = 0; x < output.width(); ++x) {
            const QRgb pixel = line[x];
            const auto adjust = [brightness, contrast](int channel) {
                const double value = (channel - 127.5) * contrast + 127.5 + brightness * 1.5;
                return qBound(0, qRound(value), 255);
            };
            int red = adjust(qRed(pixel));
            int green = adjust(qGreen(pixel));
            int blue = adjust(qBlue(pixel));
            const int gray = qRound(0.299 * red + 0.587 * green + 0.114 * blue);
            red = qBound(0, qRound(gray + (red - gray) * saturation), 255);
            green = qBound(0, qRound(gray + (green - gray) * saturation), 255);
            blue = qBound(0, qRound(gray + (blue - gray) * saturation), 255);
            line[x] = qRgba(red, green, blue, qAlpha(pixel));
        }
    }
    return output;
}

void MainWindow::updatePreview() {
    if (sourceImage_.isNull()) return;
    QImage frame = renderWallpaper(QSize(244, 530));
    if (motionEnabled_) {
        const double drift = qSin(motionPhase_ * 0.052) * 5.0;
        QTransform transform;
        transform.translate(drift, 0);
        frame = frame.transformed(transform, Qt::SmoothTransformation);
        frame = frame.scaled(244, 530, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    }
    previewLabel_->setPixmap(QPixmap::fromImage(frame).scaled(
        previewLabel_->size() - QSize(6, 6), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    previewLabel_->setText({});
}

void MainWindow::exportPng() {
    if (sourceImage_.isNull()) {
        QMessageBox::information(this, "Nothing to export", "Import an image first.");
        return;
    }
    const QString fileName = QFileDialog::getSaveFileName(this, "Export wallpaper",
        "PosterTendies-Wallpaper.png", "PNG image (*.png)");
    if (fileName.isEmpty()) return;
    const QImage output = renderWallpaper(targetResolution());
    if (output.isNull() || !output.save(fileName, "PNG")) {
        QMessageBox::critical(this, "Export failed", "Could not write the PNG file.");
        return;
    }
    setStatus("PNG exported: " + QFileInfo(fileName).fileName());
}

void MainWindow::openTendies() {
    const QString fileName = QFileDialog::getOpenFileName(this, "Open Tendies package", {},
        "Tendies packages (*.tendies);;ZIP archives (*.zip)");
    if (fileName.isEmpty()) return;

    TendiesArchiveInfo info;
    QString error;
    if (!TendiesArchive::inspect(fileName, info, error)) {
        QMessageBox::warning(this, "Could not inspect package", error);
        setStatus("Package inspection failed");
        return;
    }

    const double compressedMiB = info.compressedBytes / (1024.0 * 1024.0);
    const double uncompressedMiB = info.uncompressedBytes / (1024.0 * 1024.0);
    QString report;
    report += "PACKAGE\n" + info.fileName + "\n\n";
    report += "DETECTED LAYOUT\n" + info.format + "\n\n";
    report += QString("FILES\n%1 entries\n%2 MiB compressed\n%3 MiB uncompressed\n\nASSET INVENTORY\n%4 images\n%5 videos\n%6 property lists\n%7 descriptors\n\n")
        .arg(info.entryCount)
        .arg(compressedMiB, 0, 'f', 2)
        .arg(uncompressedMiB, 0, 'f', 2)
        .arg(info.imageCount)
        .arg(info.videoCount)
        .arg(info.plistCount)
        .arg(info.descriptorCount);
    report += "ROOT FOLDERS\n";
    report += info.roots.isEmpty() ? "(none detected)\n" : info.roots.join("\n") + "\n";
    report += "\nARCHIVE CONTENTS (first 250 entries)\n";
    report += info.previewEntries.join("\n");
    if (info.entryCount > quint32(info.previewEntries.size()))
        report += QString("\n\n... and %1 more entries").arg(info.entryCount - info.previewEntries.size());

    QDialog dialog(this);
    dialog.setWindowTitle("Tendies package inspector");
    dialog.resize(650, 560);
    auto* layout = new QVBoxLayout(&dialog);
    auto* summary = new QLabel(QString("%1  ·  %2  ·  %3 files")
        .arg(info.fileName, info.format).arg(info.entryCount));
    summary->setStyleSheet("font-weight:700; color:#d9eea5; padding:4px;");
    auto* search = new QLineEdit;
    search->setPlaceholderText("Find a file or folder in this package…");
    search->setClearButtonEnabled(true);
    search->setStyleSheet("QLineEdit { background:#20252d; color:#eef0e9; border:1px solid #343b46; border-radius:7px; padding:8px; }");
    auto* contents = new QPlainTextEdit;
    contents->setReadOnly(true);
    contents->setLineWrapMode(QPlainTextEdit::NoWrap);
    contents->setPlainText(report);
    contents->setStyleSheet("QPlainTextEdit { background:#15191f; color:#e7ebdf; border:1px solid #343b46; border-radius:8px; padding:10px; font-family:Consolas; }");
    connect(search, &QLineEdit::textChanged, contents, [contents](const QString& query) {
        if (query.isEmpty()) return;
        QTextCursor cursor = contents->textCursor();
        cursor.movePosition(QTextCursor::Start);
        contents->setTextCursor(cursor);
        contents->find(query, QTextDocument::FindCaseSensitively);
    });
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    auto* saveReportButton = buttons->addButton("Save report", QDialogButtonBox::ActionRole);
    connect(saveReportButton, &QPushButton::clicked, &dialog, [&dialog, report] {
        const QString path = QFileDialog::getSaveFileName(&dialog, "Save package report",
            "Tendies-Report.txt", "Text report (*.txt)");
        if (path.isEmpty()) return;
        QFile output(path);
        if (!output.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QMessageBox::warning(&dialog, "Save failed", "Could not write the report file.");
            return;
        }
        output.write(report.toUtf8());
        QMessageBox::information(&dialog, "Report saved", "The package report was saved.");
    });
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(summary);
    layout->addWidget(search);
    layout->addWidget(contents, 1);
    layout->addWidget(buttons);
    dialog.exec();
    setStatus("Inspected package: " + QFileInfo(fileName).fileName());
}

void MainWindow::setStatus(const QString& message) {
    statusLabel_->setText(message);
}
