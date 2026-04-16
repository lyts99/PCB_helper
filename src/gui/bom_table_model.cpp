#include "bom_table_model.h"
#include "bom_parser.h"
#include <QDebug>
#include <QStringList>

BomTableModel::BomTableModel(QObject* parent)
    : QAbstractTableModel(parent) {}

BomTableModel::~BomTableModel() = default;

void BomTableModel::setBomData(const QVector<pcb::BomRow>& rows) {
    beginResetModel();
    rows_ = rows;
    selected_.resize(rows.size(), false);
    endResetModel();
}

void BomTableModel::clearData() {
    beginResetModel();
    rows_.clear();
    selected_.clear();
    endResetModel();
}

int BomTableModel::rowCount(const QModelIndex& parent) const {
    if (parent.isValid()) return 0;
    return rows_.size();
}

int BomTableModel::columnCount(const QModelIndex& parent) const {
    if (parent.isValid()) return 0;
    return ColumnCount;
}

QVariant BomTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid()) return QVariant();
    if (index.row() >= rows_.size()) return QVariant();

    const auto& row = rows_[index.row()];

    if (role == Qt::CheckStateRole && index.column() == Checkbox) {
        return selected_[index.row()] ? Qt::Checked : Qt::Unchecked;
    }

    if (role != Qt::DisplayRole && role != Qt::EditRole) return QVariant();

    switch (index.column()) {
    case Designator:    return QString::fromStdString(row.designator);
    case Comment:       return QString::fromStdString(row.comment);
    case Quantity:      return QString::fromStdString(row.quantity);
    case Footprint:     return QString::fromStdString(row.footprint);
    case MPN:          return QString::fromStdString(row.mpn);
    case SPN:          return QString::fromStdString(row.spn);
    case Manufacturer:  return QString::fromStdString(row.manufacturer);
    case Supplier:      return QString::fromStdString(row.supplier);
    default:           return QVariant();
    }
}

QVariant BomTableModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (role != Qt::DisplayRole) return QVariant();

    static const QStringList headers = {
        "选择", "位号", "描述", "数量", "封装", "厂商编号", "供应商编号", "厂商", "供应商"
    };

    if (orientation == Qt::Horizontal && section < headers.size()) {
        return headers[section];
    }
    return QVariant();
}

Qt::ItemFlags BomTableModel::flags(const QModelIndex& index) const {
    if (!index.isValid()) return Qt::NoItemFlags;

    Qt::ItemFlags flags = Qt::ItemIsEnabled | Qt::ItemIsSelectable;
    if (index.column() == Checkbox) {
        flags |= Qt::ItemIsUserCheckable;
    }
    return flags;
}

bool BomTableModel::setData(const QModelIndex& index, const QVariant& value, int role) {
    if (!index.isValid()) return false;

    if (role == Qt::CheckStateRole && index.column() == Checkbox) {
        selected_[index.row()] = (value.toInt() == Qt::Checked);
        emit dataChanged(index, index, {role});
        return true;
    }
    return false;
}

void BomTableModel::selectAll() {
    beginResetModel();
    selected_.fill(true);
    endResetModel();
}

void BomTableModel::deselectAll() {
    beginResetModel();
    selected_.fill(false);
    endResetModel();
}

void BomTableModel::invertSelection() {
    beginResetModel();
    for (auto& s : selected_) s = !s;
    endResetModel();
}

QVector<size_t> BomTableModel::getSelectedRows() const {
    QVector<size_t> result;
    for (int i = 0; i < selected_.size(); ++i) {
        if (selected_[i]) result.push_back(static_cast<size_t>(i));
    }
    return result;
}

int BomTableModel::totalParts() const {
    int total = 0;
    for (const auto& row : rows_) {
        bool ok;
        int qty = QString::fromStdString(row.quantity).toInt(&ok);
        total += ok ? qty : 1;
    }
    return total;
}

int BomTableModel::uniqueParts() const {
    QStringList unique;
    for (const auto& row : rows_) {
        QString key = QString::fromStdString(row.comment);
        if (!unique.contains(key)) unique.append(key);
    }
    return unique.size();
}
