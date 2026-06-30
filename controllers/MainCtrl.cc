#include "MainCtrl.h"
#include <drogon/orm/Mapper.h>
#include <optional>
#include "../models/Posts.h"
#include "../models/Users.h"
#include <algorithm>

namespace {

std::string slugFromTitle(const std::string &title) {
    std::string slug;
    for (auto c : title) {
        if (std::isalnum(static_cast<unsigned char>(c))) {
            slug.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
        } else if (std::isspace(static_cast<unsigned char>(c)) || c == '_' || c == '-') {
            if (slug.empty() || slug.back() != '-') {
                slug.push_back('-');
            }
        }
    }
    if (!slug.empty() && slug.back() == '-') {
        slug.pop_back();
    }
    return slug.empty() ? "post" : slug;
}

int64_t currentUserId(const HttpRequestPtr &req) {
    if (auto session = req->session()) {
        auto id = session->get<std::string>("user_id");
        if (!id.empty()) {
            try {
                return std::stoll(id);
            } catch (...) {
            }
        }
    }
    return 0;
}

std::string currentUsername(const HttpRequestPtr &req) {
    if (auto session = req->session()) {
        return session->get<std::string>("username");
    }
    return std::string();
}

std::optional<drogon_model::sqlite3::Posts> getPostById(const drogon::orm::DbClientPtr &db, int id) {
    auto result = db->execSqlSync("select * from posts where id = ?", id);
    if (result.empty()) {
        return std::nullopt;
    }
    return drogon_model::sqlite3::Posts(result[0], -1);
}

} // namespace

void MainCtrl::CreatePost(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&callback) {
    auto userId = currentUserId(req);
    if (userId <= 0) {
        callback(HttpResponse::newRedirectionResponse("/login"));
        return;
    }
    auto title = req->getParameter("title");
    auto slug = req->getParameter("slug");
    auto content = req->getParameter("content");

    if (title.empty() || content.empty()) {
        HttpViewData data;
        data["errorMsg"] = "Title and content are required.";
        data["title"] = title;
        data["slug"] = slug;
        data["content"] = content;
        callback(HttpResponse::newHttpViewResponse("create_post.csp", data));
        return;
    }
    if (slug.empty()) {
        slug = slugFromTitle(title);
    }
    auto db = drogon::app().getDbClient();
    drogon::orm::Mapper<drogon_model::sqlite3::Posts> mapper(db);
    drogon_model::sqlite3::Posts post;
    post.setTitle(title);
    post.setSlug(slug);
    post.setContent(content);
    post.setAuthorId(userId);
    mapper.insert(post);
    callback(HttpResponse::newRedirectionResponse("/"));
}

void MainCtrl::UpdatePost(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&callback, int id) {
    auto userId = currentUserId(req);
    if (userId <= 0) {
        callback(HttpResponse::newRedirectionResponse("/login"));
        return;
    }
    auto db = app().getDbClient();
    auto postOpt = getPostById(db, id);
    if (!postOpt.has_value() || postOpt->getValueOfAuthorId() != userId) {
        callback(HttpResponse::newRedirectionResponse("/"));
        return;
    }
    auto title = req->getParameter("title");
    auto slug = req->getParameter("slug");
    auto content = req->getParameter("content");
    if (title.empty() || content.empty()) {
        HttpViewData data;
        data["errorMsg"] = "Title and content are required.";
        data["id"] = id;
        data["title"] = title;
        data["slug"] = slug;
        data["content"] = content;
        callback(HttpResponse::newHttpViewResponse("update_post.csp", data));
        return;
    }
    if (slug.empty()) {
        slug = slugFromTitle(title);
    }
    auto &post = *postOpt;
    post.setTitle(title);
    post.setSlug(slug);
    post.setContent(content);
    drogon::orm::Mapper<drogon_model::sqlite3::Posts> mapper(db);
    mapper.update(post);
    callback(HttpResponse::newRedirectionResponse("/post/" + std::to_string(id)));
}

void MainCtrl::CreatePostForm(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&callback) {
    if (currentUserId(req) <= 0) {
        callback(HttpResponse::newRedirectionResponse("/login"));
        return;
    }
    callback(HttpResponse::newHttpViewResponse("create_post.csp"));
}

