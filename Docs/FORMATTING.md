# Source formatting

ViperNode uses two spaces for HTML, CSS, JavaScript, JSON and C++, and four spaces for Python. Keep source files readable; generated WebAssembly and its JavaScript glue are not edited or formatted manually.

The repository includes EditorConfig, Prettier, clang-format and VS Code workspace settings. Open the project folder in VS Code. Install the recommended extensions if you want editor formatting for future changes. The supplied source is already formatted. Format on save is intentionally disabled so opening or saving the project does not automatically rewrite files.

For future changes, use **Format Document** in VS Code or the relevant formatter below. These tools are optional for development and are never required to play or build ViperNode.

- Web: `npx --yes prettier@3.6.2 --write "Web/**/*.{html,css,js,mjs,json}" "Tests/*.mjs"`.
- C++: `clang-format -i Headers/*.h Sources/*.cpp Tests/*.cpp`
- Python: `python3 -m black Scripts Tests` (requires Black).

For the manifest specifically, use `npx --yes prettier@3.6.2 --parser json --write Web/manifest.webmanifest`.

After changing source, run the native tests and rebuild the web app. Never format `build-web/` or hand-edit its generated files. The build script updates the service worker fingerprint automatically.
