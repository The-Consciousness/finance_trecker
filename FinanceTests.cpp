#include <gtest/gtest.h>
#include <fstream>
#include <cstdio>
#include <memory>
#include <string>
#include <iterator>
#include "Models.h"
#include "Reports.h"
#include "FinanceManager.h"

// Тестирование моделей данных (Transaction и CategoryRegistry)

TEST(ModelsTest, CategoryRegistryHandlesValidAndOutOfBoundsValues)
{
    CategoryRegistry reg;

    EXPECT_EQ(reg.getInfo(Category::Supermarkets).name, "Супермаркеты");
    EXPECT_EQ(reg.getInfo(Category::Supermarkets).colorHex, "#FF6B6B");
    EXPECT_EQ(reg.getInfo(Category::Housing).name, "ЖКХ и дом");

    EXPECT_EQ(CategoryRegistry::fromInt(0), Category::Supermarkets);
    EXPECT_EQ(CategoryRegistry::fromInt(8), Category::Other);
    EXPECT_EQ(CategoryRegistry::fromInt(-5), Category::Other);
    EXPECT_EQ(CategoryRegistry::fromInt(999), Category::Other);
}

TEST(ModelsTest, TransactionDateKeysAndSettersValidation)
{
    Transaction tx(1, "ВкусВилл", 1500.0, Category::Supermarkets, "04.12.2026");

    EXPECT_EQ(tx.getYearMonthKey(), "2026.12");
    EXPECT_EQ(tx.getDateSortKey(), "20261204");

    tx.setTitle("");
    tx.setAmount(-300.0);
    tx.setDate("");
    EXPECT_EQ(tx.getTitle(), "ВкусВилл");
    EXPECT_DOUBLE_EQ(tx.getAmount(), 1500.0);
    EXPECT_EQ(tx.getDate(), "04.12.2026");

    tx.setTitle("Пятёрочка");
    tx.setAmount(2100.50);
    tx.setCategory(Category::Other);
    tx.setDate("15.12.2026");
    EXPECT_EQ(tx.getTitle(), "Пятёрочка");
    EXPECT_DOUBLE_EQ(tx.getAmount(), 2100.50);
    EXPECT_EQ(tx.getCategory(), Category::Other);
    EXPECT_EQ(tx.getDateSortKey(), "20261215");
}

// Фикстура для тестов FinanceManager с изоляцией временных файлов

class FinanceManagerTest : public ::testing::Test
{
protected:
    const std::string tmpDb = "gtest_tmp_db.csv";
    const std::string tmpLim = "gtest_tmp_lim.csv";
    const std::string tmpExcel = "gtest_report.csv";
    const std::string tmpHtml = "gtest_dashboard.html";

    std::unique_ptr<FinanceManager> manager;

    void SetUp() override
    {
        cleanupTempFiles();
        manager = std::make_unique<FinanceManager>(tmpDb, tmpLim);
    }

    void TearDown() override
    {
        manager.reset();
        cleanupTempFiles();
    }

    void cleanupTempFiles()
    {
        std::remove(tmpDb.c_str());
        std::remove(tmpLim.c_str());
        std::remove(tmpExcel.c_str());
        std::remove(tmpHtml.c_str());
    }
};

// Тестирование CRUD (добавление, поиск, редактирование, удаление)

TEST_F(FinanceManagerTest, AddExpenseRejectsInvalidInputAndAssignsSequentialIds)
{
    EXPECT_FALSE(manager->addExpense("", 500.0, Category::Other, "10.12.2026"));
    EXPECT_FALSE(manager->addExpense("Тест", 0.0, Category::Other, "10.12.2026"));
    EXPECT_FALSE(manager->addExpense("Тест", -100.0, Category::Other, "10.12.2026"));
    EXPECT_FALSE(manager->addExpense("Тест", 100.0, Category::Other, ""));
    EXPECT_TRUE(manager->getAllTransactions().empty());

    EXPECT_TRUE(manager->addExpense("Кофе;Бин", 350.0, Category::FastFood, "12.12.2026"));
    EXPECT_TRUE(manager->addExpense("Метро", 65.0, Category::Transport, "13.12.2026"));

    ASSERT_EQ(manager->getAllTransactions().size(), 2u);
    EXPECT_EQ(manager->getAllTransactions()[0].getId(), 1);
    EXPECT_EQ(manager->getAllTransactions()[1].getId(), 2);
    EXPECT_EQ(manager->getAllTransactions()[0].getTitle(), "Кофе,Бин");
}

