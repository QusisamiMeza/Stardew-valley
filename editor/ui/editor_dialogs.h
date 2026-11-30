#ifndef EDITOR_DIALOGS_H
#define EDITOR_DIALOGS_H

#include <QString>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "map/zone.h"

class QWidget;

class EditorDialogs {
public:
    explicit EditorDialogs(QWidget& parent);

    void show_message(const QString& title, const QString& text) const;
    void show_warning(const QString& title, const QString& text) const;
    void show_error(const QString& title, const QString& text) const;
    void show_validation_errors(const std::vector<std::string>& errors) const;

    bool confirm_cancel_portal() const;

    std::optional<uint16_t> choose_zone(const std::vector<const Zone*>& zones) const;
    QString ask_save_path() const;

private:
    QWidget& parent;
};

#endif  // EDITOR_DIALOGS_H
