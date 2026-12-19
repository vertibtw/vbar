#pragma once
#include <gtkmm.h>
#include <sigc++/sigc++.h>
#include <string>

namespace bar::modules {

class RotatedLabel : public Gtk::Widget {
    public:
    explicit RotatedLabel(const Glib::ustring &text = "");
    ~RotatedLabel() override;

    sigc::signal<void()> text_changed;

    void set_text(const Glib::ustring &text);
    void set_ellipsize(Pango::EllipsizeMode mode);
    void set_max_width_chars(int chars);
    void set_max_text_length(int pixels);
    void set_rotated(bool rotated);
    bool is_rotated() const;
    int get_natural_text_length() const;

    protected:
    void measure_vfunc(Gtk::Orientation orientation, int for_size, int &minimum, int &natural,
                       int &minimum_baseline, int &natural_baseline) const override;
    void size_allocate_vfunc(int width, int height, int baseline) override;
    void snapshot_vfunc(const Glib::RefPtr<Gtk::Snapshot> &snapshot) override;
    Gtk::SizeRequestMode get_request_mode_vfunc() const override;

    private:
    Gtk::Label label;
    bool rotated = false;
    int max_text_length = -1;
};

} // namespace bar::modules
