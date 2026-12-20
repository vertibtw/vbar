#pragma once
#include "rotated_label.hpp"
#include <gtkmm.h>
#include <memory>

namespace bar::services {
class MprisService;
}

namespace bar::modules {
class Media : public Gtk::Box {
    public:
    Media(Gtk::Popover *, std::shared_ptr<bar::services::MprisService>);
    ~Media() = default;
    RotatedLabel *text_label() const;

    private:
    std::shared_ptr<bar::services::MprisService> service;
    RotatedLabel *label = Gtk::make_managed<RotatedLabel>();
    Gtk::Popover *popover = nullptr;
    Gtk::Button *previous_btn = nullptr;
    Gtk::Button *play_btn = nullptr;
    Gtk::Button *next_btn = nullptr;
    Gtk::Label *play_label = nullptr;

    void update();
};
} // namespace bar::modules
