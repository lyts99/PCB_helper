#define _USE_MATH_DEFINES
#include "gerber_parser.h"
#include <fstream>
#include <sstream>
#include <cmath>
#include <algorithm>
#include <regex>
#include <cctype>
#include <limits>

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

static double parseNumber(const std::string& s, double scale = 1.0) {
    if (s.empty()) return 0.0;
    std::string str = s;
    std::replace(str.begin(), str.end(), ',', '.');
    try {
        return std::stod(str) * scale;
    } catch (...) {
        return 0.0;
    }
}

GerberParser::GerberParser(const std::string& filepath)
    : filepath_(filepath)
    , unit_inch_(false)
    , current_x_(0.0)
    , current_y_(0.0)
    , offset_x_(0.0)
    , offset_y_(0.0)
    , scale_(1.0)
    , mirror_x_(false)
    , mirror_y_(false)
    , polar_mode_(false)
    , polar_ccw_(true)
    , g74_arc_single_(true)
    , g90_absolute_(false)
    , format_x_int_(3)
    , format_x_dec_(6)
    , format_y_int_(3)
    , format_y_dec_(6)
    , current_aperture_(-1)
{}

GerberParser::~GerberParser() = default;

bool GerberParser::parse() {
    std::ifstream file(filepath_);
    if (!file.is_open()) {
        result_.error_message = "Cannot open file: " + filepath_;
        return false;
    }

    result_.filepath = filepath_;
    std::string line;
    while (std::getline(file, line)) {
        if (!parseLine(trim(line))) {
            return false;
        }
    }

    result_.parsed = true;
    computeBoundingBox();
    return true;
}

void GerberParser::computeBoundingBox() {
    if (result_.lines.empty()) return;

    result_.min_x = result_.max_x = result_.lines[0].x;
    result_.min_y = result_.max_y = result_.lines[0].y;

    for (const auto& ln : result_.lines) {
        result_.min_x = std::min(result_.min_x, std::min(ln.x, ln.end_x));
        result_.max_x = std::max(result_.max_x, std::max(ln.x, ln.end_x));
        result_.min_y = std::min(result_.min_y, std::min(ln.y, ln.end_y));
        result_.max_y = std::max(result_.max_y, std::max(ln.y, ln.end_y));
    }

    result_.board_width = result_.max_x - result_.min_x;
    result_.board_height = result_.max_y - result_.min_y;
}

