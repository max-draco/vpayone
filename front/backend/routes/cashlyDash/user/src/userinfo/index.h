#ifndef LOGIN_MANAGER_HPP
#define LOGIN_MANAGER_HPP

#include <iostream>
#include <string>
#include <openssl/sha.h>
#include <ctime>
#include <curl/curl.h>
#include "../wsDbConfig/wsDbConfig.h"
#include <jwt-cpp/jwt.h>
#include "../libs/json.hpp"
#include <pqxx/pqxx>  // Ensure you include pqxx for PostgreSQL

// Function to hash passwords
std::string hash_password(const std::string& password) {
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256(reinterpret_cast<const unsigned char*>(password.c_str()), password.size(), hash);
    
    std::string hashed_password;
    for (int i = 0; i < SHA256_DIGEST_LENGTH; ++i) {
        char buffer[3];
        snprintf(buffer, sizeof(buffer), "%02x", hash[i]);
        hashed_password += buffer;
    }
    return hashed_password;
}

class wsLogin {
public:
    // Fetch user info based on email
    std::string userinfo(wsDbConfig& dbConfig, const std::string& email) {
        try {
            pqxx::work W(*dbConfig.getConnection());  // Start transaction
            
            // Use parameterized query to prevent SQL injection
            std::string query = "SELECT username, email, full_name, phone_number, dob, address, profile_pic FROM fgg WHERE email = " + W.quote(email) + ";";
            pqxx::result R = W.exec(query);

            // Check if a user was found
            if (!R.empty()) {
                // Create a JSON object to hold user data
                nlohmann::json user_data = {
                    {"username", R[0][0].is_null() ? "null" : R[0][0].as<std::string>()},  // Username
                    {"email", R[0][1].is_null() ? "null" : R[0][1].as<std::string>()},      // Emai
                };
                W.commit(); // Commit transaction after fetching data
                return user_data.dump(4); // Return JSON string with pretty formatting
            } else {
                // User not found case
                nlohmann::json error_response = {
                    {"response", {
                        {"code", 0},
                        {"payload", {
                            {"message", "User not found."}
                        }}
                    }}
                };
                return error_response.dump(4); // Return JSON string with pretty formatting
            }
        } catch (const std::exception& e) {
            std::cerr << "Database error: " << e.what() << std::endl;

            // Return an error response if a database exception occurs
            nlohmann::json error_response = {
                {"response", {
                    {"code", 0},
                    {"payload", {
                        {"message", "Database error."}
                    }}
                }}
            };
            return error_response.dump(4); // Return error JSON on exception
        }
    }
};

#endif // LOGIN_MANAGER_HPP
