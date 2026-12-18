#include "FinanceManager.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cmath>
#include <cctype>
#include <limits>
#include <cstdlib>

FinanceManager::FinanceManager(const std::string &txFile, const std::string &limFile)
    : nextId(1), dbFile(txFile), limitsFile(limFile)
{
    reportGenerators.push_back(std::make_unique<ExcelReportGenerator>("finance_report.csv"));
    reportGenerators.push_back(std::make_unique<HtmlDashboardGenerator>("dashboard.html"));
}

std::string FinanceManager::sanitizeText(std::string s)
{
    std::replace(s.begin(), s.end(), ';', ',');
    return s;
}

std::string FinanceManager::toLowerUtf8(const std::string &str)
{
    std::string res;
    res.reserve(str.size());
    for (size_t i = 0; i < str.size(); ++i)
    {
        unsigned char c1 = static_cast<unsigned char>(str[i]);
        if (c1 < 0x80)
        {
            res.push_back(static_cast<char>(std::tolower(c1)));
        }
        else if (c1 == 0xD0 && i + 1 < str.size())
        {
            unsigned char c2 = static_cast<unsigned char>(str[i + 1]);
            if (c2 >= 0x90 && c2 <= 0x9F) // А-П -> а-п
            {
                res.push_back(static_cast<char>(0xD0));
                res.push_back(static_cast<char>(c2 + 0x20));
            }
            else if (c2 >= 0xA0 && c2 <= 0xAF) // Р-Я -> р-я
            {
                res.push_back(static_cast<char>(0xD1));
                res.push_back(static_cast<char>(c2 - 0x20));
            }
            else if (c2 == 0x81) // Ё -> ё
            {
                res.push_back(static_cast<char>(0xD1));
                res.push_back(static_cast<char>(0x91));
            }
            else // Строчные а-п и прочие двухбайтовые символы с 0xD0
            {
                res.push_back(static_cast<char>(c1));
                res.push_back(static_cast<char>(c2));
            }
            ++i;
        }
        else if (c1 == 0xD1 && i + 1 < str.size())
        {
            // Строчные р-я, ё и прочие символы с ведущим байтом 0xD1 копируем парой без изменений
            res.push_back(static_cast<char>(c1));
            res.push_back(static_cast<char>(str[i + 1]));
            ++i;
        }
        else
        {
            res.push_back(static_cast<char>(c1));
        }
    }
    return res;
}

void FinanceManager::seedDemoData()
{
    // Ноябрь 2026
    addExpense("ЖКУ за ноябрь", 4650.00, Category::Housing, "05.11.2026");
    addExpense("Лента Супермаркет", 2800.00, Category::Supermarkets, "12.11.2026");
    addExpense("Шоколадница", 1400.00, Category::FastFood, "15.11.2026");
    addExpense("АЗС Лукойл", 1950.00, Category::Transport, "19.11.2026");
    addExpense("Wildberries Покупки", 2400.00, Category::Other, "21.11.2026");
    addExpense("Перекрёсток", 3120.00, Category::Supermarkets, "24.11.2026");
    addExpense("МТС Мобильная связь", 690.00, Category::Subscriptions, "26.11.2026");
    addExpense("Аптека 36.6", 1150.00, Category::Health, "28.11.2026");
    addExpense("Кинотеатр КАРО", 980.00, Category::Entertainment, "30.11.2026");

    // Декабрь 2026
    addExpense("Коммунальные услуги", 4850.00, Category::Housing, "02.12.2026");
    addExpense("ВкусВилл", 2450.00, Category::Supermarkets, "04.12.2026");
    addExpense("Яндекс Go", 650.00, Category::Transport, "05.12.2026");
    addExpense("Дринкит Кофе", 350.00, Category::FastFood, "07.12.2026");
    addExpense("Lamoda", 5490.00, Category::Clothing, "09.12.2026");
    addExpense("Пятёрочка", 1890.50, Category::Supermarkets, "10.12.2026");
    addExpense("Яндекс Плюс", 299.00, Category::Subscriptions, "11.12.2026");
    addExpense("Додо Пицца", 1250.00, Category::FastFood, "12.12.2026");
    addExpense("Карта Тройка", 2000.00, Category::Transport, "13.12.2026");
    addExpense("Steam Игры", 1499.00, Category::Entertainment, "14.12.2026");
    addExpense("Ozon Товары для дома", 1640.00, Category::Other, "15.12.2026");

    setLimit(Category::Supermarkets, 12000.0);
    setLimit(Category::FastFood, 2500.0);
    setLimit(Category::Transport, 5000.0);
    setLimit(Category::Clothing, 5000.0);

    saveDatabase();
}

