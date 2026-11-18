#ifndef CELL_ITEMS_H
#define CELL_ITEMS_H

#include <cstdint>
#include <optional>
#include <vector>

class QGraphicsItem;

struct GridCell {
    int row;
    int col;
};

class CellItems {
public:
    CellItems(uint16_t rows, uint16_t cols);

    void set(int row, int col, QGraphicsItem* item);
    void clear(int row, int col);
    void clear_all();
    void resize(uint16_t rows, uint16_t cols);
    std::optional<GridCell> cell_of(const QGraphicsItem* item) const;

private:
    uint16_t grid_rows;
    uint16_t grid_cols;
    std::vector<QGraphicsItem*> items;

    QGraphicsItem*& item_at(int row, int col);
};

#endif  // CELL_ITEMS_H
