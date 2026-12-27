#include "common.h"

void routeRequest(SOCKET clientsocket, string request) {

    size_t firstSpace = request.find(' ');

    size_t secondSpace = request.find(' ', firstSpace + 1);

    size_t firstLineEnd = request.find("\r\n");

    if (firstSpace == string::npos ||
        secondSpace == string::npos ||
        firstLineEnd == string::npos ||
        firstSpace == 0 ||
        secondSpace <= firstSpace + 1 ||
        secondSpace >= firstLineEnd) {

        sendResponse(
            clientsocket,
            400,
            "<h1>400 Bad Request</h1>"
        );

        return;
    }

    string method = request.substr(0, firstSpace);

    string url = request.substr(
        firstSpace + 1,
        secondSpace - firstSpace - 1
    );

    // Remove query string from URL.

    size_t queryPosition = url.find('?');

    if (queryPosition != string::npos) {
        url = url.substr(0, queryPosition);
    }


    // --------------------------------
    // ROUTE 1: GET /about
    // --------------------------------

    if (method == "GET" && url == "/about") {

        string html =
            "<html>"
            "<body>"
            "<h1>About Page</h1>"
            "<p>This is my C++ HTTP Server.</p>"
            "</body>"
            "</html>";

        sendResponse(clientsocket, 200, html);

        return;
    }


    // --------------------------------
    // ROUTE 2: POST /register
    // --------------------------------

    if (method == "POST" && url == "/register") {

        string body = getBody(request);

        string username = getFormValue(body, "username");

        string email = getFormValue(body, "email");

        string password = getFormValue(body, "password");

        if (username.empty() ||
            email.empty() ||
            password.empty()) {

            sendResponse(
                clientsocket,
                400,
                "{\"message\":\"Username, email and password are required.\"}",
                "",
                "application/json"
            );

            return;
        }

        if (username.size() > 50 ||
            email.size() > 254 ||
            password.size() < 12 ||
            password.size() > 128) {

            sendResponse(
                clientsocket,
                400,
                "{\"message\":\"Invalid input length. Password must be 12-128 characters.\"}",
                "",
                "application/json"
            );

            return;
        }

        RegistrationResult result = registerUser(
            username,
            email,
            password
        );

        if (result == RegistrationResult::SUCCESS) {

            {
                unique_lock<mutex> lock(printMutex);

                cout << "\nNew user registered!\n";
                cout << "Username: " << username << endl;
                cout << "Email: " << email << endl;
            }

            sendResponse(
                clientsocket,
                201,
                "{\"message\":\"Registration successful!\"}",
                "",
                "application/json"
            );

            return;
        }

        if (result == RegistrationResult::DUPLICATE_EMAIL) {

            sendResponse(
                clientsocket,
                409,
                "{\"message\":\"This email is already registered.\"}",
                "",
                "application/json"
            );

            return;
        }

        sendResponse(
            clientsocket,
            500,
            "{\"message\":\"Database error. Registration failed.\"}",
            "",
            "application/json"
        );

        return;
    }


    // --------------------------------
    // ROUTE 3: GET /login
    // DISPLAY LOGIN FORM
    // --------------------------------

    if (method == "GET" && url == "/login") {

        string fileContent;
        string contentType;
        int statusCode = 404;

        bool fileFound = readStaticFile(
            "/login.html",
            fileContent,
            contentType,
            statusCode
        );

        if (!fileFound) {

            sendResponse(
                clientsocket,
                statusCode,
                "<h1>Login page not found!</h1>"
            );

            return;
        }

        sendResponse(
            clientsocket,
            200,
            fileContent,
            "",
            contentType
        );

        return;
    }


    // --------------------------------
    // ROUTE 4: GET /register
    // DISPLAY REGISTRATION FORM
    // --------------------------------

    if (method == "GET" && url == "/register") {

        string fileContent;
        string contentType;
        int statusCode = 404;

        bool fileFound = readStaticFile(
            "/register.html",
            fileContent,
            contentType,
            statusCode
        );

        if (!fileFound) {

            sendResponse(
                clientsocket,
                statusCode,
                "<h1>Registration page not found!</h1>"
            );

            return;
        }

        sendResponse(
            clientsocket,
            200,
            fileContent,
            "",
            contentType
        );

        return;
    }


    // --------------------------------
    // ROUTE 5: POST /login
    // REAL SQLITE LOGIN + SESSION
    // --------------------------------

    if (method == "POST" && url == "/login") {

        string body = getBody(request);

        // Accept either email or username as the identifier.

        string identifier = getFormValue(body, "email");

        if (identifier.empty()) {
            identifier = getFormValue(body, "username");
        }

        string password = getFormValue(body, "password");

        if (identifier.empty() || password.empty()) {

            sendResponse(
                clientsocket,
                400,
                "<h1>Username/email and password are required.</h1>"
            );

            return;
        }

        if (identifier.size() > 254 || password.size() > 128) {

            sendResponse(
                clientsocket,
                400,
                "<h1>Invalid input.</h1>"
            );

            return;
        }

        // Verify credentials using SQLite.

        int userID = -1;

        bool authenticated = authenticateUser(
            identifier,
            password,
            userID
        );

        if (!authenticated) {

            sendResponse(
                clientsocket,
                401,
                "<h1>Invalid username/email or password.</h1>"
            );

            return;
        }

        // Create a session only after successful login.

        string sessionID;

        if (!createSession(userID, sessionID)) {

            sendResponse(
                clientsocket,
                500,
                "<h1>Could not create session.</h1>"
            );

            return;
        }

        {
            unique_lock<mutex> lock(printMutex);

            cout << "\nUser logged in successfully!\n";
            cout << "User ID: " << userID << endl;
        }

        // Send session ID to the browser.

        string cookieHeader =
            "Set-Cookie: session_id=" + sessionID +
            "; HttpOnly; SameSite=Lax; Path=/\r\n";

        string responseHTML =
            "<html>"
            "<body>"
            "<h1>Login successful!</h1>"
            "<p>Welcome!</p>"
            "<a href='/dashboard'>Open Dashboard</a>"
            "</body>"
            "</html>";

        sendResponse(
            clientsocket,
            200,
            responseHTML,
            cookieHeader
        );

        return;
    }


    // --------------------------------
    // ROUTE 6: GET /dashboard
    // PROTECTED ROUTE
    // --------------------------------

    if (method == "GET" && url == "/dashboard") {

        // Extract session ID from browser cookie.

        string sessionID = getCookieValue(
            request,
            "session_id"
        );

        int userID = -1;

        // Validate the session.

        if (!isSessionValid(sessionID, userID)) {

            string body =
                "<html>"
                "<body>"
                "<h1>Please login first!</h1>"
                "<a href='/login'>Go to Login</a>"
                "</body>"
                "</html>";

            sendResponse(
                clientsocket,
                401,
                body
            );

            return;
        }

        // Session is valid.

        string body =
            "<html>"
            "<body>"
            "<h1>Welcome to your Dashboard!</h1>"
            "<p>Your User ID is: " +
            to_string(userID) +
            "</p>"
            "</body>"
            "</html>";

        sendResponse(
            clientsocket,
            200,
            body
        );

        return;
    }


    // --------------------------------
    // ROUTE 7: STATIC FILE SERVING
    // --------------------------------

    if (method == "GET") {

        string fileContent;
        string contentType;
        int statusCode = 404;

        bool fileFound = readStaticFile(
            url,
            fileContent,
            contentType,
            statusCode
        );

        if (!fileFound) {

            sendResponse(
                clientsocket,
                statusCode,
                "<h1>" + to_string(statusCode) +
                " " + getStatusMessage(statusCode) + "</h1>"
            );

            return;
        }

        sendResponse(
            clientsocket,
            200,
            fileContent,
            "",
            contentType
        );

        return;
    }


    // --------------------------------
    // ROUTE 8: UNSUPPORTED METHOD
    // --------------------------------

    if (method != "GET" && method != "POST") {

        sendResponse(
            clientsocket,
            405,
            "<h1>405 Method Not Allowed</h1>",
            "Allow: GET, POST\r\n"
        );

        return;
    }


    // --------------------------------
    // ROUTE 9: UNKNOWN URL
    // --------------------------------

    sendResponse(
        clientsocket,
        404,
        "<h1>404 Not Found</h1>"
    );
}