bool FinanceManager::loadDatabase()
{
    std::ifstream db(dbFile);
    if (!db.is_open())
        return false;

    transactions.clear();
    std::string line;
    std::getline(db, line);
    int maxId = 0;

    while (std::getline(db, line))
    {
        if (line.empty())
            continue;
        std::stringstream ss(line);
        std::string idStr, date, title, catStr, amountStr;

        if (std::getline(ss, idStr, ';') &&
            std::getline(ss, date, ';') &&
            std::getline(ss, title, ';') &&
            std::getline(ss, catStr, ';') &&
            std::getline(ss, amountStr, ';'))
        {
            try
            {
                int id = std::stoi(idStr);
                Category cat = CategoryRegistry::fromInt(std::stoi(catStr));
                double amount = std::stod(amountStr);
                transactions.emplace_back(id, title, amount, cat, date);
                if (id > maxId)
                    maxId = id;
            }
            catch (...)
            {
                continue;
            }
        }
    }
    nextId = maxId + 1;
    db.close();

    categoryLimits.clear();
    std::ifstream lim(limitsFile);
    if (lim.is_open())
    {
        std::getline(lim, line);
        while (std::getline(lim, line))
        {
            if (line.empty())
                continue;
            std::stringstream ss(line);
            std::string catStr, limitStr;
            if (std::getline(ss, catStr, ';') && std::getline(ss, limitStr, ';'))
            {
                try
                {
                    setLimit(CategoryRegistry::fromInt(std::stoi(catStr)), std::stod(limitStr));
                }
                catch (...)
                {
                    continue;
                }
            }
        }
        lim.close();
    }
    return true;
}

bool FinanceManager::saveDatabase() const
{
    std::ofstream db(dbFile);
    if (!db.is_open())
        return false;

    db << "ID;Date;Title;CategoryID;Amount\n";
    for (const auto &tx : transactions)
    {
        db << tx.getId() << ";" << tx.getDate() << ";" << tx.getTitle() << ";"
           << static_cast<int>(tx.getCategory()) << ";"
           << std::fixed << std::setprecision(2) << tx.getAmount() << "\n";
    }
    db.close();

    std::ofstream lim(limitsFile);
    if (lim.is_open())
    {
        lim << "CategoryID;Limit\n";
        for (const auto &pair : categoryLimits)
        {
            lim << static_cast<int>(pair.first) << ";"
                << std::fixed << std::setprecision(2) << pair.second << "\n";
        }
        lim.close();
    }
    return true;
}

bool FinanceManager::addExpense(const std::string &title, double amount, Category cat, const std::string &date)
{
    if (amount <= 0.0 || title.empty() || date.empty())
        return false;
    transactions.emplace_back(nextId++, sanitizeText(title), amount, cat, sanitizeText(date));
    return true;
}

bool FinanceManager::editExpense(int id, const std::string &newTitle, double newAmount, Category newCat, const std::string &newDate)
{
    if (newAmount <= 0.0 || newTitle.empty() || newDate.empty())
        return false;
    for (auto &tx : transactions)
    {
        if (tx.getId() == id)
        {
            tx.setTitle(sanitizeText(newTitle));
            tx.setAmount(newAmount);
            tx.setCategory(newCat);
            tx.setDate(sanitizeText(newDate));
            return true;
        }
    }
    return false;
}

