#include "AuthCtrl.h"
#include <drogon/orm/Mapper.h>
#include <optional>
#include <regex>
#include <sstream>
#include "../models/Users.h"
#include "../utils/PasswordUtils.h"

namespace {

bool isValidUsername(const std::string &username) {
    if (username.size() < 3 || username.size() > 32) {
        return false;
    }
    for (auto c : username) {
        if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-')) {
            return false;
        }
    }
    return true;
}

bool isValidEmail(const std::string &email) {
    static const std::regex pattern(R"(^[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}$)");
    return std::regex_match(email, pattern);
}

bool isValidPassword(const std::string &password) {
    if (password.size() < 8) {
        return false;
    }
    bool hasLetter = false;
    bool hasDigit = false;
    for (auto c : password) {
        if (std::isalpha(static_cast<unsigned char>(c))) {
            hasLetter = true;
        } else if (std::isdigit(static_cast<unsigned char>(c))) {
            hasDigit = true;
        }
    }
    return hasLetter && hasDigit;
}

std::optional<drogon_model::sqlite3::Users> findUserByIdentifier(const drogon::orm::DbClientPtr &db, const std::string &identifier) {
    auto result = db->execSqlSync("select * from users where username = ? or email = ? limit 1", identifier, identifier);
    if (result.empty()) {
        return std::nullopt;
    }
    return drogon_model::sqlite3::Users(result[0], -1);
}

std::optional<drogon_model::sqlite3::Users> findUserById(const drogon::orm::DbClientPtr &db, int64_t userId) {
    auto result = db->execSqlSync("select * from users where id = ? limit 1", userId);
    if (result.empty()) {
        return std::nullopt;
    }
    return drogon_model::sqlite3::Users(result[0], -1);
}

std::string formatDate(const trantor::Date &date) {
    return date.toFormattedString("%Y-%m-%d %H:%M:%S");
}

} // namespace

static std::string sessionUserId(const HttpRequestPtr &req) {
    if (auto session = req->session()) {
        return session->get<std::string>("user_id");
    }
    return std::string();
}

static std::string sessionUsername(const HttpRequestPtr &req) {
    if (auto session = req->session()) {
        return session->get<std::string>("username");
    }
    return std::string();
}

void AuthCtrl::showLogin(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback) {
    if (!sessionUserId(req).empty()) {
        callback(HttpResponse::newRedirectionResponse("/"));
        return;
    }
    HttpViewData data;
    data["title"] = "Sign in to Posta";
    data["errorMsg"] = std::string();
    data["identifier"] = std::string();
    callback(HttpResponse::newHttpViewResponse("login.csp", data));
}

void AuthCtrl::submitLogin(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback) {
    auto identifier = req->getParameter("identifier");
    auto password = req->getParameter("password");
    HttpViewData data;
    data["identifier"] = identifier;
    if (identifier.empty() || password.empty()) {
        data["errorMsg"] = "Please enter both username/email and password.";
        callback(HttpResponse::newHttpViewResponse("login.csp", data));
        return;
    }
    auto db = drogon::app().getDbClient();
    auto userOpt = findUserByIdentifier(db, identifier);
    if (!userOpt.has_value() || !PasswordUtils::verifyPassword(password, userOpt->getValueOfPasswordHash())) {
        data["errorMsg"] = "Invalid username/email or password.";
        callback(HttpResponse::newHttpViewResponse("login.csp", data));
        return;
    }
    auto session = req->session();
    if (session) {
        session->insert("user_id", std::to_string(userOpt->getValueOfId()));
        session->insert("username", userOpt->getValueOfUsername());
    }
    callback(HttpResponse::newRedirectionResponse("/"));
}

void AuthCtrl::showSignup(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback) {
    if (!sessionUserId(req).empty()) {
        callback(HttpResponse::newRedirectionResponse("/"));
        return;
    }
    HttpViewData data;
    data["title"] = "Create a Posta account";
    data["errorMsg"] = std::string();
    data["username"] = std::string();
    data["email"] = std::string();
    callback(HttpResponse::newHttpViewResponse("signup.csp", data));
}

void AuthCtrl::submitSignup(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback) {
    auto username = req->getParameter("username");
    auto email = req->getParameter("email");
    auto password = req->getParameter("password");
    auto confirmPassword = req->getParameter("confirm_password");
    HttpViewData data;
    data["username"] = username;
    data["email"] = email;
    if (!isValidUsername(username)) {
        data["errorMsg"] = "Username must be 3-32 characters and contain only letters, numbers, dash or underscore.";
        callback(HttpResponse::newHttpViewResponse("signup.csp", data));
        return;
    }
    if (!isValidEmail(email)) {
        data["errorMsg"] = "Please enter a valid email address.";
        callback(HttpResponse::newHttpViewResponse("signup.csp", data));
        return;
    }
    if (!isValidPassword(password)) {
        data["errorMsg"] = "Password must be at least 8 characters long and include letters and numbers.";
        callback(HttpResponse::newHttpViewResponse("signup.csp", data));
        return;
    }
    if (password != confirmPassword) {
        data["errorMsg"] = "The passwords do not match.";
        callback(HttpResponse::newHttpViewResponse("signup.csp", data));
        return;
    }
    auto db = drogon::app().getDbClient();
    auto countResult = db->execSqlSync("select count(*) as total from users where username = ? or email = ?", username, email);
    if (!countResult.empty() && countResult[0]["total"].as<int64_t>() > 0) {
        data["errorMsg"] = "Username or email is already taken.";
        callback(HttpResponse::newHttpViewResponse("signup.csp", data));
        return;
    }
    drogon::orm::Mapper<drogon_model::sqlite3::Users> mapper(db);
    drogon_model::sqlite3::Users user;
    user.setUsername(username);
    user.setEmail(email);
    user.setPasswordHash(PasswordUtils::makePasswordHash(password));
    mapper.insert(user);
    auto session = req->session();
    if (session) {
        session->insert("user_id", std::to_string(user.getValueOfId()));
        session->insert("username", username);
    }
    callback(HttpResponse::newRedirectionResponse("/"));
}

