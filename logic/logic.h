#pragma once
#include <string>
#include <vector>
#include "bclogic_export.h"

// 4 разные цифры
BCLOGIC_EXPORT bool isValid(const std::string &s);
// G - на своём месте, Y - есть, но не на месте, X - нет
BCLOGIC_EXPORT std::string score(const std::string &secret, const std::string &guess);
BCLOGIC_EXPORT std::string randomSecret();

// бот: оставляет только числа, не противоречащие прошлым ответам
class BCLOGIC_EXPORT Bot {
public:
    Bot();
    std::string next() const;
    void apply(const std::string &guess, const std::string &marks);
private:
    std::vector<std::string> left;
};
