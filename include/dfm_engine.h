#pragma once
#include <string>
#include <vector>
#include <memory>

namespace pcb {

// DFM检查规则类型
enum class DfmRuleType {
    MinLineWidth,          // 最小线宽
    MinClearance,           // 最小间距
    MinAnnularRing,        // 最小焊盘环形圈
    MinSolderMaskBridge,   // 最小阻焊桥
    MinSilkscreenWidth,    // 最小丝印线宽
    ViaDiameter,           // 过孔尺寸
    DrillDiameter,         // 钻孔尺寸
    PadSize,               // 焊盘尺寸
    CopperClearance,       // 铜皮到板边距离
    SilkscreenOverPad,     // 丝印覆盖焊盘
    AcuteAngle,            // 锐角铜皮
    UnconnectedPad,        // 未连接焊盘
    NetShort,              // 网络短路
    // 新增检查项
    ViaSpacing,            // 过孔间距
    TraceAngle,            // 走线角度检查(仅允许0/45/90度)
    SolderPadMismatch,     // 阻焊开窗与焊盘不匹配
    ViaStarved,            // 树脂塞孔不足
    ThermalPad,            // 热焊盘检查
    TestPointSpacing,      // 测试点间距
    ComponentClearance,    // 器件间距
    PinCountMismatch,      // 引脚数量不匹配
    TrackLengthMismatch,   // 差分对长度不匹配
    MissingTeardrop,       // 泪滴缺失
};

// 单条DFM规则
struct DfmRule {
    DfmRuleType type;
    std::string name;
    std::string description;
    double threshold;          // 阈值
    double severity;           // 严重程度 (1-10)
    bool enabled = true;
    std::string recommendation;  // 修复建议
};

// DFM检查结果
struct DfmViolation {
    size_t rule_id;
    std::string rule_name;
    double x, y;
    std::string object_type;  // line, pad, via, track
    std::string net_name;
    double measured_value;
    double threshold_value;
    std::string description;
    int severity;  // 1-10

    std::string location() const;
};

// DFM检查引擎
class DfmEngine {
public:
    DfmEngine();
    ~DfmEngine();

    // 加载Gerber数据进行DFM检查
    bool loadGerber(const std::string& copper_layer,
                    const std::string& mask_layer,
                    const std::string& drill_file);

    // 执行全部检查
    std::vector<DfmViolation> runAllChecks();

    // 分类执行检查
    std::vector<DfmViolation> checkLineWidth();
    std::vector<DfmViolation> checkClearance();
    std::vector<DfmViolation> checkAnnularRing();
    std::vector<DfmViolation> checkSolderMask();
    std::vector<DfmViolation> checkSilkscreen();
    std::vector<DfmViolation> checkDrill();
    std::vector<DfmViolation> checkPadSize();
    std::vector<DfmViolation> checkAcuteAngle();
    std::vector<DfmViolation> checkCopperClearance();

    // 新增检查方法
    std::vector<DfmViolation> checkViaSpacing();
    std::vector<DfmViolation> checkTraceAngle();
    std::vector<DfmViolation> checkSolderPadMismatch();
    std::vector<DfmViolation> checkThermalPad();
    std::vector<DfmViolation> checkTestPointSpacing();
    std::vector<DfmViolation> checkComponentClearance();
    std::vector<DfmViolation> checkPinCountMismatch();
    std::vector<DfmViolation> checkTrackLengthMismatch();
    std::vector<DfmViolation> checkMissingTeardrop();

    // 规则管理
    void setRule(const DfmRule& rule);
    void setRuleEnabled(DfmRuleType type, bool enabled);
    const std::vector<DfmRule>& getRules() const { return rules_; }

    // 统计
    struct Statistics {
        size_t total_violations = 0;
        size_t critical = 0;
        size_t major = 0;
        size_t minor = 0;
        double pass_rate = 0.0;
    };
    Statistics getStatistics() const;

    struct TraceSegment {
        double x1, y1, x2, y2;
        double width;
    };

    struct LayerData {
        std::vector<std::pair<double, double>> pads;
        std::vector<double> pad_diameters;
        std::vector<std::tuple<double, double, double>> vias;
        std::vector<std::pair<double, double>> drills;
        std::vector<double> drill_diameters;
        std::vector<double> drill_tools;
        std::vector<TraceSegment> trace_segments;
        double min_width = 0.0;
        double min_clearance = 0.0;
    };

    void parseExcellonDrill(const std::string& filepath);

    // 报告生成
    std::string generateReport() const;
    bool exportReport(const std::string& filepath) const;

private:
    std::vector<DfmRule> rules_;
    std::vector<DfmViolation> violations_;

    LayerData copper_data_;
    LayerData mask_data_;

    void initDefaultRules();
    bool loadGerberFile(const std::string& filepath, LayerData& data);
};

}  // namespace pcb