bool FinanceManager::removeExpenseById(int id)
{
    for (auto it = transactions.begin(); it != transactions.end(); ++it)
    {
        if (it->getId() == id)
        {
            transactions.erase(it);
            return true;
        }
    }
    return false;
}

const Transaction *FinanceManager::findById(int id) const
{
    for (const auto &tx : transactions)
    {
        if (tx.getId() == id)
            return &tx;
    }
    return nullptr;
}

void FinanceManager::setLimit(Category cat, double limit)
{
    if (limit <= 0.0)
        categoryLimits.erase(cat);
    else
        categoryLimits[cat] = limit;
}

double FinanceManager::getLimit(Category cat) const
{
    auto it = categoryLimits.find(cat);
    return (it != categoryLimits.end()) ? it->second : 0.0;
}

AnalyticsSummary FinanceManager::calculateSummary(const std::vector<Transaction> &list) const
{
    AnalyticsSummary summary = {0.0, 0.0, 0.0, 0.0, "-", false, "", "", 0.0, 0.0, 0.0};
    if (list.empty())
        return summary;

    std::vector<double> amounts;
    amounts.reserve(list.size());
    std::map<std::string, double> monthlyMap;

    for (const auto &tx : list)
    {
        double a = tx.getAmount();
        summary.totalSpent += a;
        amounts.push_back(a);

        if (a > summary.maxAmount)
        {
            summary.maxAmount = a;
            summary.maxTitle = tx.getTitle();
        }
        monthlyMap[tx.getYearMonthKey()] += a;
    }

    summary.averageCheck = summary.totalSpent / static_cast<double>(list.size());

    std::sort(amounts.begin(), amounts.end());
    size_t n = amounts.size();
    if (n % 2 == 1)
    {
        summary.medianCheck = amounts[n / 2];
    }
    else
    {
        summary.medianCheck = (amounts[n / 2 - 1] + amounts[n / 2]) / 2.0;
    }

    if (monthlyMap.size() >= 2)
    {
        auto currIt = monthlyMap.rbegin();
        auto prevIt = currIt;
        ++prevIt;

        summary.currMonthTotal = currIt->second;
        summary.prevMonthTotal = prevIt->second;

        auto formatLabel = [](const std::string &ym)
        {
            return (ym.size() == 7 && ym[4] == '.') ? (ym.substr(5, 2) + "." + ym.substr(0, 4)) : ym;
        };
        summary.currMonthLabel = formatLabel(currIt->first);
        summary.prevMonthLabel = formatLabel(prevIt->first);

        if (summary.prevMonthTotal > 0.0)
        {
            summary.monthDeltaPercent = std::round(((summary.currMonthTotal - summary.prevMonthTotal) / summary.prevMonthTotal) * 1000.0) / 10.0;
            summary.hasMonthlyComparison = true;
        }
    }

    return summary;
}

std::vector<ChartSector> FinanceManager::buildSectors(const std::vector<Transaction> &list) const
{
    double total = 0.0;
    for (const auto &tx : list)
        total += tx.getAmount();

    std::vector<ChartSector> sectors;
    if (total <= 0.0)
        return sectors;

    std::map<Category, double> catTotals;
    for (const auto &tx : list)
    {
        catTotals[tx.getCategory()] += tx.getAmount();
    }

    std::vector<std::pair<Category, double>> sortedCats(catTotals.begin(), catTotals.end());
    std::sort(sortedCats.begin(), sortedCats.end(),
              [](const std::pair<Category, double> &a, const std::pair<Category, double> &b)
              {
                  return a.second > b.second;
              });

    for (const auto &pair : sortedCats)
    {
        double percent = std::round((pair.second / total) * 1000.0) / 10.0;
        CategoryInfo info = registry.getInfo(pair.first);
        sectors.push_back({info.name, pair.second, percent, getLimit(pair.first), info.colorHex});
    }
    return sectors;
}

