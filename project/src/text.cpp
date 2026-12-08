#include <text.h>

namespace nano_edr{
    std::string ToLower(const std::string& path) {
        std::string answer = path;
        std::ranges::transform(answer, answer.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        return answer;
    }
}