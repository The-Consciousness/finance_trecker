#include "Models.h"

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
    if (value < 0 || value > 8)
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
    if (!newDate.empty())
        date = newDate;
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
