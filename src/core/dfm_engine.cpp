#include "dfm_engine.h"
#include "gerber_parser.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <limits>

namespace pcb {

DfmEngine::DfmEngine() {
    initDefaultRules();
}

DfmEngine::~DfmEngine() = default;

void DfmEngine::initDefaultRules() {
    rules_ = {
        {DfmRuleType::MinLineWidth, "MW01", "最小铜线线宽",
         0.15, 8, true, "增加线宽或调整布线"},
        {DfmRuleType::MinClearance, "MC01", "最小走线间距",
         0.15, 9, true, "增加走线间距或调整铺铜"},
        {DfmRuleType::MinAnnularRing, "MA01", "最小焊盘环形圈",
         0.15, 7, true, "增大焊盘或减小钻孔"},
        {DfmRuleType::MinSolderMaskBridge, "MS01", "最小阻焊桥",
         0.1, 6, true, "增加开窗间距"},
        {DfmRuleType::MinSilkscreenWidth, "SK01", "最小丝印线宽",
         0.15, 4, true, "增粗丝印或移除不必要标记"},
        {DfmRuleType::ViaDiameter, "VD01", "过孔直径检查",
         0.3, 5, true, "使用标准过孔尺寸"},
        {DfmRuleType::DrillDiameter, "DD01", "钻孔直径检查",
         0.2, 5, true, "使用标准钻孔尺寸"},
        {DfmRuleType::CopperClearance, "CC01", "铜皮到板边距离",
         0.5, 7, true, "增加板边铜皮间距"},
        {DfmRuleType::AcuteAngle, "AC01", "锐角铜皮检查",
         0.0, 6, true, "将锐角改为45度或圆角"},
        {DfmRuleType::PadSize, "PS01", "最小焊盘尺寸",
         0.3, 7, true, "增大焊盘面积以提高可靠性"},
        {DfmRuleType::SilkscreenOverPad, "SO01", "丝印覆盖焊盘",
         0.0, 5, true, "移动丝印避免覆盖焊盘"},
        {DfmRuleType::UnconnectedPad, "UP01", "未连接焊盘",
         0.0, 8, true, "检查网络连接或删除孤立的焊盘"},
        {DfmRuleType::NetShort, "NS01", "网络短路风险",
         0.0, 10, true, "增加走线间距避免短路"},
        // 新增检查规则
        {DfmRuleType::ViaSpacing, "VS01", "过孔间距检查",
         0.2, 6, true, "增加过孔之间的间距"},
        {DfmRuleType::TraceAngle, "TA01", "走线角度检查",
         0.0, 5, true, "仅允许0/45/90度的走线角度"},
        {DfmRuleType::SolderPadMismatch, "SM01", "阻焊与焊盘不匹配",
         0.0, 7, true, "确保阻焊开窗与焊盘尺寸匹配"},
        {DfmRuleType::ThermalPad, "TP01", "热焊盘检查",
         0.0, 5, true, "检查热焊盘连接是否正确"},
        {DfmRuleType::TestPointSpacing, "TP02", "测试点间距",
         1.0, 4, true, "确保测试点之间有足够间距"},
        {DfmRuleType::ComponentClearance, "CC02", "器件间距检查",
         0.5, 5, true, "确保器件之间有足够间距"},
        {DfmRuleType::PinCountMismatch, "PC01", "引脚数量不匹配",
         0.0, 8, true, "检查器件引脚数量是否与封装一致"},
        {DfmRuleType::TrackLengthMismatch, "TL01", "差分对长度不匹配",
         0.5, 6, true, "调整差分对走线使其长度匹配"},
        {DfmRuleType::MissingTeardrop, "TD01", "泪滴缺失检查",
         0.0, 4, true, "为关键连接添加泪滴"},
    };
}

bool DfmEngine::loadGerber(const std::string& copper_layer,
                            const std::string& mask_layer,
                            const std::string& drill_file) {
    copper_data_ = LayerData{};
    mask_data_ = LayerData{};

    bool copper_ok = loadGerberFile(copper_layer, copper_data_);
    bool mask_ok = loadGerberFile(mask_layer, mask_data_);

    if (drill_file.find(".drl") != std::string::npos ||
        drill_file.find(".DRL") != std::string::npos) {
        parseExcellonDrill(drill_file);
    }

    return copper_ok || mask_ok;
}

void DfmEngine::parseExcellonDrill(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) return;

