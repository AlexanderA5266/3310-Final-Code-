#pragma once

#include "Account.h"

#include <queue>
#include <stack>
#include <unordered_map>
#include <string>

class BankingSystem {
private:
    enum class TransactionType {
        Deposit,
        Withdrawal,
        Transfer
    };

    struct Transaction {
        TransactionType type;
        int accountOne;
        int accountTwo;
        double amount;
    };

    Account* head;

    // Hash table for fast account searching
    std::unordered_map<int, Account*> accountTable;

    // Queue for pending transactions
    std::queue<Transaction> transactionQueue;

    // Stack for undoing transactions
    std::stack<Transaction> undoStack;

    // Array for storing transaction amounts
    double transactionAmounts[100];
    int transactionAmountCount;

    int nextAccountNumber;

    Account* findAccount(int accountNumber);
    void storeTransactionAmount(double amount);
    void saveAccounts();
    void loadAccounts();
    void clearAccounts();

public:
    BankingSystem();
    ~BankingSystem();

    void run();

    void createAccount();
    void displayAccount();
    void deposit();
    void withdraw();
    void transferMoney();

    void searchByName();
    void sortAccountsByBalance();
    void processTransactionQueue();
    void undoLastTransaction();

    void displayAllAccounts();
    void displayTransactionArray();
};
