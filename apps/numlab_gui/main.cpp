#include "matrix_window.h"

#include <QApplication>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setStyle("Fusion");
    QApplication::setApplicationName("NumLab");
    MatrixWindow window;
    window.show();
    return app.exec();
}