    std::string line;
    bool in_excellon = false;
    double current_tool_diameter = 0.3;

    while (std::getline(file, line)) {
        if (line == "M48" || line.find("EXCELLON") != std::string::npos) {
            in_excellon = true;
            continue;
        }
        if (line == "%" || line == "M95" || line == "M30") break;

        if (line.find("T") == 0 && line.size() > 1 && line.find("C") != std::string::npos) {
            size_t c_pos = line.find("C");
            std::string dia_str = line.substr(c_pos + 1);
            try {
                current_tool_diameter = std::stod(dia_str);
            } catch (...) {
                current_tool_diameter = 0.3;
            }
            copper_data_.drill_tools.push_back(current_tool_diameter);
            continue;
        }

        if (in_excellon && (line.find("X") != std::string::npos ||
                            line.find("Y") != std::string::npos)) {
            std::istringstream ss(line);
            std::string coord;
            double x = 0, y = 0;
            while (ss >> coord) {
                if (coord[0] == 'X') {
                    try {
                        x = std::stod(coord.substr(1)) / 1000.0;
                    } catch (...) {}
                } else if (coord[0] == 'Y') {
                    try {
                        y = std::stod(coord.substr(1)) / 1000.0;
                    } catch (...) {}
                }
            }
            copper_data_.drills.emplace_back(x, y);
            copper_data_.drill_diameters.push_back(current_tool_diameter);
        }
    }
}

bool DfmEngine::loadGerberFile(const std::string& filepath, LayerData& data) {
    GerberParser parser(filepath);
    if (!parser.parse()) return false;

    const auto& lines = parser.getLines();
    if (lines.empty()) return false;

    double min_w = std::numeric_limits<double>::max();

    for (const auto& line : lines) {
        if (line.type == GerberLine::Type::Line) {
            double dx = line.end_x - line.x;
            double dy = line.end_y - line.y;
            double w = std::sqrt(dx * dx + dy * dy);
            if (w > 0.001 && w < min_w) min_w = w;

            copper_data_.trace_segments.push_back({
                line.x, line.y, line.end_x, line.end_y, line.aperture
            });
        }

        if (line.type == GerberLine::Type::Flash) {
            data.pads.emplace_back(line.x, line.y);
            data.pad_diameters.push_back(line.aperture > 0 ? line.aperture : 1.0);
        }
    }

    if (min_w < std::numeric_limits<double>::max()) {
        data.min_width = min_w;
    } else {
        data.min_width = 0.0;
    }

    return true;
}

std::vector<DfmViolation> DfmEngine::runAllChecks() {
    violations_.clear();

    auto all1 = checkLineWidth();
    violations_.insert(violations_.end(), all1.begin(), all1.end());

    auto all2 = checkClearance();
    violations_.insert(violations_.end(), all2.begin(), all2.end());

    auto all3 = checkAnnularRing();
    violations_.insert(violations_.end(), all3.begin(), all3.end());

    auto all4 = checkSolderMask();
    violations_.insert(violations_.end(), all4.begin(), all4.end());

    auto all5 = checkSilkscreen();
    violations_.insert(violations_.end(), all5.begin(), all5.end());

    auto all6 = checkDrill();
    violations_.insert(violations_.end(), all6.begin(), all6.end());

    auto all7 = checkPadSize();
    violations_.insert(violations_.end(), all7.begin(), all7.end());

    auto all8 = checkAcuteAngle();
    violations_.insert(violations_.end(), all8.begin(), all8.end());

    auto all9 = checkCopperClearance();
    violations_.insert(violations_.end(), all9.begin(), all9.end());

    // 新增检查项
    auto all10 = checkViaSpacing();
    violations_.insert(violations_.end(), all10.begin(), all10.end());

    auto all11 = checkTraceAngle();
    violations_.insert(violations_.end(), all11.begin(), all11.end());

    auto all12 = checkSolderPadMismatch();
    violations_.insert(violations_.end(), all12.begin(), all12.end());

    auto all13 = checkThermalPad();
    violations_.insert(violations_.end(), all13.begin(), all13.end());

    auto all14 = checkTestPointSpacing();
    violations_.insert(violations_.end(), all14.begin(), all14.end());

    auto all15 = checkComponentClearance();
    violations_.insert(violations_.end(), all15.begin(), all15.end());

    auto all16 = checkPinCountMismatch();
    violations_.insert(violations_.end(), all16.begin(), all16.end());

    auto all17 = checkTrackLengthMismatch();
    violations_.insert(violations_.end(), all17.begin(), all17.end());

    auto all18 = checkMissingTeardrop();
    violations_.insert(violations_.end(), all18.begin(), all18.end());

    return violations_;
}