std::vector<Transaction> FinanceManager::filterByMonth(const std::string &monthYear) const
{
    if (monthYear.empty())
        return transactions;
    std::vector<Transaction> result;
    for (const auto &tx : transactions)
    {
        if (tx.getDate().find(monthYear) != std::string::npos)
            result.push_back(tx);
    }
    return result;
}

std::vector<Transaction> FinanceManager::filterByCategory(Category cat) const
{
    std::vector<Transaction> result;
    for (const auto &tx : transactions)
    {
        if (tx.getCategory() == cat)
            result.push_back(tx);
    }
    return result;
}

std::vector<Transaction> FinanceManager::searchByKeyword(const std::string &keyword) const
{
    std::string q = toLowerUtf8(keyword);
    std::vector<Transaction> result;
    for (const auto &tx : transactions)
    {
        if (toLowerUtf8(tx.getTitle()).find(q) != std::string::npos)
        {
            result.push_back(tx);
        }
    }
    return result;
}

std::vector<Transaction> FinanceManager::getSortedTransactions(int sortMode) const
{
    std::vector<Transaction> sorted = transactions;
    if (sortMode == 1)
    {
        std::sort(sorted.begin(), sorted.end(), [](const Transaction &a, const Transaction &b)
                  { return a.getDateSortKey() < b.getDateSortKey(); });
    }
    else if (sortMode == 2)
    {
        std::sort(sorted.begin(), sorted.end(), [](const Transaction &a, const Transaction &b)
                  { return a.getAmount() < b.getAmount(); });
    }
    else
    {
        std::sort(sorted.begin(), sorted.end(), [](const Transaction &a, const Transaction &b)
                  { return a.getId() < b.getId(); });
    }
    return sorted;
}

const std::vector<Transaction> &FinanceManager::getAllTransactions() const
{
    return transactions;
}

void FinanceManager::exportAllReports(const std::vector<Transaction> &list, const std::string &periodTitle) const
{
    AnalyticsSummary summary = calculateSummary(list);
    std::vector<ChartSector> sectors = buildSectors(list);
    for (const auto &gen : reportGenerators)
    {
        gen->generate(summary, sectors, list, registry, periodTitle);
    }
}

void FinanceManager::printConsoleDashboard(const std::vector<Transaction> &list, const std::string &periodTitle) const
{
    AnalyticsSummary summary = calculateSummary(list);
    std::vector<ChartSector> sectors = buildSectors(list);

    std::cout << "\n--- Финансовая аналитика (" << periodTitle << ") | Итого: "
              << std::fixed << std::setprecision(2) << summary.totalSpent << " руб. ---\n";

    if (list.empty())
    {
        std::cout << "  Операций по заданным критериям не найдено.\n";
        return;
    }

    std::cout << "  Средний чек: " << summary.averageCheck << " руб. | "
              << "Медиана: " << summary.medianCheck << " руб. | "
              << "Макс.: " << summary.maxAmount << " руб. (" << summary.maxTitle << ")\n";

    if (summary.hasMonthlyComparison)
    {
        std::cout << "  Динамика (" << summary.currMonthLabel << " к " << summary.prevMonthLabel << "): "
                  << (summary.monthDeltaPercent >= 0 ? "+" : "") << std::setprecision(1) << summary.monthDeltaPercent << "%\n";
    }

    std::cout << "\nСтруктура расходов и лимиты:\n";
    for (const auto &s : sectors)
    {
        int barLength = static_cast<int>(s.percent / 5.0);
        if (barLength > 20)
            barLength = 20;
        std::string bar(barLength, '#');
        std::string empty(20 - barLength, '.');

        std::cout << std::left << std::setw(21) << s.categoryName
                  << " [" << bar << empty << "] "
                  << std::right << std::setw(5) << std::fixed << std::setprecision(1) << s.percent << "%  "
                  << std::setw(9) << std::setprecision(2) << s.amount << " руб.";

        if (s.limit > 0)
        {
            if (s.amount > s.limit)
                std::cout << "  [!] Превышен лимит (" << s.limit << " руб.)";
            else
                std::cout << "  [Лимит: " << s.limit << " руб.]";
        }
        std::cout << "\n";
    }

    std::cout << "\nСписок операций (" << list.size() << "):\n";
    for (auto it = list.rbegin(); it != list.rend(); ++it)
    {
        CategoryInfo info = registry.getInfo(it->getCategory());
        std::cout << " #" << std::left << std::setw(3) << it->getId()
                  << " | " << std::setw(10) << it->getDate()
                  << " | " << std::setw(23) << it->getTitle()
                  << " | " << std::setw(20) << info.name
                  << " | -" << std::right << std::setw(9) << std::fixed << std::setprecision(2) << it->getAmount() << " руб.\n";
    }
}