TEST_F(FinanceManagerTest, EditExpenseUpdatesTransactionAndHandlesMissingId)
{
    ASSERT_TRUE(manager->addExpense("Додо Пицца", 800.0, Category::FastFood, "10.12.2026"));

    EXPECT_TRUE(manager->editExpense(1, "Додо Комбо", 1250.0, Category::Entertainment, "11.12.2026"));
    const Transaction *tx = manager->findById(1);
    ASSERT_NE(tx, nullptr);
    EXPECT_EQ(tx->getTitle(), "Додо Комбо");
    EXPECT_DOUBLE_EQ(tx->getAmount(), 1250.0);
    EXPECT_EQ(tx->getCategory(), Category::Entertainment);
    EXPECT_EQ(tx->getDate(), "11.12.2026");

    EXPECT_FALSE(manager->editExpense(1, "Додо", -10.0, Category::FastFood, "11.12.2026"));
    EXPECT_FALSE(manager->editExpense(999, "Призрак", 100.0, Category::Other, "11.12.2026"));
}

TEST_F(FinanceManagerTest, RemoveExpenseByIdDeletesOnlyTargetRecord)
{
    manager->addExpense("Первая", 100.0, Category::Other, "01.12.2026");
    manager->addExpense("Вторая", 200.0, Category::Other, "02.12.2026");
    manager->addExpense("Третья", 300.0, Category::Other, "03.12.2026");

    EXPECT_TRUE(manager->removeExpenseById(2));
    EXPECT_FALSE(manager->removeExpenseById(2));
    EXPECT_EQ(manager->findById(2), nullptr);
    ASSERT_EQ(manager->getAllTransactions().size(), 2u);
    EXPECT_NE(manager->findById(1), nullptr);
    EXPECT_NE(manager->findById(3), nullptr);
}

// Аналитика, статистика, фильтрация, поиск UTF-8 и сортировка

TEST_F(FinanceManagerTest, EmptyTransactionsSummaryReturnsZeroesSafely)
{
    AnalyticsSummary summary = manager->calculateSummary(manager->getAllTransactions());
    EXPECT_DOUBLE_EQ(summary.totalSpent, 0.0);
    EXPECT_DOUBLE_EQ(summary.averageCheck, 0.0);
    EXPECT_DOUBLE_EQ(summary.medianCheck, 0.0);
    EXPECT_DOUBLE_EQ(summary.maxAmount, 0.0);
    EXPECT_FALSE(summary.hasMonthlyComparison);
    EXPECT_TRUE(manager->buildSectors(manager->getAllTransactions()).empty());
}

TEST_F(FinanceManagerTest, SummaryCalculatesOddMedianAverageAndMaxCorrectly)
{
    manager->addExpense("Кофе", 200.0, Category::FastFood, "01.12.2026");
    manager->addExpense("Одежда", 1400.0, Category::Clothing, "02.12.2026");
    manager->addExpense("Такси", 500.0, Category::Transport, "03.12.2026");

    AnalyticsSummary s = manager->calculateSummary(manager->getAllTransactions());
    EXPECT_NEAR(s.totalSpent, 2100.0, 0.01);
    EXPECT_NEAR(s.averageCheck, 700.0, 0.01);
    EXPECT_NEAR(s.medianCheck, 500.0, 0.01);
    EXPECT_NEAR(s.maxAmount, 1400.0, 0.01);
    EXPECT_EQ(s.maxTitle, "Одежда");
    EXPECT_FALSE(s.hasMonthlyComparison);
}