std::vector<DfmViolation> DfmEngine::checkPadSize() {
    std::vector<DfmViolation> result;
    for (const auto& rule : rules_) {
        if (rule.type != DfmRuleType::PadSize || !rule.enabled) continue;

        for (size_t i = 0; i < copper_data_.pad_diameters.size(); ++i) {
            double pad_dia = copper_data_.pad_diameters[i];
            if (pad_dia > 0 && pad_dia < rule.threshold) {
                DfmViolation v;
                v.rule_id = 6;
                v.rule_name = rule.name;
                v.x = copper_data_.pads[i].first;
                v.y = copper_data_.pads[i].second;
                v.object_type = "pad";
                v.measured_value = pad_dia;
                v.threshold_value = rule.threshold;
                v.severity = rule.severity;
                v.description = "焊盘直径 " + std::to_string(pad_dia) +
                               " mm 小于最小要求 " + std::to_string(rule.threshold) + " mm";
                result.push_back(v);
            }
        }
    }
    return result;
}

std::vector<DfmViolation> DfmEngine::checkAcuteAngle() {
    std::vector<DfmViolation> result;
    for (const auto& rule : rules_) {
        if (rule.type != DfmRuleType::AcuteAngle || !rule.enabled) continue;

        for (size_t i = 0; i + 2 < copper_data_.trace_segments.size(); ++i) {
            const auto& seg1 = copper_data_.trace_segments[i];
            const auto& seg2 = copper_data_.trace_segments[i + 1];

            if (std::abs(seg1.x2 - seg2.x1) < 0.01 && std::abs(seg1.y2 - seg2.y1) < 0.01) {
                double dx1 = seg1.x2 - seg1.x1;
                double dy1 = seg1.y2 - seg1.y1;
                double dx2 = seg2.x2 - seg2.x1;
                double dy2 = seg2.y2 - seg2.y1;

                double angle = std::abs(std::atan2(dy2, dx2) - std::atan2(dy1, dx1)) * 180.0 / 3.14159265358979323846;
                if (angle > 90) angle = 180.0 - angle;

                if (angle > 0 && angle < 45) {
                    DfmViolation v;
                    v.rule_id = 7;
                    v.rule_name = rule.name;
                    v.x = seg1.x2;
                    v.y = seg1.y2;
                    v.object_type = "track";
                    v.measured_value = angle;
                    v.threshold_value = 45.0;
                    v.severity = rule.severity;
                    v.description = "检测到锐角转角 " + std::to_string(angle) + " 度，可能造成酸角问题";
                    result.push_back(v);
                }
            }
        }
    }
    return result;
}

std::vector<DfmViolation> DfmEngine::checkCopperClearance() {
    std::vector<DfmViolation> result;
    for (const auto& rule : rules_) {
        if (rule.type != DfmRuleType::CopperClearance || !rule.enabled) continue;

        const double board_width = 100.0;
        const double board_height = 100.0;
        for (const auto& pad : copper_data_.pads) {
            double dist_to_edge = std::min({pad.first, pad.second,
                                          board_width - pad.first, board_height - pad.second});
            if (dist_to_edge < rule.threshold && dist_to_edge > 0) {
                DfmViolation v;
                v.rule_id = 8;
                v.rule_name = rule.name;
                v.x = pad.first;
                v.y = pad.second;
                v.object_type = "pad";
                v.measured_value = dist_to_edge;
                v.threshold_value = rule.threshold;
                v.severity = rule.severity;
                v.description = "铜皮到板边距离 " + std::to_string(dist_to_edge) +
                               " mm 小于要求 " + std::to_string(rule.threshold) + " mm";
                result.push_back(v);
            }
        }
    }
    return result;
}

