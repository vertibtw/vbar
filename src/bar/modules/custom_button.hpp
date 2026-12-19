#pragma once
#include "rotated_label.hpp"
#include <gtkmm.h>
#include <string>

namespace bar::modules {
class CustomButton : public Gtk::Button {
    public:
    CustomButton(const std::string &, const std::string &, const std::string & = "default", bool rotate = false);
    ~CustomButton() = default;
    RotatedLabel *text_label() const;

    private:
    RotatedLabel *text = nullptr;
};
} // namespace bar::modules
