#pragma once

#include <gtkmm.h>
#include <webkitgtk-6.0/webkit/webkit.h>

#include <iostream>
#include <string>
#include <unordered_map>

#include "uuid.hpp"
#include "handlers/nq_api.hpp"
#include "io.hpp"

using namespace std;

struct Tab {
    // uuid
    string uuid;

    // UI
    Gtk::Box* container = nullptr;
    Gtk::Label* title = nullptr;
    Gtk::Image* Icon = nullptr;
    Gtk::Entry* url_entry = nullptr;

    // webview, obviously
    WebKitWebView* web_view = nullptr;

    // state
    string url;
};


/**
 * ## Tabs Manager
 * @brief Represents the management of all tabs in NQ-Browser.
 * @param main_parent A `Gtk::Box` element that will be responsible for display the `WebKit WebView`.
 * @param tab_parent A `Gtk::Box` element responsible for display all the tabs.
 * @param url_entry A `Gtk::Entry` element responsible for display the tab URL.
 * @param verbose A `bool` value that tells if the class cant print in the console.
 * @returns void
 */
class TabsManager {
    private:
        Gtk::Stack tabs_stack;

        Gtk::Box *main_parent;
        Gtk::Box *tab_parent;
        Gtk::Entry *url_entry;
        bool verbose;

        unordered_map<string, Tab> tabs;
    public:
        TabsManager(Gtk::Box& main_parent, Gtk::Box& tab_parent, Gtk::Entry& url_entry, bool verbose):
            main_parent(&main_parent), tab_parent(&tab_parent), url_entry(&url_entry), verbose(verbose) {
            WebKitWebsiteDataManager* website_data_manager =
                webkit_network_session_get_website_data_manager(
                    webkit_network_session_get_default()
                );

            webkit_website_data_manager_set_favicons_enabled(
                website_data_manager,
                TRUE
            );

            tabs_stack.set_hexpand();
            tabs_stack.set_vexpand();

            main_parent.append(tabs_stack);
        }
        /**
         * ## Add Tab
         * @brief Creates a new tab with `WebKit WebView` included, automatically registering to the list of tabs and displaying on the screen.
         * @param url A `std::string` value that will tell what URL the WebView must open. If empty, the default value will be `nq://home`.
         * @param auto_show A `bool` value that represents if the WebView must be displayed right after the creation of the tab.
         * @returns The tab UUID.
         */
        string add_tab(string url = "", bool auto_show = true, bool expose_api = true) {
            string tab_uuid = gen_uuid();

            if (verbose) std::cout << INFO << "Tab UUID created!: '" << tab_uuid << "'" << std::endl;

            // main container
            auto *tab_container = Gtk::make_managed<Gtk::Box>();
            tab_container->set_spacing(8);
            tab_container->set_hexpand();
            tab_container->set_name(tab_uuid);
            tab_container->add_css_class("tab-container");
            tab_container->set_size_request(-1, 32);
            tab_container->set_margin(3);

            auto click_controller = Gtk::GestureClick::create();

            click_controller->signal_pressed().connect(
                [this, tab_uuid](int n_press, double x, double y) {
                    tabs_stack.set_visible_child(tab_uuid);
                }
            );

            tab_container->add_controller(click_controller);

            auto *tab_icon = Gtk::make_managed<Gtk::Image>();
            tab_icon->set_from_icon_name("x-office-calendar-symbolic");
            tab_icon->set_size_request(32, 32);

            auto *tab_title = Gtk::make_managed<Gtk::Label>();
            tab_title->set_text("Browser Tab");
            tab_title->set_ellipsize(Pango::EllipsizeMode::END);
            tab_title->set_max_width_chars(20);

            auto *tab_spacer = Gtk::make_managed<Gtk::Box>();
            tab_spacer->set_hexpand();

            auto *close_tab = Gtk::make_managed<Gtk::Button>();
            close_tab->set_image_from_icon_name("window-close-symbolic");
            close_tab->set_size_request(-1, 32);
            
            close_tab->signal_clicked().connect([this, tab_uuid]() {
                remove_tab(tab_uuid);
            });

            tab_container->append(*tab_icon);
            tab_container->append(*tab_title);
            tab_container->append(*tab_spacer);
            tab_container->append(*close_tab);

            WebKitWebView* web_view =
                WEBKIT_WEB_VIEW(webkit_web_view_new());
            
            gtk_widget_add_css_class(
                GTK_WIDGET(web_view),
                "web-view"
            );

            g_signal_connect(
                web_view,
                "notify::favicon",
                G_CALLBACK(+[](GObject* object, GParamSpec*, gpointer data) {
                    auto* web_view = WEBKIT_WEB_VIEW(object);
                    auto* image = GTK_IMAGE(data);

                    GdkTexture* favicon =
                        webkit_web_view_get_favicon(web_view);

                    if (favicon) {

                        gtk_image_set_from_paintable(
                            image,
                            GDK_PAINTABLE(favicon)
                        );
                    }
                }),
                tab_icon->gobj()
            );
            
            g_signal_connect(
                web_view,
                "notify::title",
                G_CALLBACK(+[](GObject* object, GParamSpec*, gpointer data) {
                    auto* web_view = WEBKIT_WEB_VIEW(object);
                    auto* label = GTK_LABEL(data);
                    
                    const char* title = webkit_web_view_get_title(web_view);
                    
                    gtk_label_set_text(
                        label,
                        title ? title : "Nq-Browser Tab"
                    );
                }),
                tab_title->gobj()
            );

            if (expose_api) {
                NQ::API::expose(web_view, verbose);
            }

            webkit_web_view_load_uri(web_view, 
                url.empty()
                    ? "nq://home"
                    : url.c_str()
            );
            
            tabs_stack.add(*Glib::wrap(GTK_WIDGET(web_view)), tab_uuid);

            tab_parent->append(*tab_container);
            

            if (auto_show) {
                tabs_stack.set_visible_child(tab_uuid);
            }

            Tab tab_info;
            tab_info.container = tab_container;
            tab_info.Icon = tab_icon;
            tab_info.title = tab_title;
            tab_info.url_entry = url_entry;
            tab_info.url = url;
            tab_info.uuid = tab_uuid;
            tab_info.web_view = web_view;

            tabs[tab_uuid] = tab_info;

            if (verbose) std::cout << SUCCESS << "Tab created and add to the list!" << std::endl;

            // to avoid segfaults ;)
            g_signal_connect(
                web_view,
                "notify::uri",
                G_CALLBACK(+[](GObject* object, GParamSpec*, gpointer data) {
                    auto* web_view = WEBKIT_WEB_VIEW(object);
                    auto* tab = static_cast<Tab*>(data);

                    const char* uri = webkit_web_view_get_uri(web_view);

                    tab->url = uri ? uri : "";
                    
                    gtk_editable_set_text(
                        GTK_EDITABLE(tab->url_entry->gobj()),
                        uri ? uri : ""
                    );
                }),
                &tabs[tab_uuid]
            );

            return tab_uuid;
        }