void AuthCtrl::logout(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback) {
    if (auto session = req->session()) {
        session->erase("user_id");
        session->erase("username");
    }
    callback(HttpResponse::newRedirectionResponse("/login"));
}

void AuthCtrl::showProfile(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback) {
    auto sessionUser = sessionUserId(req);
    if (sessionUser.empty()) {
        callback(HttpResponse::newRedirectionResponse("/login"));
        return;
    }
    auto userId = std::stoll(sessionUser);
    auto db = drogon::app().getDbClient();
    auto userOpt = findUserById(db, userId);
    if (!userOpt.has_value()) {
        callback(HttpResponse::newRedirectionResponse("/logout"));
        return;
    }
    HttpViewData data;
    data["username"] = userOpt->getValueOfUsername();
    data["email"] = userOpt->getValueOfEmail();
    data["createdAt"] = formatDate(userOpt->getValueOfCreatedAt());
    data["errorMsg"] = std::string();
    data["successMsg"] = std::string();
    callback(HttpResponse::newHttpViewResponse("profile.csp", data));
}

void AuthCtrl::submitProfile(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback) {
    auto sessionUser = sessionUserId(req);
    if (sessionUser.empty()) {
        callback(HttpResponse::newRedirectionResponse("/login"));
        return;
    }
    auto userId = std::stoll(sessionUser);
    auto username = req->getParameter("username");
    auto email = req->getParameter("email");
    auto currentPassword = req->getParameter("current_password");
    auto newPassword = req->getParameter("new_password");
    auto confirmPassword = req->getParameter("confirm_password");

    HttpViewData data;
    data["username"] = username;
    data["email"] = email;
    data["createdAt"] = std::string();
    data["successMsg"] = std::string();
    data["errorMsg"] = std::string();

    if (!isValidUsername(username)) {
        data["errorMsg"] = "Username must be 3-32 characters and contain only letters, numbers, dash or underscore.";
        callback(HttpResponse::newHttpViewResponse("profile.csp", data));
        return;
    }
    if (!isValidEmail(email)) {
        data["errorMsg"] = "Please enter a valid email address.";
        callback(HttpResponse::newHttpViewResponse("profile.csp", data));
        return;
    }
    if (!newPassword.empty() && newPassword != confirmPassword) {
        data["errorMsg"] = "New password and confirmation do not match.";
        callback(HttpResponse::newHttpViewResponse("profile.csp", data));
        return;
    }
    auto db = drogon::app().getDbClient();
    auto userOpt = findUserById(db, userId);
    if (!userOpt.has_value()) {
        callback(HttpResponse::newRedirectionResponse("/logout"));
        return;
    }
    auto existingCheck = db->execSqlSync("select count(*) as total from users where (username = ? or email = ?) and id != ?", username, email, userId);
    if (!existingCheck.empty() && existingCheck[0]["total"].as<int64_t>() > 0) {
        data["errorMsg"] = "That username or email is already used by another account.";
        callback(HttpResponse::newHttpViewResponse("profile.csp", data));
        return;
    }
    auto &user = *userOpt;
    user.setUsername(username);
    user.setEmail(email);
    if (!newPassword.empty()) {
        if (currentPassword.empty() || !PasswordUtils::verifyPassword(currentPassword, user.getValueOfPasswordHash())) {
            data["errorMsg"] = "To change your password, provide the current password and a valid new password.";
            callback(HttpResponse::newHttpViewResponse("profile.csp", data));
            return;
        }
        if (!isValidPassword(newPassword)) {
            data["errorMsg"] = "New password must be at least 8 characters long and include letters and numbers.";
            callback(HttpResponse::newHttpViewResponse("profile.csp", data));
            return;
        }
        user.setPasswordHash(PasswordUtils::makePasswordHash(newPassword));
    }
    drogon::orm::Mapper<drogon_model::sqlite3::Users> mapper(db);
    mapper.update(user);
    if (auto session = req->session()) {
        session->insert("username", username);
    }
    data["createdAt"] = formatDate(user.getValueOfCreatedAt());
    data["successMsg"] = "Your account details were updated successfully.";
    callback(HttpResponse::newHttpViewResponse("profile.csp", data));
}