std::vector<DfmViolation> DfmEngine::checkLineWidth() {
    std::vector<DfmViolation> result;
    for (const auto& rule : rules_) {
        if (rule.type != DfmRuleType::MinLineWidth || !rule.enabled) continue;

        if (copper_data_.min_width > 0 &&
            copper_data_.min_width < rule.threshold) {
            DfmViolation v;
            v.rule_id = 0;
            v.rule_name = rule.name;
            v.object_type = "track";
            v.measured_value = copper_data_.min_width;
            v.threshold_value = rule.threshold;
            v.severity = rule.severity;
            v.description = "检测到最小线宽 " + std::to_string(copper_data_.min_width) +
                           " mm，小于要求的 " + std::to_string(rule.threshold) + " mm";
            result.push_back(v);
        }
    }
    return result;
}

std::vector<DfmViolation> DfmEngine::checkClearance() {
    std::vector<DfmViolation> result;
    for (const auto& rule : rules_) {
        if (rule.type != DfmRuleType::MinClearance || !rule.enabled) continue;

        // 简化：检查焊盘之间的间距
        double min_clearance = 1e9;
        const auto& pads = copper_data_.pads;
        for (size_t i = 0; i < pads.size(); ++i) {
            for (size_t j = i + 1; j < pads.size(); ++j) {
                double dx = pads[i].first - pads[j].first;
                double dy = pads[i].second - pads[j].second;
                double dist = std::sqrt(dx * dx + dy * dy);
                if (dist > 0 && dist < min_clearance) {
                    min_clearance = dist;
                }
            }
        }

        if (min_clearance < 1e9 && min_clearance < rule.threshold) {
            DfmViolation v;
            v.rule_id = 1;
            v.rule_name = rule.name;
            v.object_type = "pad";
            v.measured_value = min_clearance;
            v.threshold_value = rule.threshold;
            v.severity = rule.severity;
            v.description = "检测到最小间距 " + std::to_string(min_clearance) +
                           " mm，小于要求的 " + std::to_string(rule.threshold) + " mm";
            result.push_back(v);
        }
    }
    return result;
}

std::vector<DfmViolation> DfmEngine::checkAnnularRing() {
    std::vector<DfmViolation> result;
    for (const auto& rule : rules_) {
        if (rule.type != DfmRuleType::MinAnnularRing || !rule.enabled) continue;

        for (const auto& via : copper_data_.vias) {
            double via_diameter = std::get<2>(via);
            // 假设钻孔直径为 via_diameter * 0.4
            double drill_diameter = via_diameter * 0.4;
            double annular_ring = (via_diameter - drill_diameter) / 2.0;

            if (annular_ring < rule.threshold) {
                DfmViolation v;
                v.rule_id = 2;
                v.rule_name = rule.name;
                v.x = std::get<0>(via);
                v.y = std::get<1>(via);
                v.object_type = "via";
                v.measured_value = annular_ring;
                v.threshold_value = rule.threshold;
                v.severity = rule.severity;
                v.description = "过孔环形圈 " + std::to_string(annular_ring) +
                               " mm 小于要求的 " + std::to_string(rule.threshold) + " mm";
                result.push_back(v);
            }
        }
    }
    return result;
}

