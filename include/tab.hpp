#pragma once

#include <gtkmm.h>
#include <webkitgtk-6.0/webkit/webkit.h>

#include <string>

using namespace std;

struct Tab {
    // identification
    string uuid;

    // UI
    Gtk::Box* container = nullptr;
    Gtk::Label* title = nullptr;
    Gtk::Image* icon = nullptr;

    // browser, obviously
    WebKitWebView* webview = nullptr;

    // state
    string url;
};