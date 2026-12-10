#include <QApplication>
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setStyle("Fusion");   // ستايل ثابت عشان الـ QSS يطلع نفس الشكل على أي جهاز

    MainWindow window;
    window.show();
    return app.exec();
}
