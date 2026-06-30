# Posta - Drogon Blog Application

A modern blog application built with **Drogon**, a high-performance C++17 web framework. Posta provides user authentication, post management, and a RESTful API for blogging functionality.

## Table of Contents

- [Project Overview](#project-overview)
- [Project Structure](#project-structure)
- [Routes & API Documentation](#routes--api-documentation)
- [Database Schema](#database-schema)
- [Technology Stack](#technology-stack)
- [Configuration](#configuration)
- [Building & Running](#building--running)
- [Development](#development)

---

## Project Overview

**Posta** is a full-stack blog platform featuring:

- **User Authentication**: Secure login/signup with password hashing
- **Post Management**: Create, read, update, and delete blog posts
- **User Profiles**: User profile management and display
- **RESTful API**: JSON API endpoints for posts and users
- **Web Views**: Server-side rendered HTML views using Drogon's CSP templating
- **Session Management**: Persistent user sessions with configurable timeouts
- **Database**: SQLite for data persistence

**Server**: Listens on `0.0.0.0:5555`

---

## Project Structure

```
posta_drogon_website/
├── controllers/              # HTTP request handlers (MVC controllers)
│   ├── AuthCtrl.cc/h        # Authentication (login, signup, logout, profile)
│   ├── MainCtrl.cc/h        # Web pages (post listing, creation, updates)
│   ├── RestfulPostsCtrl.cc/h    # REST API for posts
│   ├── RestfulUsersCtrl.cc/h    # REST API for users
│   └── RestfulPostsCtrlBase.cc/h, RestfulUsersCtrlBase.cc/h  # Base classes
├── models/                  # Data models (auto-generated ORM)
│   ├── Posts.h/cc           # Post model with columns: id, author_id, title, slug, content, timestamps
│   ├── Users.h/cc           # User model with columns: id, username, email, password_hash, created_at
│   └── model.json           # Model configuration
├── views/                   # Server-side rendered templates (CSP format)
│   ├── index.csp            # Homepage - list all posts
│   ├── post_detail.csp      # Individual post view
│   ├── create_post.csp      # Post creation form
│   ├── update_post.csp      # Post editing form
│   ├── login.csp            # Login page
│   ├── signup.csp           # User registration page
│   └── profile.csp          # User profile page
├── filters/                 # HTTP filters/middleware (empty)
├── plugins/                 # Drogon plugins (empty)
├── utils/                   # Utility functions
│   └── PasswordUtils.h      # Password hashing utilities
├── test/                    # Unit tests
│   └── test_main.cc         # Test entry point
├── build/                   # CMake build output (auto-generated)
├── uploads/                 # File upload storage
│   └── tmp/                 # Temporary uploads directory
├── main.cc                  # Application entry point
├── CMakeLists.txt           # CMake build configuration
├── config.json              # Main configuration file (JSON)
├── config.yaml              # Alternative YAML configuration
└── schema.sql               # Database schema definitions
```

### Key Directories

| Directory | Purpose |
|-----------|---------|
| `controllers/` | HTTP request handlers - define routes and business logic |
| `models/` | ORM data models - auto-generated from database schema |
| `views/` | HTML templates (CSP format) for server-side rendering |
| `filters/` | Middleware/filters for request processing |
| `plugins/` | External plugin integrations |
| `utils/` | Shared utility functions |
| `test/` | Unit and integration tests |
| `build/` | CMake build artifacts |

---

## Routes & API Documentation

### 1. Authentication Routes (Web Pages)

**Controller**: `AuthCtrl`

#### Login
- **GET** `/login` - Display login form
- **POST** `/login` - Submit login credentials
  - **Parameters**: `username`, `password`
  - **Response**: Redirects to homepage on success, login page on failure

#### Signup (Registration)
- **GET** `/signup` - Display signup form
- **POST** `/signup` - Create new user account
  - **Parameters**: `username`, `email`, `password`, `password_confirm`
  - **Response**: Redirects to homepage on success, signup page on failure

#### Logout
- **GET** `/logout` - Clear session and logout user
  - **Response**: Redirects to homepage

#### Profile
- **GET** `/profile` - Display current user's profile (requires authentication)
- **POST** `/profile` - Update user profile information
  - **Parameters**: `email`, `username` (optional)
  - **Response**: Refreshes profile page with updated info

---

### 2. Post Management Routes (Web Pages)

**Controller**: `MainCtrl`

#### Homepage / Post Listing
- **GET** `/` - Display homepage with all blog posts
- **GET** `/post/list` - Display list of posts (alias for `/`)
  - **Response**: Rendered HTML with post list

#### View Post Details
- **GET** `/post/{id}` - Display individual post with full content
  - **Path Parameter**: `id` - Post ID (integer)
  - **Response**: Rendered HTML post detail page

#### Create Post (Form & Submit)
- **GET** `/post/create` - Display post creation form (requires authentication)
- **POST** `/post/create` - Submit new post
  - **Parameters**: `title`, `content` (form data)
  - **Response**: Redirects to newly created post on success

#### Update Post (Form & Submit)
- **GET** `/post/update/{id}` - Display post editing form (requires ownership)
  - **Path Parameter**: `id` - Post ID
- **POST** `/post/update/{id}` - Submit post updates
  - **Path Parameter**: `id` - Post ID
  - **Parameters**: `title`, `content`
  - **Response**: Redirects to updated post

#### Delete Post
- **POST** `/post/delete/{id}` - Delete a post (requires ownership)
  - **Path Parameter**: `id` - Post ID
  - **Response**: Redirects to homepage after deletion

---

### 3. REST API - Posts

**Controller**: `RestfulPostsCtrl`

Base path: `/posts`

#### Get All Posts
- **GET** `/posts` - Retrieve all posts as JSON
  - **Query Parameters**: (optional) `limit`, `offset` for pagination
  - **Response**: JSON array of posts
  ```json
  [
    {
      "id": 1,
      "author_id": 1,
      "title": "First Post",
      "slug": "first-post",
      "content": "Post content here...",
      "created_at": "2024-01-01T10:00:00Z",
      "updated_at": "2024-01-01T10:00:00Z"
    }
  ]
  ```

#### Get Single Post
- **GET** `/posts/{id}` - Retrieve specific post by ID
  - **Path Parameter**: `id` - Post ID
  - **Response**: JSON object with post details

#### Create Post (API)
- **POST** `/posts` - Create new post via API
  - **Content-Type**: `application/json`
  - **Request Body**:
    ```json
    {
      "title": "New Post Title",
      "slug": "new-post-title",
      "content": "Post content...",
      "author_id": 1
    }
    ```
  - **Response**: Created post with ID and timestamps (201 Created)

#### Update Post (API)
- **PUT** `/posts/{id}` - Update existing post
  - **Path Parameter**: `id` - Post ID
  - **Content-Type**: `application/json`
  - **Request Body**: Same as POST (only changed fields needed)
  - **Response**: Updated post object (200 OK)

#### Delete Post (API)
- **DELETE** `/posts/{id}` - Delete post by ID
  - **Path Parameter**: `id` - Post ID
  - **Response**: Empty response (204 No Content) or error message

#### CORS Support
- **OPTIONS** `/posts` - CORS preflight request support
- **OPTIONS** `/posts/{id}` - CORS preflight for single post endpoint

---

### 4. REST API - Users

**Controller**: `RestfulUsersCtrl`

Base path: `/users`

#### Get All Users
- **GET** `/users` - Retrieve all users
  - **Response**: JSON array of users
  ```json
  [
    {
      "id": 1,
      "username": "john_doe",
      "email": "john@example.com",
      "password_hash": "[hashed]",
      "created_at": "2024-01-01T10:00:00Z"
    }
  ]
  ```

#### Get Single User
- **GET** `/users/{id}` - Retrieve user by ID
  - **Path Parameter**: `id` - User ID

#### Create User (API)
- **POST** `/users` - Create new user via API
  - **Content-Type**: `application/json`
  - **Request Body**:
    ```json
    {
      "username": "new_user",
      "email": "user@example.com",
      "password_hash": "[hashed_password]"
    }
    ```

#### Update User (API)
- **PUT** `/users/{id}` - Update user information
  - **Path Parameter**: `id` - User ID
  - **Content-Type**: `application/json`

#### Delete User (API)
- **DELETE** `/users/{id}` - Delete user account
  - **Path Parameter**: `id` - User ID

#### CORS Support
- **OPTIONS** `/users` - CORS preflight for users collection
- **OPTIONS** `/users/{id}` - CORS preflight for single user

---

## Database Schema

### Tables

#### `users` Table
| Column | Type | Constraints | Description |
|--------|------|-------------|-------------|
| `id` | INTEGER | PRIMARY KEY | Unique user identifier |
| `username` | TEXT | NOT NULL, UNIQUE | User login name |
| `email` | TEXT | NOT NULL, UNIQUE | User email address |
| `password_hash` | TEXT | NOT NULL | Bcrypt or similar hash |
| `created_at` | DATETIME | NOT NULL | Account creation timestamp |

#### `posts` Table
| Column | Type | Constraints | Description |
|--------|------|-------------|-------------|
| `id` | INTEGER | PRIMARY KEY | Unique post identifier |
| `author_id` | INTEGER | FOREIGN KEY (users.id) | Post author |
| `title` | TEXT | NOT NULL | Post title |
| `slug` | TEXT | UNIQUE | URL-friendly post identifier |
| `content` | TEXT | NOT NULL | Full post content/body |
| `created_at` | DATETIME | NOT NULL | Post creation timestamp |
| `updated_at` | DATETIME | NOT NULL | Last modification timestamp |

### Models

The project uses Drogon ORM with auto-generated model classes:

- **`Posts`** - ORM model in [models/Posts.h](models/Posts.h) and [models/Posts.cc](models/Posts.cc)
- **`Users`** - ORM model in [models/Users.h](models/Users.h) and [models/Users.cc](models/Users.cc)

Models provide database mapping, validation, and query building capabilities.

---

## Technology Stack

| Component | Technology | Version |
|-----------|-----------|---------|
| Framework | **Drogon** | Latest |
| Language | **C++** | C++17/C++20 |
| Database | **SQLite3** | Latest |
| Build System | **CMake** | 3.5+ |
| HTTP Server | **Trantor** (built-in) | N/A |
| ORM | **Drogon ORM** | Built-in |
| JSON | **jsoncpp** | Latest |
| Session Management | **Drogon Built-in** | N/A |
| Plugin System | **Drogon Plugins** | AccessLogger, PromExporter |

---

## Configuration

### Configuration Files

#### 1. **config.json** (Primary Configuration)

```json
{
  "db_clients": [{
    "name": "default",
    "rdbms": "sqlite3",
    "filename": "../posta.db",
    "number_of_connections": 1,
    "timeout": -1.0
  }],
  "app": {
    "number_of_threads": 1,
    "enable_session": true,
    "session_timeout": 3600,
    "session_same_site": "Lax",
    "session_cookie_key": "POSTA_SESSION",
    "session_max_age": 3600,
    "document_root": "./",
    "home_page": "index.html",
    "use_implicit_page": true,
    "implicit_page": "index.html",
    "use_gzip": true,
    "use_sendfile": true,
    "log": {
      "use_spdlog": false,
      "log_level": "DEBUG"
    }
  }
}
```

**Key Settings**:
- `db_clients` - Database connection pool
- `enable_session` - Enable HTTP sessions
- `session_timeout` - Session expiration in seconds
- `log_level` - Logging verbosity (DEBUG, INFO, WARN, ERROR)

#### 2. **config.yaml** (Alternative Configuration)

Alternative YAML format configuration (currently commented out in main.cc).

### Server Configuration

**main.cc** currently configures:

```cpp
drogon::app().addListener("0.0.0.0", 5555);  // HTTP on port 5555
drogon::app().loadConfigFile("../config.json");
drogon::app().run();  // Start server
```

---

## Building & Running

### Prerequisites

- CMake 3.5 or later
- C++17+ compiler (GCC, Clang, MSVC)
- Drogon framework with dependencies
- SQLite3 development libraries
- jsoncpp library

### Build Steps

```bash
# Navigate to project directory
cd posta_drogon_website

# Create build directory
mkdir -p build
cd build

# Generate CMake build files
cmake ..

# Compile project
cmake --build .

# Or use make directly
make
```

### Running the Application

```bash
# From build directory
./posta

# Server will output:
# [INFO] [2024-01-01 10:00:00] Server running on 0.0.0.0:5555
```

**Access the application**:
- Homepage: `http://localhost:5555/`
- Login: `http://localhost:5555/login`
- API: `http://localhost:5555/posts` (JSON API)

### Running Tests

```bash
cd build
cmake --build . --target posta_test
./test/posta_test
```

---

## Development

### Project Architecture

```
HTTP Request
    ↓
    └─→ Router (Drogon)
         ↓
         └─→ Controller (MainCtrl, AuthCtrl, etc.)
              ↓
              ├─→ Database Query (ORM Models)
              ├─→ Business Logic
              └─→ Response Rendering
                   ↓
                   ├─→ JSON (REST API)
                   └─→ HTML (CSP Templates)
```

### Adding New Routes

1. **Create/Modify Controller** in `controllers/`
2. **Define routes** using `METHOD_LIST_BEGIN/END`
3. **Implement handler methods**
4. **Rebuild** with CMake

Example:

```cpp
class MyCtrl : public drogon::HttpController<MyCtrl> {
  public:
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(MyCtrl::getPage, "/mypage", Get);
    METHOD_LIST_END
    
    void getPage(const HttpRequestPtr& req, 
                 std::function<void(const HttpResponsePtr&)>&& callback);
};
```

### Database Queries with ORM

```cpp
// Find all posts by user
auto mapper = drogon::orm::Mapper<Posts>{};
auto posts = mapper.findBy(Criteria(Posts::Cols::_author_id, CompareOperator::EQ, userId));

// Insert new post
Posts post;
post.setTitle("New Post");
post.setAuthorId(userId);
mapper.insert(post);
```

### Adding Database Migrations

Edit `schema.sql` and regenerate models:

```bash
cd build
drogon_ctl create model <model_name> <database>
```

### Debugging

**Enable detailed logging**:

In `config.json`, set:
```json
"log": {
  "log_level": "DEBUG"
}
```

**View server logs**:
```
./posta 2>&1 | tail -f
```

---

## File Reference

| File | Purpose |
|------|---------|
| [main.cc](main.cc) | Application entry point |
| [CMakeLists.txt](CMakeLists.txt) | Build configuration |
| [config.json](config.json) | Runtime configuration |
| [controllers/](controllers/) | HTTP request handlers |
| [models/](models/) | ORM data models |
| [views/](views/) | HTML templates |
| [utils/PasswordUtils.h](utils/PasswordUtils.h) | Password hashing |

---

## Notes

- **Sessions**: Enabled by default with 1-hour expiration
- **Database**: SQLite used for simplicity; easily switchable to PostgreSQL/MySQL
- **Static Files**: `/static/` directory for CSS, JS, images
- **File Uploads**: Stored in `build/uploads/tmp/` with subdirectories
- **Metrics**: Prometheus metrics available at `/metrics` (PromExporter plugin)
- **Access Logs**: Stored in `access.log` (AccessLogger plugin)

---

## License

[Add your license here]

## Author

[Add author information here]
