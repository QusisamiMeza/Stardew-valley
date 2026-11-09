#ifndef MAP_PAINTER_H
#define MAP_PAINTER_H

class MapPainter {
public:
    virtual void paint_cell(int row, int col) = 0;
    virtual void erase_cell(int row, int col) = 0;
    virtual void clear_cell(int row, int col) = 0;

    virtual ~MapPainter() = default;
};

#endif  // MAP_PAINTER_H
