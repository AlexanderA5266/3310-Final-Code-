
#include "Account.h"
#include <iostream>
#include <iomanip>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <random>
#include <fstream>
#include <string>

using namespace std;
using namespace chrono;

// Linear search through the linked list
Account* linearSearch(Account* head, int id)
{
    Account* current = head;

    while (current != nullptr)
    {
        if (current->accountNumber == id)
            return current;

        current = current->next;
    }

    return nullptr;
}

// Search using the hash table
Account* hashSearch(
    const unordered_map<int, Account*>& accountTable,
    int id)
{
    auto it = accountTable.find(id);

    if (it != accountTable.end())
        return it->second;

    return nullptr;
}

int main()
{
    const int searches = 10000;
    const int trials = 5;

    int datasetSizes[] = {
        100, 1000, 10000, 100000
    };

    mt19937 generator(3310);

    ofstream results("BenchmarkResults.csv");
    ofstream raw("RawResults.csv");
    ofstream dataset("SampleDataset.csv");

    if (!results || !raw || !dataset)
    {
        cerr << "Error creating CSV files.\n";
        return 1;
    }

    results << setprecision(12);
    raw << setprecision(12);

    results << "Accounts,Searches,Linear_ms,Hash_ms,"
        << "Speedup,Reduction_percent,"
        << "Linear_throughput,Hash_throughput\n";

    raw << "Accounts,Trial,Searches,"
        << "Linear_ms,Hash_ms\n";

    dataset << "AccountNumber,Name,Balance\n";

    cout << fixed << setprecision(6);

    cout << "========================================\n";
    cout << " BANKING SYSTEM PERFORMANCE BENCHMARK\n";
    cout << "========================================\n";

    cout << "Searches per trial: " << searches << endl;
    cout << "Trials per dataset: " << trials << endl;

    volatile long long checksum = 0;

    for (int n : datasetSizes)
    {
        Account* head = nullptr;
        Account* tail = nullptr;

        unordered_map<int, Account*> accountTable;

        // Generate synthetic customer accounts
        for (int i = 0; i < n; i++)
        {
            Account* account = new Account(
                1001 + i,
                "Customer " + to_string(i + 1),
                500.00
            );

            if (head == nullptr)
                head = account;
            else
                tail->next = account;

            tail = account;

            accountTable[account->accountNumber] =
                account;

            // Export a sample dataset
            if (n == 100)
            {
                dataset << account->accountNumber << ","
                    << account->name << ","
                    << fixed << setprecision(2)
                    << account->balance << "\n";
            }
        }

        // Generate identical search requests
        vector<int> queries;

        uniform_int_distribution<int> distribution(
            1001, 1000 + n
        );

        for (int i = 0; i < searches; i++)
        {
            queries.push_back(distribution(generator));
        }

        // Verify that both methods return the same account
        for (int id : queries)
        {
            if (linearSearch(head, id) !=
                hashSearch(accountTable, id))
            {
                cerr << "Search verification failed.\n";
                return 1;
            }
        }

        double totalLinear = 0;
        double totalHash = 0;

        cout << "\n========================================\n";
        cout << "Dataset size: " << n << " accounts\n";
        cout << "========================================\n";

        for (int trial = 1; trial <= trials; trial++)
        {
            // Measure linear search execution time
            auto start = steady_clock::now();

            for (int id : queries)
            {
                Account* found = linearSearch(head, id);

                if (found != nullptr)
                    checksum = checksum + found->accountNumber;
            }

            auto end = steady_clock::now();

            double linearTime =
                duration<double, milli>(
                    end - start
                ).count();

            // Measure hash table execution time
            start = steady_clock::now();

            for (int id : queries)
            {
                Account* found =
                    hashSearch(accountTable, id);

                if (found != nullptr)
                    checksum = checksum + found->accountNumber;
            }

            end = steady_clock::now();

            double hashTime =
                duration<double, milli>(
                    end - start
                ).count();

            totalLinear += linearTime;
            totalHash += hashTime;

            // Export individual trial results
            raw << n << ","
                << trial << ","
                << searches << ","
                << linearTime << ","
                << hashTime << "\n";

            cout << "Trial " << trial
                << " | Linear: " << linearTime << " ms"
                << " | Hash: " << hashTime << " ms\n";
        }

        // Calculate average execution times
        double linearTime = totalLinear / trials;
        double hashTime = totalHash / trials;

        if (linearTime <= 0 || hashTime <= 0)
        {
            cerr << "Invalid timing measurement.\n";
            return 1;
        }

        // Calculate performance metrics
        double speedup = linearTime / hashTime;

        double reduction =
            (linearTime - hashTime)
            / linearTime * 100.0;

        double linearThroughput =
            searches / (linearTime / 1000.0);

        double hashThroughput =
            searches / (hashTime / 1000.0);

        // Display average results
        cout << "\nAVERAGE RESULTS\n";
        cout << "Linear Search: "
            << linearTime << " ms\n";

        cout << "Hash Search: "
            << hashTime << " ms\n";

        cout << "Speedup: "
            << speedup << "x\n";

        cout << "Time Reduction: "
            << reduction << "%\n";

        cout << "Linear Throughput: "
            << linearThroughput << " searches/sec\n";

        cout << "Hash Throughput: "
            << hashThroughput << " searches/sec\n";

        // Export average results
        results << n << ","
            << searches << ","
            << linearTime << ","
            << hashTime << ","
            << speedup << ","
            << reduction << ","
            << linearThroughput << ","
            << hashThroughput << "\n";

        // Release allocated memory
        accountTable.clear();

        while (head != nullptr)
        {
            Account* temp = head;
            head = head->next;
            delete temp;
        }
    }

    results.close();
    raw.close();
    dataset.close();

    cout << "\n========================================\n";
    cout << " BENCHMARK COMPLETED\n";
    cout << "========================================\n";

    cout << "Files generated:\n";
    cout << "1. BenchmarkResults.csv\n";
    cout << "2. RawResults.csv\n";
    cout << "3. SampleDataset.csv\n";

    cout << "\nVerification checksum: "
        << checksum << endl;

    return 0;
}
