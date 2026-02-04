#include "DatabaseManager.h"

#include <QDateTime>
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
        return false;
    }

    if (!createTables()) {
        return false;
    }

    seedEmployees();
    return true;
}

bool DatabaseManager::createTables()
{
    QSqlQuery query(m_db);

    const char* employeesSql =
        "CREATE TABLE IF NOT EXISTS employees ("
        "id INTEGER PRIMARY KEY, "
        "name TEXT NOT NULL)";
    if (!query.exec(employeesSql)) {
        return false;
    }

    const char* attendanceSql =
        "CREATE TABLE IF NOT EXISTS attendance ("
        "id INTEGER PRIMARY KEY, "
        "employee_id INTEGER NOT NULL, "
        "timestamp DATETIME NOT NULL, "
        "FOREIGN KEY(employee_id) REFERENCES employees(id))";
    if (!query.exec(attendanceSql)) {
        return false;
    }

    return true;
}

void DatabaseManager::seedEmployees()
{
    QSqlQuery checkQuery(m_db);
    if (!checkQuery.exec("SELECT COUNT(*) FROM employees")) {
        return;
    }

    if (checkQuery.next() && checkQuery.value(0).toInt() > 0) {
        return;
    }

    QSqlQuery insertQuery(m_db);
    insertQuery.prepare("INSERT INTO employees (id, name) VALUES (:id, :name)");
    insertQuery.bindValue(":id", 1);
    insertQuery.bindValue(":name", "Employee 1");
    insertQuery.exec();
}

void DatabaseManager::logCheckIn(int employeeId)
{
    QSqlQuery query(m_db);
    query.prepare("INSERT INTO attendance (employee_id, timestamp) "
                  "VALUES (:employee_id, :timestamp)");
    query.bindValue(":employee_id", employeeId);
    query.bindValue(":timestamp", QDateTime::currentDateTime());
    query.exec();
}
