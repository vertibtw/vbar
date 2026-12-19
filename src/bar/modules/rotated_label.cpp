#include "rotated_label.hpp"
#include <algorithm>

namespace bar::modules {

RotatedLabel::RotatedLabel(const Glib::ustring &text) {
    this->label.set_text(text);
    this->label.set_parent(*this);
}

RotatedLabel::~RotatedLabel() {
    this->label.unparent();
}

void RotatedLabel::set_text(const Glib::ustring &text) {
    if (this->label.get_text() == text)
        return;
    this->label.set_text(text);
    this->text_changed.emit();
}

void RotatedLabel::set_ellipsize(Pango::EllipsizeMode mode) {
    this->label.set_ellipsize(mode);
}

void RotatedLabel::set_max_width_chars(int chars) {
    this->label.set_max_width_chars(chars);
}

void RotatedLabel::set_max_text_length(int pixels) {
    if (this->max_text_length == pixels)
        return;
    this->max_text_length = pixels;
    this->queue_resize();
}

void RotatedLabel::set_rotated(bool rotated) {
    if (this->rotated == rotated)
        return;
    this->rotated = rotated;
    this->queue_resize();
}

bool RotatedLabel::is_rotated() const {
    return this->rotated;
}

int RotatedLabel::get_natural_text_length() const {
    int minimum = 0;
    int natural = 0;
    int minimum_baseline = -1;
    int natural_baseline = -1;
    this->label.measure(Gtk::Orientation::HORIZONTAL, -1, minimum, natural, minimum_baseline, natural_baseline);
    return natural;
}

void RotatedLabel::measure_vfunc(Gtk::Orientation orientation, int for_size, int &minimum, int &natural,
                                 int &minimum_baseline, int &natural_baseline) const {
    // swaps the label's width and height
    const Gtk::Orientation child_orientation =
        this->rotated
            ? (orientation == Gtk::Orientation::HORIZONTAL ? Gtk::Orientation::VERTICAL : Gtk::Orientation::HORIZONTAL)
            : orientation;

    this->label.measure(child_orientation, for_size, minimum, natural, minimum_baseline, natural_baseline);

    if (this->max_text_length >= 0 && child_orientation == Gtk::Orientation::HORIZONTAL) {
        natural = std::min(natural, this->max_text_length);
        minimum = std::min(minimum, natural);
    }

    if (this->rotated) {
        minimum_baseline = -1;
        natural_baseline = -1;
    }
}

void RotatedLabel::size_allocate_vfunc(int width, int height, int baseline) {
    if (!this->rotated) {
        this->label.size_allocate(Gdk::Rectangle(0, 0, width, height), baseline);
        return;
    }

    // The child is laid out in unrotated coordinates, so its dimensions are swappe
    this->label.size_allocate(Gdk::Rectangle(0, 0, height, width), -1);
}

void RotatedLabel::snapshot_vfunc(const Glib::RefPtr<Gtk::Snapshot> &snapshot) {
    if (!this->rotated) {
        this->snapshot_child(this->label, snapshot);
        return;
    }

    snapshot->save();
    snapshot->translate(Gdk::Graphene::Point(this->get_width(), 0));
    snapshot->rotate(90);
    this->snapshot_child(this->label, snapshot);
    snapshot->restore();
}

Gtk::SizeRequestMode RotatedLabel::get_request_mode_vfunc() const {
    const auto mode = this->label.get_request_mode();
    if (!this->rotated)
        return mode;

    if (mode == Gtk::SizeRequestMode::HEIGHT_FOR_WIDTH)
        return Gtk::SizeRequestMode::WIDTH_FOR_HEIGHT;
    if (mode == Gtk::SizeRequestMode::WIDTH_FOR_HEIGHT)
        return Gtk::SizeRequestMode::HEIGHT_FOR_WIDTH;
    return mode;
}

} // namespace bar::modules
