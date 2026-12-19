#include "custom_button.hpp"
#include <glibmm/spawn.h>
#include "../../util/log.hpp"
#include <format>

namespace bar::modules {
CustomButton::CustomButton(const std::string &label, const std::string &exec, const std::string &type, bool rotate) {
    this->text = Gtk::make_managed<RotatedLabel>(label);
    this->text->set_ellipsize(Pango::EllipsizeMode::END);
    this->text->set_rotated(rotate);
    this->set_child(*this->text);
    this->add_css_class("custom_button");

    if (type == "default" || type == "subtext" || type == "accent") {
        this->add_css_class("type-" + type);
    } else {
        lg::warn(std::format("unknown custom module type '{}', using default", type));
        this->add_css_class("type-default");
    }

    if (!exec.empty()) {
        this->signal_clicked().connect([exec]() {
            Glib::spawn_async("", {"/bin/sh", "-c", exec});
        });
    }
}

RotatedLabel *CustomButton::text_label() const {
    return this->text;
}
} // namespace bar::modules
