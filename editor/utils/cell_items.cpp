#include "utils/cell_items.h"

#include <QGraphicsItem>
#include <algorithm>
#include <iterator>
#include <utility>

CellItems::CellItems(uint16_t rows, uint16_t cols):
        grid_rows(rows), grid_cols(cols), items(std::size_t(rows) * cols, nullptr) {}

void CellItems::set(int row, int col, QGraphicsItem* item) {
    QGraphicsItem*& cell = item_at(row, col);
    delete cell;
    cell = item;
}

void CellItems::clear(int row, int col) { set(row, col, nullptr); }

void CellItems::clear_all() {
    for (QGraphicsItem*& item: items) {
        delete item;
        item = nullptr;
    }
}

void CellItems::resize(uint16_t rows, uint16_t cols) {
    std::vector<QGraphicsItem*> resized(std::size_t(rows) * cols, nullptr);

    for (int row = 0; row < grid_rows; ++row) {
        for (int col = 0; col < grid_cols; ++col) {
            QGraphicsItem* item = item_at(row, col);
            if (row < rows && col < cols) {
                resized[row * cols + col] = item;
            } else {
                delete item;
            }
        }
    }

    items = std::move(resized);
    grid_rows = rows;
    grid_cols = cols;
}

std::optional<GridCell> CellItems::cell_of(const QGraphicsItem* item) const {
    if (!item) {
        return std::nullopt;
    }

    const auto it = std::find(items.begin(), items.end(), item);
    if (it == items.end()) {
        return std::nullopt;
    }

    const int index = int(std::distance(items.begin(), it));
    return GridCell{index / grid_cols, index % grid_cols};
}

QGraphicsItem*& CellItems::item_at(int row, int col) { return items[row * grid_cols + col]; }
