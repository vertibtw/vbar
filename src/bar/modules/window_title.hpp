#pragma once
#include "../../ipc/hyprland/ipc.hpp"
#include "rotated_label.hpp"
#include <gtkmm.h>
#include <memory>
#include <string>

namespace bar {
namespace modules {
class WindowTitle : public Gtk::Box {
    private:
    Gtk::Image *icon;
    RotatedLabel *title;

    std::shared_ptr<hyprland::Ipc> ipc;

    std::unordered_map<std::string, Glib::RefPtr<Gio::Icon>> app_icons;
    [[nodiscard]] std::unordered_map<std::string, Glib::RefPtr<Gio::Icon>> get_app_icons();

    public:
    void on_window_title_change(std::string); // yes great name
    RotatedLabel *text_label() const;

    WindowTitle(std::shared_ptr<hyprland::Ipc>, bool show_icon = true);
    ~WindowTitle() = default;

    private:
    bool show_icon = true;
};
} // namespace modules
} // namespace bar
