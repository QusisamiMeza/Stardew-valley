#ifndef PORTAL_CREATOR_H
#define PORTAL_CREATOR_H

#include <QObject>
#include <QString>
#include <cstdint>
#include <optional>

#include "map/zone.h"

class EditorDialogs;
class MapEditor;

class PortalCreator: public QObject {
    Q_OBJECT

public:
    PortalCreator(MapEditor& editor, const EditorDialogs& dialogs, QObject* parent = nullptr);

    uint16_t selected_zone_id() const;
    std::optional<uint16_t> ask_destination_zone();
    void show_zone(uint16_t zone_id);

    bool is_walkable(int row, int col) const;
    bool is_object_base(int row, int col) const;
    bool has_portal(int row, int col) const;
    void add_portal(uint16_t origin_zone, int origin_row, int origin_col, int row, int col);
    void end_portal_creation();

    void lock_zone_selection();
    void unlock_zone_selection();

    bool confirm_cancel_portal();
    void show_message(const QString& title, const QString& text);
    void show_warning(const QString& title, const QString& text);

signals:
    void zone_requested(uint16_t zone_id);
    void creation_ended();
    void zone_selection_locked(bool locked);

private:
    MapEditor& editor;
    const EditorDialogs& dialogs;

    bool is_selectable_portal_destination(const Zone& zone) const;
};

#endif  // PORTAL_CREATOR_H