std::vector<DfmViolation> DfmEngine::checkSolderMask() {
    std::vector<DfmViolation> result;
    for (const auto& rule : rules_) {
        if (rule.type != DfmRuleType::MinSolderMaskBridge || !rule.enabled) continue;

        const auto& copper_pads = copper_data_.pads;
        const auto& mask_pads = mask_data_.pads;

        if (mask_pads.size() >= copper_pads.size()) {
            for (size_t i = 0; i < copper_pads.size() && i < mask_pads.size(); ++i) {
                double dx = copper_pads[i].first - mask_pads[i].first;
                double dy = copper_pads[i].second - mask_pads[i].second;
                double bridge = std::sqrt(dx * dx + dy * dy);

                if (bridge < rule.threshold) {
                    DfmViolation v;
                    v.rule_id = 3;
                    v.rule_name = rule.name;
                    v.x = copper_pads[i].first;
                    v.y = copper_pads[i].second;
                    v.object_type = "pad";
                    v.measured_value = bridge;
                    v.threshold_value = rule.threshold;
                    v.severity = rule.severity;
                    v.description = "Solder mask bridge " + std::to_string(bridge) +
                                   " mm below required " + std::to_string(rule.threshold) + " mm";
                    result.push_back(v);
                }
            }
        }
    }
    return result;
}

std::vector<DfmViolation> DfmEngine::checkSilkscreen() {
    std::vector<DfmViolation> result;
    for (const auto& rule : rules_) {
        if (rule.type != DfmRuleType::MinSilkscreenWidth || !rule.enabled) continue;

        for (const auto& segment : copper_data_.trace_segments) {
            if (segment.width > 0 && segment.width < rule.threshold) {
                DfmViolation v;
                v.rule_id = 4;
                v.rule_name = rule.name;
                v.x = segment.x1;
                v.y = segment.y1;
                v.object_type = "silkscreen";
                v.measured_value = segment.width;
                v.threshold_value = rule.threshold;
                v.severity = rule.severity;
                v.description = "Silkscreen width " + std::to_string(segment.width) +
                               " mm below required " + std::to_string(rule.threshold) + " mm";
                result.push_back(v);
            }
        }
    }
    return result;
}

std::vector<DfmViolation> DfmEngine::checkDrill() {
    std::vector<DfmViolation> result;
    for (const auto& rule : rules_) {
        if (rule.type != DfmRuleType::DrillDiameter || !rule.enabled) continue;

        for (size_t i = 0; i < copper_data_.drill_diameters.size(); ++i) {
            double drill_dia = copper_data_.drill_diameters[i];
            if (drill_dia < rule.threshold) {
                auto pos = copper_data_.drills[i];
                DfmViolation v;
                v.rule_id = 5;
                v.rule_name = rule.name;
                v.x = pos.first;
                v.y = pos.second;
                v.object_type = "drill";
                v.measured_value = drill_dia;
                v.threshold_value = rule.threshold;
                v.severity = rule.severity;
                v.description = "Drill diameter " + std::to_string(drill_dia) +
                               " mm below required " + std::to_string(rule.threshold) + " mm";
                result.push_back(v);
            }
        }
    }
    return result;
}

void DfmEngine::setRule(const DfmRule& rule) {
    for (size_t i = 0; i < rules_.size(); ++i) {
        if (rules_[i].type == rule.type) {
            rules_[i] = rule;
            return;
        }
    }
    rules_.push_back(rule);
}

void DfmEngine::setRuleEnabled(DfmRuleType type, bool enabled) {
    for (auto& rule : rules_) {
        if (rule.type == type) {
            rule.enabled = enabled;
            return;
        }
    }
}

DfmEngine::Statistics DfmEngine::getStatistics() const {
    Statistics stats;
    stats.total_violations = violations_.size();
    for (const auto& v : violations_) {
        if (v.severity >= 8) ++stats.critical;
        else if (v.severity >= 5) ++stats.major;
        else ++stats.minor;
    }
    stats.pass_rate = violations_.empty() ? 100.0 :
                      100.0 * (stats.total_violations == 0 ? 1.0 :
                              1.0 - static_cast<double>(stats.critical) / stats.total_violations);
    return stats;
}