TEST_F(FinanceManagerTest, SummaryCalculatesEvenMedianAndMonthlyDynamics)
{
    // Ноябрь: 1000.0; Декабрь: 500 + 300 + 1200 = 2000.0 (+100.0%)
    manager->addExpense("Магнит", 1000.0, Category::Supermarkets, "10.11.2026");
    manager->addExpense("Яндекс Go", 500.0, Category::Transport, "01.12.2026");
    manager->addExpense("Яндекс Плюс", 300.0, Category::Subscriptions, "05.12.2026");
    manager->addExpense("Додо Пицца", 1200.0, Category::FastFood, "10.12.2026");

    AnalyticsSummary s = manager->calculateSummary(manager->getAllTransactions());
    EXPECT_NEAR(s.totalSpent, 3000.0, 0.01);
    EXPECT_NEAR(s.averageCheck, 750.0, 0.01);
    EXPECT_NEAR(s.medianCheck, 750.0, 0.01);
    EXPECT_TRUE(s.hasMonthlyComparison);
    EXPECT_EQ(s.prevMonthLabel, "11.2026");
    EXPECT_EQ(s.currMonthLabel, "12.2026");
    EXPECT_NEAR(s.monthDeltaPercent, 100.0, 0.01);
}

TEST_F(FinanceManagerTest, BuildSectorsSortsDescendingAndAttachesLimits)
{
    manager->addExpense("Ашан", 3000.0, Category::Supermarkets, "01.12.2026");
    manager->addExpense("Метро", 1000.0, Category::Transport, "02.12.2026");
    manager->setLimit(Category::Supermarkets, 2500.0);

    auto sectors = manager->buildSectors(manager->getAllTransactions());
    ASSERT_EQ(sectors.size(), 2u);

    EXPECT_EQ(sectors[0].categoryName, "Супермаркеты");
    EXPECT_NEAR(sectors[0].percent, 75.0, 0.01);
    EXPECT_NEAR(sectors[0].limit, 2500.0, 0.01);

    EXPECT_EQ(sectors[1].categoryName, "Транспорт и такси");
    EXPECT_NEAR(sectors[1].percent, 25.0, 0.01);
    EXPECT_DOUBLE_EQ(sectors[1].limit, 0.0);
}

TEST_F(FinanceManagerTest, FiltersCaseInsensitiveSearchAndSorting)
{
    manager->addExpense("Яндекс Go", 650.0, Category::Transport, "05.12.2026");
    manager->addExpense("ВкусВилл", 2450.0, Category::Supermarkets, "10.11.2026");
    manager->addExpense("Яндекс Плюс", 299.0, Category::Subscriptions, "11.12.2026");
    manager->addExpense("Дринкит Кофе", 350.0, Category::FastFood, "01.12.2026");
    manager->addExpense("Ёгурт и Сыр", 500.0, Category::Supermarkets, "08.12.2026");

    // Регистронезависимый поиск по кириллице UTF-8 (включая букву Ё)
    EXPECT_EQ(manager->searchByKeyword("яндекс").size(), 2u);
    EXPECT_EQ(manager->searchByKeyword("КОФЕ").size(), 1u);
    EXPECT_EQ(manager->searchByKeyword("ёгурт").size(), 1u);
    EXPECT_EQ(manager->searchByKeyword("Несуществующее").size(), 0u);

    EXPECT_EQ(manager->filterByMonth("11.2026").size(), 1u);
    EXPECT_EQ(manager->filterByMonth("12.2026").size(), 4u);
    EXPECT_EQ(manager->filterByCategory(Category::Supermarkets).size(), 2u);

    auto byDate = manager->getSortedTransactions(1);
    ASSERT_EQ(byDate.size(), 5u);
    EXPECT_EQ(byDate.front().getDate(), "10.11.2026");
    EXPECT_EQ(byDate.back().getDate(), "11.12.2026");

    auto byAmount = manager->getSortedTransactions(2);
    EXPECT_DOUBLE_EQ(byAmount.front().getAmount(), 299.0);
    EXPECT_DOUBLE_EQ(byAmount.back().getAmount(), 2450.0);
}

// Лимиты бюджета и сохранение / загрузка CSV

