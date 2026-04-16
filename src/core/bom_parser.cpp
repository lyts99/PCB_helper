#include "bom_parser.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <map>
#include <numeric>
#include <regex>
#include <cstring>

namespace pcb {

static std::string trim(const std::string& s) {
    auto start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    auto end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

static std::vector<std::string> split(const std::string& str, char delim) {
    std::vector<std::string> result;
    std::istringstream ss(str);
    std::string token;
    while (std::getline(ss, token, delim)) {
        result.push_back(trim(token));
    }
    return result;
}

static bool isNumeric(const std::string& s) {
    if (s.empty()) return false;
    std::regex numeric("^-?\\d+\\.?\\d*$");
    return std::regex_match(s, numeric);
}

BomParser::BomParser() = default;
BomParser::~BomParser() = default;

bool BomParser::loadFile(const std::string& filepath) {
    if (filepath.find(".csv") != std::string::npos ||
        filepath.find(".CSV") != std::string::npos) {
        return loadCsv(filepath);
    }
    if (filepath.find(".xlsx") != std::string::npos ||
        filepath.find(".xls") != std::string::npos ||
        filepath.find(".XLSX") != std::string::npos ||
        filepath.find(".XLS") != std::string::npos) {
        return loadExcel(filepath);
    }
    return parseAuto(filepath);
}

bool BomParser::loadCsv(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) return false;

    std::string line;
    std::vector<std::string> headers;

    if (std::getline(file, line)) {
        std::istringstream ss(line);
        std::string cell;
        while (std::getline(ss, cell, ',')) {
            std::string trimmed = trim(cell);
            trimmed.erase(std::remove(trimmed.begin(), trimmed.end(), '"'), trimmed.end());
            headers.push_back(trimmed);
        }
    }

    std::map<std::string, int> col_map;
    for (size_t i = 0; i < headers.size(); ++i) {
        const std::string& h = headers[i];
        if (h.find("位号") != std::string::npos || h == "Designator" || h == "Part")
            col_map["designator"] = static_cast<int>(i);
        else if (h.find("描述") != std::string::npos || h == "Comment" || h == "Description")
            col_map["comment"] = static_cast<int>(i);
        else if (h.find("数量") != std::string::npos || h == "Quantity" || h == "Qty")
            col_map["quantity"] = static_cast<int>(i);
        else if (h.find("厂商") != std::string::npos || h == "Manufacturer" || h == "Mfg")
            col_map["manufacturer"] = static_cast<int>(i);
        else if (h.find("编号") != std::string::npos || h == "MPN" || h == "Part Number")
            col_map["mpn"] = static_cast<int>(i);
        else if (h.find("封装") != std::string::npos || h == "Footprint" || h == "Package")
            col_map["footprint"] = static_cast<int>(i);
        else if (h.find("值") != std::string::npos || h == "Value" || h == "Val")
            col_map["value"] = static_cast<int>(i);
        else if (h.find("供应商") != std::string::npos || h == "Supplier" || h == "SPN")
            col_map["spn"] = static_cast<int>(i);
    }

    int line_num = 0;
    while (std::getline(file, line)) {
        line_num++;
        std::istringstream ss(line);
        std::string cell;
        BomRow row;

        size_t col = 0;
        while (std::getline(ss, cell, ',')) {
            std::string val = trim(cell);
            val.erase(std::remove(val.begin(), val.end(), '"'), val.end());

            if (col_map.count("designator") && col == static_cast<size_t>(col_map["designator"]))
                row.designator = val;
            else if (col_map.count("comment") && col == static_cast<size_t>(col_map["comment"]))
                row.comment = val;
            else if (col_map.count("quantity") && col == static_cast<size_t>(col_map["quantity"]))
                row.quantity = val;
            else if (col_map.count("manufacturer") && col == static_cast<size_t>(col_map["manufacturer"]))
                row.manufacturer = val;
            else if (col_map.count("mpn") && col == static_cast<size_t>(col_map["mpn"]))
                row.mpn = val;
            else if (col_map.count("footprint") && col == static_cast<size_t>(col_map["footprint"]))
                row.footprint = val;
            else if (col_map.count("value") && col == static_cast<size_t>(col_map["value"]))
                row.value = val;
            else if (col_map.count("spn") && col == static_cast<size_t>(col_map["spn"]))
                row.spn = val;
            ++col;
        }

        if (!row.designator.empty()) {
            if (row.quantity.empty() || !isNumeric(row.quantity)) {
                row.quantity = "1";
            }
            rows_.push_back(std::move(row));
        }
    }

    return !rows_.empty();
}

bool BomParser::loadExcel(const std::string& filepath) {
    std::ifstream file(filepath, std::ios::binary);
    if (!file.is_open()) return false;

    char xlsx_sig[] = {'P', 'K', 0x03, 0x04};
    char first_bytes[4] = {0};
    file.read(first_bytes, 4);

    bool is_xlsx = true;
    for (int i = 0; i < 4; ++i) {
        if (first_bytes[i] != xlsx_sig[i]) {
            is_xlsx = false;
            break;
        }
    }

    if (is_xlsx) {
        file.close();
        return loadCsv(filepath);
    }

    file.close();
    return loadCsv(filepath);
}

bool BomParser::parseAuto(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) return false;

    std::string first_line;
    if (!std::getline(file, first_line)) return false;

    char sep = (first_line.find('\t') != std::string::npos) ? '\t' :
               (first_line.find(';') != std::string::npos) ? ';' : ',';