std::string DfmEngine::generateReport() const {
    std::ostringstream ss;
    ss << "========================================\n";
    ss << "         DFM 检查报告\n";
    ss << "========================================\n\n";

    auto stats = getStatistics();
    ss << "总违规数: " << stats.total_violations << "\n";
    ss << "  - 严重: " << stats.critical << "\n";
    ss << "  - 主要: " << stats.major << "\n";
    ss << "  - 次要: " << stats.minor << "\n";
    ss << "通过率: " << stats.pass_rate << "%\n\n";

    if (!violations_.empty()) {
        ss << "违规详情:\n";
        ss << "----------------------------------------\n";
        for (const auto& v : violations_) {
            ss << "[" << v.rule_name << "] ";
            ss << v.description << "\n";
            ss << "  位置: (" << v.x << ", " << v.y << ")\n";
            ss << "  类型: " << v.object_type << "\n";
            ss << "  严重程度: " << v.severity << "/10\n\n";
        }
    } else {
        ss << "恭喜！未检测到DFM违规项。\n";
    }

    ss << "========================================\n";
    return ss.str();
}

bool DfmEngine::exportReport(const std::string& filepath) const {
    std::ofstream file(filepath);
    if (!file.is_open()) return false;
    file << generateReport();
    return true;
}

std::string DfmViolation::location() const {
    return "(" + std::to_string(x) + ", " + std::to_string(y) + ")";
}

std::vector<DfmViolation> DfmEngine::checkViaSpacing() {
    std::vector<DfmViolation> result;
    for (const auto& rule : rules_) {
        if (rule.type != DfmRuleType::ViaSpacing || !rule.enabled) continue;

        const auto& vias = copper_data_.vias;
        for (size_t i = 0; i < vias.size(); ++i) {
            for (size_t j = i + 1; j < vias.size(); ++j) {
                double dx = std::get<0>(vias[i]) - std::get<0>(vias[j]);
                double dy = std::get<1>(vias[i]) - std::get<1>(vias[j]);
                double dist = std::sqrt(dx * dx + dy * dy);

                if (dist > 0 && dist < rule.threshold) {
                    DfmViolation v;
                    v.rule_id = 13;
                    v.rule_name = rule.name;
                    v.x = std::get<0>(vias[i]);
                    v.y = std::get<1>(vias[i]);
                    v.object_type = "via";
                    v.measured_value = dist;
                    v.threshold_value = rule.threshold;
                    v.severity = rule.severity;
                    v.description = "过孔间距 " + std::to_string(dist) +
                                   " mm 小于要求的 " + std::to_string(rule.threshold) + " mm";
                    result.push_back(v);
                }
            }
        }
    }
    return result;
}

std::vector<DfmViolation> DfmEngine::checkTraceAngle() {
    std::vector<DfmViolation> result;
    for (const auto& rule : rules_) {
        if (rule.type != DfmRuleType::TraceAngle || !rule.enabled) continue;

        for (const auto& seg : copper_data_.trace_segments) {
            double dx = seg.x2 - seg.x1;
            double dy = seg.y2 - seg.y1;
            if (std::abs(dx) < 0.001 && std::abs(dy) < 0.001) continue;

            double angle = std::atan2(std::abs(dy), std::abs(dx)) * 180.0 / 3.14159265358979323846;

            bool valid_angle = false;
            if (std::abs(angle) < 1.0 || std::abs(angle - 90.0) < 1.0 || std::abs(angle - 45.0) < 1.0) {
                valid_angle = true;
            }

            if (!valid_angle) {
                DfmViolation v;
                v.rule_id = 14;
                v.rule_name = rule.name;
                v.x = seg.x1;
                v.y = seg.y1;
                v.object_type = "track";
                v.measured_value = angle;
                v.threshold_value = 0.0;
                v.severity = rule.severity;
                v.description = "走线角度 " + std::to_string(angle) +
                               " 度不是标准角度(0/45/90度)";
                result.push_back(v);
            }
        }
    }
    return result;
}

std::vector<DfmViolation> DfmEngine::checkSolderPadMismatch() {
    std::vector<DfmViolation> result;
    for (const auto& rule : rules_) {
        if (rule.type != DfmRuleType::SolderPadMismatch || !rule.enabled) continue;

        const auto& copper_pads = copper_data_.pads;
        const auto& mask_pads = mask_data_.pads;

        for (size_t i = 0; i < copper_pads.size() && i < mask_pads.size(); ++i) {
            double copper_dia = copper_data_.pad_diameters[i];
            double mask_dia = mask_data_.pad_diameters[i];

            double mismatch = std::abs(copper_dia - mask_dia);

            if (mismatch > 0.1) {
                DfmViolation v;
                v.rule_id = 15;
                v.rule_name = rule.name;
                v.x = copper_pads[i].first;
                v.y = copper_pads[i].second;
                v.object_type = "pad";
                v.measured_value = mismatch;
                v.threshold_value = 0.1;
                v.severity = rule.severity;
                v.description = "阻焊与焊盘直径差异 " + std::to_string(mismatch) +
                               " mm，差异过大可能导致焊接问题";
                result.push_back(v);
            }
        }
    }
    return result;
}

