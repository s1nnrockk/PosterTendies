#pragma once
#include <QImage>
#include <QMainWindow>
#include <QLabel>
#include <QSlider>
#include <QTimer>

class MainWindow final : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
private:
    void buildUi();
    void importImage();
    void exportPng();
    void openTendies();
    void updatePreview();
    void setStatus(const QString& message);
    QImage renderWallpaper(const QSize& size) const;
    QImage sourceImage_;
    QLabel* previewLabel_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QLabel* imageInfoLabel_ = nullptr;
    QSlider* zoomSlider_ = nullptr;
    QSlider* horizontalPositionSlider_ = nullptr;
    QSlider* verticalPositionSlider_ = nullptr;
    QTimer motionTimer_;
    bool motionEnabled_ = false;
    int motionPhase_ = 0;
    int rotationDegrees_ = 0;
};
