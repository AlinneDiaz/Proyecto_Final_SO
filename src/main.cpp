// Simulador de Sistemas Operativos - Equipo 13

#include <QApplication>
#include <QWidget>

int main(int argc, char* argv[]) {

    QApplication app(argc, argv);

    QApplication::setStyle("Fusion");

    QWidget ventana;
    ventana.setWindowTitle("Simulador de Sistemas Operativos - Equipo 13");
    ventana.resize(900, 600);
    ventana.show();

    return app.exec();
}
