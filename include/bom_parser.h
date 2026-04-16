#pragma once
#include <string>
#include <vector>
#include <optional>

namespace pcb {

// BOM表行数据
struct BomRow {
    std::string designator;   // 位号（如R1, C1, U1）
    std::string comment;       // 描述/型号
    std::string quantity;      // 数量
    std::string manufacturer;  // 厂商
    std::string mpn;           // 厂商编号
    std::string supplier;       // 供应商
    std::string spn;           // 供应商编号
    std::string footprint;      // 封装
    std::string value;         // 参数值
    bool selected = false;      // UI选中状态
};

// BOM文件格式
enum class BomFormat { Auto, Csv, Excel, Altium, KiCad };

// BOM解析器
class BomParser {
public:
    BomParser();
    ~BomParser();

    bool loadFile(const std::string& filepath);
    bool loadCsv(const std::string& filepath);
    bool loadExcel(const std::string& filepath);

    std::vector<BomRow> getRows() const { return rows_; }
    size_t getRowCount() const { return rows_.size(); }
    size_t getUniquePartCount() const;
    std::vector<std::string> getDesignators() const;

    // BOM比对（检测两个BOM之间的差异）
    struct BomDiff {
        std::vector<std::string> added;      // 新增的物料
        std::vector<std::string> removed;    // 删除的物料
        std::vector<std::string> quantity_changed;  // 数量变化的物料
        std::vector<std::string> unchanged;
    };
    BomDiff compare(const BomParser& other) const;

    // 导出功能
    bool exportCsv(const std::string& filepath, const std::vector<size_t>& row_indices = {}) const;
    bool exportExcel(const std::string& filepath, const std::vector<size_t>& row_indices = {}) const;

    // 物料分组（按comment/value分组统计）
    std::vector<std::pair<BomRow, size_t>> groupByPart() const;

    // 过滤
    std::vector<BomRow> filterByDesignatorPrefix(const std::string& prefix) const;
    std::vector<BomRow> filterByKeyword(const std::string& keyword) const;

    void setFormat(BomFormat fmt) { format_ = fmt; }

private:
    bool parseAuto(const std::string& filepath);
    bool detectBomFormat(const std::string& filepath);

    std::vector<BomRow> rows_;
    BomFormat format_ = BomFormat::Auto;
};

}  // namespace pcb