int FinanceManager::readInt(const std::string &prompt)
{
    int val;
    while (true)
    {
        std::cout << prompt;
        if (std::cin >> val)
        {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return val;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "[Ошибка] Введите целое число.\n";
    }
}

double FinanceManager::readDouble(const std::string &prompt)
{
    double val;
    while (true)
    {
        std::cout << prompt;
        if (std::cin >> val && val >= 0.0)
        {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return val;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "[Ошибка] Введите положительное число.\n";
    }
}

std::string FinanceManager::readLine(const std::string &prompt)
{
    std::string s;
    std::cout << prompt;
    std::getline(std::cin, s);
    return s;
}

Category FinanceManager::chooseCategory()
{
    std::cout << "\nВыберите категорию:\n"
              << "  1. Супермаркеты\n  2. Фастфуд и кафе\n  3. Транспорт и такси\n"
              << "  4. Подписки и связь\n  5. Одежда и обувь\n  6. Здоровье и аптеки\n"
              << "  7. Развлечения и кино\n  8. ЖКХ и дом\n  9. Разное\n";
    int choice = readInt("Номер (1-9): ");
    switch (choice)
    {
    case 1:
        return Category::Supermarkets;
    case 2:
        return Category::FastFood;
    case 3:
        return Category::Transport;
    case 4:
        return Category::Subscriptions;
    case 5:
        return Category::Clothing;
    case 6:
        return Category::Health;
    case 7:
        return Category::Entertainment;
    case 8:
        return Category::Housing;
    default:
        return Category::Other;
    }
}

void FinanceManager::printMenu()
{
    std::cout << "\n--- Финансовая аналитика: меню ---\n"
              << "  1. Показать всю аналитику и историю расходов\n"
              << "  2. Добавить новый расход\n"
              << "  3. Редактировать операцию по ID\n"
              << "  4. Удалить операцию по ID\n"
              << "  5. Поиск по названию / Фильтр / Сортировка\n"
              << "  6. Установить / изменить лимит на категорию\n"
              << "  7. Сформировать отчеты (CSV + HTML-дашборд) и открыть\n"
              << "  0. Сохранить и выйти\n";
}

void FinanceManager::run()
{
    if (!loadDatabase())
    {
        seedDemoData();
    }
    exportAllReports(transactions, "Все время");

    while (true)
    {
        printMenu();
        int choice = readInt("Ваш выбор: ");

        if (choice == 0)
        {
            saveDatabase();
            exportAllReports(transactions, "Все время");
            std::cout << "\n[OK] Данные сохранены.\n";
            break;
        }
        else if (choice == 1)
        {
            printConsoleDashboard(getSortedTransactions(1), "Все время");
        }
        else if (choice == 2)
        {
            std::string title = readLine("Название операции (например, Магнит): ");
            double amount = readDouble("Сумма в рублях: ");
            Category cat = chooseCategory();
            std::string date = readLine("Дата (ДД.ММ.ГГГГ, например 15.12.2026): ");

            if (addExpense(title, amount, cat, date))
            {
                saveDatabase();
                exportAllReports(getSortedTransactions(1), "Все время");
                std::cout << "[OK] Расход добавлен.\n";
            }
            else
            {
                std::cout << "[Ошибка] Проверьте заполнение полей.\n";
            }
        }
        else if (choice == 3)
        {
            printConsoleDashboard(transactions, "Все время");
            int id = readInt("Введите ID операции для редактирования: ");
            if (findById(id) == nullptr)
            {
                std::cout << "[Ошибка] Операция с ID #" << id << " не найдена.\n";
                continue;
            }
            std::string newTitle = readLine("Новое название: ");
            double newAmount = readDouble("Новая сумма в рублях: ");
            Category newCat = chooseCategory();
            std::string newDate = readLine("Новая дата (ДД.ММ.ГГГГ): ");

            if (editExpense(id, newTitle, newAmount, newCat, newDate))
            {
                saveDatabase();
                exportAllReports(getSortedTransactions(1), "Все время");
                std::cout << "[OK] Операция #" << id << " обновлена.\n";
            }
            else
            {
                std::cout << "[Ошибка] Некорректные данные.\n";
            }
        }
        else if (choice == 4)
        {
            printConsoleDashboard(transactions, "Все время");
            int id = readInt("Введите ID для удаления: ");
            if (removeExpenseById(id))
            {
                saveDatabase();
                exportAllReports(getSortedTransactions(1), "Все время");
                std::cout << "[OK] Операция #" << id << " удалена.\n";
            }
            else
            {
                std::cout << "[Ошибка] ID не найден.\n";
            }
        }
        else if (choice == 5)
        {
            std::cout << "\n  1. Фильтр по месяцу (ММ.ГГГГ)\n"
                      << "  2. Фильтр по категории\n"
                      << "  3. Поиск по ключевому слову (названию)\n"
                      << "  4. Сортировать операции по сумме (самые дорогие сверху)\n";
            int sub = readInt("Выберите режим (1-4): ");
            if (sub == 1)
            {
                std::string m = readLine("Введите месяц и год (например, 11.2026 или 12.2026): ");
                auto filtered = filterByMonth(m);
                printConsoleDashboard(filtered, "Месяц: " + m);
                exportAllReports(filtered, "Месяц " + m);
            }
            else if (sub == 2)
            {
                Category cat = chooseCategory();
                printConsoleDashboard(filterByCategory(cat), "Категория: " + registry.getInfo(cat).name);
            }
            else if (sub == 3)
            {
                std::string kw = readLine("Введите слово для поиска (например, яндекс): ");
                printConsoleDashboard(searchByKeyword(kw), "Поиск: " + kw);
            }
            else if (sub == 4)
            {
                auto sorted = getSortedTransactions(2);
                printConsoleDashboard(sorted, "Сортировка по сумме");
            }
        }
        else if (choice == 6)
        {
            Category cat = chooseCategory();
            double limit = readDouble("Месячный лимит в рублях (0 - отключить): ");
            setLimit(cat, limit);
            saveDatabase();
            exportAllReports(getSortedTransactions(1), "Все время");
            std::cout << "[OK] Лимит обновлен.\n";
        }
        else if (choice == 7)
        {
            int scope = readInt("Экспорт (1 - все время, 2 - за месяц, 3 - по категории): ");
            if (scope == 2)
            {
                std::string m = readLine("Введите месяц и год (ММ.ГГГГ): ");
                exportAllReports(filterByMonth(m), "Месяц " + m);
            }
            else if (scope == 3)
            {
                Category cat = chooseCategory();
                exportAllReports(filterByCategory(cat), "Категория: " + registry.getInfo(cat).name);
            }
            else
            {
                exportAllReports(getSortedTransactions(1), "Все время");
            }

            std::cout << "[OK] Отчеты сформированы:\n";
            for (const auto &gen : reportGenerators)
            {
                std::cout << "  - " << gen->getOutputFilename() << "\n";
            }
#ifdef _WIN32
            std::system("start dashboard.html");
#endif
        }
        else
        {
            std::cout << "[Ошибка] Неизвестный пункт меню.\n";
        }
    }
}
