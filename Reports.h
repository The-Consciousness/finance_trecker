#pragma once
#include <vector>
#include <string>
#include "Models.h"

class IReportGenerator
{
public:
    virtual ~IReportGenerator() = default;

    virtual bool generate(
        const AnalyticsSummary &summary,
        const std::vector<ChartSector> &sectors,
        const std::vector<Transaction> &transactions,
        const CategoryRegistry &registry,
        const std::string &periodLabel) const = 0;

    virtual std::string getOutputFilename() const = 0;
};

class ExcelReportGenerator : public IReportGenerator
{
private:
    std::string filename;

public:
    explicit ExcelReportGenerator(const std::string &outputFilename = "finance_report.csv");

    bool generate(
        const AnalyticsSummary &summary,
        const std::vector<ChartSector> &sectors,
        const std::vector<Transaction> &transactions,
        const CategoryRegistry &registry,
        const std::string &periodLabel) const override;

    std::string getOutputFilename() const override;
};

class HtmlDashboardGenerator : public IReportGenerator
{
private:
    std::string filename;

    static std::string formatMoney(double val);
    static std::string getFirstUtf8Char(const std::string &str);
    static std::string escapeHtml(const std::string &str);
    static std::string getDashboardStylesheet();

public:
    explicit HtmlDashboardGenerator(const std::string &outputFilename = "dashboard.html");

    bool generate(
        const AnalyticsSummary &summary,
        const std::vector<ChartSector> &sectors,
        const std::vector<Transaction> &transactions,
        const CategoryRegistry &registry,
        const std::string &periodLabel) const override;

    std::string getOutputFilename() const override;
};
