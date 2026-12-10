#include "handlers/nq_api.hpp"

#include <iostream>
#include <string>

#include "io.hpp"

namespace NQ::API {
    constexpr const char* NQ_VERSION = "0.0.1-alpha";

    static void on_message(
        WebKitUserContentManager* manager,
        JSCValue* message,
        gpointer user_data
    ) {
        auto* web_view = WEBKIT_WEB_VIEW(user_data);

        std::cout << "fui chamado!" << std::endl;

        gchar* request = jsc_value_to_string(message);

        if (strcmp(request, "getVersion") == 0) {
            std::cout << "pediu versão!" << std::endl;
        }

        g_free(request);

        std::string script =
            "window.dispatchEvent(new CustomEvent("
            "'nq:version', { detail: '" +
            std::string(NQ_VERSION) +
            "' }));";

        webkit_web_view_evaluate_javascript(
            web_view,
            script.c_str(),
            -1,
            nullptr,
            nullptr,
            nullptr,
            nullptr,
            nullptr
        );
    }
    
    void expose(WebKitWebView* web_view, bool verbose) {
        auto* manager = webkit_web_view_get_user_content_manager(web_view);

        if (verbose) std::cout << SUCCESS << "API exposed!" << std::endl;

        webkit_user_content_manager_register_script_message_handler(
            manager,
            "nq",
            nullptr
        );

        g_signal_connect(
            manager,
            "script-message-received::nq",
            G_CALLBACK(on_message),
            web_view
        );

        const char* api_script = R"JS(
            window.nq = {
                browser: {
                    getVersion() {
                        return new Promise((resolve) => {
                            
                            const handler = (event) => {
                                resolve(event.detail);
                            };

                            window.addEventListener(
                                "nq:version",
                                handler,
                                { once: true }
                            );

                            window.webkit.messageHandlers.nq.postMessage(
                                "getVersion"
                            );
                        });
                    }
                }
            };
        )JS";

        auto* user_script = webkit_user_script_new(
            api_script,
            WEBKIT_USER_CONTENT_INJECT_TOP_FRAME,
            WEBKIT_USER_SCRIPT_INJECT_AT_DOCUMENT_START,
            nullptr,
            nullptr
        );

        webkit_user_content_manager_add_script(
            manager,
            user_script
        );

        webkit_user_script_unref(user_script);
    }
}