TEST_F(FinanceManagerTest, SetUpdateAndDisableCategoryLimits)
{
    manager->setLimit(Category::FastFood, 2000.0);
    EXPECT_DOUBLE_EQ(manager->getLimit(Category::FastFood), 2000.0);

    manager->setLimit(Category::FastFood, 3500.0);
    EXPECT_DOUBLE_EQ(manager->getLimit(Category::FastFood), 3500.0);

    manager->setLimit(Category::FastFood, 0.0);
    EXPECT_DOUBLE_EQ(manager->getLimit(Category::FastFood), 0.0);
}

TEST_F(FinanceManagerTest, SaveAndLoadDatabasePreservesTransactionsLimitsAndNextId)
{
    manager->addExpense("Тест Операция", 1500.75, Category::Health, "15.12.2026");
    manager->setLimit(Category::Health, 3000.0);
    ASSERT_TRUE(manager->saveDatabase());

    FinanceManager reloaded(tmpDb, tmpLim);
    ASSERT_TRUE(reloaded.loadDatabase());

    ASSERT_EQ(reloaded.getAllTransactions().size(), 1u);
    const Transaction *tx = reloaded.findById(1);
    ASSERT_NE(tx, nullptr);
    EXPECT_EQ(tx->getTitle(), "Тест Операция");
    EXPECT_NEAR(tx->getAmount(), 1500.75, 0.01);
    EXPECT_EQ(tx->getCategory(), Category::Health);
    EXPECT_EQ(tx->getDate(), "15.12.2026");
    EXPECT_NEAR(reloaded.getLimit(Category::Health), 3000.0, 0.01);

    reloaded.addExpense("Следующая", 100.0, Category::Other, "16.12.2026");
    EXPECT_NE(reloaded.findById(2), nullptr);
}

// Полиморфизм генераторов отчетов (CSV и HTML-дашборд)

TEST_F(FinanceManagerTest, PolymorphicReportGeneratorsCreateValidFiles)
{
    manager->addExpense("Lamoda", 5490.0, Category::Clothing, "09.12.2026");
    manager->setLimit(Category::Clothing, 5000.0);

    auto list = manager->getAllTransactions();
    auto summary = manager->calculateSummary(list);
    auto sectors = manager->buildSectors(list);

    std::unique_ptr<IReportGenerator> excelGen = std::make_unique<ExcelReportGenerator>(tmpExcel);
    std::unique_ptr<IReportGenerator> htmlGen = std::make_unique<HtmlDashboardGenerator>(tmpHtml);

    EXPECT_TRUE(excelGen->generate(summary, sectors, list, CategoryRegistry(), "Тест"));
    EXPECT_TRUE(htmlGen->generate(summary, sectors, list, CategoryRegistry(), "Тест"));

    std::ifstream htmlStream(tmpHtml);
    ASSERT_TRUE(htmlStream.is_open());
    std::string html((std::istreambuf_iterator<char>(htmlStream)), std::istreambuf_iterator<char>());

    EXPECT_NE(html.find("Lamoda"), std::string::npos);
    EXPECT_NE(html.find("5 490.00"), std::string::npos);
    EXPECT_NE(html.find("conic-gradient"), std::string::npos);
    EXPECT_NE(html.find("Превышение на 490.00"), std::string::npos);
}

// Новые тесты: валидация дат, точный фильтр, лимит за несколько месяцев, HTML-экранирование, битый CSV

TEST_F(FinanceManagerTest, ValidatesDatesStrictlyIncludingLeapYears)
{
    EXPECT_TRUE(Transaction::isValidDate("29.02.2024"));
    EXPECT_FALSE(Transaction::isValidDate("29.02.2026"));
    EXPECT_FALSE(Transaction::isValidDate("31.04.2026"));
    EXPECT_FALSE(Transaction::isValidDate("13.13.2026"));
    EXPECT_FALSE(Transaction::isValidDate("привет"));
    EXPECT_FALSE(manager->addExpense("Тест", 100.0, Category::Other, "99.99.2026"));
    EXPECT_TRUE(manager->getAllTransactions().empty());
}

