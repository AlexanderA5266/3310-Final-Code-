#include "BankingSystem.h"

#include <iostream>
#include <iomanip>
#include <fstream>
#include <vector>
#include <algorithm>
#include <limits>

using namespace std;

BankingSystem::BankingSystem() {
    head = nullptr;
    transactionAmountCount = 0;
    nextAccountNumber = 1001;

    loadAccounts();
}

BankingSystem::~BankingSystem() {
    saveAccounts();
    clearAccounts();
}

void BankingSystem::clearAccounts() {
    Account* current = head;

    while (current != nullptr) {
        Account* temporary = current;
        current = current->next;
        delete temporary;
    }

    head = nullptr;
    accountTable.clear();
}

Account* BankingSystem::findAccount(int accountNumber) {
    if (accountTable.find(accountNumber) != accountTable.end()) {
        return accountTable[accountNumber];
    }

    return nullptr;
}

void BankingSystem::createAccount() {
    string name;
    double startingBalance;

    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    cout << "Enter customer name: ";
    getline(cin, name);

    cout << "Enter starting balance: ";
    cin >> startingBalance;

    if (startingBalance < 0) {
        cout << "Starting balance cannot be negative.\n";
        return;
    }

    Account* newAccount =
        new Account(nextAccountNumber, name, startingBalance);

    // Add account to linked list
    if (head == nullptr) {
        head = newAccount;
    }
    else {
        Account* current = head;

        while (current->next != nullptr) {
            current = current->next;
        }

        current->next = newAccount;
    }

    // Add account to hash table
    accountTable[nextAccountNumber] = newAccount;

    cout << "\nAccount created successfully.\n";
    cout << "Your account number is: "
        << nextAccountNumber << "\n";

    nextAccountNumber++;
}

void BankingSystem::displayAccount() {
    int accountNumber;

    cout << "Enter account number: ";
    cin >> accountNumber;

    Account* account = findAccount(accountNumber);

    if (account == nullptr) {
        cout << "Account not found.\n";
        return;
    }

    cout << fixed << setprecision(2);
    cout << "\nAccount Number: " << account->accountNumber << "\n";
    cout << "Customer Name: " << account->name << "\n";
    cout << "Balance: $" << account->balance << "\n";
}

void BankingSystem::deposit() {
    int accountNumber;
    double amount;

    cout << "Enter account number: ";
    cin >> accountNumber;

    Account* account = findAccount(accountNumber);

    if (account == nullptr) {
        cout << "Account not found.\n";
        return;
    }

    cout << "Enter deposit amount: ";
    cin >> amount;

    if (amount <= 0) {
        cout << "Amount must be greater than zero.\n";
        return;
    }

    account->balance += amount;

    Transaction transaction;
    transaction.type = TransactionType::Deposit;
    transaction.accountOne = accountNumber;
    transaction.accountTwo = 0;
    transaction.amount = amount;

    transactionQueue.push(transaction);
    undoStack.push(transaction);
    storeTransactionAmount(amount);

    cout << "Deposit completed successfully.\n";
}

void BankingSystem::withdraw() {
    int accountNumber;
    double amount;

    cout << "Enter account number: ";
    cin >> accountNumber;

    Account* account = findAccount(accountNumber);

    if (account == nullptr) {
        cout << "Account not found.\n";
        return;
    }

    cout << "Enter withdrawal amount: ";
    cin >> amount;

    if (amount <= 0) {
        cout << "Amount must be greater than zero.\n";
        return;
    }

    if (amount > account->balance) {
        cout << "Insufficient funds.\n";
        return;
    }

    account->balance -= amount;

    Transaction transaction;
    transaction.type = TransactionType::Withdrawal;
    transaction.accountOne = accountNumber;
    transaction.accountTwo = 0;
    transaction.amount = amount;

    transactionQueue.push(transaction);
    undoStack.push(transaction);
    storeTransactionAmount(amount);

    cout << "Withdrawal completed successfully.\n";
}

