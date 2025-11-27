#include <iostream>
#include <vector>
#include <string>
#include <cstring>
#include <cstdlib>

// Простая имитация парсера RESP для демонстрации
class SimpleRESPParser {
public:
    bool Parse(const std::vector<char>& data) {
        if (data.empty()) return false;
        
        try {
            size_t pos = 0;
            return ParseRESP(data, pos);
        } catch (...) {
            return false;
        }
    }

private:
    bool ParseRESP(const std::vector<char>& data, size_t& pos) {
        if (pos >= data.size()) return false;
        
        char type = data[pos++];
        switch (type) {
            case '*': { // Array
                long long array_len = ReadInteger(data, pos);
                if (array_len < 0) return false;
                
                for (long long i = 0; i < array_len; i++) {
                    if (!ParseRESP(data, pos)) return false;
                }
                break;
            }
            case '$': { // Bulk String
                long long str_len = ReadInteger(data, pos);
                if (str_len < -1) return false;
                
                if (str_len == -1) { // Null bulk string
                    break;
                }
                
                if (pos + str_len + 2 > data.size()) return false;
                pos += str_len + 2; // Skip string content and CRLF
                break;
            }
            case '+': // Simple String
            case '-': // Error
            case ':': // Integer
                if (!ReadUntilCRLF(data, pos)) return false;
                break;
            default:
                return false;
        }
        
        return true;
    }
    
    long long ReadInteger(const std::vector<char>& data, size_t& pos) {
        long long value = 0;
        bool negative = false;
        
        if (pos >= data.size()) throw std::runtime_error("Unexpected end");
        
        if (data[pos] == '-') {
            negative = true;
            pos++;
        }
        
        while (pos < data.size() && data[pos] >= '0' && data[pos] <= '9') {
            value = value * 10 + (data[pos] - '0');
            pos++;
        }
        
        if (!ReadUntilCRLF(data, pos)) throw std::runtime_error("No CRLF");
        
        return negative ? -value : value;
    }
    
    bool ReadUntilCRLF(const std::vector<char>& data, size_t& pos) {
        while (pos < data.size() - 1) {
            if (data[pos] == '\r' && data[pos + 1] == '\n') {
                pos += 2;
                return true;
            }
            pos++;
        }
        return false;
    }
};

int main(int argc, char* argv[]) {
    // Читаем все данные из stdin
    std::vector<char> input_data;
    char buffer[4096];
    
    while (std::cin.read(buffer, sizeof(buffer)) || std::cin.gcount() > 0) {
        input_data.insert(input_data.end(), buffer, buffer + std::cin.gcount());
    }
    
    SimpleRESPParser parser;
    bool result = parser.Parse(input_data);
    
    return result ? 0 : 1;
}