void MainCtrl::UpdatePostForm(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&callback, int id) {
    auto userId = currentUserId(req);
    if (userId <= 0) {
        callback(HttpResponse::newRedirectionResponse("/login"));
        return;
    }
    auto db = app().getDbClient();
    auto postOpt = getPostById(db, id);
    if (!postOpt.has_value() || postOpt->getValueOfAuthorId() != userId) {
        callback(HttpResponse::newRedirectionResponse("/"));
        return;
    }
    auto &post = *postOpt;
    HttpViewData data;
    data["id"] = post.getValueOfId();
    data["title"] = post.getValueOfTitle();
    data["slug"] = post.getValueOfSlug();
    data["content"] = post.getValueOfContent();
    callback(HttpResponse::newHttpViewResponse("update_post.csp", data));
}

void MainCtrl::DeletePost(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&callback, int id) {
    auto userId = currentUserId(req);
    if (userId <= 0) {
        callback(HttpResponse::newRedirectionResponse("/login"));
        return;
    }
    auto db = app().getDbClient();
    auto postOpt = getPostById(db, id);
    if (!postOpt.has_value() || postOpt->getValueOfAuthorId() != userId) {
        callback(HttpResponse::newRedirectionResponse("/"));
        return;
    }
    drogon::orm::Mapper<drogon_model::sqlite3::Posts> mapper(db);
    mapper.deleteByPrimaryKey(id);
    callback(HttpResponse::newRedirectionResponse("/"));
}

void MainCtrl::GetPosts(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&callback) {
    auto db = app().getDbClient();
    auto result = db->execSqlSync("select p.id, p.title, p.slug, p.content, p.author_id, p.created_at, u.username as author_name from posts p left join users u on u.id = p.author_id order by p.created_at desc");
    std::vector<std::map<std::string, std::string>> posts;
    for (const auto &row : result) {
        std::map<std::string, std::string> item;
        item["id"] = std::to_string(row["id"].as<int64_t>());
        item["title"] = row["title"].as<std::string>();
        item["slug"] = row["slug"].as<std::string>();
        item["content"] = row["content"].as<std::string>();
        item["authorId"] = std::to_string(row["author_id"].as<int64_t>());
        item["authorName"] = row["author_name"].isNull() ? "Unknown" : row["author_name"].as<std::string>();
        item["createdAt"] = row["created_at"].as<std::string>();
        posts.emplace_back(std::move(item));
    }
    HttpViewData data;
    data["posts"] = posts;
    data["isLoggedIn"] = currentUserId(req) > 0;
    data["currentUserId"] = static_cast<int>(currentUserId(req));
    data["currentUsername"] = currentUsername(req);
    callback(HttpResponse::newHttpViewResponse("index.csp", data));
}

void MainCtrl::GetPost(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&callback, int id) {
    auto db = app().getDbClient();
    auto result = db->execSqlSync("select p.id, p.title, p.slug, p.content, p.author_id, p.created_at, p.updated_at, u.username as author_name from posts p left join users u on u.id = p.author_id where p.id = ? limit 1", id);
    if (result.empty()) {
        callback(HttpResponse::newRedirectionResponse("/"));
        return;
    }
    const auto &row = result[0];
    HttpViewData data;
    data["id"] = row["id"].as<int64_t>();
    data["title"] = row["title"].as<std::string>();
    data["slug"] = row["slug"].as<std::string>();
    data["content"] = row["content"].as<std::string>();
    data["authorId"] = row["author_id"].as<int64_t>();
    data["authorName"] = row["author_name"].isNull() ? "Unknown" : row["author_name"].as<std::string>();
    data["createdAt"] = row["created_at"].as<std::string>();
    data["updatedAt"] = row["updated_at"].as<std::string>();
    auto ownerId = currentUserId(req);
    data["isOwner"] = ownerId > 0 && ownerId == row["author_id"].as<int64_t>();
    data["currentUsername"] = currentUsername(req);
    data["isLoggedIn"] = ownerId > 0;
    callback(HttpResponse::newHttpViewResponse("post_detail.csp", data));
}
