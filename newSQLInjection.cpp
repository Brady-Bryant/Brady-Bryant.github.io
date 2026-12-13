#include <algorithm>
#include <cctype> // Added for std::tolower
#include <iostream>
#include <locale>
#include <tuple>
#include <vector>

#include "sqlite3.h"


bool run_query(sqlite3* db, const std::string& sql, std::vector< user_record >& records)
{
    // Clear any prior results
    records.clear();

    if (db == nullptr || sql.empty())
    {
        std::cout << "Invalid database handle or empty query." << std::endl;
        return false;
    }

    // Safely convert query to lowercase for case-insensitive inspection
    std::string lower_sql(sql);
    std::transform(lower_sql.begin(), lower_sql.end(), lower_sql.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    // 1. Block SQL comment sequences and stacked queries
    std::string trimmed_sql = lower_sql;
    if (!trimmed_sql.empty() && trimmed_sql.back() == ';')
    {
        trimmed_sql.pop_back();
    }

    if (trimmed_sql.find("--") != std::string::npos ||
        trimmed_sql.find("/*") != std::string::npos ||
        trimmed_sql.find(';') != std::string::npos)
    {
        std::cout << "Potential SQL Injection detected (comments/stacked query)! Query blocked: " << sql << std::endl;
        return false;
    }

    // 2. Inspect the WHERE clause (using the provided str_where constant) for OR-based injection
    size_t where_pos = trimmed_sql.find(str_where);
    if (where_pos != std::string::npos)
    {
        std::string where_clause = trimmed_sql.substr(where_pos + str_where.length());

        // Check for "or" bounded by whitespace or quotes (e.g., " or ", "'or'", "' or ")
        size_t search_pos = 0;
        while ((search_pos = where_clause.find("or", search_pos)) != std::string::npos)
        {
            bool valid_left = (search_pos == 0) ||
                              std::isspace(static_cast<unsigned char>(where_clause[search_pos - 1])) ||
                              where_clause[search_pos - 1] == '\'' ||
                              where_clause[search_pos - 1] == ')';

            size_t after_or = search_pos + 2;
            bool valid_right = (after_or < where_clause.length()) &&
                               (std::isspace(static_cast<unsigned char>(where_clause[after_or])) ||
                                where_clause[after_or] == '\'' ||
                                where_clause[after_or] == '(');

            if (valid_left && valid_right)
            {
                // Look for comparison operators (=, !=, <>, >, <, like) after the OR keyword
                std::string after_or_str = where_clause.substr(after_or);
                if (after_or_str.find('=') != std::string::npos ||
                    after_or_str.find('<') != std::string::npos ||
                    after_or_str.find('>') != std::string::npos ||
                    after_or_str.find("like") != std::string::npos)
                {
                    std::cout << "Potential SQL Injection detected! Query blocked: " << sql << std::endl;
                    return false;
                }
            }
            search_pos += 2;
        }
    }

    char* error_message = nullptr;
    if (sqlite3_exec(db, sql.c_str(), callback, &records, &error_message) != SQLITE_OK)
    {
        std::cout << "Data failed to be queried from USERS table. ERROR = "
                  << (error_message ? error_message : "Unknown error") << std::endl;
        if (error_message != nullptr)
        {
            sqlite3_free(error_message);
        }
        return false;
    }

    return true;
}