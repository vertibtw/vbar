#include "custom_button.hpp"
#include <glibmm/spawn.h>

namespace bar::modules {
CustomButton::CustomButton(const std::string &label, const std::string &exec) {
    this->set_label(label);
    this->add_css_class("custom_button");
    this->signal_clicked().connect([exec]() {
        Glib::spawn_async("", {"/bin/sh", "-c", exec});
    });
}
} // namespace bar::modules
