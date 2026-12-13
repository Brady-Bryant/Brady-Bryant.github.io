#include <cassert>
#include <chrono>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

//Encrypt or decrypt a source string using the provided key via XOR.
std::string encrypt_decrypt(const std::string& source, const std::string& key)
{
    const auto key_length = key.length();
    const auto source_length = source.length();

    assert(key_length > 0);
    assert(source_length > 0);

    std::string output = source;

    for (size_t i = 0; i < source_length; ++i)
    {
        output[i] = source[i] ^ key[i % key_length];
    }

    assert(output.length() == source_length);
    return output;
}

//Reads an entire file into a string in binary mode to preserve exact bytes.
std::string read_file(const std::string& filename)
{
    std::ifstream fs(filename, std::ios::in | std::ios::binary);
    if (!fs.is_open())
    {
        throw std::runtime_error("Failed to open input file: " + filename);
    }

    std::ostringstream buffer;
    buffer << fs.rdbuf();
    return buffer.str();
}

//Extracts the first line (student name) from the file data.
std::string get_student_name(const std::string& string_data)
{
    size_t pos = string_data.find('\n');
    if (pos != std::string::npos)
    {
        std::string name = string_data.substr(0, pos);
        // Strip trailing carriage return if the file uses Windows CRLF line endings
        if (!name.empty() && name.back() == '\r')
        {
            name.pop_back();
        }
        return name;
    }
    return string_data;
}

//Helper to format the current timestamp safely without _CRT_SECURE_NO_WARNINGS.
std::string get_current_timestamp()
{
    const auto now = std::chrono::system_clock::now();
    const std::time_t current_time = std::chrono::system_clock::to_time_t(now);
    std::tm time_info{};

#ifdef _WIN32
    localtime_s(&time_info, &current_time);
#else
    localtime_r(&current_time, &time_info);
#endif

    std::ostringstream oss;
    oss << std::put_time(&time_info, "%Y-%m-%d, %H:%M:%S");
    return oss.str();
}

//Saves metadata headers and binary payload data to a file.
void save_data_file(const std::string& filename, const std::string& student_name, const std::string& key, const std::string& data)
{
    std::ofstream of(filename, std::ios::out | std::ios::binary);
    if (!of.is_open())
    {
        throw std::runtime_error("Failed to open output file: " + filename);
    }

    of << student_name << '\n'
       << get_current_timestamp() << '\n'
       << key << '\n'
       << data;
}

int main()
{
    std::cout << "Encryption Decryption Test!" << std::endl;

    const std::string file_name = "inputdatafile.txt";
    const std::string encrypted_file_name = "encrypteddatafile.txt";
    const std::string decrypted_file_name = "decrypteddatafile.txt";
    const std::string key = "the key is now longer";

    try
    {
        const std::string source_string = read_file(file_name);
        if (source_string.empty())
        {
            std::cerr << "Error: Input file is empty." << std::endl;
            return 1;
        }

        const std::string student_name = get_student_name(source_string);

        const std::string encrypted_string = encrypt_decrypt(source_string, key);
        save_data_file(encrypted_file_name, student_name, key, encrypted_string);

        const std::string decrypted_string = encrypt_decrypt(encrypted_string, key);
        save_data_file(decrypted_file_name, student_name, key, decrypted_string);

        std::cout << "Read File: " << file_name
                  << " - Encrypted To: " << encrypted_file_name
                  << " - Decrypted To: " << decrypted_file_name << std::endl;
    }
    catch (const std::exception& ex)
    {
        std::cerr << "Error: " << ex.what() << std::endl;
        return 1;
    }

    return 0;
}