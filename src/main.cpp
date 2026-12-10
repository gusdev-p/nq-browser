#include <gtkmm.h>
#include <webkitgtk-6.0/webkit/webkit.h>
#include <adwaita.h>
#include <gio/gio.h>

#include <iostream>
#include <string>
#include <unordered_map>

#include "uuid.hpp"
#include "handlers/nq_sheme_handler.hpp"
#include "tab_manager.hpp"
#include "io.hpp"

WebKitWebContext *context =
    webkit_web_context_get_default();

int main(int argc, char **argv) {
    bool verbose = false;

    for (int i = 0; i < argc; i++) {
        std::string arg = argv[i];

        if (arg == "--verbose" || arg == "-v") {
            verbose = true;
        }

        for (int j = i; j < argc - 1; j++) {
            argv[j] = argv[j + 1];
        }

        argc--;
        i--;
    }

    adw_init();

    std::shared_ptr<TabsManager> tabs_manager;

    auto app = Gtk::Application::create(
        "dev.gusdev-p.nq-browser"
    );


    app->signal_activate().connect([&]() {
        webkit_web_context_register_uri_scheme(
            context,
            "nq",
            nq_scheme_handler,
            nullptr,
            nullptr
        );

        auto builder = Gtk::Builder::create_from_resource(
            "/dev/gusdev-p/nq-browser/generated/main.ui"
        );

        auto css_provider = Gtk::CssProvider::create();

        css_provider->load_from_resource(
            "/dev/gusdev-p/nq-browser/generated/main.css"
        );
        
        Gtk::StyleContext::add_provider_for_display(
            Gdk::Display::get_default(),
            css_provider,
            GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
        );

        AdwStyleManager *style_manager = adw_style_manager_get_default();
        const bool is_dark_theme = 
            adw_style_manager_get_dark(style_manager)
                ? true // to guarantee
                : false;

        AdwApplicationWindow* window =
            ADW_APPLICATION_WINDOW(
                gtk_builder_get_object(
                    builder->gobj(),
                    "window"
                )
            );

        if (!window) {
            std::cerr << "Erro ao carregar a janela!\n";
            return;
        }

        auto webkit_container = std::dynamic_pointer_cast<Gtk::Box>(
            builder->get_object("webkit-container")
        );

        if (!webkit_container) {
            std::cerr << "Container WebKit não encontrado!\n";
            return;
        }

        auto tabs_container = std::dynamic_pointer_cast<Gtk::Box>(builder->get_object("tab-container"));

        if (!tabs_container) {
            std::cerr << "Can't get the 'tab-container' item :(" << std::endl;
            return;
        }

        
        auto url_entry = std::dynamic_pointer_cast<Gtk::Entry>(builder->get_object("url-entry"));
        
        if (!url_entry) {
            std::cerr << "can't get the 'url-entry'!" << std::endl;
            return;
        }

        tabs_manager = std::make_shared<TabsManager>(*webkit_container, *tabs_container, *url_entry, verbose);
        
        url_entry->signal_activate().connect([tabs_manager, url_entry, verbose]() {
            std::string url = url_entry->get_text();
            if (verbose) std::cout << INFO << "New URL: '" << url << "'" << std::endl;

            if (url.empty()) return;

            if (url.find("://") == std::string::npos && url.find('.') == std::string::npos) {
                gchar *encoded = g_uri_escape_string(
                    url.c_str(),
                    nullptr,
                    TRUE
                );

                std::string query = encoded;

                url = "https://www.google.com/search?q=" + query;

                g_free(encoded);
            }
            else if (url.find("://") == std::string::npos) {
                gchar *encoded = g_uri_escape_string(
                    url.c_str(),
                    nullptr,
                    TRUE
                );

                std::string query = encoded;

                url = "https://" + query;

                if (verbose) std::cout << INFO << "New URL result: '" << url << "'" << std::endl;

                g_free(encoded);
            }

            try {
                tabs_manager->set_url("", url);
            } catch (const std::exception& e) {
                if (verbose) std::cerr << ERROR << "Navigation error: " << e.what() << std::endl;
            }
        });


        auto icon = std::dynamic_pointer_cast<Gtk::Image>(builder->get_object("logo-img"));
        icon->set_hexpand(true);
        icon->set_vexpand(true);
        icon->set_from_resource(
            is_dark_theme
                ? "/dev/gusdev-p/nq-browser/logo/monochrome/light.svg"
                : "/dev/gusdev-p/nq-browser/logo/monochrome/dark.svg"
        );

        auto logo_button = std::dynamic_pointer_cast<Gtk::Button>(builder->get_object("logo"));
        
        auto logo_motion = Gtk::EventControllerMotion::create();

        logo_motion->signal_enter().connect([icon](double, double) {
            icon->set_from_icon_name("preferences-system-symbolic");
        });

        logo_motion->signal_leave().connect([icon, is_dark_theme]() {
            icon->set_from_resource(
                is_dark_theme
                    ? "/dev/gusdev-p/nq-browser/logo/monochrome/light.svg"
                    : "/dev/gusdev-p/nq-browser/logo/monochrome/dark.svg"
            );
        });

        logo_button->add_controller(logo_motion);

        tabs_manager.get()->add_tab();

        // set up the back and forward buttons
        auto forward_button = std::dynamic_pointer_cast<Gtk::Button>(
            builder->get_object("forward-button")
        );

        auto back_button = std::dynamic_pointer_cast<Gtk::Button>(
            builder->get_object("back-button")
        );

        if (!forward_button || !back_button) {
            std::cerr << "Can't get the 'forward' and 'back' buttons :(" << std::endl;
            return;
        }

        forward_button->signal_clicked().connect([tabs_manager, verbose]() {
            try {
                auto& active_tab = tabs_manager.get()->get_active_tab();
                auto *web_view = active_tab.web_view;

                if (webkit_web_view_can_go_forward(web_view)) {
                    webkit_web_view_go_forward(web_view);
                }
            } catch (const exception& e) {
                if (verbose) std::cerr << ERROR << "Can't go forward: " << e.what() << std::endl;
                return;
            }
        });

        back_button->signal_clicked().connect([tabs_manager, verbose]() {
            try {
                auto& active_tab = tabs_manager.get()->get_active_tab();
                auto *web_view = active_tab.web_view;

                if (webkit_web_view_can_go_back(web_view)) {
                    webkit_web_view_go_back(web_view);
                }
            } catch (const exception& e) {
                if (verbose) std::cerr << ERROR << "Can't go back: " << e.what() << std::endl;
                return;
            }

        });

        // main logic of creating tabs :0
        auto create_tab_button = std::dynamic_pointer_cast<Gtk::Button>(builder->get_object("new-tab"));

        create_tab_button->signal_clicked().connect([tabs_manager, tabs_container]() {
            tabs_manager.get()->add_tab();
        });

        gtk_application_add_window(
            GTK_APPLICATION(app->gobj()),
            GTK_WINDOW(window)
        );

        gtk_window_present(GTK_WINDOW(window));
    });

    return app->run(argc, argv);
}
