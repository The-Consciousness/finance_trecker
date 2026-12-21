#pragma once
#include <vector>
#include <map>
#include <string>
#include <memory>
#include "Models.h"
#include "Reports.h"

class FinanceManager
{
private:
    CategoryRegistry registry;
    std::vector<Transaction> transactions;
    std::map<Category, double> categoryLimits;
    std::vector<std::unique_ptr<IReportGenerator>> reportGenerators;
    int nextId;

    std::string dbFile;
    std::string limitsFile;

    void seedDemoData();
    void exportAllReports(const std::vector<Transaction> &list, const std::string &periodTitle) const;
    void printConsoleDashboard(const std::vector<Transaction> &list, const std::string &periodTitle) const;

    static std::string sanitizeText(std::string s);
    static std::string toLowerUtf8(const std::string &str);
    static size_t utf8CharCount(const std::string &str);
    static std::string padUtf8(const std::string &str, size_t targetWidth);
    static int readInt(const std::string &prompt);
    static double readDouble(const std::string &prompt, bool allowZero = false);
    static std::string readLine(const std::string &prompt);
    static Category chooseCategory();
    static void printMenu();

public:
    FinanceManager(const std::string &txFile = "finance_db.csv", const std::string &limFile = "limits_db.csv");

    bool loadDatabase();
    bool saveDatabase() const;

    bool addExpense(const std::string &title, double amount, Category cat, const std::string &date);
    bool editExpense(int id, const std::string &newTitle, double newAmount, Category newCat, const std::string &newDate);
    bool removeExpenseById(int id);
    const Transaction *findById(int id) const;

    void setLimit(Category cat, double limit);
    double getLimit(Category cat) const;

    AnalyticsSummary calculateSummary(const std::vector<Transaction> &list) const;
    std::vector<ChartSector> buildSectors(const std::vector<Transaction> &list) const;
    std::vector<Transaction> filterByMonth(const std::string &monthYear) const;
    std::vector<Transaction> filterByCategory(Category cat) const;
    std::vector<Transaction> searchByKeyword(const std::string &keyword) const;
    std::vector<Transaction> getSortedTransactions(int sortMode) const; // 1: дата, 2: сумма, 3: ID
    const std::vector<Transaction> &getAllTransactions() const;

    void run();
};
