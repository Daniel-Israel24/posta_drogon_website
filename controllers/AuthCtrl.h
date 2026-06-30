#pragma once

#include <drogon/HttpController.h>

using namespace drogon;

class AuthCtrl : public drogon::HttpController<AuthCtrl>
{
  public:
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(AuthCtrl::showLogin, "/login", Get);
    ADD_METHOD_TO(AuthCtrl::submitLogin, "/login", Post);
    ADD_METHOD_TO(AuthCtrl::showSignup, "/signup", Get);
    ADD_METHOD_TO(AuthCtrl::submitSignup, "/signup", Post);
    ADD_METHOD_TO(AuthCtrl::logout, "/logout", Get);
    ADD_METHOD_TO(AuthCtrl::showProfile, "/profile", Get);
    ADD_METHOD_TO(AuthCtrl::submitProfile, "/profile", Post);
    METHOD_LIST_END

    void showLogin(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);
    void submitLogin(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);
    void showSignup(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);
    void submitSignup(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);
    void logout(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);
    void showProfile(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);
    void submitProfile(const HttpRequestPtr &req, std::function<void (const HttpResponsePtr &)> &&callback);
};
