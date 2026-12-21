#include "Models.h"
#include <cctype>

CategoryRegistry::CategoryRegistry()
{
    dictionary[Category::Supermarkets] = {"Супермаркеты", "#FF6B6B"};
    dictionary[Category::FastFood] = {"Фастфуд и кафе", "#4ECDC4"};
    dictionary[Category::Transport] = {"Транспорт и такси", "#45B7D1"};
    dictionary[Category::Subscriptions] = {"Подписки и связь", "#FFA07A"};
    dictionary[Category::Clothing] = {"Одежда и обувь", "#A29BFE"};
    dictionary[Category::Health] = {"Здоровье и аптеки", "#2ECC71"};
    dictionary[Category::Entertainment] = {"Развлечения и кино", "#FD79A8"};
    dictionary[Category::Housing] = {"ЖКХ и дом", "#F39C12"};
    dictionary[Category::Other] = {"Разное", "#9299A2"};
}

CategoryInfo CategoryRegistry::getInfo(Category cat) const
{
    auto it = dictionary.find(cat);
    if (it != dictionary.end())
        return it->second;
    return {"Разное", "#9299A2"};
}

Category CategoryRegistry::fromInt(int value)
{
    if (value < 0 || value > static_cast<int>(Category::Other))
        return Category::Other;
    return static_cast<Category>(value);
}

Transaction::Transaction(int txId, const std::string &txTitle, double txAmount, Category txCategory, const std::string &txDate)
    : id(txId), title(txTitle), amount(txAmount), category(txCategory), date(txDate) {}

int Transaction::getId() const { return id; }
std::string Transaction::getTitle() const { return title; }
double Transaction::getAmount() const { return amount; }
Category Transaction::getCategory() const { return category; }
std::string Transaction::getDate() const { return date; }

void Transaction::setTitle(const std::string &newTitle)
{
    if (!newTitle.empty())
        title = newTitle;
}

void Transaction::setAmount(double newAmount)
{
    if (newAmount > 0.0)
        amount = newAmount;
}

void Transaction::setCategory(Category newCategory)
{
    category = newCategory;
}

void Transaction::setDate(const std::string &newDate)
{
    if (isValidDate(newDate))
        date = newDate;
}

bool Transaction::isValidDate(const std::string &date)
{
    if (date.size() != 10 || date[2] != '.' || date[5] != '.')
        return false;

    for (size_t i = 0; i < 10; ++i)
    {
        if (i == 2 || i == 5)
            continue;
        if (!std::isdigit(static_cast<unsigned char>(date[i])))
            return false;
    }

    int day = std::stoi(date.substr(0, 2));
    int month = std::stoi(date.substr(3, 2));
    int year = std::stoi(date.substr(6, 4));

    if (year < 1900 || year > 2100 || month < 1 || month > 12 || day < 1)
        return false;

    static const int daysInMonth[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDay = daysInMonth[month - 1];
    bool isLeap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    if (month == 2 && isLeap)
        maxDay = 29;

    return day <= maxDay;
}

std::string Transaction::getYearMonthKey() const
{
    if (date.size() == 10 && date[2] == '.' && date[5] == '.')
    {
        return date.substr(6, 4) + "." + date.substr(3, 2);
    }
    return date;
}

std::string Transaction::getDateSortKey() const
{
    if (date.size() == 10 && date[2] == '.' && date[5] == '.')
    {
        return date.substr(6, 4) + date.substr(3, 2) + date.substr(0, 2);
    }
    return date;
}
