#pragma once

#include <gtkmm.h>
#include <webkitgtk-6.0/webkit/webkit.h>

#include <iostream>
#include <string>
#include <unordered_map>

#include "uuid.hpp"

using namespace std;

struct Tab {
    // uuid
    string uuid;

    // UI
    Gtk::Box* container = nullptr;
    Gtk::Label* title = nullptr;
    Gtk::Image* Icon = nullptr;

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
 * @returns void
 */
class TabsManager {
    private:
        Gtk::Stack tabs_stack;

        Gtk::Box *main_parent;
        Gtk::Box *tab_parent;

        unordered_map<string, Tab> tabs;
    public:
        TabsManager(Gtk::Box& main_parent, Gtk::Box& tab_parent): main_parent(&main_parent), tab_parent(&tab_parent) {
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
        string add_tab(string url = "", bool auto_show = true) {
            string tab_uuid = gen_uuid();

            // main container
            auto *tab_container = Gtk::make_managed<Gtk::Box>();
            tab_container->set_spacing(8);
            tab_container->set_hexpand();
            tab_container->set_name(tab_uuid);
            tab_container->add_css_class("tab-container");
            tab_container->set_size_request(-1, 32);
            tab_container->set_margin(3);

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

            tab_container->append(*tab_icon);
            tab_container->append(*tab_title);
            tab_container->append(*tab_spacer);
            tab_container->append(*close_tab);

            WebKitWebView* web_view =
                WEBKIT_WEB_VIEW(webkit_web_view_new());
            
            auto* prop = g_object_class_find_property(
                G_OBJECT_GET_CLASS(web_view),
                "favicon"
            );

            std::cout << "Favicon property: "
                << (prop ? "EXISTS" : "NOT FOUND")
                << std::endl;
            
            guint signal_id = g_signal_lookup(
                "notify",
                G_OBJECT_TYPE(web_view)
            );
            
            std::cout << "notify signal: " << signal_id << std::endl;

            g_signal_connect(
                web_view,
                "notify::favicon",
                G_CALLBACK(+[](GObject* object, GParamSpec*, gpointer data) {
                    auto* web_view = WEBKIT_WEB_VIEW(object);
                    auto* image = GTK_IMAGE(data);

                    GdkTexture* favicon =
                        webkit_web_view_get_favicon(web_view);

                    std::cout << "[FAVICON] Signal triggered!" << std::endl;

                    if (favicon) {
                        std::cout << "[FAVICON] Found!" << std::endl;

                        gtk_image_set_from_paintable(
                            image,
                            GDK_PAINTABLE(favicon)
                        );
                    } else {
                        std::cout << "[FAVICON] nullptr!" << std::endl;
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
            tab_info.url = url;
            tab_info.uuid = tab_uuid;
            tab_info.web_view = web_view;

            tabs[tab_uuid] = tab_info;

            // to avoid segfaults ;)
            g_signal_connect(
                web_view,
                "notify::uri",
                G_CALLBACK(+[](GObject* object, GParamSpec*, gpointer data) {
                    auto* web_view = WEBKIT_WEB_VIEW(object);
                    auto* tab = static_cast<Tab*>(data);

                    const char* uri = webkit_web_view_get_uri(web_view);

                    tab->url = uri ? uri : "";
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
                return;
            }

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
                return;
            }

            auto widget = Glib::wrap(GTK_WIDGET(it->second.web_view));

            tabs_stack.remove(*widget);
            tab_parent->remove(*it->second.container);
            tabs.erase(it);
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
};
