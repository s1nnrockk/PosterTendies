#include "MainWindow.h"
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>
#include <QPixmap>
#include <QtMath>

namespace {
QPushButton* makeButton(const QString& text, const QString& objectName = {}) {
    auto* button = new QPushButton(text);
    button->setObjectName(objectName);
    button->setCursor(Qt::PointingHandCursor);
    button->setMinimumHeight(38);
    return button;
}
}

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("PosterTendies");
    resize(1380, 860);
    setMinimumSize(1050, 680);
    buildUi();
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
    auto* subtitle = new QLabel("C++ DESKTOP EDITION  ·  0.1.0");
    subtitle->setObjectName("Muted");
    brandBox->addWidget(brand);
    brandBox->addWidget(subtitle);
    topLayout->addLayout(brandBox);
    topLayout->addStretch();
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
    auto* description = new QLabel("Create and prepare your iPhone wallpaper.");
    description->setObjectName("Muted");
    headingText->addWidget(eyebrow);
    headingText->addWidget(title);
    headingText->addWidget(description);
    heading->addLayout(headingText);
    heading->addStretch();
    auto* resolution = new QLabel("iPhone Portrait  ·  1179 × 2556");
    resolution->setObjectName("Muted");
    heading->addWidget(resolution, 0, Qt::AlignVCenter);
    centerLayout->addLayout(heading);

    auto* canvas = new QFrame;
    canvas->setObjectName("Canvas");
    auto* canvasLayout = new QVBoxLayout(canvas);
    canvasLayout->setContentsMargins(14, 12, 14, 12);
    auto* canvasHeader = new QHBoxLayout;
    auto* canvasLabel = new QLabel("PREVIEW CANVAS");
    canvasLabel->setObjectName("Section");
    auto* canvasState = new QLabel("EMPTY CANVAS");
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
    auto* footer = new QLabel("Portrait preview  ·  Export target: 1179 × 2556 PNG");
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
    inspectorLayout->setSpacing(14);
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
    zoomSlider_->setRange(50, 250);
    zoomSlider_->setValue(100);
    inspectorLayout->addWidget(zoomSlider_);
    auto* motionTitle = new QLabel("MOTION PREVIEW");
    motionTitle->setObjectName("Section");
    inspectorLayout->addWidget(motionTitle);
    auto* motionButton = makeButton("▶  Toggle motion preview");
    inspectorLayout->addWidget(motionButton);
    auto* packageTitle = new QLabel("TENDIES PACKAGE");
    packageTitle->setObjectName("Section");
    inspectorLayout->addWidget(packageTitle);
    auto* packageHint = new QLabel("Native .tendies parsing and PosterBoard export are planned for the next engine milestone.");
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
    connect(openButton, &QPushButton::clicked, this, &MainWindow::openTendies);
    connect(builderNav, &QPushButton::clicked, this, &MainWindow::openTendies);
    connect(motionNav, &QPushButton::clicked, this, [this, motionButton] {
        motionEnabled_ = !motionEnabled_;
        if (motionEnabled_) motionTimer_.start(40); else motionTimer_.stop();
        motionButton->setText(motionEnabled_ ? "Ⅱ  Pause motion preview" : "▶  Toggle motion preview");
        setStatus(motionEnabled_ ? "Motion preview enabled" : "Motion preview paused");
    });
    connect(motionButton, &QPushButton::clicked, this, [this, motionButton] {
        motionEnabled_ = !motionEnabled_;
        if (motionEnabled_) motionTimer_.start(40); else motionTimer_.stop();
        motionButton->setText(motionEnabled_ ? "Ⅱ  Pause motion preview" : "▶  Toggle motion preview");
        setStatus(motionEnabled_ ? "Motion preview enabled" : "Motion preview paused");
    });
    connect(zoomSlider_, &QSlider::valueChanged, this, &MainWindow::updatePreview);
    setStatus("Ready · Import an image to begin");
}

void MainWindow::importImage() {
    const QString fileName = QFileDialog::getOpenFileName(this, "Import wallpaper", {},
        "Images (*.png *.jpg *.jpeg *.bmp *.webp)");
    if (fileName.isEmpty()) return;
    QImage loaded(fileName);
    if (loaded.isNull()) {
        QMessageBox::warning(this, "Import failed", "The selected image could not be decoded.");
        return;
    }
    sourceImage_ = loaded;
    imageInfoLabel_->setText(QString("%1\n%2 × %3").arg(QFileInfo(fileName).fileName())
        .arg(sourceImage_.width()).arg(sourceImage_.height()));
    setStatus("Imported: " + QFileInfo(fileName).fileName());
    updatePreview();
}

void MainWindow::updatePreview() {
    if (sourceImage_.isNull()) return;
    const QSize target(244, 530);
    QImage fitted = sourceImage_.scaled(target, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    const double zoom = zoomSlider_->value() / 100.0;
    fitted = fitted.scaled(qMax(1, static_cast<int>(fitted.width() * zoom)),
        qMax(1, static_cast<int>(fitted.height() * zoom)), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    if (fitted.width() < target.width() || fitted.height() < target.height())
        fitted = fitted.scaled(target, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    const double offset = motionEnabled_ ? qSin(motionPhase_ * 0.052) * 7.0 : 0.0;
    const int cropX = qBound(0, (fitted.width() - target.width()) / 2 + static_cast<int>(offset),
        qMax(0, fitted.width() - target.width()));
    const int cropY = qMax(0, (fitted.height() - target.height()) / 2);
    const QImage cropped = fitted.copy(cropX, cropY, target.width(), target.height());
    previewLabel_->setPixmap(QPixmap::fromImage(cropped).scaled(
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
    const QSize outputSize(1179, 2556);
    QImage output = sourceImage_.scaled(outputSize, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    const double zoom = zoomSlider_->value() / 100.0;
    output = output.scaled(qMax(outputSize.width(), static_cast<int>(output.width() * zoom)),
        qMax(outputSize.height(), static_cast<int>(output.height() * zoom)),
        Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    const int cropX = qMax(0, (output.width() - outputSize.width()) / 2);
    const int cropY = qMax(0, (output.height() - outputSize.height()) / 2);
    output = output.copy(cropX, cropY, outputSize.width(), outputSize.height());
    if (!output.save(fileName, "PNG")) {
        QMessageBox::critical(this, "Export failed", "Could not write the PNG file.");
        return;
    }
    setStatus("PNG exported: " + QFileInfo(fileName).fileName());
}

void MainWindow::openTendies() {
    const QString fileName = QFileDialog::getOpenFileName(this, "Open Tendies package", {},
        "Tendies packages (*.tendies);;ZIP archives (*.zip)");
    if (fileName.isEmpty()) return;
    QMessageBox::information(this, "Tendies package",
        "Selected package:\n" + fileName +
        "\n\nArchive inspection and native PosterBoard resource editing are not implemented yet.");
    setStatus("Selected package: " + QFileInfo(fileName).fileName());
}

void MainWindow::setStatus(const QString& message) {
    statusLabel_->setText(message);
}
