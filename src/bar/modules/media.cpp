#include "media.hpp"
#include "../../services/mpris_service.hpp"
#include "../bar.hpp"

namespace bar::modules {

// should probably move this to util later
static Gtk::Button *icon_button(Gtk::Label &label) {
    auto *button = Gtk::make_managed<Gtk::Button>();

    button->add_css_class("image_btn");
    button->set_has_frame(false);
    button->set_child(label);

    return button;
}

Media::Media(Gtk::Popover *popover, std::shared_ptr<bar::services::MprisService> service)
    : service(service) {
    this->set_orientation(bar::orientation);
    this->set_spacing(2);
    this->add_css_class("media");

    this->label->set_rotated(bar::orientation == Gtk::Orientation::VERTICAL);
    this->label->set_ellipsize(Pango::EllipsizeMode::END);
    this->label->set_max_width_chars(40);
    this->label->set_margin_start(4);
    this->label->set_margin_end(4);

    // Parent the popover to the module and open it from a click on the text, so the
    // label keeps its original size instead of inheriting a button's padding.
    this->popover = popover;
    if (this->popover)
        this->popover->set_parent(*this);
    auto click = Gtk::GestureClick::create();
    click->signal_pressed().connect([this](int, double, double) {
        if (!this->popover)
            return;
        if (this->popover->get_visible())
            this->popover->popdown();
        else
            this->popover->popup();
    });
    this->label->add_controller(click);

    auto *previous_label = Gtk::make_managed<Gtk::Label>("\uF048");
    this->play_label = Gtk::make_managed<Gtk::Label>("\uF04B");
    auto *next_label = Gtk::make_managed<Gtk::Label>("\uF051");
    this->previous_btn = icon_button(*previous_label);
    this->play_btn = icon_button(*this->play_label);
    this->next_btn = icon_button(*next_label);

    this->append(*this->previous_btn);
    this->append(*this->play_btn);
    this->append(*this->next_btn);
    this->append(*this->label);

    this->previous_btn->signal_clicked().connect([this]() { this->service->previous(); });
    this->play_btn->signal_clicked().connect([this]() { this->service->play_pause(); });
    this->next_btn->signal_clicked().connect([this]() { this->service->next(); });

    this->service->changed.connect(sigc::mem_fun(*this, &Media::update));
    this->update();
}

RotatedLabel *Media::text_label() const {
    return this->label;
}

void Media::update() {
    const auto &state = this->service->state();
    this->set_visible(state.available);
    if (!state.available)
        return;

    Glib::ustring text;
    for (gunichar c : state.title)
        text += (c == '\n' || c == '\r') ? ' ' : c;
    if (!state.artist.empty()) {
        Glib::ustring artist;
        for (gunichar c : state.artist)
            artist += (c == '\n' || c == '\r') ? ' ' : c;
        text = artist + " - " + text;
    }

    this->label->set_text(text.empty() ? "Unknown" : text);
    this->previous_btn->set_sensitive(state.can_previous);
    this->next_btn->set_sensitive(state.can_next);
    this->play_label->set_text(state.playing ? "\uF04C" : "\uF04B");
}

} // namespace bar::modules
