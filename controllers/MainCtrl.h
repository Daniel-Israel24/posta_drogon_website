#pragma once

#include <drogon/HttpController.h>

using namespace drogon;

class MainCtrl : public drogon::HttpController<MainCtrl>
{
  public:
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(MainCtrl::CreatePost, "/post/create", Post);
    ADD_METHOD_TO(MainCtrl::UpdatePost, "/post/update/{id}", Post);
    ADD_METHOD_TO(MainCtrl::DeletePost, "/post/delete/{id}", Post);
    ADD_METHOD_TO(MainCtrl::CreatePostForm, "/post/create", Get);
    ADD_METHOD_TO(MainCtrl::UpdatePostForm, "/post/update/{id}", Get);
    ADD_METHOD_TO(MainCtrl::GetPosts, "/", Get);
    ADD_METHOD_TO(MainCtrl::GetPosts, "/post/list", Get);
    ADD_METHOD_TO(MainCtrl::GetPost, "/post/{id}", Get);
    METHOD_LIST_END

    void CreatePost(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&callback);
    void UpdatePost(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&callback, int id);
    void CreatePostForm(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&callback);
    void UpdatePostForm(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&callback, int id);
    void DeletePost(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&callback, int id);
    void GetPosts(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&callback);
    void GetPost(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&callback, int id);
};
