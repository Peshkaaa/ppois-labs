#include "console_io.hpp"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <exception>
#include <iostream>
#include <string>

namespace cli {

std::string trim(const std::string& value) {
    std::size_t begin = 0;
    while (begin < value.size() && std::isspace(static_cast<unsigned char>(value[begin])) != 0) {
        ++begin;
    }
    std::size_t end = value.size();
    while (end > begin && std::isspace(static_cast<unsigned char>(value[end - 1])) != 0) {
        --end;
    }
    return value.substr(begin, end - begin);
}

bool parseCents(const std::string& input, long long& result) {
    std::string text = trim(input);
    if (text.empty()) return false;
    std::replace(text.begin(), text.end(), ',', '.');
    const std::size_t dot = text.find('.');
    if (dot != std::string::npos && text.find('.', dot + 1) != std::string::npos) return false;

    const std::string whole = dot == std::string::npos ? text : text.substr(0, dot);
    const std::string fraction = dot == std::string::npos ? std::string() : text.substr(dot + 1);
    if (whole.empty() || whole.size() > 9 || fraction.size() > 2) return false;

    long long wholeValue = 0;
    for (char ch : whole) {
        if (ch < '0' || ch > '9') return false;
        wholeValue = wholeValue * 10 + (ch - '0');
    }
    long long fractionValue = 0;
    for (char ch : fraction) {
        if (ch < '0' || ch > '9') return false;
        fractionValue = fractionValue * 10 + (ch - '0');
    }
    if (fraction.size() == 1) fractionValue *= 10;
    result = wholeValue * 100 + fractionValue;
    return true;
}

std::string formatClock(int minutes) {
    if (minutes < 0) return "?";
    const int hours = minutes / 60;
    const int mins = minutes % 60;
    return (hours < 10 ? "0" : "") + std::to_string(hours) + ":" +
           (mins < 10 ? "0" : "") + std::to_string(mins);
}

std::string askText(const std::string& prompt) {
    std::cout << prompt << ": " << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) throw InputEnded{};
    return trim(line);
}

int askInt(const std::string& prompt) {
    while (true) {
        const std::string text = askText(prompt);
        try {
            std::size_t consumed = 0;
            const int value = std::stoi(text, &consumed);
            if (consumed == text.size()) return value;
        } catch (const std::exception&) {
            // Ниже выводится понятное сообщение и ввод повторяется.
        }
        std::cout << "Ошибка: введите целое число.\n";
    }
}

Money askMoney(const std::string& prompt) {
    while (true) {
        long long cents = 0;
        if (parseCents(askText(prompt), cents)) return Money(cents);
        std::cout << "Ошибка: введите сумму, например 150 или 150.50.\n";
    }
}

bool askYesNo(const std::string& prompt) {
    while (true) {
        const std::string answer = askText(prompt + " (да/нет)");
        if (answer == "да" || answer == "д" || answer == "yes" || answer == "y" || answer == "1") return true;
        if (answer == "нет" || answer == "н" || answer == "no" || answer == "n" || answer == "0") return false;
        std::cout << "Ошибка: ответьте «да» или «нет».\n";
    }
}

PaymentMethod askPaymentMethod() {
    while (true) {
        const int method = askInt("Способ оплаты (1 — наличные, 2 — карта, 3 — перевод)");
        if (method == 1) return PaymentMethod::Cash;
        if (method == 2) return PaymentMethod::Card;
        if (method == 3) return PaymentMethod::Transfer;
        std::cout << "Ошибка: выберите 1, 2 или 3.\n";
    }
}

}  // namespace cli