bool GerberParser::parseLine(const std::string& line) {
    if (line.empty() || line[0] == '#') return true;

    char cmd = line[0];

    switch (cmd) {
    case 'G': {
        int code = std::stoi(line.substr(1, 2));
        switch (code) {
        case 0:
            if (current_aperture_ >= 0 && !apertures_.empty()) {
                GerberLine gl;
                gl.type = GerberLine::Type::Flash;
                gl.x = current_x_;
                gl.y = current_y_;
                gl.aperture = apertures_.back().param1;
                result_.lines.push_back(gl);
                updateBoundingBox(current_x_, current_y_);
            }
            break;
        case 1:
        case 2:
            break;
        case 4:
        case 70: case 71: case 72: case 73:
            break;
        case 74:
            g74_arc_single_ = true;
            break;
        case 75:
            g74_arc_single_ = false;
            break;
        case 90:
            g90_absolute_ = true;
            break;
        case 91:
            g90_absolute_ = false;
            break;
        }
        break;
    }

    case 'D': {
        int code = std::stoi(line.substr(1));
        if (code == 1 || code == 2) {
        } else if (code == 3) {
            if (current_aperture_ >= 0 && !apertures_.empty()) {
                GerberLine gl;
                gl.type = GerberLine::Type::Flash;
                gl.x = current_x_;
                gl.y = current_y_;
                gl.aperture = apertures_[current_aperture_].param1;
                result_.lines.push_back(gl);
            }
        } else if (code >= 10 && code <= 199) {
            int aperture_idx = code - 10;
            if (aperture_idx >= 0 && aperture_idx < static_cast<int>(apertures_.size())) {
                current_aperture_ = aperture_idx;
            }
        }
        break;
    }

    case 'M': {
        std::string rest = line.substr(2);
        if (rest == "0" || rest == "00") {
        } else if (rest == "2" || rest == "02") {
        }
        break;
    }

    case 'X': {
        std::regex coord_regex(R"(X([+-]?\d+)Y([+-]?\d+)(D\d+)?)");
        std::string str = line;

        double prev_x = current_x_;
        double prev_y = current_y_;
        double new_x = prev_x;
        double new_y = prev_y;
        int operation = 0;

        for (std::sregex_iterator it(str.begin(), str.end(), coord_regex), end; it != end; ++it) {
            const std::smatch& m = *it;
            double coord_scale = 1.0 / std::pow(10.0, format_x_dec_);
            if (m[1].matched) new_x = parseNumber(m[1].str(), coord_scale);
            if (m[2].matched) new_y = parseNumber(m[2].str(), coord_scale);
            if (m[3].matched) {
                std::string d = m[3].str();
                if (d == "D01") operation = 1;
                else if (d == "D02") operation = 2;
                else if (d == "D03") operation = 3;
            }
        }

        if (g90_absolute_) {
            current_x_ = new_x;
            current_y_ = new_y;
        } else {
            current_x_ += new_x;
            current_y_ += new_y;
        }

        double aperture_dia = 0.0;
        if (current_aperture_ >= 0 && current_aperture_ < static_cast<int>(apertures_.size())) {
            aperture_dia = apertures_[current_aperture_].param1;
        }

        if (operation == 1) {
            GerberLine gl;
            gl.type = GerberLine::Type::Line;
            gl.x = prev_x;
            gl.y = prev_y;
            gl.end_x = current_x_;
            gl.end_y = current_y_;
            gl.aperture = aperture_dia;
            result_.lines.push_back(gl);
            updateBoundingBox(prev_x, prev_y);
            updateBoundingBox(current_x_, current_y_);
        } else if (operation == 2) {
            updateBoundingBox(current_x_, current_y_);
        } else if (operation == 3) {
            GerberLine gl;
            gl.type = GerberLine::Type::Flash;
            gl.x = current_x_;
            gl.y = current_y_;
            gl.aperture = aperture_dia;
            result_.lines.push_back(gl);
            updateBoundingBox(current_x_, current_y_);
        }
        break;
    }

    case 'Y': {
        std::string str = line.substr(1);
        size_t dpos = str.find('D');
        if (dpos != std::string::npos) {
            double val = parseNumber(str.substr(0, dpos));
            if (g90_absolute_) current_y_ = val;
            else current_y_ += val;
        }
        break;
    }

    case 'A': {
        std::string str = line.substr(2);
        Aperture ap;
        ap.id = static_cast<int>(apertures_.size()) + 1;

        if (str.find("C,") == 0) {
            ap.shape = Aperture::Shape::Circle;
            ap.param1 = parseNumber(str.substr(2));
            ap.param2 = 0;
        } else if (str.find("R,") == 0) {
            ap.shape = Aperture::Shape::Rectangle;
            auto parts = split(str.substr(2), ',');
            if (parts.size() >= 2) {
                ap.param1 = parseNumber(parts[0]);
                ap.param2 = parseNumber(parts[1]);
            }
        } else if (str.find("O,") == 0) {
            ap.shape = Aperture::Shape::Obround;
            auto parts = split(str.substr(2), ',');
            if (parts.size() >= 2) {
                ap.param1 = parseNumber(parts[0]);
                ap.param2 = parseNumber(parts[1]);
            }
        } else if (str.find("P,") == 0) {
            ap.shape = Aperture::Shape::Polygon;
            auto parts = split(str.substr(2), ',');
            if (!parts.empty()) ap.param1 = parseNumber(parts[0]);
            if (parts.size() >= 2) ap.param2 = parseNumber(parts[1]);
        }

        apertures_.push_back(ap);
        break;
    }

    case '%': {
        if (line.size() < 4) break;

        std::string str = line.substr(1, line.size() - 2);

        if (str.find("FSLAX") == 0) {
            int x_pos = str.find('X');
            int y_pos = str.find('Y');
            if (x_pos != std::string::npos && y_pos != std::string::npos) {
                std::string x_fmt = str.substr(x_pos + 1, y_pos - x_pos - 1);
                std::string y_fmt = str.substr(y_pos + 1);
                if (y_fmt.find('*') != std::string::npos)
                    y_fmt = y_fmt.substr(0, y_fmt.find('*'));

                try {
                    format_x_int_ = std::stoi(x_fmt.substr(0, 1));
                    format_x_dec_ = std::stoi(x_fmt.substr(1, 1));
                    format_y_int_ = std::stoi(y_fmt.substr(0, 1));
                    format_y_dec_ = std::stoi(y_fmt.substr(1, 1));
                } catch (...) {}
            }
        } else if (str.find("MOIN") != std::string::npos) {
            unit_inch_ = true;
        } else if (str.find("MOMM") != std::string::npos) {
            unit_inch_ = false;
        }
        break;
    }

    default:
        break;
    }

    return true;
}

