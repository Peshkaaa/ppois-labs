#pragma once

#include <string>

#include "billing.hpp"

namespace cli {

struct InputEnded {};

std::string trim(const std::string& value);
bool parseCents(const std::string& input, long long& result);
std::string formatClock(int minutes);

std::string askText(const std::string& prompt);
int askInt(const std::string& prompt);
Money askMoney(const std::string& prompt);
bool askYesNo(const std::string& prompt);
PaymentMethod askPaymentMethod();

}  // namespace cli
