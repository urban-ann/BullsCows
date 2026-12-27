#include "logic.h"
#include <algorithm>
#include <random>

bool isValid(const std::string &s) {
    if (s.size() != 4) return false;
    for (size_t i = 0; i < 4; ++i)
        if (s[i] < '0' || s[i] > '9' || s.find(s[i]) != i) return false;
    return true;
}

std::string score(const std::string &secret, const std::string &guess) {
    std::string r = "XXXX";
    for (size_t i = 0; i < 4; ++i) {
        if (guess[i] == secret[i]) r[i] = 'G';
        else if (secret.find(guess[i]) != std::string::npos) r[i] = 'Y';
    }
    return r;
}

static std::vector<std::string> allNumbers() {
    std::vector<std::string> v;
    for (int n = 0; n < 10000; ++n) {
        std::string s = std::to_string(10000 + n).substr(1);
        if (isValid(s)) v.push_back(s);
    }
    return v;
}

static size_t randomIndex(size_t size) {
    static std::mt19937 gen(std::random_device{}());
    return std::uniform_int_distribution<size_t>(0, size - 1)(gen);
}

std::string randomSecret() {
    const auto v = allNumbers();
    return v[randomIndex(v.size())];
}

Bot::Bot() : left(allNumbers()) {}

std::string Bot::next() const { return left[randomIndex(left.size())]; }

void Bot::apply(const std::string &guess, const std::string &marks) {
    left.erase(std::remove_if(left.begin(), left.end(), [&](const std::string &c) {
        return score(c, guess) != marks;
    }), left.end());
}
