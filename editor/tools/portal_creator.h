#ifndef PORTAL_CREATOR_H
#define PORTAL_CREATOR_H

#include <QString>
#include <cstdint>
#include <optional>

// Operaciones que PortalTool necesita del editor
class PortalCreator {
public:
    virtual uint16_t selected_zone_id() const = 0;
    // Pide al usuario la zona destino. Nada si cancela.
    virtual std::optional<uint16_t> ask_destination_zone() = 0;
    virtual void show_zone(uint16_t zone_id) = 0;

    virtual bool is_walkable(int row, int col) const = 0;
    virtual bool is_object_base(int row, int col) const = 0;
    virtual bool has_portal(int row, int col) const = 0;
    // Crea un portal en la celda de origen que lleva a (row, col) de la zona actual
    virtual void add_portal(uint16_t origin_zone, int origin_row, int origin_col, int row,
                            int col) = 0;
    // Avisa que terminó la creación del portal (creado o cancelado)
    virtual void end_portal_creation() = 0;

    virtual bool confirm_cancel_portal() = 0;
    virtual void show_message(const QString& title, const QString& text) = 0;
    virtual void show_warning(const QString& title, const QString& text) = 0;

    virtual ~PortalCreator() = default;
};

#endif  // PORTAL_CREATOR_H
