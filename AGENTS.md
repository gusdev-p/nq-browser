# NQ-Browser Agent Notes

## Project

- C++20 desktop browser using GTK4/gtkmm, WebKitGTK 6, and libadwaita.
- Entry point: `src/main.cpp`.
- Tab lifecycle and WebKit views: `include/tab_manager.hpp`.
- Custom `nq://` resources: `include/handlers/nq_sheme_handler.hpp` and `resources/`.

## UI and Resources

- Edit the UI source in `blueprint-ui/main.blp` and CSS in `blueprint-ui/main.css`.
- `resources/main.ui` and `resources/main.css` are generated during the build; do not hand-edit them.
- Add packaged assets to `resources/nq.gresource.xml` and update the matching dependency list in `CMakeLists.txt`.

## Build

- Build an existing configuration: `make compile`.
- Configure and build: `make compile-all`.
- Run the application: `make test`.
- `config.mk` defines the build directory and whether `compile-full` auto-runs the app.

## Editing Guidelines

- Keep changes small and consistent with the existing structure and style.
- Explain planned source changes and get explicit approval before editing files.
- Do not use `sudo` or `apt` without explicit approval.
- Preserve widget and callback lifetimes: WebKit signal data must outlive the connected signal.
