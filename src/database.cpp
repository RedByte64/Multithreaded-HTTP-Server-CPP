#include "common.h"

bool initializeDatabase() {

    int result = sqlite3_open("server.db", &DB);

    if (result != SQLITE_OK) {

        cout << "Database opening failed: "
             << sqlite3_errmsg(DB) << endl;

        if (DB != nullptr) {
            sqlite3_close(DB);
            DB = nullptr;
        }

        return false;
    }

    sqlite3_busy_timeout(DB, 5000);

    const char* sql =
        "CREATE TABLE IF NOT EXISTS users ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "username TEXT NOT NULL,"
        "email TEXT NOT NULL UNIQUE,"
        "password TEXT NOT NULL"
        ");";

    char* errorMessage = nullptr;

    result = sqlite3_exec(
        DB,
        sql,
        nullptr,
        nullptr,
        &errorMessage
    );

    if (result != SQLITE_OK) {

        cout << "Table creation failed: "
             << (errorMessage ? errorMessage : "Unknown error")
             << endl;

        sqlite3_free(errorMessage);

        sqlite3_close(DB);
        DB = nullptr;

        return false;
    }

    cout << "SQLite database initialized successfully!\n";

    return true;
}

RegistrationResult registerUser(
    const string& username,
    const string& email,
    const string& password
) {

    unique_lock<mutex> lock(databaseMutex);

    sqlite3_stmt* stmt = nullptr;

    const char* sql =
        "INSERT INTO users (username, email, password) "
        "VALUES (?, ?, ?);";

    int result = sqlite3_prepare_v2(
        DB,
        sql,
        -1,
        &stmt,
        nullptr
    );

    if (result != SQLITE_OK) {

        cout << "SQL preparation failed: "
             << sqlite3_errmsg(DB) << endl;

        return RegistrationResult::DATABASE_ERROR;
    }

    sqlite3_bind_text(
        stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT
    );

    sqlite3_bind_text(
        stmt, 2, email.c_str(), -1, SQLITE_TRANSIENT
    );

    sqlite3_bind_text(
        stmt, 3, password.c_str(), -1, SQLITE_TRANSIENT
    );

    result = sqlite3_step(stmt);

    int databaseError = sqlite3_errcode(DB);

    sqlite3_finalize(stmt);

    if (result == SQLITE_DONE) {
        return RegistrationResult::SUCCESS;
    }

    if (databaseError == SQLITE_CONSTRAINT) {
        return RegistrationResult::DUPLICATE_EMAIL;
    }

    cout << "Database insertion failed: "
         << sqlite3_errmsg(DB) << endl;

    return RegistrationResult::DATABASE_ERROR;
}

bool authenticateUser(
    const string& identifier,
    const string& password,
    int& userID
) {

    unique_lock<mutex> lock(databaseMutex);

    sqlite3_stmt* stmt = nullptr;

    const char* sql =
        "SELECT id FROM users "
        "WHERE (email = ? OR username = ?) "
        "AND password = ?;";

    int result = sqlite3_prepare_v2(
        DB,
        sql,
        -1,
        &stmt,
        nullptr
    );

    if (result != SQLITE_OK) {

        cout << "Login SQL preparation failed: "
             << sqlite3_errmsg(DB) << endl;

        return false;
    }

    sqlite3_bind_text(
        stmt, 1, identifier.c_str(), -1, SQLITE_TRANSIENT
    );

    sqlite3_bind_text(
        stmt, 2, identifier.c_str(), -1, SQLITE_TRANSIENT
    );

    sqlite3_bind_text(
        stmt, 3, password.c_str(), -1, SQLITE_TRANSIENT
    );

    result = sqlite3_step(stmt);

    if (result == SQLITE_ROW) {

        userID = sqlite3_column_int(stmt, 0);

        sqlite3_finalize(stmt);

        return true;
    }

    sqlite3_finalize(stmt);

    if (result != SQLITE_DONE) {

        cout << "Login database error: "
             << sqlite3_errmsg(DB) << endl;
    }

    return false;
}
