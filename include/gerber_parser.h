#pragma once
#include <string>
#include <vector>
#include <memory>
#include <optional>

namespace pcb {

// Gerber光绘文件基本图元
struct GerberLine {
    enum class Type { Move, Line, Arc, Flash, Unknown } type;
    double x = 0.0, y = 0.0;
    double end_x = 0.0, end_y = 0.0;  // 直线/圆弧终点
    double i = 0.0, j = 0.0;          // 圆弧参数
    double aperture = 0.0;            // 光圈直径
    bool d02_flash = false;            // 闪光操作

    double startAngle() const;
    double endAngle() const;
    double radius() const;
};

// PCB层信息
struct LayerInfo {
    std::string name;
    std::string type;      // copper, soldermask, silkscreen, drill
    double offset_x = 0.0, offset_y = 0.0;
    bool mirrored = false;
};

// Gerber文件解析结果
struct GerberFile {
    std::string filepath;
    std::vector<GerberLine> lines;
    LayerInfo layer;
    double board_width = 0.0, board_height = 0.0;
    double min_x = 0.0, min_y = 0.0, max_x = 0.0, max_y = 0.0;
    bool parsed = false;
    std::string error_message;
};

// Gerber解析器
class GerberParser {
public:
    explicit GerberParser(const std::string& filepath);
    ~GerberParser();

    bool parse();
    GerberFile getResult() const { return result_; }
    const std::vector<GerberLine>& getLines() const { return result_.lines; }
    double getBoardWidth() const { return result_.board_width; }
    double getBoardHeight() const { return result_.board_height; }
    std::string getError() const { return result_.error_message; }

    // 坐标转换（将当前坐标转换为全局坐标）
    double toGlobalX(double x) const;
    double toGlobalY(double y) const;

private:
    bool parseLine(const std::string& line);
    void updateBoundingBox(double x, double y);
    void computeBoundingBox();

    void setOffset(double x, double y);
    void setScale(double s);
    void setMirror(bool mx, bool my);
    void setPolarMode(bool on, bool ccw = true);

    std::vector<GerberLine> interpolateArc(double cx, double cy, double start_angle,
                                           double end_angle, double radius, double aperture);

    std::string filepath_;
    GerberFile result_;

    // 解析状态机
    double current_x_ = 0.0, current_y_ = 0.0;
    double offset_x_ = 0.0, offset_y_ = 0.0;
    double scale_ = 1.0;
    bool mirror_x_ = false, mirror_y_ = false;
    bool polar_mode_ = false, polar_ccw_ = true;

    // 光圈表
    struct Aperture {
        int id;
        enum class Shape { Circle, Rectangle, Obround, Polygon } shape;
        double param1, param2;  // 形状参数
        double rotation = 0.0;
    };
    std::vector<Aperture> apertures_;
    int current_aperture_ = -1;

    // G-code状态
    bool g74_arc_single_ = true;  // G74: 单象限弧, G75: 多象限弧
    bool g90_absolute_ = false;       // G90: 绝对坐标, G91: 增量坐标
    int format_x_int_ = 3, format_x_dec_ = 6;
    int format_y_int_ = 3, format_y_dec_ = 6;
    bool unit_inch_ = false;  // MOIN=英寸, MOMM=毫米
};

}  // namespace pcb
