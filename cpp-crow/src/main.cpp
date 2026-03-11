#include "crow.h"
#include <pqxx/pqxx>
#include <cstdlib>
#include <string>

std::string db_url;

int main() {
    const char* env_url = std::getenv("DATABASE_URL");
    db_url = env_url ? env_url : "postgresql://postgres:postgres@db:5432/itemsdb";

    // Create table on startup
    {
        pqxx::connection c(db_url);
        pqxx::work txn(c);
        txn.exec(R"(
            CREATE TABLE IF NOT EXISTS items (
                id SERIAL PRIMARY KEY,
                name VARCHAR(255) NOT NULL,
                description TEXT,
                created_at TIMESTAMPTZ DEFAULT NOW()
            )
        )");
        txn.commit();
    }

    crow::SimpleApp app;

    // GET /health
    CROW_ROUTE(app, "/health")([]() {
        crow::json::wvalue r;
        r["status"] = "ok";
        return crow::response(200, r);
    });

    // GET /items
    CROW_ROUTE(app, "/items")([]() {
        pqxx::connection c(db_url);
        pqxx::work txn(c);
        auto rows = txn.exec("SELECT id, name, description, created_at FROM items ORDER BY id");
        txn.commit();

        crow::json::wvalue result = crow::json::wvalue::list();
        int i = 0;
        for (const auto& row : rows) {
            crow::json::wvalue item;
            item["id"] = row[0].as<int>();
            item["name"] = std::string(row[1].c_str());
            item["description"] = row[2].is_null() ? "" : std::string(row[2].c_str());
            item["created_at"] = std::string(row[3].c_str());
            result[i++] = std::move(item);
        }
        return crow::response(200, result);
    });

    // POST /items
    CROW_ROUTE(app, "/items").methods(crow::HTTPMethod::POST)([](const crow::request& req) {
        auto body = crow::json::load(req.body);
        if (!body || !body.has("name") || std::string(body["name"].s()).empty()) {
            crow::json::wvalue e;
            e["error"] = "name is required";
            return crow::response(400, e);
        }
        std::string name = std::string(body["name"].s());
        std::string desc = body.has("description") ? std::string(body["description"].s()) : "";

        pqxx::connection c(db_url);
        pqxx::work txn(c);
        auto res = txn.exec_params(
            "INSERT INTO items (name, description) VALUES ($1, $2) RETURNING id, name, description, created_at",
            name, desc
        );
        txn.commit();

        crow::json::wvalue item;
        item["id"] = res[0][0].as<int>();
        item["name"] = std::string(res[0][1].c_str());
        item["description"] = res[0][2].is_null() ? "" : std::string(res[0][2].c_str());
        item["created_at"] = std::string(res[0][3].c_str());
        return crow::response(201, item);
    });

    // GET /items/<id>
    CROW_ROUTE(app, "/items/<int>")([](int id) {
        pqxx::connection c(db_url);
        pqxx::work txn(c);
        auto res = txn.exec_params(
            "SELECT id, name, description, created_at FROM items WHERE id=$1", id
        );
        txn.commit();

        if (res.empty()) {
            crow::json::wvalue e;
            e["error"] = "not found";
            return crow::response(404, e);
        }
        crow::json::wvalue item;
        item["id"] = res[0][0].as<int>();
        item["name"] = std::string(res[0][1].c_str());
        item["description"] = res[0][2].is_null() ? "" : std::string(res[0][2].c_str());
        item["created_at"] = std::string(res[0][3].c_str());
        return crow::response(200, item);
    });

    // PUT /items/<id>
    CROW_ROUTE(app, "/items/<int>").methods(crow::HTTPMethod::PUT)([](const crow::request& req, int id) {
        auto body = crow::json::load(req.body);
        if (!body) {
            crow::json::wvalue e;
            e["error"] = "invalid json";
            return crow::response(400, e);
        }
        std::string name = body.has("name") ? std::string(body["name"].s()) : "";
        std::string desc = body.has("description") ? std::string(body["description"].s()) : "";

        pqxx::connection c(db_url);
        pqxx::work txn(c);
        auto res = txn.exec_params(
            "UPDATE items SET name=$1, description=$2 WHERE id=$3 RETURNING id, name, description, created_at",
            name, desc, id
        );
        txn.commit();

        if (res.empty()) {
            crow::json::wvalue e;
            e["error"] = "not found";
            return crow::response(404, e);
        }
        crow::json::wvalue item;
        item["id"] = res[0][0].as<int>();
        item["name"] = std::string(res[0][1].c_str());
        item["description"] = res[0][2].is_null() ? "" : std::string(res[0][2].c_str());
        item["created_at"] = std::string(res[0][3].c_str());
        return crow::response(200, item);
    });

    // DELETE /items/<id>
    CROW_ROUTE(app, "/items/<int>").methods(crow::HTTPMethod::Delete)([](int id) {
        pqxx::connection c(db_url);
        pqxx::work txn(c);
        auto res = txn.exec_params("DELETE FROM items WHERE id=$1 RETURNING id", id);
        txn.commit();

        if (res.empty()) {
            crow::json::wvalue e;
            e["error"] = "not found";
            return crow::response(404, e);
        }
        return crow::response(204);
    });

    app.port(8080).multithreaded().run();
    return 0;
}
