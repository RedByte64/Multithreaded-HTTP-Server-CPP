#include "common.h"

bool decodeURL(string url, string& decoded) {

    decoded.clear();

    auto hexValue = [](char c) -> int {

        if (c >= '0' && c <= '9') return c - '0';

        if (c >= 'a' && c <= 'f') return c - 'a' + 10;

        if (c >= 'A' && c <= 'F') return c - 'A' + 10;

        return -1;
    };

    for (size_t i = 0; i < url.size(); i++) {

        if (url[i] == '%') {

            if (i + 2 >= url.size()) {
                return false;
            }

            int high = hexValue(url[i + 1]);
            int low = hexValue(url[i + 2]);

            if (high == -1 || low == -1) {
                return false;
            }

            char value = (high * 16) + low;

            if (value == '\0' ||
                value == '\\' ||
                value == '/') {

                return false;
            }

            decoded += value;

            i += 2;
        }
        else {

            decoded += url[i];
        }
    }

    return true;
}

string getContentType(string filename) {

    size_t position = filename.find_last_of('.');

    if (position == string::npos) {
        return "application/octet-stream";
    }

    string extension = toLowerCase(
        filename.substr(position)
    );

    if (extension == ".html" || extension == ".htm")
        return "text/html; charset=utf-8";

    if (extension == ".css")
        return "text/css; charset=utf-8";

    if (extension == ".js")
        return "application/javascript";

    if (extension == ".json")
        return "application/json";

    if (extension == ".txt")
        return "text/plain; charset=utf-8";

    if (extension == ".png")
        return "image/png";

    if (extension == ".jpg" || extension == ".jpeg")
        return "image/jpeg";

    if (extension == ".gif")
        return "image/gif";

    if (extension == ".svg")
        return "image/svg+xml";

    if (extension == ".ico")
        return "image/x-icon";

    if (extension == ".pdf")
        return "application/pdf";

    if (extension == ".webp")
        return "image/webp";

    return "application/octet-stream";
}

bool isInsidePublicFolder(
    const fs::path& root,
    const fs::path& file
) {

    fs::path relativePath = file.lexically_relative(root);

    if (relativePath.empty() || relativePath.is_absolute()) {
        return false;
    }

    for (const auto& part : relativePath) {

        if (part == "..") {
            return false;
        }
    }

    return true;
}

bool readStaticFile(
    string url,
    string& fileContent,
    string& contentType,
    int& statusCode
) {

    statusCode = 404;

    string decodedURL;

    if (!decodeURL(url, decodedURL)) {
        statusCode = 400;
        return false;
    }

    if (decodedURL.empty() || decodedURL[0] != '/') {
        statusCode = 400;
        return false;
    }

    if (decodedURL.size() > 1 && decodedURL[1] == '/') {
        statusCode = 400;
        return false;
    }

    string relativeURL = decodedURL.substr(1);

    if (relativeURL.find('\\') != string::npos ||
        relativeURL.find(':') != string::npos) {

        statusCode = 403;
        return false;
    }

    stringstream pathStream(relativeURL);

    string component;

    while (getline(pathStream, component, '/')) {

        if (component == ".." || component == ".") {
            statusCode = 403;
            return false;
        }
    }

    if (relativeURL.empty()) {
        relativeURL = "index.html";
    }

    try {

        fs::path root = fs::canonical("public");

        fs::path requestedPath = root / fs::path(relativeURL);

        fs::path actualPath = fs::canonical(requestedPath);

        if (!isInsidePublicFolder(root, actualPath)) {
            statusCode = 403;
            return false;
        }

        if (fs::is_directory(actualPath)) {

            actualPath = fs::canonical(
                actualPath / "index.html"
            );

            if (!isInsidePublicFolder(root, actualPath)) {
                statusCode = 403;
                return false;
            }
        }

        if (!fs::is_regular_file(actualPath)) {
            statusCode = 404;
            return false;
        }

        uintmax_t fileSize = fs::file_size(actualPath);

        if (fileSize > MAX_STATIC_FILE_SIZE) {
            statusCode = 413;
            return false;
        }

        ifstream file(actualPath, ios::binary);

        if (!file.is_open()) {
            statusCode = 404;
            return false;
        }

        fileContent.assign(
            istreambuf_iterator<char>(file),
            istreambuf_iterator<char>()
        );

        if (file.bad()) {
            statusCode = 500;
            return false;
        }

        contentType = getContentType(actualPath.string());

        statusCode = 200;

        return true;
    }
    catch (const fs::filesystem_error&) {

        statusCode = 404;
        return false;
    }
}
