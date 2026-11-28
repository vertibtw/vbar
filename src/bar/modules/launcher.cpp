#include "launcher.hpp"
#include <format>
#include <iostream>

namespace bar::modules {
LauncherButton::LauncherButton() {
    this->label->set_text("");
    this->add_css_class("launcher_btn");
    this->set_child(*this->label);
    this->signal_clicked().connect([]() -> void {
        std::string cmd = "sh -c 'if pgrep -x rofi > /dev/null; then pkill -x rofi; else rofi -show drun ; fi'";
        Glib::spawn_command_line_async(cmd);
    });
}
} // namespace bar::modules
