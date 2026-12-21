#include "Reports.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>

ExcelReportGenerator::ExcelReportGenerator(const std::string &outputFilename)
    : filename(outputFilename) {}

bool ExcelReportGenerator::generate(
    const AnalyticsSummary &summary,
    const std::vector<ChartSector> &sectors,
    const std::vector<Transaction> &transactions,
    const CategoryRegistry &registry,
    const std::string &periodLabel) const
{
    (void)summary;
    (void)sectors;
    (void)periodLabel;

    std::ofstream file(filename);
    if (!file.is_open())
        return false;

    file << "\xEF\xBB\xBF"; // UTF-8 BOM для Excel
    file << "ID;Дата;Название;Категория;Сумма (руб.);Цвет HEX\n";

    for (const auto &tx : transactions)
    {
        CategoryInfo info = registry.getInfo(tx.getCategory());
        file << tx.getId() << ";" << tx.getDate() << ";" << tx.getTitle() << ";"
             << info.name << ";" << std::fixed << std::setprecision(2) << tx.getAmount()
             << ";" << info.colorHex << "\n";
    }
    file.close();
    return !file.fail();
}

std::string ExcelReportGenerator::getOutputFilename() const
{
    return filename;
}

HtmlDashboardGenerator::HtmlDashboardGenerator(const std::string &outputFilename)
    : filename(outputFilename) {}

std::string HtmlDashboardGenerator::escapeHtml(const std::string &str)
{
    std::string out;
    out.reserve(str.size());
    for (char c : str)
    {
        switch (c)
        {
        case '&':
            out += "&amp;";
            break;
        case '<':
            out += "&lt;";
            break;
        case '>':
            out += "&gt;";
            break;
        case '"':
            out += "&quot;";
            break;
        case '\'':
            out += "&#39;";
            break;
        default:
            out.push_back(c);
            break;
        }
    }
    return out;
}

std::string HtmlDashboardGenerator::getFirstUtf8Char(const std::string &str)
{
    if (str.empty())
        return "?";
    unsigned char c = static_cast<unsigned char>(str[0]);
    size_t charLen = 1;
    if ((c & 0x80) == 0)
        charLen = 1;
    else if ((c & 0xE0) == 0xC0)
        charLen = 2;
    else if ((c & 0xF0) == 0xE0)
        charLen = 3;
    else if ((c & 0xF8) == 0xF0)
        charLen = 4;
    return str.substr(0, (charLen <= str.size()) ? charLen : str.size());
}

std::string HtmlDashboardGenerator::formatMoney(double val)
{
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << val;
    std::string raw = oss.str();

    size_t dotPos = raw.find('.');
    std::string intPart = (dotPos == std::string::npos) ? raw : raw.substr(0, dotPos);
    std::string fracPart = (dotPos == std::string::npos) ? "" : raw.substr(dotPos);

    std::string formattedInt;
    formattedInt.reserve(intPart.size() + intPart.size() / 3);
    int count = 0;
    for (int i = static_cast<int>(intPart.size()) - 1; i >= 0; --i)
    {
        if (intPart[i] == '-')
        {
            formattedInt.push_back('-');
            break;
        }
        if (count > 0 && count % 3 == 0)
        {
            formattedInt.push_back(' ');
        }
        formattedInt.push_back(intPart[i]);
        ++count;
    }
    std::reverse(formattedInt.begin(), formattedInt.end());
    return formattedInt + fracPart;
}

