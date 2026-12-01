#include "Account.h"

Account::Account(
    int number,
    const std::string& customerName,
    double startingBalance
) {
    accountNumber = number;
    name = customerName;
    balance = startingBalance;
    next = nullptr;
}
