#pragma once

#include <string>

class Account {
public:
    int accountNumber;
    std::string name;
    double balance;
    Account* next;

    Account(int number, const std::string& customerName, double startingBalance);
};
