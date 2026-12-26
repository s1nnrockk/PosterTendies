#pragma once
#include <QImage>
#include <QMainWindow>
#include <QLabel>
#include <QSlider>
#include <QTimer>
#include <QComboBox>
#include <QDragEnterEvent>
#include <QDropEvent>

class MainWindow final : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
private:
    void buildUi();
    void importImage();
    bool loadImageFromPath(const QString& path);
    void exportAllPresets();
    void saveSettings() const;
    void loadSettings();
    void exportPng();
    void openTendies();
    void updatePreview();
    void setStatus(const QString& message);
    QSize targetResolution() const;
protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;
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
