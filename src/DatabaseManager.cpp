#include "DatabaseManager.h"

#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QVariant>

DatabaseManager& DatabaseManager::instance()
{
    static DatabaseManager instance;
    return instance;
}

DatabaseManager::DatabaseManager()
{
}

DatabaseManager::~DatabaseManager()
{
    if (m_db.isOpen()) {
        m_db.close();
    }
}

bool DatabaseManager::initialize()
{
    if (!QSqlDatabase::isDriverAvailable("QSQLITE")) {
        m_lastError = "SQLite driver not available. Drivers: " + QSqlDatabase::drivers().join(", ");
        qWarning() << m_lastError;
        return false;
    }

    if (QSqlDatabase::contains("attendance_connection")) {
        m_db = QSqlDatabase::database("attendance_connection");
    } else {
        m_db = QSqlDatabase::addDatabase("QSQLITE", "attendance_connection");
        const QString appDataDir =
            QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        if (!appDataDir.isEmpty()) {
            QDir().mkpath(appDataDir);
            m_db.setDatabaseName(appDataDir + QDir::separator() + "attendance.db");
        } else {
            m_db.setDatabaseName("attendance.db");
        }
    }

    if (!m_db.open()) {
        m_lastError = "Failed to open database: " + m_db.lastError().text();
        qWarning() << m_lastError;
        return false;
    }

    if (!createTables()) {
        if (m_lastError.isEmpty()) {
            m_lastError = "Failed to create tables.";
        }
        return false;
    }

    seedEmployees();
    return true;
}

bool DatabaseManager::createTables()
{
    if (!m_db.isOpen()) {
        m_lastError = "Database is not open.";
        return false;
    }
    QSqlQuery query(m_db);

    const char* employeesSql =
        "CREATE TABLE IF NOT EXISTS employees ("
        "id INTEGER PRIMARY KEY, "
        "name TEXT NOT NULL)";
    if (!query.exec(employeesSql)) {
        m_lastError = query.lastError().text();
        return false;
    }

    const char* attendanceSql =
        "CREATE TABLE IF NOT EXISTS attendance ("
        "id INTEGER PRIMARY KEY, "
        "employee_id INTEGER NOT NULL, "
        "timestamp DATETIME NOT NULL, "
        "FOREIGN KEY(employee_id) REFERENCES employees(id))";
    if (!query.exec(attendanceSql)) {
        m_lastError = query.lastError().text();
        return false;
    }

    return true;
}

void DatabaseManager::seedEmployees()
{
    if (!m_db.isOpen()) {
        return;
    }
    QSqlQuery checkQuery(m_db);
    if (!checkQuery.exec("SELECT COUNT(*) FROM employees")) {
        m_lastError = checkQuery.lastError().text();
        return;
    }

    if (checkQuery.next() && checkQuery.value(0).toInt() > 0) {
        return;
    }

    QSqlQuery insertQuery(m_db);
    insertQuery.prepare("INSERT INTO employees (id, name) VALUES (:id, :name)");
    insertQuery.bindValue(":id", 1);
    insertQuery.bindValue(":name", "Employee 1");
    if (!insertQuery.exec()) {
        m_lastError = insertQuery.lastError().text();
    }
}

void DatabaseManager::logCheckIn(int employeeId)
{
    if (!m_db.isOpen()) {
        return;
    }
    QSqlQuery query(m_db);
    query.prepare("INSERT INTO attendance (employee_id, timestamp) "
                  "VALUES (:employee_id, :timestamp)");
    query.bindValue(":employee_id", employeeId);
    query.bindValue(":timestamp", QDateTime::currentDateTime());
    query.exec();
}

bool DatabaseManager::isOpen() const
{
    return m_db.isOpen();
}

QSqlDatabase DatabaseManager::database() const
{
    return m_db;
}

QString DatabaseManager::lastError() const
{
    return m_lastError;
}