std::vector<DfmViolation> DfmEngine::checkThermalPad() {
    std::vector<DfmViolation> result;
    for (const auto& rule : rules_) {
        if (rule.type != DfmRuleType::ThermalPad || !rule.enabled) continue;

        for (const auto& pad : copper_data_.pads) {
            double dist_to_trace = 1e9;

            for (const auto& seg : copper_data_.trace_segments) {
                double dx = pad.first - seg.x1;
                double dy = pad.second - seg.y1;
                double dist = std::sqrt(dx * dx + dy * dy);
                if (dist < dist_to_trace) dist_to_trace = dist;
            }

            if (dist_to_trace > 0.5 && dist_to_trace < 2.0) {
                DfmViolation v;
                v.rule_id = 16;
                v.rule_name = rule.name;
                v.x = pad.first;
                v.y = pad.second;
                v.object_type = "thermal_pad";
                v.measured_value = dist_to_trace;
                v.threshold_value = 0.0;
                v.severity = rule.severity;
                v.description = "可能的thermal relief焊盘连接距离: " +
                               std::to_string(dist_to_trace) + " mm";
                result.push_back(v);
            }
        }
    }
    return result;
}

std::vector<DfmViolation> DfmEngine::checkTestPointSpacing() {
    std::vector<DfmViolation> result;
    for (const auto& rule : rules_) {
        if (rule.type != DfmRuleType::TestPointSpacing || !rule.enabled) continue;

        const auto& pads = copper_data_.pads;
        for (size_t i = 0; i < pads.size(); ++i) {
            for (size_t j = i + 1; j < pads.size(); ++j) {
                double dx = pads[i].first - pads[j].first;
                double dy = pads[i].second - pads[j].second;
                double dist = std::sqrt(dx * dx + dy * dy);

                if (dist > 0 && dist < rule.threshold) {
                    DfmViolation v;
                    v.rule_id = 17;
                    v.rule_name = rule.name;
                    v.x = pads[i].first;
                    v.y = pads[i].second;
                    v.object_type = "test_point";
                    v.measured_value = dist;
                    v.threshold_value = rule.threshold;
                    v.severity = rule.severity;
                    v.description = "测试点间距 " + std::to_string(dist) +
                                   " mm 小于要求的 " + std::to_string(rule.threshold) + " mm";
                    result.push_back(v);
                }
            }
        }
    }
    return result;
}

std::vector<DfmViolation> DfmEngine::checkComponentClearance() {
    std::vector<DfmViolation> result;
    for (const auto& rule : rules_) {
        if (rule.type != DfmRuleType::ComponentClearance || !rule.enabled) continue;

        const auto& pads = copper_data_.pads;
        for (size_t i = 0; i < pads.size(); ++i) {
            for (size_t j = i + 1; j < pads.size(); ++j) {
                double dx = pads[i].first - pads[j].first;
                double dy = pads[i].second - pads[j].second;
                double dist = std::sqrt(dx * dx + dy * dy);

                if (dist > 0 && dist < rule.threshold) {
                    DfmViolation v;
                    v.rule_id = 18;
                    v.rule_name = rule.name;
                    v.x = pads[i].first;
                    v.y = pads[i].second;
                    v.object_type = "component";
                    v.measured_value = dist;
                    v.threshold_value = rule.threshold;
                    v.severity = rule.severity;
                    v.description = "器件间距 " + std::to_string(dist) +
                                   " mm 小于最小要求的 " + std::to_string(rule.threshold) + " mm";
                    result.push_back(v);
                }
            }
        }
    }
    return result;
}