        /**
         * ## Show Tab
         * @brief Displays the tab specified by the UUID.
         * @param uuid A `std::string` value that represents the tab UUID.
         * @note If the tab don't exists it will NOT throw any error, just return.
         * @returns void
         */
        void show_tab(const string& uuid) {
            auto it = tabs.find(uuid);

            if (it == tabs.end()) {
                if (verbose) std::cout << WARNING << "Can't found the tab UUID: '" << uuid << "' :(" << std::endl;
                return;
            }

            if (verbose) std::cout << SUCCESS << "Tab UUID found: '" << uuid << "'!" << std::endl;
            tabs_stack.set_visible_child(*Glib::wrap(GTK_WIDGET(it->second.web_view)));
        }

        /**
         * ## Remove Tab
         * @brief Removes the tab specified by the UUID.
         * @param uuid A `std::string` value that represents the tab UUID.
         * @note if the tab don't exists it will NOT throw any error, just return.
         * @returns void
         */
        void remove_tab(const string& uuid) {
            auto it = tabs.find(uuid);

            if (it == tabs.end()) {
                if (verbose) std::cout << WARNING << "Can't remove the tab UUID: '" << uuid << "' :(" << std::endl;
                return;
            }

            bool was_active = tabs_stack.get_visible_child_name() == uuid;

            auto widget = Glib::wrap(GTK_WIDGET(it->second.web_view));

            tabs_stack.remove(*widget);
            tab_parent->remove(*it->second.container);
            tabs.erase(it);

            if (verbose) std::cout << SUCCESS << "Tab removed! '" << uuid << "'" << std::endl;

            if (was_active && !tabs.empty()) {
                auto next_tab = tabs.begin();
                show_tab(next_tab->second.uuid);
                if (verbose) std::cout << INFO << "Next tab was set as active!" << std::endl;
            }
        }

        /**
         * ## Has Tab
         * @brief Returns a value that represents if the tab specified by the UUID exists.
         * @param uuid A `std::string` value that represents the tab UUID.
         * @return A `bool` value that represents if the tab exists.
         */
        bool has_tab(const string& uuid) const {
            return tabs.contains(uuid);
        }

        /**
         * ## Get Active Tab
         * @brief Returns the tab object, specified by the UUID.
         * @note If the tab can't be found, it will throw a `runtime_error`, so use try/catch ;)
         * @returns A object that represents the active tab.
         */
        Tab& get_active_tab() {
            auto uuid = tabs_stack.get_visible_child_name();

            if (uuid.empty()) {
                throw runtime_error("No active tab :(");
            }

            if (verbose) std::cout << INFO << "Returning the active tab..." << std::endl;
            return tabs.at(uuid);
        }

        /**
         * ## Get Tab Count
         * @brief Returns a quantity of how much tabs exists.
         * @returns A `size_t` value that tells how much tabs exists.
         */
        size_t get_tab_count() const {
            return tabs.size();
        }

        /**
         * ## Set URL
         * @brief receives the tab UUID (leave empty for get the active one), an URL and set the active URI of the `Web View`.
         * @param raw_uuid The tab UUID, leave empty for get the active tab automatically.
         * @param url The new URL, leave empty and it will return the default home `nq://home`
         * @note The `url` parameter MUST be encoded and have the protocol (ex.: `https://`, `http://`, `nq://`)
         * @return The tab reference with the changes.
         */
        Tab& set_url(std::string raw_uuid = "", std::string url = "nq://home") {
            std::string tab_uuid = raw_uuid.empty()
                ? get_active_tab().uuid
                : raw_uuid;
            
            auto it = tabs.find(tab_uuid);

            if (it == tabs.end()) {
                throw runtime_error("The specified tab: '" + tab_uuid + "' don't exists :(");
            }

            Tab& tab = it->second;

            auto *web_view = tab.web_view;

            webkit_web_view_load_uri(web_view, url.c_str());

            tab.url = url;

            if (verbose) std::cout << SUCCESS << "Active tab URL set to: '" << url << "'!" << std::endl;

            return tab;
        }
};
