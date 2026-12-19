# Bundled runtime components

This preview dynamically links the unmodified Qt Core, Gui and Widgets libraries
from Qt 6.11.2, plus the Windows platform/style plugins and the MinGW runtime.
These dependencies retain their original copyrights and licenses. Their license
texts, the installed Qt SPDX inventory, and Qt attribution pages are in `licenses/`.

- Qt source for this installed version: https://download.qt.io/archive/qt/6.11/6.11.2/submodules/
- Qt base source repository: https://code.qt.io/cgit/qt/qtbase.git/tree/?h=v6.11.2
- GCC runtime source: https://gcc.gnu.org/releases.html
- MinGW-w64 runtime source: https://www.mingw-w64.org/downloads/

Qt is linked through replaceable DLLs. The bundled dependency license texts do
not grant a separate license to the NumLab application code. This preview does
not add restrictions on modifying or replacing the bundled open-source libraries
or on reverse engineering the application for debugging such modifications.