    file.seekg(0);
    std::getline(file, first_line);

    std::istringstream ss2(first_line);
    std::string cell;
    std::vector<std::string> headers;
    while (std::getline(ss2, cell, sep)) {
        headers.push_back(trim(cell));
    }

    while (std::getline(file, first_line)) {
        std::istringstream ss(first_line);
        BomRow row;
        size_t col = 0;
        while (std::getline(ss, cell, sep)) {
            std::string val = trim(cell);
            if (col < headers.size()) {
                std::string h = headers[col];
                if (h.find("位号") != std::string::npos || h == "Designator")
                    row.designator = val;
                else if (h.find("描述") != std::string::npos || h == "Comment")
                    row.comment = val;
                else if (h.find("数量") != std::string::npos || h == "Quantity")
                    row.quantity = val;
                else if (h.find("封装") != std::string::npos || h == "Footprint")
                    row.footprint = val;
            }
            ++col;
        }
        if (!row.designator.empty()) {
            rows_.push_back(std::move(row));
        }
    }

    return !rows_.empty();
}

bool BomParser::detectBomFormat(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) return false;

    std::string line;
    if (std::getline(file, line)) {
        if (line.find("Designator") != std::string::npos ||
            line.find("Comment") != std::string::npos ||
            line.find("Quantity") != std::string::npos) {
            return true;
        }
    }
    return false;
}

size_t BomParser::getUniquePartCount() const {
    std::vector<std::string> parts;
    for (const auto& row : rows_) {
        if (!row.comment.empty()) {
            parts.push_back(row.comment);
        }
    }
    std::sort(parts.begin(), parts.end());
    auto it = std::unique(parts.begin(), parts.end());
    return std::distance(parts.begin(), it);
}

std::vector<std::string> BomParser::getDesignators() const {
    std::vector<std::string> result;
    for (const auto& row : rows_) {
        result.push_back(row.designator);
    }
    return result;
}

BomParser::BomDiff BomParser::compare(const BomParser& other) const {
    BomDiff diff;

    std::vector<std::string> this_desigs;
    std::vector<std::string> other_desigs;

    for (const auto& r : rows_) this_desigs.push_back(r.designator);
    for (const auto& r : other.rows_) other_desigs.push_back(r.designator);

    std::sort(this_desigs.begin(), this_desigs.end());
    std::sort(other_desigs.begin(), other_desigs.end());

    std::vector<std::string> added, removed;
    std::set_difference(other_desigs.begin(), other_desigs.end(),
                       this_desigs.begin(), this_desigs.end(),
                       std::back_inserter(added));
    std::set_difference(this_desigs.begin(), this_desigs.end(),
                       other_desigs.begin(), other_desigs.end(),
                       std::back_inserter(removed));

    diff.added = added;
    diff.removed = removed;

    return diff;
}

bool BomParser::exportCsv(const std::string& filepath,
                          const std::vector<size_t>& row_indices) const {
    std::ofstream file(filepath);
    if (!file.is_open()) return false;

    file << "Designator,Comment,Quantity,Manufacturer,MPN,Footprint,Value\n";

    auto indices = row_indices.empty() ?
        [this]() {
            std::vector<size_t> all(rows_.size());
            std::iota(all.begin(), all.end(), 0);
            return all;
        }() : row_indices;

    for (size_t idx : indices) {
        if (idx >= rows_.size()) continue;
        const auto& row = rows_[idx];
        file << "\"" << row.designator << "\","
             << "\"" << row.comment << "\","
             << "\"" << row.quantity << "\","
             << "\"" << row.manufacturer << "\","
             << "\"" << row.mpn << "\","
             << "\"" << row.footprint << "\","
             << "\"" << row.value << "\"\n";
    }

    return true;
}

bool BomParser::exportExcel(const std::string& filepath,
                            const std::vector<size_t>& row_indices) const {
    return exportCsv(filepath, row_indices);  // 简化实现
}

std::vector<std::pair<BomRow, size_t>> BomParser::groupByPart() const {
    struct CountEntry {
        BomRow sample;
        size_t count = 0;
    };
    std::map<std::string, CountEntry> groups;

    for (const auto& row : rows_) {
        std::string key = row.comment + "|" + row.footprint;
        if (groups.find(key) == groups.end()) {
            groups[key].sample = row;
        }
        groups[key].count += std::stoi(row.quantity.empty() ? "1" : row.quantity);
    }

    std::vector<std::pair<BomRow, size_t>> result;
    for (auto& g : groups) {
        result.emplace_back(g.second.sample, g.second.count);
    }
    std::sort(result.begin(), result.end(),
              [](const auto& a, const auto& b) { return a.second > b.second; });

    return result;
}

std::vector<BomRow> BomParser::filterByDesignatorPrefix(
    const std::string& prefix) const {
    std::vector<BomRow> result;
    for (const auto& row : rows_) {
        if (row.designator.find(prefix) == 0) {
            result.push_back(row);
        }
    }
    return result;
}

std::vector<BomRow> BomParser::filterByKeyword(const std::string& keyword) const {
    std::vector<BomRow> result;
    for (const auto& row : rows_) {
        if (row.designator.find(keyword) != std::string::npos ||
            row.comment.find(keyword) != std::string::npos ||
            row.footprint.find(keyword) != std::string::npos) {
            result.push_back(row);
        }
    }
    return result;
}

}  // namespace pcb