void GerberParser::updateBoundingBox(double x, double y) {
    if (result_.lines.empty()) {
        result_.min_x = result_.max_x = x;
        result_.min_y = result_.max_y = y;
    } else {
        result_.min_x = std::min(result_.min_x, x);
        result_.max_x = std::max(result_.max_x, x);
        result_.min_y = std::min(result_.min_y, y);
        result_.max_y = std::max(result_.max_y, y);
    }
}

double GerberParser::toGlobalX(double x) const {
    double val = (mirror_x_ ? -x : x) + offset_x_;
    return val * scale_;
}

double GerberParser::toGlobalY(double y) const {
    double val = (mirror_y_ ? -y : y) + offset_y_;
    return val * scale_;
}

void GerberParser::setOffset(double x, double y) {
    offset_x_ = x;
    offset_y_ = y;
}

void GerberParser::setScale(double s) {
    scale_ = s;
}

void GerberParser::setMirror(bool mx, bool my) {
    mirror_x_ = mx;
    mirror_y_ = my;
}

void GerberParser::setPolarMode(bool on, bool ccw) {
    polar_mode_ = on;
    polar_ccw_ = ccw;
}

std::vector<GerberLine> GerberParser::interpolateArc(double cx, double cy, double start_angle,
                                                     double end_angle, double radius, double aperture) {
    std::vector<GerberLine> segments;
    const int num_segments = static_cast<int>(std::abs(end_angle - start_angle) / 15.0) + 1;
    double prev_x = cx + radius * std::cos(start_angle * M_PI / 180.0);
    double prev_y = cy + radius * std::sin(start_angle * M_PI / 180.0);

    for (int i = 1; i <= num_segments; ++i) {
        double angle = start_angle + (end_angle - start_angle) * i / num_segments;
        double curr_x = cx + radius * std::cos(angle * M_PI / 180.0);
        double curr_y = cy + radius * std::sin(angle * M_PI / 180.0);

        GerberLine gl;
        gl.type = GerberLine::Type::Arc;
        gl.x = prev_x;
        gl.y = prev_y;
        gl.end_x = curr_x;
        gl.end_y = curr_y;
        gl.aperture = aperture;
        segments.push_back(gl);

        prev_x = curr_x;
        prev_y = curr_y;
    }
    return segments;
}

double GerberLine::startAngle() const { return 0.0; }
double GerberLine::endAngle() const { return 0.0; }
double GerberLine::radius() const { return std::sqrt(i * i + j * j); }

}  // namespace pcb