std::string HtmlDashboardGenerator::getDashboardStylesheet()
{
    return R"(
        :root {
            --bg: #F6F7F8; --card: #FFFFFF; --text: #333333; --muted: #9299A2;
            --accent: #FFDD2D; --danger: #F5222D; --success: #00B92D;
        }
        * { box-sizing: border-box; margin: 0; padding: 0; font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif; }
        body { background-color: var(--bg); color: var(--text); padding-bottom: 50px; }
        header { background: var(--card); padding: 16px 40px; box-shadow: 0 2px 12px rgba(0,0,0,0.04); display: flex; justify-content: space-between; align-items: center; margin-bottom: 28px; }
        .logo { font-weight: 800; font-size: 22px; display: flex; align-items: center; gap: 10px; }
        .badge { background: var(--accent); padding: 4px 12px; border-radius: 8px; font-weight: 900; }
        .container { max-width: 1080px; margin: 0 auto; display: grid; grid-template-columns: 1.05fr 1.2fr; gap: 24px; padding: 0 20px; }
        @media (max-width: 850px) { .container { grid-template-columns: 1fr; } }
        .card { background: var(--card); border-radius: 22px; padding: 26px; box-shadow: 0 6px 24px rgba(0,0,0,0.03); margin-bottom: 24px; }
        h2 { font-size: 20px; font-weight: 700; margin-bottom: 18px; }
        .total-label { color: var(--muted); font-size: 14px; margin-bottom: 6px; }
        .total-row { display: flex; align-items: baseline; gap: 12px; flex-wrap: wrap; margin-bottom: 20px; }
        .total-amount { font-size: 36px; font-weight: 800; }
        .delta-badge { font-size: 13px; font-weight: 600; padding: 4px 10px; border-radius: 10px; }
        .delta-up { background: #FFF1F0; color: var(--danger); }
        .delta-down { background: #F6FFED; color: var(--success); }
        .kpi-grid { display: grid; grid-template-columns: repeat(3, 1fr); gap: 10px; margin-bottom: 22px; }
        .kpi-box { background: var(--bg); padding: 12px; border-radius: 14px; }
        .kpi-title { font-size: 11px; color: var(--muted); margin-bottom: 4px; text-transform: uppercase; letter-spacing: 0.4px; }
        .kpi-val { font-size: 15px; font-weight: 700; color: var(--text); }
        .kpi-sub { font-size: 11px; color: var(--muted); margin-top: 2px; white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }
        .chart-wrap { display: flex; align-items: center; gap: 22px; margin-bottom: 12px; }
        .donut { width: 140px; height: 140px; border-radius: 50%; display: flex; align-items: center; justify-content: center; flex-shrink: 0; }
        .donut-inner { width: 96px; height: 96px; background: var(--card); border-radius: 50%; display: flex; flex-direction: column; align-items: center; justify-content: center; text-align: center; }
        .donut-inner span { font-size: 12px; color: var(--muted); }
        .donut-inner b { font-size: 15px; color: var(--text); }
        .tags { display: flex; flex-wrap: wrap; gap: 8px; }
        .tag { display: flex; align-items: center; gap: 6px; font-size: 13px; background: var(--bg); padding: 6px 12px; border-radius: 12px; font-weight: 500; }
        .dot { width: 10px; height: 10px; border-radius: 50%; display: inline-block; flex-shrink: 0; }
        .cat-row { padding: 12px 0; border-bottom: 1px solid #F0F2F5; }
        .cat-row:last-child { border-bottom: none; }
        .cat-top { display: flex; justify-content: space-between; align-items: center; font-size: 15px; }
        .limit-bar-bg { height: 6px; background: #ECEEF2; border-radius: 4px; margin-top: 8px; overflow: hidden; }
        .limit-bar-fill { height: 100%; border-radius: 4px; }
        .limit-text { font-size: 12px; color: var(--muted); margin-top: 4px; display: flex; justify-content: space-between; gap: 8px; flex-wrap: wrap; }
        .over-limit { color: var(--danger); font-weight: 600; }
        .tx-item { display: flex; justify-content: space-between; align-items: center; padding: 13px 0; border-bottom: 1px solid #F0F2F5; }
        .tx-item:last-child { border-bottom: none; }
        .tx-left { display: flex; align-items: center; gap: 14px; }
        .tx-icon { width: 42px; height: 42px; border-radius: 50%; display: flex; align-items: center; justify-content: center; color: #FFF; font-weight: 800; font-size: 16px; flex-shrink: 0; }
        .tx-title { font-weight: 600; font-size: 15px; margin-bottom: 2px; }
        .tx-meta { font-size: 13px; color: var(--muted); }
        .tx-amount { font-weight: 700; font-size: 16px; white-space: nowrap; }
        .btn-note { display: block; width: 100%; background: var(--accent); color: var(--text); text-align: center; padding: 14px; border-radius: 12px; font-weight: 700; border: none; font-size: 15px; margin-top: 16px; }
    )";
}

bool HtmlDashboardGenerator::generate(
    const AnalyticsSummary &summary,
    const std::vector<ChartSector> &sectors,
    const std::vector<Transaction> &transactions,
    const CategoryRegistry &registry,
    const std::string &periodLabel) const
{
    std::ofstream uiFile(filename);
    if (!uiFile.is_open())
        return false;

    const std::string safePeriod = escapeHtml(periodLabel);
    const bool hasData = !sectors.empty() && summary.totalSpent > 0.0;

    std::ostringstream gradient;
    if (!hasData)
    {
        gradient << "conic-gradient(#E2E5E9 0% 100%)";
    }
    else
    {
        gradient << "conic-gradient(";
        double currentPercent = 0.0;
        for (size_t i = 0; i < sectors.size(); ++i)
        {
            double startPercent = (currentPercent > 100.0) ? 100.0 : currentPercent;
            double nextPercent = (i == sectors.size() - 1) ? 100.0 : (startPercent + sectors[i].percent);
            if (nextPercent > 100.0)
                nextPercent = 100.0;
            if (nextPercent < startPercent)
                nextPercent = startPercent;

            gradient << sectors[i].colorHex << " "
                     << std::fixed << std::setprecision(1) << startPercent << "% "
                     << nextPercent << "%";
            if (i < sectors.size() - 1)
                gradient << ", ";
            currentPercent = nextPercent;
        }
        gradient << ")";
    }

    uiFile << "<!DOCTYPE html><html lang='ru'><head><meta charset='UTF-8'>\n"
           << "<meta name='viewport' content='width=device-width, initial-scale=1.0'>\n"
           << "<title>Финансовая аналитика — Отчет</title>\n"
           << "<style>" << getDashboardStylesheet() << "</style>\n</head><body>\n";

    uiFile << "<header>\n"
           << "  <div class='logo'><span class='badge'>₽</span> Финансовая аналитика</div>\n"
           << "  <div style='color:#9299A2; font-size:14px;'>Период: " << safePeriod << "</div>\n"
           << "</header>\n<div class='container'>\n<div>\n";

    uiFile << "  <div class='card'>\n"
           << "    <div class='total-label'>Общие расходы (" << safePeriod << ")</div>\n"
           << "    <div class='total-row'>\n"
           << "      <div class='total-amount'>" << formatMoney(summary.totalSpent) << " ₽</div>\n";

    if (summary.hasMonthlyComparison)
    {
        bool up = (summary.monthDeltaPercent >= 0);
        uiFile << "      <div class='delta-badge " << (up ? "delta-up" : "delta-down") << "'>"
               << (up ? "▲ +" : "▼ ") << std::fixed << std::setprecision(1) << summary.monthDeltaPercent
               << "% (" << escapeHtml(summary.currMonthLabel) << " к " << escapeHtml(summary.prevMonthLabel) << ")</div>\n";
    }

    uiFile << "    </div>\n"
           << "    <div class='kpi-grid'>\n"
           << "      <div class='kpi-box'><div class='kpi-title'>Средний чек</div><div class='kpi-val'>" << formatMoney(summary.averageCheck) << " ₽</div></div>\n"
           << "      <div class='kpi-box'><div class='kpi-title'>Медиана</div><div class='kpi-val'>" << formatMoney(summary.medianCheck) << " ₽</div></div>\n"
           << "      <div class='kpi-box'><div class='kpi-title'>Макс. трата</div><div class='kpi-val'>" << formatMoney(summary.maxAmount) << " ₽</div><div class='kpi-sub'>" << escapeHtml(summary.maxTitle) << "</div></div>\n"
           << "    </div>\n";

    uiFile << "    <div class='chart-wrap'>\n"
           << "      <div class='donut' style='background: " << gradient.str() << ";'>\n"
           << "        <div class='donut-inner'><span>" << (hasData ? "Траты" : "Нет трат") << "</span><b>" << (hasData ? "100%" : "0%") << "</b></div>\n"
           << "      </div>\n<div class='tags'>\n";

    for (const auto &s : sectors)
    {
        uiFile << "        <div class='tag'><span class='dot' style='background:" << s.colorHex << "'></span>"
               << escapeHtml(s.categoryName) << " (" << std::fixed << std::setprecision(1) << s.percent << "%)</div>\n";
    }
    uiFile << "      </div>\n</div>\n</div>\n";

    uiFile << "  <div class='card'>\n<h2>Категории и контроль лимитов</h2>\n";
    if (sectors.empty())
        uiFile << "<p style='color:#9299A2'>Нет расходов для анализа.</p>\n";

    for (const auto &s : sectors)
    {
        uiFile << "    <div class='cat-row'>\n<div class='cat-top'>\n"
               << "      <div><span class='dot' style='background:" << s.colorHex << "; margin-right:8px;'></span><b>" << escapeHtml(s.categoryName) << "</b></div>\n"
               << "      <div><b>" << formatMoney(s.amount) << " ₽</b> <span style='color:#9299A2'>(" << std::fixed << std::setprecision(1) << s.percent << "%)</span></div>\n"
               << "    </div>\n";

        if (s.limit > 0)
        {
            double checkAmount = s.limitMonthLabel.empty() ? s.amount : s.monthSpent;
            double ratio = (checkAmount / s.limit) * 100.0;
            double barWidth = (ratio > 100.0) ? 100.0 : ratio;
            bool exceeded = (checkAmount > s.limit);
            std::string barColor = exceeded ? "#F5222D" : s.colorHex;
            std::string safeMonth = escapeHtml(s.limitMonthLabel);
            std::string monthSuffix = safeMonth.empty() ? "" : (" в " + safeMonth);
            std::string limitTitle = safeMonth.empty()
                                         ? ("Лимит: " + formatMoney(s.limit) + " ₽")
                                         : ("Лимит за " + safeMonth + ": " + formatMoney(checkAmount) + " / " + formatMoney(s.limit) + " ₽");

            uiFile << "    <div class='limit-bar-bg'><div class='limit-bar-fill' style='width:" << std::fixed << std::setprecision(1) << barWidth << "%; background:" << barColor << ";'></div></div>\n"
                   << "    <div class='limit-text'><span>" << limitTitle << "</span>\n";
            if (exceeded)
            {
                uiFile << "      <span class='over-limit'>Превышение" << monthSuffix << " на " << formatMoney(checkAmount - s.limit) << " ₽!</span>\n";
            }
            else
            {
                uiFile << "      <span style='color:#00B92D;'>Остаток" << monthSuffix << ": " << formatMoney(s.limit - checkAmount) << " ₽</span>\n";
            }
            uiFile << "    </div>\n";
        }
        uiFile << "    </div>\n";
    }
    uiFile << "    <div class='btn-note'>Управление операциями выполняется через консоль C++</div>\n</div>\n</div>\n";

    uiFile << "<div>\n<div class='card'>\n<h2>История операций (" << transactions.size() << ")</h2>\n";
    if (transactions.empty())
        uiFile << "<p style='color:#9299A2'>Список операций пуст.</p>\n";

    for (auto it = transactions.rbegin(); it != transactions.rend(); ++it)
    {
        CategoryInfo info = registry.getInfo(it->getCategory());
        std::string firstLetter = escapeHtml(getFirstUtf8Char(info.name));
        uiFile << "  <div class='tx-item'>\n<div class='tx-left'>\n"
               << "    <div class='tx-icon' style='background:" << info.colorHex << ";'>" << firstLetter << "</div>\n"
               << "    <div><div class='tx-title'>" << escapeHtml(it->getTitle()) << "</div>\n"
               << "    <div class='tx-meta'>" << escapeHtml(info.name) << " • " << escapeHtml(it->getDate()) << " • ID #" << it->getId() << "</div></div>\n"
               << "  </div>\n<div class='tx-amount'>− " << formatMoney(it->getAmount()) << " ₽</div>\n</div>\n";
    }
    uiFile << "</div>\n</div>\n</div>\n</body></html>";
    uiFile.close();
    return !uiFile.fail();
}

std::string HtmlDashboardGenerator::getOutputFilename() const
{
    return filename;
}
