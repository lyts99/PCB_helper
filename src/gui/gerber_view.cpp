#include "gerber_view.h"
#include <gerber_parser.h>
#include <QPainterPath>
#include <QWheelEvent>
#include <QScrollBar>
#include <QDebug>

GerberView::GerberView(QWidget* parent)
    : QGraphicsView(parent)
    , scene_(new QGraphicsScene(this))
{
    setScene(scene_);
    setRenderHint(QPainter::Antialiasing, true);
    setRenderHint(QPainter::SmoothPixmapTransform, true);
    setDragMode(QGraphicsView::ScrollHandDrag);
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setResizeAnchor(QGraphicsView::AnchorUnderMouse);
    setBackgroundBrush(QBrush(QColor(30, 30, 30)));
    setForegroundBrush(Qt::NoBrush);

    // 默认图层颜色
    layer_colors_ = {
        QColor(255, 100, 100),  // 铜层 - 红色
        QColor(100, 255, 100),  // 绿油层 - 绿色
        QColor(255, 255, 100),  // 丝印层 - 黄色
        QColor(100, 200, 255),  // 焊盘层 - 蓝色
        QColor(200, 200, 200),  // 钻孔层 - 灰色
    };

    setMinimumSize(400, 300);
}

GerberView::~GerberView() = default;

void GerberView::loadGerber(const pcb::GerberFile& gerber) {
    scene_->clear();
    layers_.clear();

    double board_width_mm = gerber.board_width;
    double board_height_mm = gerber.board_height;

    if (board_width_mm < 1.0 || board_height_mm < 1.0) {
        board_width_mm = gerber.max_x - gerber.min_x;
        board_height_mm = gerber.max_y - gerber.min_y;
    }

    if (board_width_mm < 1.0) board_width_mm = 100.0;
    if (board_height_mm < 1.0) board_height_mm = 100.0;

    QRectF bounds(0, 0, board_width_mm, board_height_mm);
    scene_->setSceneRect(bounds);

    QPainterPath board_outline;
    board_outline.addRect(bounds.adjusted(-2, -2, 2, 2));
    QPen outline_pen(Qt::white, 0.5);
    outline_pen.setStyle(Qt::DashLine);
    scene_->addPath(board_outline, outline_pen);

    const double scale = 1.0;

    for (const auto& line : gerber.lines) {
        double x = line.x - gerber.min_x;
        double y = line.y - gerber.min_y;
        double ex = line.end_x - gerber.min_x;
        double ey = line.end_y - gerber.min_y;

        switch (line.type) {
        case pcb::GerberLine::Type::Line: {
            QLineF qline(x * scale, (board_height_mm - y) * scale,
                          ex * scale, (board_height_mm - ey) * scale);
            if (qline.length() > 0.001) {
                QPen pen(QColor(220, 150, 50), 0.3);
                pen.setCapStyle(Qt::RoundCap);
                scene_->addLine(qline, pen);
            }
            break;
        }
        case pcb::GerberLine::Type::Flash: {
            double radius = (line.aperture > 0 ? line.aperture : 0.5) * 0.5 * scale;
            QPointF center(x * scale, (board_height_mm - y) * scale);
            if (radius > 0.01) {
                scene_->addEllipse(center.x() - radius, center.y() - radius,
                                   radius * 2, radius * 2,
                                   QPen(Qt::cyan, 0.2), QBrush(Qt::cyan));
            } else {
                scene_->addEllipse(center.x() - 0.5, center.y() - 0.5, 1, 1,
                                   QPen(Qt::cyan, 0.2), QBrush(Qt::cyan));
            }
            break;
        }
        case pcb::GerberLine::Type::Move: {
            scene_->addEllipse(
                x * scale - 0.3, (board_height_mm - y) * scale - 0.3, 0.6, 0.6,
                QPen(QColor(100, 100, 255), 0.2), QBrush(Qt::NoBrush));
            break;
        }
        case pcb::GerberLine::Type::Arc:
        case pcb::GerberLine::Type::Unknown:
        default:
            break;
        }
    }

    fitInView();
}

