#pragma once
#include <gtkmm.h>
#include <string>

namespace bar::modules {
class CustomButton : public Gtk::Button {
    public:
    CustomButton(const std::string &, const std::string &, const std::string & = "default");
    ~CustomButton() = default;
};
} // namespace bar::modules