void BankingSystem::transferMoney() {
    int senderNumber;
    int receiverNumber;
    double amount;

    cout << "Enter sender account number: ";
    cin >> senderNumber;

    cout << "Enter receiver account number: ";
    cin >> receiverNumber;

    Account* sender = findAccount(senderNumber);
    Account* receiver = findAccount(receiverNumber);

    if (sender == nullptr || receiver == nullptr) {
        cout << "One or both accounts were not found.\n";
        return;
    }

    if (senderNumber == receiverNumber) {
        cout << "Sender and receiver cannot be the same.\n";
        return;
    }

    cout << "Enter transfer amount: ";
    cin >> amount;

    if (amount <= 0) {
        cout << "Amount must be greater than zero.\n";
        return;
    }

    if (amount > sender->balance) {
        cout << "Insufficient funds.\n";
        return;
    }

    sender->balance -= amount;
    receiver->balance += amount;

    Transaction transaction;
    transaction.type = TransactionType::Transfer;
    transaction.accountOne = senderNumber;
    transaction.accountTwo = receiverNumber;
    transaction.amount = amount;

    transactionQueue.push(transaction);
    undoStack.push(transaction);
    storeTransactionAmount(amount);

    cout << "Transfer completed successfully.\n";
}

void BankingSystem::storeTransactionAmount(double amount) {
    if (transactionAmountCount < 100) {
        transactionAmounts[transactionAmountCount] = amount;
        transactionAmountCount++;
    }
}

void BankingSystem::searchByName() {
    string searchName;
    bool found = false;

    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    cout << "Enter customer name: ";
    getline(cin, searchName);

    Account* current = head;

    while (current != nullptr) {
        if (current->name.find(searchName) != string::npos) {
            cout << "\nAccount Number: "
                << current->accountNumber << "\n";
            cout << "Customer Name: "
                << current->name << "\n";
            cout << fixed << setprecision(2);
            cout << "Balance: $"
                << current->balance << "\n";

            found = true;
        }

        current = current->next;
    }

    if (!found) {
        cout << "No matching customer was found.\n";
    }
}

void BankingSystem::sortAccountsByBalance() {
    vector<Account*> accounts;

    Account* current = head;

    while (current != nullptr) {
        accounts.push_back(current);
        current = current->next;
    }

    sort(
        accounts.begin(),
        accounts.end(),
        [](Account* first, Account* second) {
            return first->balance > second->balance;
        }
    );

    cout << "\nAccounts Sorted by Balance:\n";
    cout << fixed << setprecision(2);

    for (Account* account : accounts) {
        cout << account->accountNumber
            << " - " << account->name
            << " - $" << account->balance << "\n";
    }
}

void BankingSystem::processTransactionQueue() {
    if (transactionQueue.empty()) {
        cout << "There are no pending transactions.\n";
        return;
    }

    cout << "\nProcessing Transactions:\n";

    while (!transactionQueue.empty()) {
        Transaction transaction = transactionQueue.front();
        transactionQueue.pop();

        if (transaction.type == TransactionType::Deposit) {
            cout << "Deposit - Account "
                << transaction.accountOne
                << " - $"
                << transaction.amount << "\n";
        }
        else if (transaction.type == TransactionType::Withdrawal) {
            cout << "Withdrawal - Account "
                << transaction.accountOne
                << " - $"
                << transaction.amount << "\n";
        }
        else {
            cout << "Transfer - Account "
                << transaction.accountOne
                << " to Account "
                << transaction.accountTwo
                << " - $"
                << transaction.amount << "\n";
        }
    }
}