void GerberView::clear() {
    scene_->clear();
    layers_.clear();
}

void GerberView::setBackgroundColor(const QColor& color) {
    setBackgroundBrush(QBrush(color));
}

void GerberView::setGridVisible(bool visible) {
    grid_visible_ = visible;
    viewport()->update();
}

void GerberView::setAntiAliasing(bool enabled) {
    anti_aliasing_ = enabled;
    setRenderHint(QPainter::Antialiasing, enabled);
}

void GerberView::wheelEvent(QWheelEvent* event) {
    const double delta = 1.15;
    qreal factor = event->angleDelta().y() > 0 ? delta : 1.0 / delta;

    qreal new_zoom = zoom_factor_ * factor;
    if (new_zoom < 0.01 || new_zoom > 100.0) return;

    scale(factor, factor);
    zoom_factor_ = new_zoom;
    emit zoomChanged(zoom_factor_);
}

void GerberView::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::MiddleButton ||
        (event->button() == Qt::LeftButton && event->modifiers() & Qt::ShiftModifier)) {
        panning_ = true;
        last_mouse_pos_ = event->pos();
        setCursor(Qt::ClosedHandCursor);
        event->accept();
    } else {
        QGraphicsView::mousePressEvent(event);
    }
}

void GerberView::mouseMoveEvent(QMouseEvent* event) {
    if (panning_) {
        QPointF delta = event->pos() - last_mouse_pos_;
        horizontalScrollBar()->setValue(horizontalScrollBar()->value() - delta.x());
        verticalScrollBar()->setValue(verticalScrollBar()->value() - delta.y());
        last_mouse_pos_ = event->pos();
        event->accept();
    } else {
        QGraphicsView::mouseMoveEvent(event);
    }

    // 显示鼠标坐标
    QPointF scene_pos = mapToScene(event->pos());
    emit positionChanged(scene_pos.x(), scene_pos.y());
}

void GerberView::mouseReleaseEvent(QMouseEvent* event) {
    if (panning_) {
        panning_ = false;
        setCursor(Qt::ArrowCursor);
        event->accept();
    } else {
        QGraphicsView::mouseReleaseEvent(event);
    }
}

void GerberView::drawBackground(QPainter* painter, const QRectF& rect) {
    QGraphicsView::drawBackground(painter, rect);

    if (grid_visible_) {
        drawGrid(painter, rect);
    }
}

void GerberView::drawGrid(QPainter* painter, const QRectF& rect) {
    painter->save();
    painter->setPen(QPen(QColor(50, 50, 50), 0.1));

    const double grid_size = 1.0;  // 1mm 网格
    double start_x = std::floor(rect.left() / grid_size) * grid_size;
    double start_y = std::floor(rect.top() / grid_size) * grid_size;

    for (double x = start_x; x < rect.right(); x += grid_size) {
        painter->drawLine(QPointF(x, rect.top()), QPointF(x, rect.bottom()));
    }
    for (double y = start_y; y < rect.bottom(); y += grid_size) {
        painter->drawLine(QPointF(rect.left(), y), QPointF(rect.right(), y));
    }

    painter->restore();
}

void GerberView::zoomIn() {
    scale(1.2, 1.2);
    zoom_factor_ *= 1.2;
    emit zoomChanged(zoom_factor_);
}

void GerberView::zoomOut() {
    scale(1.0 / 1.2, 1.0 / 1.2);
    zoom_factor_ /= 1.2;
    emit zoomChanged(zoom_factor_);
}

void GerberView::fitInView() {
    if (!scene_->sceneRect().isEmpty()) {
        QGraphicsView::fitInView(scene_->sceneRect(), Qt::KeepAspectRatio);
        zoom_factor_ = 1.0;
        emit zoomChanged(zoom_factor_);
    }
}

void GerberView::updateSceneRect() {
    if (!scene_->items().isEmpty()) {
        scene_->setSceneRect(scene_->itemsBoundingRect());
    }
}

QPainterPath GerberView::buildPainterPath(const pcb::GerberFile& gerber) const {
    QPainterPath path;
    // 详细路径构建逻辑
    return path;
}
