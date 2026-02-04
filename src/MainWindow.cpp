#include "MainWindow.h"

#include "DatabaseManager.h"

#include <QDateTime>
#include <QDebug>
#include <QHBoxLayout>
#include <QImage>
#include <QLabel>
#include <QPushButton>
#include <QSqlQueryModel>
#include <QTableView>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include <opencv2/imgproc.hpp>

namespace {
QImage matToQImage(const cv::Mat& mat)
{
    if (mat.type() != CV_8UC3) {
        return QImage();
    }

    QImage image(mat.data, mat.cols, mat.rows, static_cast<int>(mat.step),
                 QImage::Format_RGB888);
    return image.copy(); // Detach from cv::Mat storage
}
} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setupUi();
    setupDatabase();
    setupCamera();

    m_timer = new QTimer(this);
    // Qt Signals & Slots: the timer emits timeout() every interval,
    // and this connects it to updateFrame() to refresh the UI.
    connect(m_timer, &QTimer::timeout, this, &MainWindow::updateFrame);
    m_timer->start(30);
}

MainWindow::~MainWindow()
{
    if (m_capture.isOpened()) {
        m_capture.release();
    }
}

void MainWindow::setupUi()
{
    auto* central = new QWidget(this);
    auto* mainLayout = new QHBoxLayout(central);

    m_videoLabel = new QLabel(this);
    m_videoLabel->setMinimumSize(640, 480);
    m_videoLabel->setAlignment(Qt::AlignCenter);
    m_videoLabel->setStyleSheet("background-color: #202020; color: #DDDDDD;");
    m_videoLabel->setText("Camera not started");

    auto* rightPanel = new QWidget(this);
    auto* rightLayout = new QVBoxLayout(rightPanel);

    m_tableView = new QTableView(this);
    m_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);

    m_checkInButton = new QPushButton("Check-in", this);
    // Qt Signals & Slots: the button emits clicked(),
    // and this connects it to onCheckInClicked() to log attendance.
    connect(m_checkInButton, &QPushButton::clicked, this, &MainWindow::onCheckInClicked);

    rightLayout->addWidget(m_tableView);
    rightLayout->addWidget(m_checkInButton);
    rightLayout->setStretch(0, 1);

    mainLayout->addWidget(m_videoLabel, 2);
    mainLayout->addWidget(rightPanel, 1);

    setCentralWidget(central);
    resize(1000, 600);
    setWindowTitle("Smart Face Recognition Attendance System");
}

void MainWindow::setupDatabase()
{
    if (!DatabaseManager::instance().initialize()) {
        m_videoLabel->setText("Database not available. See logs for details.");
        return;
    }

    m_attendanceModel = new QSqlQueryModel(this);
    m_tableView->setModel(m_attendanceModel);
    refreshAttendance();
}

void MainWindow::setupCamera()
{
    if (!m_capture.open(0)) {
        m_videoLabel->setText("Unable to open camera");
        return;
    }

    if (!m_faceCascade.load("haarcascade_frontalface_default.xml")) {
        m_videoLabel->setText("Missing haarcascade_frontalface_default.xml");
    }
}

void MainWindow::refreshAttendance()
{
    if (!m_attendanceModel || !DatabaseManager::instance().isOpen()) {
        return;
    }

    const QString queryText =
        "SELECT attendance.id, employees.name, attendance.timestamp "
        "FROM attendance "
        "LEFT JOIN employees ON employees.id = attendance.employee_id "
        "ORDER BY attendance.timestamp DESC";
    m_attendanceModel->setQuery(queryText, DatabaseManager::instance().database());
}

void MainWindow::updateFrame()
{
    if (!m_capture.isOpened()) {
        return;
    }

    cv::Mat frame;
    if (!m_capture.read(frame) || frame.empty()) {
        return;
    }

    std::vector<cv::Rect> faces;
    if (!m_faceCascade.empty()) {
        cv::Mat gray;
        cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
        m_faceCascade.detectMultiScale(gray, faces, 1.1, 3, 0, cv::Size(60, 60));
    }

    for (const auto& face : faces) {
        cv::rectangle(frame, face, cv::Scalar(0, 255, 0), 2);
    }

    cv::Mat rgb;
    cv::cvtColor(frame, rgb, cv::COLOR_BGR2RGB);

    QImage image = matToQImage(rgb);
    if (!image.isNull()) {
        QPixmap pixmap = QPixmap::fromImage(image);
        m_videoLabel->setPixmap(pixmap.scaled(m_videoLabel->size(),
                                             Qt::KeepAspectRatio,
                                             Qt::SmoothTransformation));
    }
}

void MainWindow::onCheckInClicked()
{
    if (!DatabaseManager::instance().isOpen()) {
        return;
    }
    DatabaseManager::instance().logCheckIn(m_dummyEmployeeId);
    refreshAttendance();
}
