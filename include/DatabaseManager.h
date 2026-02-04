#pragma once

#include <QSqlDatabase>

class DatabaseManager
{
public:
    static DatabaseManager& instance();

    bool initialize();
    void logCheckIn(int employeeId);
    bool isOpen() const;
    QSqlDatabase database() const;
    QString lastError() const;

private:
    DatabaseManager();
    ~DatabaseManager();
    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

    bool createTables();
    void seedEmployees();

    QSqlDatabase m_db;
    QString m_lastError;
};
