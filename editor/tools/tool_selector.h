#ifndef TOOL_SELECTOR_H
#define TOOL_SELECTOR_H

#include <Qt>
#include <map>
#include <memory>
#include <optional>

#include "tools/paint_tool.h"

// Dueño de las herramientas de pintura: activa una por vez y le reenvía los eventos de la escena
class ToolSelector {
public:
    void add(int id, std::unique_ptr<PaintTool> tool);
    // Activa la herramienta si la activa acepta desactivarse; si no, sigue la anterior
    void select(int id);
    // Precondición: ya se seleccionó alguna herramienta
    int active_id() const;

    void press(int row, int col, Qt::MouseButton button);
    void move(int row, int col, Qt::MouseButtons buttons);
    void release(Qt::MouseButton button);

private:
    std::map<int, std::unique_ptr<PaintTool>> tools;
    std::optional<int> active;

    PaintTool& active_tool();
};

#endif  // TOOL_SELECTOR_H
