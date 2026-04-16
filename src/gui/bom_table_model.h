#ifndef BOM_TABLE_MODEL_H
#define BOM_TABLE_MODEL_H

#include <QAbstractTableModel>
#include <QVector>
#include <QStringList>

// 前向声明，避免跨模块依赖
namespace pcb {
    struct BomRow;
}

class BomTableModel : public QAbstractTableModel {
    Q_OBJECT

public:
    enum ColumnRole {
        Checkbox = 0,
        Designator = 1,
        Comment = 2,
        Quantity = 3,
        Footprint = 4,
        MPN = 5,
        SPN = 6,
        Manufacturer = 7,
        Supplier = 8,
        ColumnCount = 9
    };

    explicit BomTableModel(QObject* parent = nullptr);
    ~BomTableModel();

    void setBomData(const QVector<pcb::BomRow>& rows);
    void clearData();

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                       int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex& index) const override;
    bool setData(const QModelIndex& index, const QVariant& value,
                int role = Qt::EditRole) override;

    // 批量操作
    void selectAll();
    void deselectAll();
    void invertSelection();
    QVector<size_t> getSelectedRows() const;

    // 统计
    int totalParts() const;
    int uniqueParts() const;

private:
    QVector<pcb::BomRow> rows_;
    QVector<bool> selected_;
};

#endif  // BOM_TABLE_MODEL_H
