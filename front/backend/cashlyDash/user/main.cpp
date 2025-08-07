#include <chrono>
#include <ctime> 
#include "src/libs/crow_all.h"
#include "src/libs/json.hpp"
#include "src/userinfo/index.h"
#include <iostream>
long long current_timestamp() {
    auto now = std::chrono::system_clock::now();
    return std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
}
nlohmann::json create_response(int responseCode, const std::string& message, long long timestamp, const nlohmann::json& userDetails) {
    return {
        {"response", {
            {"code", responseCode},
            {"payload", {
                {"message", message},
                {"timestamp", std::to_string(timestamp)},
                {"userDetails", userDetails}
            }}
        }}
    };
}

void add_cors_headers(crow::response &res) {
    res.add_header("Access-Control-Allow-Origin", "*");
    res.add_header("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
    res.add_header("Access-Control-Allow-Headers", "Content-Type, Authorization");
}

int main() {
    crow::SimpleApp app;

    wsDbConfig dbConfig("samplex", "msl", "BK221409", "127.0.0.1", 5432);
    wsLogin creds;

    CROW_ROUTE(app, "/login").methods(crow::HTTPMethod::POST, crow::HTTPMethod::GET)([&dbConfig, &creds](const crow::request& req) {
        long long timestamp = current_timestamp();

        if (req.method == crow::HTTPMethod::POST) {
            try {
                auto json_data = nlohmann::json::parse(req.body);
                std::string username = json_data.at("email");
                int responseCode;
                std::string message;
                std::string userDetailsJson = creds.userinfo(dbConfig, username);
                nlohmann::json userDetails = nlohmann::json::parse(userDetailsJson);

                if (!userDetails.empty()) {
                    responseCode = 1;
                    message = "successful";
                } else {
                    responseCode = 0;
                    message = "Account not found";
                    userDetails = nlohmann::json();
                }
                nlohmann::json response_json = create_response(responseCode, message, timestamp, userDetails);
                crow::response res;
                add_cors_headers(res);
                res.code = 200;
                res.set_header("Content-Type", "application/json");
                res.write(response_json.dump(4));
                return res;

            } catch (const std::exception& e) {
                nlohmann::json response_json = create_response(0, "Request failed: " + std::string(e.what()), 0, {});
                crow::response res;
                add_cors_headers(res);
                res.code = 400;
                res.set_header("Content-Type", "application/json");
                res.write(response_json.dump(4));
                return res;
            }
        } else {
            nlohmann::json response_json = create_response(0, "Method Not Allowed", 0, {});
            crow::response res;
            add_cors_headers(res);
            res.code = 405;
            res.set_header("Content-Type", "application/json");
            res.write(response_json.dump(4));
            return res;
        }
    });
    CROW_ROUTE(app, "/login").methods(crow::HTTPMethod::OPTIONS)([]() {
        crow::response res(204);
        add_cors_headers(res);
        return res;
    });

    app.port(18084).multithreaded().run();
    return 0;
}
