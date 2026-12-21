#pragma once
#include <string>
#include <map>

enum class Category
{
    Supermarkets = 0,
    FastFood = 1,
    Transport = 2,
    Subscriptions = 3,
    Clothing = 4,
    Health = 5,
    Entertainment = 6,
    Housing = 7,
    Other = 8
};

struct CategoryInfo
{
    std::string name;
    std::string colorHex;
};

struct ChartSector
{
    std::string categoryName;
    double amount;
    double percent;
    double limit;
    std::string colorHex;
    double monthSpent = 0.0;
    std::string limitMonthLabel = "";
};

struct AnalyticsSummary
{
    double totalSpent;
    double averageCheck;
    double medianCheck;
    double maxAmount;
    std::string maxTitle;
    bool hasMonthlyComparison;
    std::string prevMonthLabel;
    std::string currMonthLabel;
    double prevMonthTotal;
    double currMonthTotal;
    double monthDeltaPercent;
};

class CategoryRegistry
{
private:
    std::map<Category, CategoryInfo> dictionary;

public:
    CategoryRegistry();
    CategoryInfo getInfo(Category cat) const;
    static Category fromInt(int value);
};

class Transaction
{
private:
    int id;
    std::string title;
    double amount;
    Category category;
    std::string date; // ДД.ММ.ГГГГ

public:
    Transaction(int txId, const std::string &txTitle, double txAmount, Category txCategory, const std::string &txDate);

    int getId() const;
    std::string getTitle() const;
    double getAmount() const;
    Category getCategory() const;
    std::string getDate() const;

    void setTitle(const std::string &newTitle);
    void setAmount(double newAmount);
    void setCategory(Category newCategory);
    void setDate(const std::string &newDate);

    static bool isValidDate(const std::string &date);
    std::string getYearMonthKey() const; // ГГГГ.ММ
    std::string getDateSortKey() const;  // ГГГГММДД
};
