#ifndef GERBER_VIEW_H
#define GERBER_VIEW_H

#include <QPainterPath>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QVector>
#include <QPair>
#include <QWidget>

namespace pcb {
    struct GerberLine;
    struct GerberFile;
}

class GerberView : public QGraphicsView {
    Q_OBJECT

public:
    explicit GerberView(QWidget* parent = nullptr);
    ~GerberView();

    void loadGerber(const pcb::GerberFile& gerber);
    void clear();
    void setBackgroundColor(const QColor& color);
    void setGridVisible(bool visible);
    void setAntiAliasing(bool enabled);

    qreal zoomFactor() const { return zoom_factor_; }
    void zoomIn();
    void zoomOut();
    void fitInView();

signals:
    void zoomChanged(qreal factor);
    void positionChanged(double x, double y);

protected:
    void wheelEvent(QWheelEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void drawBackground(QPainter* painter, const QRectF& rect) override;

private:
    void updateSceneRect();
    void drawGrid(QPainter* painter, const QRectF& rect);
    QPainterPath buildPainterPath(const pcb::GerberFile& gerber) const;

    QGraphicsScene* scene_ = nullptr;
    QVector<QPair<QPainterPath, QPen>> layers_;
    QVector<QColor> layer_colors_;
    qreal zoom_factor_ = 1.0;
    bool grid_visible_ = true;
    bool anti_aliasing_ = true;
    QPointF last_mouse_pos_;
    bool panning_ = false;
};

#endif  // GERBER_VIEW_H