TEST_F(FinanceManagerTest, FilterByMonthMatchesExactMonthYear)
{
    manager->addExpense("Январь", 100.0, Category::Other, "02.01.2026");
    manager->addExpense("Ноябрь", 200.0, Category::Other, "15.11.2026");
    manager->addExpense("Декабрь", 300.0, Category::Other, "02.12.2026");

    EXPECT_EQ(manager->filterByMonth("01.2026").size(), 1u);
    EXPECT_EQ(manager->filterByMonth("1.2026").size(), 0u);
    EXPECT_EQ(manager->filterByMonth("02").size(), 0u);
    EXPECT_EQ(manager->filterByMonth("2026.12").size(), 1u);
}

TEST_F(FinanceManagerTest, MultiMonthLimitChecksLatestMonthOnly)
{
    manager->addExpense("Шоколадница", 1400.0, Category::FastFood, "15.11.2026");
    manager->addExpense("Додо", 1600.0, Category::FastFood, "12.12.2026");
    manager->setLimit(Category::FastFood, 2500.0);

    auto sectors = manager->buildSectors(manager->getAllTransactions());
    ASSERT_EQ(sectors.size(), 1u);
    EXPECT_NEAR(sectors[0].amount, 3000.0, 0.01);
    EXPECT_NEAR(sectors[0].monthSpent, 1600.0, 0.01);
    EXPECT_EQ(sectors[0].limitMonthLabel, "12.2026");

    HtmlDashboardGenerator htmlGen(tmpHtml);
    ASSERT_TRUE(htmlGen.generate(
        manager->calculateSummary(manager->getAllTransactions()),
        sectors, manager->getAllTransactions(), CategoryRegistry(), "Все время"));

    std::ifstream htmlStream(tmpHtml);
    std::string html((std::istreambuf_iterator<char>(htmlStream)), std::istreambuf_iterator<char>());
    EXPECT_NE(html.find("Остаток в 12.2026: 900.00"), std::string::npos);
    EXPECT_EQ(html.find("Превышение"), std::string::npos);
}

TEST_F(FinanceManagerTest, HtmlGeneratorEscapesSpecialCharacters)
{
    manager->addExpense("<script>alert(1)</script> & \"кофе\"", 300.0, Category::FastFood, "10.12.2026");

    HtmlDashboardGenerator htmlGen(tmpHtml);
    ASSERT_TRUE(htmlGen.generate(
        manager->calculateSummary(manager->getAllTransactions()),
        manager->buildSectors(manager->getAllTransactions()),
        manager->getAllTransactions(), CategoryRegistry(), "<Тест>"));

    std::ifstream htmlStream(tmpHtml);
    std::string html((std::istreambuf_iterator<char>(htmlStream)), std::istreambuf_iterator<char>());
    EXPECT_EQ(html.find("<script>"), std::string::npos);
    EXPECT_NE(html.find("&lt;script&gt;alert(1)&lt;/script&gt; &amp; &quot;кофе&quot;"), std::string::npos);
    EXPECT_NE(html.find("&lt;Тест&gt;"), std::string::npos);
}

TEST_F(FinanceManagerTest, LoadDatabaseSkipsCorruptedRowsAndHandlesCRLF)
{
    {
        std::ofstream out(tmpDb, std::ios::binary);
        out << "\xEF\xBB\xBFID;Date;Title;CategoryID;Amount\r\n"
            << "1;10.12.2026;Нормально;0;500.00\r\n"
            << "2;99.99.2026;Битая дата;0;100.00\r\n"
            << "3;10.12.2026;Отрицательная;0;-50.00\r\n"
            << "4;10.12.2026;Плохая категория;99;100.00\r\n";
    }

    FinanceManager reloaded(tmpDb, tmpLim);
    ASSERT_TRUE(reloaded.loadDatabase());
    ASSERT_EQ(reloaded.getAllTransactions().size(), 1u);
    EXPECT_EQ(reloaded.getAllTransactions()[0].getTitle(), "Нормально");
}