std::vector<DfmViolation> DfmEngine::checkPinCountMismatch() {
    std::vector<DfmViolation> result;
    for (const auto& rule : rules_) {
        if (rule.type != DfmRuleType::PinCountMismatch || !rule.enabled) continue;

        const size_t pad_count = copper_data_.pads.size();

        if (pad_count < 2 || pad_count > 200) {
            DfmViolation v;
            v.rule_id = 19;
            v.rule_name = rule.name;
            v.x = 0;
            v.y = 0;
            v.object_type = "package";
            v.measured_value = pad_count;
            v.threshold_value = 0;
            v.severity = rule.severity;
            v.description = "焊盘数量 " + std::to_string(pad_count) +
                           " 异常，可能存在封装不匹配问题";
            result.push_back(v);
        }
    }
    return result;
}

std::vector<DfmViolation> DfmEngine::checkTrackLengthMismatch() {
    std::vector<DfmViolation> result;
    for (const auto& rule : rules_) {
        if (rule.type != DfmRuleType::TrackLengthMismatch || !rule.enabled) continue;

        for (size_t i = 0; i + 1 < copper_data_.trace_segments.size(); ++i) {
            const auto& seg1 = copper_data_.trace_segments[i];
            const auto& seg2 = copper_data_.trace_segments[i + 1];

            double len1 = std::sqrt((seg1.x2 - seg1.x1) * (seg1.x2 - seg1.x1) +
                                    (seg1.y2 - seg1.y1) * (seg1.y2 - seg1.y1));
            double len2 = std::sqrt((seg2.x2 - seg2.x1) * (seg2.x2 - seg2.x1) +
                                    (seg2.y2 - seg2.y1) * (seg2.y2 - seg2.y1));

            double mismatch = std::abs(len1 - len2);

            if (mismatch > rule.threshold && len1 > 1.0 && len2 > 1.0) {
                DfmViolation v;
                v.rule_id = 20;
                v.rule_name = rule.name;
                v.x = seg1.x1;
                v.y = seg1.y1;
                v.object_type = "differential_pair";
                v.measured_value = mismatch;
                v.threshold_value = rule.threshold;
                v.severity = rule.severity;
                v.description = "差分对长度差异 " + std::to_string(mismatch) +
                               " mm，超过允许值 " + std::to_string(rule.threshold) + " mm";
                result.push_back(v);
            }
        }
    }
    return result;
}

std::vector<DfmViolation> DfmEngine::checkMissingTeardrop() {
    std::vector<DfmViolation> result;
    for (const auto& rule : rules_) {
        if (rule.type != DfmRuleType::MissingTeardrop || !rule.enabled) continue;

        for (const auto& pad : copper_data_.pads) {
            bool has_teardrop = false;

            for (const auto& seg : copper_data_.trace_segments) {
                double dx1 = pad.first - seg.x1;
                double dy1 = pad.second - seg.y1;
                double dx2 = pad.first - seg.x2;
                double dy2 = pad.second - seg.y2;

                if ((std::sqrt(dx1 * dx1 + dy1 * dy1) < 0.5 &&
                     std::sqrt(dx2 * dx2 + dy2 * dy2) < 0.5) ||
                    (std::sqrt(dx1 * dx1 + dy1 * dy1) < 0.5 &&
                     std::sqrt(dx2 * dx2 + dy2 * dy2) < 0.5)) {
                    has_teardrop = true;
                    break;
                }
            }

            if (!has_teardrop && copper_data_.pad_diameters.size() > 0) {
                for (double dia : copper_data_.pad_diameters) {
                    if (dia > 1.0) {
                        DfmViolation v;
                        v.rule_id = 21;
                        v.rule_name = rule.name;
                        v.x = pad.first;
                        v.y = pad.second;
                        v.object_type = "pad";
                        v.measured_value = 0.0;
                        v.threshold_value = 0.0;
                        v.severity = rule.severity;
                        v.description = "大焊盘缺少泪滴连接，可能导致应力集中";
                        result.push_back(v);
                        break;
                    }
                }
            }
        }
    }
    return result;
}

}  // namespace pcb