void BankingSystem::undoLastTransaction() {
    if (undoStack.empty()) {
        cout << "There is no transaction to undo.\n";
        return;
    }

    Transaction transaction = undoStack.top();
    undoStack.pop();

    if (transaction.type == TransactionType::Deposit) {
        Account* account = findAccount(transaction.accountOne);

        if (account != nullptr) {
            account->balance -= transaction.amount;
        }

        cout << "Last deposit was undone.\n";
    }
    else if (transaction.type == TransactionType::Withdrawal) {
        Account* account = findAccount(transaction.accountOne);

        if (account != nullptr) {
            account->balance += transaction.amount;
        }

        cout << "Last withdrawal was undone.\n";
    }
    else {
        Account* sender = findAccount(transaction.accountOne);
        Account* receiver = findAccount(transaction.accountTwo);

        if (sender != nullptr && receiver != nullptr) {
            sender->balance += transaction.amount;
            receiver->balance -= transaction.amount;
        }

        cout << "Last transfer was undone.\n";
    }
}

void BankingSystem::displayAllAccounts() {
    if (head == nullptr) {
        cout << "No accounts exist.\n";
        return;
    }

    Account* current = head;

    cout << "\nAll Accounts:\n";
    cout << fixed << setprecision(2);

    while (current != nullptr) {
        cout << "Account Number: "
            << current->accountNumber
            << " | Name: "
            << current->name
            << " | Balance: $"
            << current->balance << "\n";

        current = current->next;
    }
}

void BankingSystem::displayTransactionArray() {
    if (transactionAmountCount == 0) {
        cout << "No transactions recorded.\n";
        return;
    }

    cout << "\nTransaction Amounts Stored in Array:\n";
    cout << fixed << setprecision(2);

    for (int i = 0; i < transactionAmountCount; i++) {
        cout << "$" << transactionAmounts[i] << "\n";
    }
}

void BankingSystem::saveAccounts() {
    ofstream file("accounts.txt");

    if (!file) {
        cout << "Could not save account information.\n";
        return;
    }

    Account* current = head;

    while (current != nullptr) {
        file << current->accountNumber << "\n";
        file << current->name << "\n";
        file << current->balance << "\n";

        current = current->next;
    }

    file.close();
}

void BankingSystem::loadAccounts() {
    ifstream file("accounts.txt");

    if (!file) {
        return;
    }

    int accountNumber;
    string name;
    double balance;

    while (file >> accountNumber) {
        file.ignore(numeric_limits<streamsize>::max(), '\n');
        getline(file, name);
        file >> balance;

        Account* newAccount =
            new Account(accountNumber, name, balance);

        if (head == nullptr) {
            head = newAccount;
        }
        else {
            Account* current = head;

            while (current->next != nullptr) {
                current = current->next;
            }

            current->next = newAccount;
        }

        accountTable[accountNumber] = newAccount;

        if (accountNumber >= nextAccountNumber) {
            nextAccountNumber = accountNumber + 1;
        }
    }

    file.close();
}

void BankingSystem::run() {
    int choice;

    do {
        cout << "\n========== BANKING MANAGEMENT SYSTEM ==========\n";
        cout << "1. Create Account\n";
        cout << "2. Display Account\n";
        cout << "3. Deposit Money\n";
        cout << "4. Withdraw Money\n";
        cout << "5. Transfer Money\n";
        cout << "6. Search Customer by Name\n";
        cout << "7. Sort Accounts by Balance\n";
        cout << "8. Process Transaction Queue\n";
        cout << "9. Undo Last Transaction\n";
        cout << "10. Display All Accounts\n";
        cout << "11. Display Transaction Array\n";
        cout << "0. Exit\n";
        cout << "Choose an option: ";
        cin >> choice;

        switch (choice) {
        case 1:
            createAccount();
            break;

        case 2:
            displayAccount();
            break;

        case 3:
            deposit();
            break;

        case 4:
            withdraw();
            break;

        case 5:
            transferMoney();
            break;

        case 6:
            searchByName();
            break;

        case 7:
            sortAccountsByBalance();
            break;

        case 8:
            processTransactionQueue();
            break;

        case 9:
            undoLastTransaction();
            break;

        case 10:
            displayAllAccounts();
            break;

        case 11:
            displayTransactionArray();
            break;

        case 0:
            cout << "Exiting program.\n";
            break;

        default:
            cout << "Invalid option.\n";
        }

    } while (choice != 0);
}
