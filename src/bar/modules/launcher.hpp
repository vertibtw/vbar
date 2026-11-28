#pragma once
#include <cstdlib>
#include <gtkmm.h>

namespace bar::modules {
class LauncherButton : public Gtk::Button {
    public:
    Gtk::Label *label = Gtk::make_managed<Gtk::Label>();
    LauncherButton();
    ~LauncherButton() = default;
};
} // namespace bar::modules
