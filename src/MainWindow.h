#pragma once

#include <QComboBox>
#include <QDropEvent>
#include <QImage>
#include <QLabel>
#include <QMainWindow>
#include <QSlider>
#include <QTimer>

class QDragEnterEvent;

class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private:
    void buildUi();
    void importImage();
    bool loadImageFromPath(const QString& path);
    void exportPng();
    void exportAllPresets();
    void openTendies();
    void updatePreview();
    void setStatus(const QString& message);
    void saveSettings() const;
    void loadSettings();

    QSize targetResolution() const;
    QImage renderWallpaper(const QSize& size) const;

    QImage sourceImage_;
    QLabel* previewLabel_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QLabel* imageInfoLabel_ = nullptr;
    QLabel* resolutionLabel_ = nullptr;
    QComboBox* devicePreset_ = nullptr;
    QSlider* zoomSlider_ = nullptr;
    QSlider* horizontalPositionSlider_ = nullptr;
    QSlider* verticalPositionSlider_ = nullptr;
    QSlider* brightnessSlider_ = nullptr;
    QSlider* contrastSlider_ = nullptr;
    QSlider* saturationSlider_ = nullptr;
    QTimer motionTimer_;
    bool motionEnabled_ = false;
    int motionPhase_ = 0;
    int rotationDegrees_ = 0;
    bool flipHorizontal_ = false;
    bool flipVertical_ = false;
};
