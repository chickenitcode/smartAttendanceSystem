#pragma once

#include <QMainWindow>

#include <opencv2/core.hpp>
#include <opencv2/objdetect.hpp>
#include <opencv2/videoio.hpp>

class QLabel;
class QPushButton;
class QTableView;
class QTimer;
class QSqlQueryModel;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private slots:
    void updateFrame();
    void onCheckInClicked();

private:
    void setupUi();
    void setupDatabase();
    void setupCamera();
    void refreshAttendance();

    QLabel* m_videoLabel = nullptr;
    QTableView* m_tableView = nullptr;
    QPushButton* m_checkInButton = nullptr;
    QTimer* m_timer = nullptr;
    QSqlQueryModel* m_attendanceModel = nullptr;

    cv::VideoCapture m_capture;
    cv::CascadeClassifier m_faceCascade;

    int m_dummyEmployeeId = 1;
};
